/* ---------- headers */

#include <xtl.h>
#include <string.h>

#include "omaha\cseries\async_io_windows.h"

#include "baselib\synchronized_value_windows.h"
#include "core\corelib\cseries\cseries_asserts.h"
#include "core\corelib\cseries\cseries_events.h"
#include "core\corelib\cseries\cseries_macros.h"
#include "core\corelib\cseries\cseries_string.h"
#include "omaha\cseries\async_io_profile.h"
#include "omaha\cseries\async_spasm.h"
#include "omaha\cseries\cseries.h"
#include "omaha\cseries\cseries_strings.h"
#include "omaha\cseries\cseries_wrapped.h"
#include "omaha\profiler\profiler.h"
#include "omaha\shell\shell_xenon.h"
#include "omaha\tag_files\files.h"

#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\cseries\\async_io_windows.cpp"

/* ---------- constants */

#define UTILITY_DRIVE_FILE_ALIGNMENT 4096
#define VALID_HANDLE(handle) ((handle) != NULL && (handle) != INVALID_HANDLE_VALUE)
#define TEST_BIT(flags, bit) (((flags) & FLAG(bit)) != 0)

enum
{
    k_async_io_max_read_chunk_size = 128 * 1024,
    k_async_io_max_write_chunk_size = 128 * 1024,
};

enum e_async_copy_state
{
    _async_copy_state_initialize = 0,
    _async_copy_state_seek_dest = 1,
    _async_copy_state_read = 2,
    _async_copy_state_write = 3,
    _async_copy_state_done = 4,
};

/* ---------- definitions */

struct s_create_file_task
{
    char file_path[256];
    unsigned long desired_access;
    unsigned long share_mode;
    unsigned long creation_disposition;
    unsigned long flags_and_attributes;
    s_file_handle volatile * out_handle;
    bool create_parent_directories;
};

struct s_close_file_task
{
    s_file_handle file;
    bool flush_stfs;
};

struct s_get_file_size_task
{
    s_file_handle file;
    unsigned long volatile * out_file_size;
};

struct s_file_raw_handle_based_task
{
    s_file_handle file;
};

struct s_read_entire_file_task
{
    s_file_handle file;
    char file_name[256];
    void * buffer;
    unsigned long buffer_size;
    unsigned long * out_file_size;
    c_synchronized_int32 * success;
    unsigned long file_size;
};

struct s_write_buffer_to_file_task
{
    s_file_handle file;
    char file_name[256];
    void const * buffer;
    unsigned long size;
    long flags;
    c_synchronized_int32 * success;
};

struct s_read_position_task
{
    s_file_handle file;
    void * buffer;
    unsigned long size;
    unsigned long offset;
    c_synchronized_int32 * bytes_read;
    unsigned long total_bytes_read;
};

struct s_write_position_task
{
    s_write_position_task(void);

    s_file_handle file;
    void * buffer;
    unsigned long size;
    unsigned long offset;
    c_synchronized_int32 * bytes_written;
    unsigned long total_bytes_written;
    c_flags_zero_init<e_write_position_flags, unsigned long, 1> flags;
    bool flush_buffers;
};

struct s_copy_position_task
{
    s_file_handle source_file;
    s_file_handle dest_file;
    long source_offset;
    long dest_offset;
    void * buffer;
    unsigned long size;
    c_synchronized_int32 * bytes_copied;
    unsigned long total_bytes_copied;
    long write_phase;
    bool is_utility_drive;
};

struct s_set_file_size_task
{
    s_file_handle file;
    long size;
    c_synchronized_int32 * success;
};

struct s_delete_file_task
{
    char file_name[256];
    bool wait_until_deleted;
    c_synchronized_int32 * success;
};

struct s_copy_file_task
{
    e_async_copy_state state;
    s_file_handle source_file;
    s_file_handle dest_file;
    unsigned long source_size;
    unsigned long bytes_read;
    unsigned long bytes_written;
    void * copy_buffer;
    unsigned long copy_buffer_size;
    bool is_utility_drive;
    c_synchronized_int32 * success;
    unsigned long storage[62];
};

struct s_enumerate_files_task
{
    bool started;
    char directory[256];
    s_find_file_data * find_file_data;
    unsigned long find_flags;
    long maximum_count;
    s_file_reference * out_references;
    long * out_reference_count;
    c_synchronized_int32 * success;
};

/* ---------- prototypes */

static unsigned long int_min(unsigned long a, int b);
static e_async_completion async_copy_file_callback(void * context);
static void async_io_report_error(bool succeeded);
static void async_io_verify_writeable_memory(void * memory, long size);
static void async_create_file_task_initialize(
    char const * file_path,
    unsigned long desired_access,
    e_file_open_disposition disposition,
    unsigned long flags_and_attributes,
    long category,
    long priority,
    s_file_handle volatile * out_handle,
    s_create_file_task * task);
static void verify_write_alignment(unsigned long position, unsigned long size);
static unsigned long set_file_position(void * file, unsigned long position);
static e_async_completion async_create_file_callback(void * context);
static e_async_completion async_close_file_callback(void * context);
static e_async_completion async_get_file_size_callback(void * context);
static e_async_completion async_flush_file_callback(void * context);
static e_async_completion async_read_entire_file_callback(void * context);
static e_async_completion async_write_buffer_to_file_callback(void * context);
static e_async_completion async_read_position_callback(void * context);
static e_async_completion async_write_position_callback(void * context);
static e_async_completion async_copy_position_callback(void * context);
static e_async_completion async_set_file_size_callback(void * context);
static e_async_completion async_delete_file_callback(void * context);
static e_async_completion async_enumerate_files_callback(void * context);

/* ---------- globals */

static unsigned long g_async_io_last_error;
static void * g_async_io_last_seek_file;

/* ---------- public code */

s_write_position_task::s_write_position_task(void) :
    flags()
{
}

s_async_task_id async_create_file(
    char const * file_path,
    unsigned long desired_access,
    e_file_open_disposition disposition,
    unsigned long flags_and_attributes,
    long category,
    long priority,
    s_file_handle volatile * out_handle,
    c_async_completion_flag * done)
{
    s_create_file_task task;
    async_create_file_task_initialize(
        file_path,
        desired_access,
        disposition,
        flags_and_attributes,
        category,
        priority,
        out_handle,
        &task);
    s_async_task_id task_id = async_task_add(priority, &task, category, async_create_file_callback, done);
    return task_id;
}

