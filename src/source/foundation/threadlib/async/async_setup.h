#pragma once
#ifndef __ASYNC_SETUP_H__
#define __ASYNC_SETUP_H__

/* ---------- headers */

#include "baselib\synchronized_value_windows.h"
#include "foundation\baselib\datatypes\static_array.h"
#include "foundation\baselib\multithreading\synchronization\semaphore_windows.h"
#include "foundation\baselib\multithreading\synchronization\virtual_guard_block.h"
#include "foundation\threadlib\multithreading\datatypes\thread_safe_linked_list.h"
#include "foundation\threadlib\async\async.h"

/* ---------- constants */

/* ---------- definitions */

struct s_async_task_element
{
    s_async_task_id task_id;
    long category;
    long priority;
    unsigned char task_data[k_maximum_async_task_data_size];
    e_async_completion (*work_callback)(void *);
    c_async_completion_flag * completion_flag;
};

struct s_async_thread_context
{
    t_thread_safe_list<s_async_task_element> free_list;
    t_thread_safe_list<s_async_task_element> work_list;
    s_static_array<t_thread_safe_list<s_async_task_element>::s_list_element, 128> element_storage;
    s_semaphore semaphore;
    s_virtual_guard_block yield_guard;
    void (*full_callback)(void);
    long unused0[3];
    long thread_index;
    c_synchronized_int32 work_list_size;
    long unused1;
    c_interlocked_int32 full_count;
};

/* ---------- prototypes */

extern void async_setup_initialize(void);
extern void async_setup_dispose(void);
extern long async_setup_get_thread_count(void);
extern long async_setup_get_thread_index_for_category(long category);
extern s_async_thread_context * async_setup_get_context_for_thread(long thread_index);
extern s_async_thread_context * async_setup_get_context_for_category(long category);
extern long async_setup_increment_total_tasks_added(void);
extern long async_setup_get_encoding_bit_count_for_thread_indices(void);

/* ---------- globals */

/* ---------- public code */

#endif // __ASYNC_SETUP_H__

