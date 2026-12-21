#pragma once
#ifndef __ASYNC_IO_WINDOWS_H__
#define __ASYNC_IO_WINDOWS_H__

/* ---------- headers */

#include "foundation\baselib\datatypes\flags.h"
#include "foundation\threadlib\async\async.h"
#include "omaha\tag_files\files_windows.h"

/* ---------- constants */

enum e_file_open_disposition
{
    _file_open_disposition_create_always = 0,
    _file_open_disposition_open_existing = 1,
    _file_open_disposition_create_new = 2,
    _file_open_disposition_open_always = 3,
    _file_open_disposition_append = 4,
    _file_open_disposition_truncate_existing = 5,
    k_number_of_file_open_dispositions
};

enum e_write_position_flags
{
    _write_position_flush_bit = 0,
    k_number_of_write_position_flags
};

enum e_file_open_flags
{
    _file_open_read_bit = 0,
    _file_open_write_bit = 1,
    _file_open_no_share_bit = 3,
};

enum e_async_file_flags
{
    _file_flag_no_buffering_bit = 0,
    _file_flag_random_access_bit = 1,
    _file_flag_sequential_scan_bit = 2,
    _file_flag_overlapped_bit = 3,
    _file_flag_share_write_bit = 4,
};

/* ---------- definitions */

class c_synchronized_int32;
struct s_file_reference;
struct s_find_file_data;

/* ---------- prototypes */

extern s_async_task_id async_create_file(
    char const * file_path,
    unsigned long desired_access,
    e_file_open_disposition disposition,
    unsigned long flags_and_attributes,
    long category,
    long priority,
    s_file_handle volatile * out_handle,
    c_async_completion_flag * done);

extern bool async_file_set_file_allocated_size_synchronous(
    char const * root_path,
    s_file_handle file,
    unsigned long allocated_size,
    __int64 * out_free_space_delta);

extern s_async_task_id async_close_file(
    s_file_handle file,
    long category,
    long priority,
    c_async_completion_flag * done);

extern s_async_task_id async_close_file_no_stfs_flush(
    s_file_handle file,
    long category,
    long priority,
    c_async_completion_flag * done);

extern s_async_task_id async_get_file_size(
    s_file_handle file,
    unsigned long volatile * out_file_size,
    long category,
    long priority,
    c_async_completion_flag * done);

extern s_async_task_id async_flush_file(
    s_file_handle file,
    long category,
    long priority,
    c_async_completion_flag * done);

extern s_async_task_id async_read_entire_file(
    char const * file_name,
    void * buffer,
    unsigned long buffer_size,
    unsigned long * out_file_size,
    long category,
    long priority,
    c_synchronized_int32 * success,
    c_async_completion_flag * done);

extern s_async_task_id async_write_buffer_to_file(
    char const * file_name,
    void const * buffer,
    unsigned long size,
    long flags,
    long category,
    long priority,
    c_synchronized_int32 * success,
    c_async_completion_flag * done);

extern s_async_task_id async_read_position(
    s_file_handle file,
    void * buffer,
    long size,
    unsigned long offset,
    long category,
    long priority,
    c_synchronized_int32 * bytes_read,
    c_async_completion_flag * done);

extern s_async_task_id async_read_position_ex(
    s_file_handle file,
    void * buffer,
    long size,
    unsigned long offset,
    long category,
    long priority,
    c_synchronized_int32 * bytes_read,
    c_async_completion_flag * done,
    e_async_block_if_full block_if_full);

extern s_async_task_id async_write_position(
    s_file_handle file,
    void * buffer,
    long size,
    unsigned long offset,
    long category,
    long priority,
    bool flush_buffers,
    c_synchronized_int32 * bytes_written,
    c_async_completion_flag * done);

extern s_async_task_id async_write_position_ex(
    s_file_handle file,
    void * buffer,
    long size,
    unsigned long offset,
    c_flags_zero_init<e_write_position_flags, unsigned long, 1> flags,
    long category,
    long priority,
    bool flush_buffers,
    c_synchronized_int32 * bytes_written,
    c_async_completion_flag * done);

extern s_async_task_id async_copy_position(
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
    c_async_completion_flag * done);

extern s_async_task_id async_set_file_size(
    s_file_handle file,
    long size,
    long category,
    long priority,
    c_synchronized_int32 * success,
    c_async_completion_flag * done);

extern s_async_task_id async_delete_file(
    char const * file_name,
    bool wait_until_deleted,
    long category,
    long priority,
    c_synchronized_int32 * success,
    c_async_completion_flag * done);

extern s_async_task_id async_copy_file_from_existing_file(
    char const * source_file_name,
    char const * dest_file_name,
    void * buffer,
    unsigned long buffer_size,
    long category,
    long priority,
    c_synchronized_int32 * success,
    c_async_completion_flag * done);

extern s_async_task_id async_perform_operation_between_files(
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
    s_file_handle * out_file_handle_b);

extern void async_create_file_synchronous(
    char const * file_path,
    unsigned long desired_access,
    e_file_open_disposition disposition,
    unsigned long flags_and_attributes,
    long category,
    long priority,
    s_file_handle * out_handle);

extern void async_close_file_synchronous(s_file_handle file);

extern void async_create_file_from_reference_blocking(
    s_file_reference const * reference,
    unsigned long desired_access,
    e_file_open_disposition disposition,
    unsigned long flags_and_attributes,
    long category,
    s_file_handle volatile * out_handle);

extern s_async_task_id async_enumerate_files(
    unsigned long find_flags,
    char const * directory,
    long maximum_count,
    s_find_file_data * in_find_file_data,
    s_file_reference * out_references,
    long * out_reference_count,
    long category,
    long priority,
    c_synchronized_int32 * success,
    c_async_completion_flag * done);

extern bool async_io_is_read_operation(void const * work_function);
extern void async_io_get_read_data_from_task_data(void const * work_function, void const * task_data, unsigned long * handle_offset, unsigned long * file_offset);

/* ---------- globals */

/* ---------- public code */

#endif // __ASYNC_IO_WINDOWS_H__