bool async_file_set_file_allocated_size_synchronous(
    char const * root_path,
    s_file_handle file,
    unsigned long allocated_size,
    __int64 * out_free_space_delta)
{
    assert_tag_debug_untracked_jul_11_2011(321, file_handle_is_valid(file));

    __int64 initial_free_bytes;
    __int64 ending_free_bytes;
    c_status_value<BOOL, FALSE> did_succeed(TRUE);
    did_succeed = GetDiskFreeSpaceExA(root_path, (PULARGE_INTEGER)&initial_free_bytes, NULL, NULL);

    bool was_successful = false;
    if (file_handle_is_valid(file))
    {
        __int64 allocation_size = allocated_size;
        if (SetFileInformationByHandle((HANDLE)file.m_handle, FileAllocationInfo, &allocation_size, sizeof(allocation_size)))
        {
            was_successful = true;
        }
        else
        {
            shell_flush_utility_drive();
            if (SetFileInformationByHandle((HANDLE)file.m_handle, FileAllocationInfo, &allocation_size, sizeof(allocation_size)))
            {
                was_successful = true;
            }
        }
    }

    async_io_report_error(was_successful);

    did_succeed = GetDiskFreeSpaceExA(root_path, (PULARGE_INTEGER)&ending_free_bytes, NULL, NULL);
    *out_free_space_delta = initial_free_bytes - ending_free_bytes;
    return was_successful;
}

s_async_task_id async_close_file(
    s_file_handle file,
    long category,
    long priority,
    c_async_completion_flag * done)
{
    s_close_file_task task;
    memset(&task, 0, sizeof(task));
    task.file = file;
    task.flush_stfs = true;
    s_async_task_id task_id = async_task_add(priority, &task, category, async_close_file_callback, done);
    return task_id;
}

s_async_task_id async_close_file_no_stfs_flush(
    s_file_handle file,
    long category,
    long priority,
    c_async_completion_flag * done)
{
    s_close_file_task task;
    memset(&task, 0, sizeof(task));
    task.file = file;
    task.flush_stfs = false;
    s_async_task_id task_id = async_task_add(priority, &task, category, async_close_file_callback, done);
    return task_id;
}

s_async_task_id async_get_file_size(
    s_file_handle file,
    unsigned long volatile * out_file_size,
    long category,
    long priority,
    c_async_completion_flag * done)
{
    *out_file_size = 0;

    s_get_file_size_task task;
    memset(&task, 0, sizeof(task));
    task.file = file;
    task.out_file_size = out_file_size;
    s_async_task_id task_id = async_task_add(priority, &task, category, async_get_file_size_callback, done);
    return task_id;
}

s_async_task_id async_flush_file(
    s_file_handle file,
    long category,
    long priority,
    c_async_completion_flag * done)
{
    s_file_raw_handle_based_task task;
    memset(&task, 0, sizeof(task));
    task.file = file;
    s_async_task_id task_id = async_task_add(priority, &task, category, async_flush_file_callback, done);
    return task_id;
}

s_async_task_id async_read_entire_file(
    char const * file_name,
    void * buffer,
    unsigned long buffer_size,
    unsigned long * out_file_size,
    long category,
    long priority,
    c_synchronized_int32 * success,
    c_async_completion_flag * done)
{
    async_io_verify_writeable_memory(buffer, buffer_size);
    if (success != NULL)
    {
        *success = false;
    }
    if (out_file_size != NULL)
    {
        *out_file_size = 0;
    }

    s_read_entire_file_task task;
    memset(&task, 0, sizeof(task));
    csstrnzcpy(task.file_name, file_name, sizeof(task.file_name));
    task.buffer = buffer;
    task.buffer_size = buffer_size;
    task.out_file_size = out_file_size;
    task.success = success;
    task.file.m_handle = (unsigned long)INVALID_HANDLE_VALUE;
    task.file_size = (unsigned long)NONE;
    s_async_task_id task_id = async_task_add(priority, &task, category, async_read_entire_file_callback, done);
    return task_id;
}

s_async_task_id async_write_buffer_to_file(
    char const * file_name,
    void const * buffer,
    unsigned long size,
    long flags,
    long category,
    long priority,
    c_synchronized_int32 * success,
    c_async_completion_flag * done)
{
    if (success != NULL)
    {
        *success = false;
    }

    s_write_buffer_to_file_task task;
    memset(&task, 0, sizeof(task));
    csstrnzcpy(task.file_name, file_name, sizeof(task.file_name));
    task.buffer = buffer;
    task.size = size;
    task.flags = flags;
    task.success = success;
    task.file.m_handle = (unsigned long)INVALID_HANDLE_VALUE;
    s_async_task_id task_id = async_task_add(priority, &task, category, async_write_buffer_to_file_callback, done);
    return task_id;
}

s_async_task_id async_read_position(
    s_file_handle file,
    void * buffer,
    long size,
    unsigned long offset,
    long category,
    long priority,
    c_synchronized_int32 * bytes_read,
    c_async_completion_flag * done)
{
    return async_read_position_ex(
        file,
        buffer,
        size,
        offset,
        category,
        priority,
        bytes_read,
        done,
        _async_block_if_full_block);
}

s_async_task_id async_read_position_ex(
    s_file_handle file,
    void * buffer,
    long size,
    unsigned long offset,
    long category,
    long priority,
    c_synchronized_int32 * bytes_read,
    c_async_completion_flag * done,
    e_async_block_if_full block_if_full)
{
    assert_tag_debug_untracked_jul_11_2011(549, file_handle_is_valid(file));
    async_io_verify_writeable_memory(buffer, size);

    s_read_position_task task;
    memset(&task, 0, sizeof(task));
    task.file = file;
    task.buffer = buffer;
    task.size = size;
    task.offset = offset;
    task.bytes_read = bytes_read;
    s_async_task_id task_id = async_task_add_ex(priority, &task, category, async_read_position_callback, done, block_if_full);
    return task_id;
}

