#pragma once
#ifndef __ASYNC_H__
#define __ASYNC_H__

/* ---------- headers */

#include "baselib\synchronized_value_windows.h"

/* ---------- constants */

enum
{
    k_maximum_async_category = 32,
    k_maximum_async_priority = 32,
    k_maximum_async_task_data_size = 288,
    k_async_task_id_thread_index_bits = 8
};

enum e_async_completion
{
    _async_completion_done = 0,
    _async_completion_retry = 1,
    _async_completion_exit_thread = 2
};

enum e_async_block_if_full
{
    _async_block_if_full_never = 0,
    _async_block_if_full_block = 1,
    k_async_block_if_full_count = 2
};

/* ---------- definitions */

struct s_async_task_id
{
    long m_id;
};

class c_async_completion_flag
{
public:
    c_async_completion_flag(void);
    c_async_completion_flag(long value);
    ~c_async_completion_flag(void);

    c_async_completion_flag & operator=(c_async_completion_flag const & other);
    operator long(void) const;
    long peek(void) const;
    long get_internal_data(void) const;
    void set_internal_data(long data);
    void set(long value);
    bool is_done(void) const;

private:
    c_synchronized_int32 m_flag;
    c_synchronized_int32 m_internal_data;
};

/* ---------- prototypes */

extern void async_initialize(void);
extern void async_request_shutdown(void);
extern void async_dispose(void);
extern void async_idle(void);
extern bool async_category_in_queue(long category);
extern bool async_task_change_priority(s_async_task_id task_id, long priority);
extern s_async_task_id async_task_add_simple_function(long priority, long category, e_async_completion (*work_callback)(void *), c_async_completion_flag * completion_flag);
extern s_async_task_id async_task_add_sized_task_data_unsafe(long priority, long category, void const * task_data, long task_data_size, e_async_completion (*work_callback)(void *), c_async_completion_flag * completion_flag, e_async_block_if_full blocking_behavior);
extern s_async_task_id async_task_add_sized_task_data_with_thread_index_unsafe(long thread_index, long priority, long category, void const * task_data, long task_data_size, e_async_completion (*work_callback)(void *), c_async_completion_flag * completion_flag, e_async_block_if_full blocking_behavior, bool * out_failed_to_add);
extern void async_yield_begin(c_async_completion_flag const * completion_flag);
extern void async_yield_end(c_async_completion_flag const * completion_flag);
extern void async_yield_until_done_simple(s_async_task_id task_id, c_async_completion_flag const * completion_flag);
extern long async_get_thread_index_from_task_id(s_async_task_id task_id);
extern long async_get_local_index_from_task_id(s_async_task_id task_id);
extern bool async_task_id_is_valid(s_async_task_id task_id);
extern e_async_completion async_exit_thread_callback(void * context);
extern s_async_task_id async_build_task_id(long task_id_number, long thread_index, long local_task_id);

/* ---------- globals */

extern s_async_task_id const k_invalid_async_task_id;

/* ---------- public code */


template<typename t_task_data>
s_async_task_id async_task_add_ex(
    long priority,
    t_task_data const * task_data,
    long category,
    e_async_completion (*work_callback)(void *),
    c_async_completion_flag * completion_flag,
    e_async_block_if_full blocking_behavior)
{
    long task_data_size = sizeof(t_task_data);
    return async_task_add_sized_task_data_unsafe(
        priority,
        category,
        task_data,
        sizeof(t_task_data),
        work_callback,
        completion_flag,
        blocking_behavior);
}

template<typename t_task_data>
s_async_task_id async_task_add(
    long priority,
    t_task_data const * task_data,
    long category,
    e_async_completion (*work_callback)(void *),
    c_async_completion_flag * completion_flag)
{
    return async_task_add_ex(
        priority,
        task_data,
        category,
        work_callback,
        completion_flag,
        _async_block_if_full_block);
}

#endif // __ASYNC_H__

