#pragma once
#ifndef __ASYNC_BUFFER_H__
#define __ASYNC_BUFFER_H__

/* ---------- headers */

#include "core\corelib\cseries\cseries_asserts.h"
#include "core\corelib\cseries\cseries_events.h"
#include "baselib\synchronized_value_windows.h"
#include "foundation\baselib\datatypes\static_array.h"
#include "foundation\baselib\memory\allocation_interface.h"
#include "foundation\threadlib\async\async.h"
#include "omaha\cseries\async_spasm.h"
#include "omaha\cseries\async_io_windows.h"
#include "omaha\tag_files\files_windows.h"
#include "omaha\shell\shell_xenon.h"

#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\cseries\\async_buffer.h"

/* ---------- constants */

enum e_async_buffer_file_access
{
    _async_buffer_file_access_write = 0,
    _async_buffer_file_access_read = 1,
    _async_buffer_file_access_read_write = 2,
};

enum e_async_buffer_disposition
{
    _async_buffer_disposition_create_new = 0,
    _async_buffer_disposition_open_existing = 1,
};

enum e_async_buffer_state
{
    k_async_buffer_state_none = -1,
    _async_buffer_state_reading = 0,
    _async_buffer_state_writing = 1,
};

/* ---------- definitions */

struct s_async_buffer
{
    void * data;
    long data_size;
    bool external_buffer;
    long bytes_consumed;
    long bytes_used;
    c_synchronized_int32 async_bytes_transferred;
    long bytes_expected;
    c_async_completion_flag async_ready;
};

class c_async_buffer_set_base
{
protected:
    c_async_buffer_set_base(long buffer_count) :
        m_buffer_count(buffer_count)
    {
        assert_tag_debug_untracked_jul_11_2011(73, buffer_count < m_buffers.get_count());
    }

    long get_buffer_count(void) const
    {
        return m_buffer_count;
    }

    s_async_buffer * get_buffer(long index)
    {
        return &m_buffers[index];
    }

    long m_buffer_count;
    s_static_array<s_async_buffer, 3> m_buffers;
};

class c_async_buffer_set : public c_async_buffer_set_base
{
public:
    c_async_buffer_set(long buffer_count, long priority, long category);
    void initialize(void);
    bool allocate_storage(c_allocation_interface * allocator, long buffer_size);
    void use_external_storage(char ** buffers, long buffer_count, long buffer_size);
    void release_storage(c_allocation_interface * allocator);
    bool open_file(char const * file_path, e_async_buffer_file_access file_access, e_async_buffer_disposition disposition);
    bool close_file(void);
    void write(void const * source, long bytes_to_write, long * out_bytes_written, bool * out_fatal_error);
    void read(void * destination, long bytes_to_read, long * bytes_read);
    bool at_end_of_file(void) const;
    bool set_position(long file_position);
    long get_position(void);
    bool ready_to_write(void);
    bool ready_to_read(void);
    bool flush(void);
    bool is_data_waiting(void);
    bool is_async_io_in_progress(void);
    void block_until_not_busy(void);
    bool set_state(e_async_buffer_state state);

private:
    long consume_bytes(void const * source, long bytes_to_consume);
    long fill_bytes(void * destination, long bytes_to_fill);
    void complete_pending_async_buffer_activity(void);
    bool handle_state(e_async_buffer_state new_state);
    void prime_buffers_for_reading(void);
    void initialize_internal(void);
    void initialize_buffer(long buffer_index);
    void async_write_buffer(long buffer_index);
    void async_read_buffer(long buffer_index);
    void swap_buffers(void);

    bool m_is_utility_drive;
    e_async_buffer_file_access m_file_access;
    e_async_buffer_state m_state;
    s_file_handle m_async_file_handle;
    long m_file_position;
    long m_virtual_position;
    long m_file_size;
    long m_buffer_index;
    bool m_storage_initialized;
    bool m_at_end_of_file;
    bool m_fatal_error;
    bool m_explicit_flush_pending;
    long m_async_priority;
    long m_async_category;
};

template<long k_priority, long k_category>
class c_async_double_buffer : public c_async_buffer_set
{
public:
    c_async_double_buffer(void);
    ~c_async_double_buffer(void);
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __ASYNC_BUFFER_H__