s_async_task_id async_write_position(
    s_file_handle file,
    void * buffer,
    long size,
    unsigned long offset,
    long category,
    long priority,
    bool flush_buffers,
    c_synchronized_int32 * bytes_written,
    c_async_completion_flag * done)
{
    c_flags_zero_init<e_write_position_flags, unsigned long, 1> flags;
    flags.clear();
    s_async_task_id task_id = async_write_position_ex(
        file,
        buffer,
        size,
        offset,
        flags,
        category,
        priority,
        flush_buffers,
        bytes_written,
        done);
    return task_id;
}

s_async_task_id async_write_position_ex(
    s_file_handle file,
    void * buffer,
    long size,
    unsigned long offset,
    c_flags_zero_init<e_write_position_flags, unsigned long, 1> flags,
    long category,
    long priority,
    bool flush_buffers,
    c_synchronized_int32 * bytes_written,
    c_async_completion_flag * done)
{
    s_write_position_task task;
    if (flush_buffers)
    {
        verify_write_alignment(offset, size);
    }
    if (bytes_written != NULL)
    {
        bytes_written->set(0);
    }

    memset(&task, 0, sizeof(task));
    task.file = file;
    task.buffer = buffer;
    task.size = size;
    task.offset = offset;
    task.bytes_written = bytes_written;
    task.flags = flags;
    task.flush_buffers = flush_buffers;
    s_async_task_id task_id = async_task_add(priority, &task, category, async_write_position_callback, done);
    return task_id;
}

s_async_task_id async_copy_position(
    s_file_handle source_file,
    s_file_handle dest_file,
    void * buffer,
    long size,
    long source_offset,
    long dest_offset,
    long category,
    long priority,
    bool is_utility_drive,
    c_synchronized_int32 * bytes_copied,
    c_async_completion_flag * done)
{
    if (bytes_copied != NULL)
    {
        bytes_copied->set(0);
    }
    async_io_verify_writeable_memory(buffer, size);

    s_copy_position_task task;
    memset(&task, 0, sizeof(task));
    task.source_file = source_file;
    task.dest_file = dest_file;
    task.buffer = buffer;
    task.size = size;
    task.source_offset = source_offset;
    task.dest_offset = dest_offset;
    task.bytes_copied = bytes_copied;
    task.is_utility_drive = is_utility_drive;
    s_async_task_id task_id = async_task_add(priority, &task, category, async_copy_position_callback, done);
    return task_id;
}

s_async_task_id async_set_file_size(
    s_file_handle file,
    long size,
    long category,
    long priority,
    c_synchronized_int32 * success,
    c_async_completion_flag * done)
{
    if (success != NULL)
    {
        *success = false;
    }

    s_set_file_size_task task;
    memset(&task, 0, sizeof(task));
    task.file = file;
    task.size = size;
    task.success = success;
    s_async_task_id task_id = async_task_add(priority, &task, category, async_set_file_size_callback, done);
    return task_id;
}

s_async_task_id async_delete_file(
    char const * file_name,
    bool wait_until_deleted,
    long category,
    long priority,
    c_synchronized_int32 * success,
    c_async_completion_flag * done)
{
    if (success != NULL)
    {
        *success = false;
    }

    s_delete_file_task task;
    memset(&task, 0, sizeof(task));
    csstrnzcpy(task.file_name, file_name, sizeof(task.file_name));
    task.wait_until_deleted = wait_until_deleted;
    task.success = success;
    s_async_task_id task_id = async_task_add(priority, &task, category, async_delete_file_callback, done);
    return task_id;
}

s_async_task_id async_copy_file_from_existing_file(
    char const * source_file_name,
    char const * dest_file_name,
    void * buffer,
    unsigned long buffer_size,
    long category,
    long priority,
    c_synchronized_int32 * success,
    c_async_completion_flag * done)
{
    assert_tag_debug_untracked_jul_11_2011(728, source_file_name!=NULL);
    assert_tag_debug_untracked_jul_11_2011(729, dest_file_name!=NULL);
    assert_tag_debug_untracked_jul_11_2011(730, buffer!=NULL);
    assert_tag_debug_untracked_jul_11_2011(731, buffer_size>0);
    assert_tag_debug_untracked_jul_11_2011(732, success!=NULL);
    assert_tag_debug_untracked_jul_11_2011(733, done!=NULL);

    if (g_force_aligned_utility_drive && shell_file_is_utility_drive_path(dest_file_name))
    {
        assert_tag_debug_untracked_jul_11_2011(744, (buffer_size%UTILITY_DRIVE_FILE_ALIGNMENT)==0);
    }

    s_copy_file_task task;
    memset(&task, 0, sizeof(task));
    task.state = _async_copy_state_initialize;
    task.copy_buffer = buffer;
    task.copy_buffer_size = buffer_size;
    task.is_utility_drive = shell_file_is_utility_drive_path(dest_file_name);
    task.success = success;

    s_async_task_id task_id = async_perform_operation_between_files(
        source_file_name,
        dest_file_name,
        false,
        true,
        false,
        false,
        1,
        2,
        category,
        priority,
        &task,
        sizeof(task),
        async_copy_file_callback,
        done,
        &task.source_file,
        &task.dest_file);
    return task_id;
}

s_async_task_id async_perform_operation_between_files(
    char const * file_name_a,
    char const * file_name_b,
    bool create_a_if_missing,
    bool create_b_if_missing,
    bool a_is_directory,
    bool b_is_directory,
    unsigned long open_flags_a,
    unsigned long open_flags_b,
    long category,
    long priority,
    void const * task_data,
    long task_data_size,
    e_async_completion (*file_operation_callback)(void *),
    c_async_completion_flag * done,
    s_file_handle * out_file_handle_a,
    s_file_handle * out_file_handle_b)
{
    assert_tag_debug_untracked_jul_11_2011(797, file_name_a!=NULL);
    assert_tag_debug_untracked_jul_11_2011(798, file_name_b!=NULL);
    assert_tag_debug_untracked_jul_11_2011(799, task_data!=NULL);
    assert_tag_debug_untracked_jul_11_2011(800, file_operation_callback!=NULL);
    assert_tag_debug_untracked_jul_11_2011(801, done!=NULL);
    assert_tag_debug_untracked_jul_11_2011(802, out_file_handle_a!=NULL);
    assert_tag_debug_untracked_jul_11_2011(803, out_file_handle_b!=NULL);
    assert_tag_debug_untracked_jul_11_2011(804, IN_RANGE_INCLUSIVE(task_data_size, 0, k_maximum_async_task_data_size));

    out_file_handle_a->m_handle = 0;
    out_file_handle_b->m_handle = 0;

    s_async_task_id callback_result = k_invalid_async_task_id;
    bool source_created = false;
    bool created_b = false;

    s_file_reference file_a;
    s_file_reference dest_ref;
    file_reference_create_from_path(&file_a, file_name_a, a_is_directory);
    file_reference_create_from_path(&dest_ref, file_name_b, b_is_directory);

    if (create_a_if_missing && !file_exists(&file_a))
    {
        file_create_parent_directories_if_not_present(&file_a);
        source_created = file_create(&file_a);
    }

    if (create_b_if_missing && !file_exists(&dest_ref))
    {
        file_create_parent_directories_if_not_present(&dest_ref);
        created_b = file_create(&dest_ref);
    }

    unsigned long io_error;
    if (file_open(&file_a, open_flags_a, &io_error))
    {
        if (file_open(&dest_ref, open_flags_b, &io_error))
        {
            if (file_reference_get_file_handle(&file_a, out_file_handle_a) &&
                file_reference_get_file_handle(&dest_ref, out_file_handle_b) &&
                file_handle_is_valid(*out_file_handle_a) &&
                file_handle_is_valid(*out_file_handle_b))
            {
                callback_result = async_task_add_sized_task_data_unsafe(
                    priority,
                    category,
                    task_data,
                    task_data_size,
                    file_operation_callback,
                    done,
                    _async_block_if_full_block);
            }

            if (!async_task_id_is_valid(callback_result))
            {
                file_close(&dest_ref);
            }
        }

        if (!async_task_id_is_valid(callback_result))
        {
            file_close(&file_a);
        }
    }

    if (!async_task_id_is_valid(callback_result))
    {
        if (source_created)
        {
            file_delete(&file_a);
        }
        if (created_b)
        {
            file_delete(&dest_ref);
        }
    }

    return callback_result;
}

void async_create_file_synchronous(
    char const * file_path,
    unsigned long desired_access,
    e_file_open_disposition disposition,
    unsigned long flags_and_attributes,
    long category,
    long priority,
    s_file_handle * out_handle)
{
    c_async_completion_flag done;
    async_create_file(file_path, desired_access, disposition, flags_and_attributes, category, priority, out_handle, &done);
    async_yield_until_done_internal(&done, false, false);
}

void async_close_file_synchronous(s_file_handle file)
{
    if (file_handle_is_valid(file))
    {
        CloseHandle((HANDLE)file.m_handle);
    }
}

void async_create_file_from_reference_blocking(
    s_file_reference const * reference,
    unsigned long desired_access,
    e_file_open_disposition disposition,
    unsigned long flags_and_attributes,
    long category,
    s_file_handle volatile * out_handle)
{
    char file_path[256];
    c_async_completion_flag done;
    file_reference_get_path(reference, file_path);
    async_create_file(file_path, desired_access, disposition, flags_and_attributes, category, 9, out_handle, &done);
    async_yield_until_done_internal(&done, false, false);
}

s_async_task_id async_enumerate_files(
    unsigned long find_flags,
    char const * directory,
    long maximum_count,
    s_find_file_data * in_find_file_data,
    s_file_reference * out_references,
    long * out_reference_count,
    long category,
    long priority,
    c_synchronized_int32 * success,
    c_async_completion_flag * done)
{
    assert_tag_debug_untracked_jul_11_2011(1005, directory!=NULL);
    assert_tag_debug_untracked_jul_11_2011(1006, maximum_count>0);
    assert_tag_debug_untracked_jul_11_2011(1007, in_find_file_data!=NULL);
    assert_tag_debug_untracked_jul_11_2011(1008, out_references!=NULL);
    assert_tag_debug_untracked_jul_11_2011(1009, out_reference_count!=NULL);
    assert_tag_debug_untracked_jul_11_2011(1010, success!=NULL);
    assert_tag_debug_untracked_jul_11_2011(1011, done!=NULL);

    *out_reference_count = 0;
    success->set(0);
    done->set(0);

    s_enumerate_files_task task;
    memset(&task, 0, sizeof(task));
    csstrnzcpy(task.directory, directory, sizeof(task.directory));
    task.find_flags = find_flags;
    task.maximum_count = maximum_count;
    task.find_file_data = in_find_file_data;
    task.out_references = out_references;
    task.out_reference_count = out_reference_count;
    task.success = success;
    s_async_task_id task_id = async_task_add(priority, &task, category, async_enumerate_files_callback, done);
    return task_id;
}

bool async_io_is_read_operation(void const * work_function)
{
    return work_function == async_read_position_callback;
}

void async_io_get_read_data_from_task_data(
    void const * work_function,
    void const * task_data,
    unsigned long * handle_offset,
    unsigned long * file_offset)
{
    assert_tag_debug_untracked_jul_11_2011(1047, work_function);
    assert_tag_debug_untracked_jul_11_2011(1048, task_data);
    assert_tag_debug_untracked_jul_11_2011(1049, handle_offset);
    assert_tag_debug_untracked_jul_11_2011(1050, file_offset);
    assert_tag_debug_untracked_jul_11_2011(1051, async_io_is_read_operation(work_function));

    if (async_io_is_read_operation(work_function))
    {
        *handle_offset = static_cast<s_read_position_task const *>(task_data)->file.m_handle;
        *file_offset = static_cast<s_read_position_task const *>(task_data)->offset;
    }
    else
    {
        *handle_offset = 0;
        *file_offset = 0;
    }
}

/* ---------- private code */

static unsigned long int_min(unsigned long a, int b)
{
    unsigned long rhs = b;
    return int_min(a, rhs);
}

static e_async_completion async_copy_file_callback(void * context)
{
    bool io_error = false;
    bool done = false;
    s_copy_file_task * task = static_cast<s_copy_file_task *>(context);

    assert_tag_debug_untracked_jul_11_2011(206, file_handle_is_valid(task->source_file));
    assert_tag_debug_untracked_jul_11_2011(207, file_handle_is_valid(task->dest_file));
    assert_tag_debug_untracked_jul_11_2011(208, task->copy_buffer!=NULL);
    assert_tag_debug_untracked_jul_11_2011(209, task->copy_buffer_size>0);

    switch (task->state)
    {
    case _async_copy_state_initialize:
        {
            task->state = _async_copy_state_seek_dest;
            task->source_size = GetFileSize((HANDLE)task->source_file.m_handle, NULL);
            unsigned long position = 0;
            io_error = (set_file_position((void *)task->source_file.m_handle, 0) != 0);
        }
        break;
    case _async_copy_state_seek_dest:
        {
            task->state = _async_copy_state_read;
            unsigned long position = 0;
            io_error = (set_file_position((void *)task->dest_file.m_handle, 0) != 0);
        }
        break;
    case _async_copy_state_read:
        {
            io_error = (ReadFile((HANDLE)task->source_file.m_handle, task->copy_buffer, task->copy_buffer_size, &task->bytes_read, NULL) == FALSE);
            async_io_record_read(task->copy_buffer_size);
            task->state = _async_copy_state_write;
        }
        break;
    case _async_copy_state_write:
        {
            if (task->is_utility_drive)
            {
                verify_write_alignment(0, task->bytes_read);
            }
            unsigned long written;
            io_error = (WriteFile((HANDLE)task->dest_file.m_handle, task->copy_buffer, task->bytes_read, &written, NULL) == FALSE);
            async_io_record_write(task->bytes_read);
            task->bytes_written += written;
            task->state = _async_copy_state_read;
            if (task->bytes_read < task->copy_buffer_size)
            {
                task->state = _async_copy_state_done;
            }
        }
        break;
    case _async_copy_state_done:
        done = true;
        break;
    default:
        halt_tag_debug_untracked_jul_11_2011(262, "unreachable");
        break;
    }

    if (io_error)
    {
        unsigned long error_code = GetLastError();
        static long category_index = NONE;
        s_event_properties event_props = { _event_error, 0, category_index };
        if (event_query(&event_props))
        {
            long event_cat = event_process(&event_props, "async:io: async_copy_file_callback() failed [%d / 0x%08X]", task->state, error_code);
            if (event_props.category_index == -1)
            {
                event_store_category(event_cat, &category_index);
            }
        }
        task->success->set(0);
        done = true;
    }

    if (done)
    {
        CloseHandle((HANDLE)task->source_file.m_handle);
        CloseHandle((HANDLE)task->dest_file.m_handle);
        if (task->is_utility_drive)
        {
            shell_flush_utility_drive();
        }
        task->success->set(!io_error);
    }

    return done ? _async_completion_retry : _async_completion_done;
}

static void async_io_report_error(bool succeeded)
{
    if (!succeeded)
    {
        unsigned long open_error_code = GetLastError();
        g_async_io_last_error = open_error_code;
        char const * error_str = "";
        switch (open_error_code)
        {
        case ERROR_INVALID_PARAMETER:
            error_str = "ERROR_INVALID_PARAMETER";
            break;
        case ERROR_NEGATIVE_SEEK:
            error_str = "ERROR_NEGATIVE_SEEK";
            break;
        case ERROR_DISK_FULL:
            error_str = "ERROR_DISK_FULL";
            break;
        }
        static long category_index = -1;
        s_event_properties event_props = { _event_critical, 0, category_index };
        if (event_query(&event_props))
        {
            long event_cat = event_process(&event_props, "system:async:io_error: %d %s", open_error_code, error_str);
            if (event_props.category_index == -1)
            {
                event_store_category(event_cat, &category_index);
            }
        }
    }
}

static void async_io_verify_writeable_memory(void * memory, long size)
{
    static long profile_index = profiler_add_new_definition("async_verify_memory", 0, __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 1108);
    c_profile_instance profile(profile_index);
    if (g_profiler_collection_enabled)
    {
        profile.begin();
    }

    assert_tag_debug_untracked_jul_11_2011(1109, memory);

    for (long offset = 0; offset < size; offset += 0x10000)
    {
        void * memory_page = offset_pointer(memory, offset);
        unsigned long protection = XQueryMemoryProtect(memory_page);
        assert_tag_debug_untracked_jul_11_2011(1123, (protection&PAGE_READONLY)==0 && (protection&PAGE_NOACCESS)==0 && (protection&PAGE_GUARD)==0);
    }
}

static void async_create_file_task_initialize(
    char const * file_path,
    unsigned long desired_access,
    e_file_open_disposition disposition,
    unsigned long flags_and_attributes,
    long category,
    long priority,
    s_file_handle volatile * out_handle,
    s_create_file_task * task)
{
    bool create_parent_dirs = false;
    unsigned long creation_disposition = 0;
    unsigned long win_access = 0;
    unsigned long share_mode = 0;
    unsigned long file_flags = 0;

    memset(task, 0, sizeof(*task));

    switch (disposition)
    {
    case _file_open_disposition_create_always:
        creation_disposition = OPEN_EXISTING;
        break;
    case _file_open_disposition_open_existing:
        creation_disposition = CREATE_ALWAYS;
        break;
    case _file_open_disposition_create_new:
        creation_disposition = CREATE_NEW;
        break;
    case _file_open_disposition_open_always:
    case _file_open_disposition_append:
        creation_disposition = OPEN_ALWAYS;
        break;
    case _file_open_disposition_truncate_existing:
        creation_disposition = TRUNCATE_EXISTING;
        break;
    default:
        halt_tag_debug_untracked_jul_11_2011(1172, "unreachable");
        break;
    }

    switch (disposition)
    {
    case _file_open_disposition_append:
        create_parent_dirs = true;
        break;
    default:
        break;
    }

    if (TEST_BIT(desired_access, _file_open_read_bit))
    {
        win_access |= GENERIC_READ;
    }
    if (TEST_BIT(desired_access, _file_open_write_bit))
    {
        win_access |= GENERIC_WRITE;
    }
    if (!TEST_BIT(desired_access, _file_open_write_bit) || TEST_BIT(desired_access, _file_open_no_share_bit))
    {
        share_mode = FILE_SHARE_READ;
    }
    if (TEST_BIT(flags_and_attributes, _file_flag_share_write_bit))
    {
        share_mode |= FILE_SHARE_WRITE;
    }
    if (TEST_BIT(flags_and_attributes, _file_flag_no_buffering_bit))
    {
        file_flags |= FILE_FLAG_NO_BUFFERING;
    }
    if (TEST_BIT(flags_and_attributes, _file_flag_overlapped_bit))
    {
        file_flags |= FILE_FLAG_OVERLAPPED;
    }
    if (TEST_BIT(flags_and_attributes, _file_flag_random_access_bit))
    {
        assert_tag_debug_untracked_jul_11_2011(1215, !TEST_BIT(flags_and_attributes, _file_flag_sequential_scan_bit));
        file_flags |= FILE_FLAG_RANDOM_ACCESS;
    }
    else if (TEST_BIT(flags_and_attributes, _file_flag_sequential_scan_bit))
    {
        file_flags |= FILE_FLAG_SEQUENTIAL_SCAN;
    }

    csstrnzcpy(task->file_path, file_path, sizeof(task->file_path));
    task->desired_access = win_access;
    task->share_mode = share_mode;
    task->creation_disposition = creation_disposition;
    task->flags_and_attributes = file_flags;
    task->out_handle = out_handle;
    task->create_parent_directories = create_parent_dirs;
}

static void verify_write_alignment(unsigned long position, unsigned long size)
{
}

static unsigned long set_file_position(void * file, unsigned long position)
{
    assert_tag_debug_untracked_jul_11_2011(1255, VALID_HANDLE(file));

    long high_part = 0;
    unsigned long previous_position = SetFilePointer((HANDLE)file, 0, NULL, FILE_CURRENT);
    unsigned long result = SetFilePointer((HANDLE)file, position, &high_part, FILE_BEGIN);
    if (previous_position != result || g_async_io_last_seek_file != file)
    {
        async_io_record_seek();
    }
    g_async_io_last_seek_file = file;
    return result;
}

static e_async_completion async_create_file_callback(void * context)
{
    s_create_file_task * task = static_cast<s_create_file_task *>(context);
    task->out_handle->m_handle = (unsigned long)CreateFileA(
        task->file_path,
        task->desired_access,
        task->share_mode,
        NULL,
        task->creation_disposition,
        task->flags_and_attributes,
        NULL);

    if (!VALID_HANDLE((HANDLE)task->out_handle->m_handle) && task->create_parent_directories)
    {
        c_static_string<256> directory_path;
        char path_copy[256];
        csstrtok_data strtok_state;
        csstrnzcpy(path_copy, task->file_path, sizeof(path_copy));
        char * token = csstrtok(path_copy, "\\", _cstrtok_delimiter_mode_skip, &strtok_state);
        directory_path.set("");
        while (token != NULL)
        {
            directory_path.append(token);
            token = csstrtok(NULL, "\\", _cstrtok_delimiter_mode_skip, &strtok_state);
            if (token != NULL)
            {
                CreateDirectoryA(directory_path.get_string(), NULL);
            }
            directory_path.append("\\");
        }
        task->out_handle->m_handle = (unsigned long)CreateFileA(
            task->file_path,
            task->desired_access,
            task->share_mode,
            NULL,
            task->creation_disposition,
            task->flags_and_attributes,
            NULL);
    }

    async_io_report_error(VALID_HANDLE((HANDLE)task->out_handle->m_handle));

    if (!VALID_HANDLE((HANDLE)task->out_handle->m_handle))
    {
        static long category_index = -1;
        s_event_properties properties = { _event_error, 0, category_index };
        c_event_wrapper event_wrapper(&properties);
        if (event_query(&properties))
        {
            long new_category = event_wrapper.process("async:create_file: failed in CreateFile for %s", task->file_path);
            if (properties.category_index == -1)
            {
                event_store_category(new_category, &category_index);
            }
        }
    }

    return _async_completion_retry;
}

static e_async_completion async_close_file_callback(void * context)
{
    s_close_file_task * close_task = static_cast<s_close_file_task *>(context);
    BOOL succeeded = CloseHandle((HANDLE)close_task->file.m_handle);
    async_io_report_error(succeeded != FALSE);
    if (close_task->flush_stfs)
    {
        shell_flush_utility_drive();
    }
    return _async_completion_retry;
}

static e_async_completion async_get_file_size_callback(void * context)
{
    s_get_file_size_task * task = static_cast<s_get_file_size_task *>(context);
    *task->out_file_size = GetFileSize((HANDLE)task->file.m_handle, NULL);
    return _async_completion_retry;
}

static e_async_completion async_flush_file_callback(void * context)
{
    s_file_raw_handle_based_task * flush_task = static_cast<s_file_raw_handle_based_task *>(context);
    BOOL succeeded = FlushFileBuffers((HANDLE)flush_task->file.m_handle);
    async_io_report_error(succeeded != FALSE);
    return _async_completion_retry;
}

static e_async_completion async_read_entire_file_callback(void * context)
{
    bool done = false;
    bool succeeded = true;
    s_read_entire_file_task * task = static_cast<s_read_entire_file_task *>(context);

    static long profile_index = profiler_add_new_definition("read_entire_file_callback", 0, __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 1375);
    c_profile_instance block_profile(profile_index);
    if (g_profiler_collection_enabled)
    {
        block_profile.begin();
    }

    if ((HANDLE)task->file.m_handle == INVALID_HANDLE_VALUE)
    {
        task->file.m_handle = (unsigned long)CreateFileA(
            task->file_name,
            GENERIC_READ,
            FILE_SHARE_READ,
            NULL,
            OPEN_EXISTING,
            FILE_ATTRIBUTE_NORMAL,
            NULL);
        succeeded = VALID_HANDLE((HANDLE)task->file.m_handle);
    }
    else if (NONE == task->file_size)
    {
        task->file_size = GetFileSize((HANDLE)task->file.m_handle, NULL);
        succeeded = (NONE != task->file_size);
        if (succeeded && task->out_file_size != NULL)
        {
            *task->out_file_size = task->file_size;
        }
    }
    else
    {
        unsigned long bytes_to_read = int_min(task->file_size, task->buffer_size);
        unsigned long bytes_read;
        BOOL read_ok = ReadFile((HANDLE)task->file.m_handle, task->buffer, bytes_to_read, &bytes_read, NULL);
        async_io_record_read(bytes_to_read);
        async_io_report_error(read_ok != FALSE);
        succeeded = (read_ok != FALSE && bytes_read == bytes_to_read);
        done = true;
    }

    if (!succeeded || done)
    {
        if ((HANDLE)task->file.m_handle != INVALID_HANDLE_VALUE)
        {
            BOOL close_handle_success = CloseHandle((HANDLE)task->file.m_handle);
            assert_tag_debug_untracked_jul_11_2011(1414, close_handle_success);
        }
        if (task->success != NULL)
        {
            *task->success = succeeded;
        }
    }

    e_async_completion result = (!done && succeeded) ? _async_completion_done : _async_completion_retry;
    return result;
}

static e_async_completion async_write_buffer_to_file_callback(void * context)
{
    bool work_done = false;
    bool succeeded = true;
    s_write_buffer_to_file_task * p_task = static_cast<s_write_buffer_to_file_task *>(context);

    static long profile_index = profiler_add_new_definition("write_buffer_to_file_callback", 0, __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 1435);
    c_profile_instance profile_scope(profile_index);
    if (g_profiler_collection_enabled)
    {
        profile_scope.begin();
    }

    if ((HANDLE)p_task->file.m_handle == INVALID_HANDLE_VALUE)
    {
        p_task->file.m_handle = (unsigned long)CreateFileA(
            p_task->file_name,
            GENERIC_WRITE,
            0,
            NULL,
            CREATE_ALWAYS,
            FILE_ATTRIBUTE_NORMAL,
            NULL);
        succeeded = ((HANDLE)p_task->file.m_handle != INVALID_HANDLE_VALUE);
    }
    else
    {
        if (p_task->size > 0)
        {
            unsigned long bytes_written;
            unsigned long aligned_count = p_task->size & ~(UTILITY_DRIVE_FILE_ALIGNMENT - 1);
            if (p_task->flags != 0 && aligned_count == p_task->size)
            {
                succeeded = (WriteFile((HANDLE)p_task->file.m_handle, p_task->buffer, p_task->size, &bytes_written, NULL) && bytes_written == p_task->size);
            }
            else
            {
                if (aligned_count == 0 || (WriteFile((HANDLE)p_task->file.m_handle, p_task->buffer, aligned_count, &bytes_written, NULL) && bytes_written == aligned_count))
                {
                    char buffer[4096];
                    unsigned long remaining_bytes = p_task->size - aligned_count;
                    assert_tag_debug_untracked_jul_11_2011(1461, VALID_INDEX(remaining_bytes, sizeof(buffer)));
                    memcpy(buffer, (char const *)p_task->buffer + aligned_count, remaining_bytes);
                    memset(buffer + remaining_bytes, 0, sizeof(buffer) - remaining_bytes);
                    succeeded = (WriteFile((HANDLE)p_task->file.m_handle, buffer, sizeof(buffer), &bytes_written, NULL) && bytes_written == sizeof(buffer));
                }
            }
        }
        work_done = true;
    }

    if (!succeeded || work_done)
    {
        if ((HANDLE)p_task->file.m_handle != INVALID_HANDLE_VALUE)
        {
            CloseHandle((HANDLE)p_task->file.m_handle);
            shell_utility_drive_flush_path(p_task->file_name);
        }
        if (p_task->success != NULL)
        {
            *p_task->success = succeeded;
        }
    }

    e_async_completion async_result = (!work_done && succeeded) ? _async_completion_done : _async_completion_retry;
    return async_result;
}

static e_async_completion async_read_position_callback(void * context)
{
    s_read_position_task * task_ptr = static_cast<s_read_position_task *>(context);
    long bytes_to_read = int_min(task_ptr->size - task_ptr->total_bytes_read, k_async_io_max_read_chunk_size);
    unsigned long actual_bytes_read = 0;
    unsigned long file_pos = set_file_position((void *)task_ptr->file.m_handle, task_ptr->offset);
    async_io_report_error(INVALID_SET_FILE_POINTER != file_pos);

    static long profile_index = profiler_add_new_definition("async_read_position_callback", 0, __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 1499);
    c_profile_instance profile(profile_index);
    if (g_profiler_collection_enabled)
    {
        profile.begin();
    }

    if (file_pos != INVALID_SET_FILE_POINTER)
    {
        void * dest = offset_pointer(task_ptr->buffer, task_ptr->total_bytes_read);
        bool was_successful = ReadFile((HANDLE)task_ptr->file.m_handle, dest, bytes_to_read, &actual_bytes_read, NULL);
        async_io_record_read(bytes_to_read);
        async_io_report_error(was_successful);

        task_ptr->total_bytes_read += actual_bytes_read;
        task_ptr->offset += actual_bytes_read;
        if (task_ptr->bytes_read != NULL)
        {
            task_ptr->bytes_read->set(task_ptr->total_bytes_read);
        }
        async_io_record_read_history(task_ptr, sizeof(*task_ptr), dest, bytes_to_read);
    }

    return (task_ptr->size == task_ptr->total_bytes_read || actual_bytes_read < (unsigned long)bytes_to_read)
        ? _async_completion_retry
        : _async_completion_done;
}

static e_async_completion async_write_position_callback(void * context)
{
    e_async_completion result = _async_completion_done;
    unsigned long bytes_written = (unsigned long)-1;
    s_write_position_task * write_task = static_cast<s_write_position_task *>(context);
    unsigned long position = set_file_position((void *)write_task->file.m_handle, write_task->offset);
    async_io_report_error(INVALID_SET_FILE_POINTER != position);

    assert_tag_debug_untracked_jul_11_2011(1535, write_task->size >= write_task->total_bytes_written);

    if (position == INVALID_SET_FILE_POINTER)
    {
        result = _async_completion_retry;
    }
    else
    {
        unsigned long chunk_size = int_min(write_task->size - write_task->total_bytes_written, k_async_io_max_write_chunk_size);
        void * source = offset_pointer(write_task->buffer, write_task->total_bytes_written);
        bool write_pass = WriteFile((HANDLE)write_task->file.m_handle, source, chunk_size, &bytes_written, NULL);

        static long profile_index = profiler_add_new_definition("async_write_position_callback", 0, __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 1548);
        c_profile_instance func_profile(profile_index);
        if (g_profiler_collection_enabled)
        {
            func_profile.begin();
        }

        async_io_record_write(chunk_size);
        async_io_report_error(write_pass);

        write_task->total_bytes_written += bytes_written;
        write_task->offset += bytes_written;
        if (write_task->size == write_task->total_bytes_written || bytes_written < chunk_size)
        {
            if (write_task->bytes_written != NULL)
            {
                write_task->bytes_written->set(write_task->total_bytes_written);
            }
            result = _async_completion_retry;
        }
    }

    if (result == _async_completion_retry && write_task->flags.test(_write_position_flush_bit))
    {
        FlushFileBuffers((HANDLE)write_task->file.m_handle);
    }
    return result;
}

static e_async_completion async_copy_position_callback(void * context)
{
    e_async_completion result = _async_completion_done;
    s_copy_position_task * copy_task = static_cast<s_copy_position_task *>(context);
    unsigned long max_chunk = int_min(k_async_io_max_read_chunk_size, k_async_io_max_write_chunk_size);
    unsigned long transfer_bytes = int_min(copy_task->size - copy_task->total_bytes_copied, max_chunk);

    static long profile_index = profiler_add_new_definition("async_copy_position_callback", 0, __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 1582);
    c_profile_instance profile_scope(profile_index);
    if (g_profiler_collection_enabled)
    {
        profile_scope.begin();
    }

    if (!copy_task->write_phase)
    {
        unsigned long bytes_read = 0;
        unsigned long position = set_file_position((void *)copy_task->source_file.m_handle, copy_task->source_offset);
        async_io_report_error(INVALID_SET_FILE_POINTER != position);
        if (position != INVALID_SET_FILE_POINTER)
        {
            BOOL read_ok = ReadFile((HANDLE)copy_task->source_file.m_handle, (char *)copy_task->buffer + copy_task->total_bytes_copied, transfer_bytes, &bytes_read, NULL);
            async_io_record_read(transfer_bytes);
            async_io_report_error(read_ok != FALSE && transfer_bytes == bytes_read);
            bytes_read = read_ok ? bytes_read : 0;
            copy_task->source_offset += bytes_read;
        }
        if (bytes_read < transfer_bytes)
        {
            result = _async_completion_retry;
        }
        copy_task->write_phase = 1;
    }
    else
    {
        unsigned long bytes_written = 0;
        unsigned long position = set_file_position((void *)copy_task->dest_file.m_handle, copy_task->dest_offset);
        async_io_report_error(INVALID_SET_FILE_POINTER != position);
        if (position != INVALID_SET_FILE_POINTER)
        {
            if (copy_task->is_utility_drive)
            {
                verify_write_alignment(position, transfer_bytes);
            }
            BOOL write_ok = WriteFile((HANDLE)copy_task->dest_file.m_handle, (char *)copy_task->buffer + copy_task->total_bytes_copied, transfer_bytes, &bytes_written, NULL);
            async_io_record_write(transfer_bytes);
            async_io_report_error(write_ok != FALSE && transfer_bytes == bytes_written);
            bytes_written = write_ok ? bytes_written : 0;
            copy_task->total_bytes_copied += bytes_written;
            copy_task->dest_offset += bytes_written;
        }
        if (copy_task->size == copy_task->total_bytes_copied || bytes_written < transfer_bytes)
        {
            result = _async_completion_retry;
        }
        copy_task->write_phase = 0;
    }

    if (copy_task->bytes_copied != NULL)
    {
        copy_task->bytes_copied->set(copy_task->total_bytes_copied);
    }

    return result;
}

static e_async_completion async_set_file_size_callback(void * context)
{
    bool succeeded = true;
    s_set_file_size_task * task = static_cast<s_set_file_size_task *>(context);
    succeeded = (INVALID_SET_FILE_POINTER != set_file_position((void *)task->file.m_handle, task->size));
    async_io_report_error(succeeded);
    if (succeeded)
    {
        succeeded = (SetEndOfFile((HANDLE)task->file.m_handle) != FALSE);
        async_io_report_error(succeeded);
    }
    if (task->success != NULL)
    {
        *task->success = succeeded;
    }
    return _async_completion_retry;
}

static e_async_completion async_delete_file_callback(void * context)
{
    bool succeeded = true;
    s_delete_file_task * task = static_cast<s_delete_file_task *>(context);
    s_file_reference file_ref;
    file_reference_create_from_path(&file_ref, task->file_name, task->wait_until_deleted);
    succeeded = file_delete(&file_ref);
    if (task->success != NULL)
    {
        *task->success = succeeded;
    }
    return _async_completion_retry;
}

static e_async_completion async_enumerate_files_callback(void * context)
{
    s_enumerate_files_task * task = static_cast<s_enumerate_files_task *>(context);
    bool succeeded = true;
    bool done = false;

    static long profile_index = profiler_add_new_definition("enumerate_files_callback", 0, __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 1812);
    c_profile_instance block_profile(profile_index);
    if (g_profiler_collection_enabled)
    {
        block_profile.begin();
    }

    if (!task->started)
    {
        s_file_reference reference;
        file_reference_create_from_path(&reference, task->directory, true);
        find_files_start(task->find_file_data, task->find_flags, &reference);
        task->started = true;
    }
    else
    {
        if (*task->out_reference_count < task->maximum_count)
        {
            if (find_files_next(task->find_file_data, &task->out_references[*task->out_reference_count], NULL))
            {
                (*task->out_reference_count)++;
            }
            else
            {
                done = true;
            }
        }
        else
        {
            done = true;
        }
    }

    if (done)
    {
        find_files_end(task->find_file_data);
        task->success->set(succeeded);
    }

    return done ? _async_completion_retry : _async_completion_done;
}
