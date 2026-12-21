#include "foundation\threadlib\async\async.h"

#include "core\corelib\cseries\cseries_asserts.h"
#include "core\corelib\cseries\cseries_events.h"
#include "core\corelib\cseries\cseries_macros.h"
#include "core\corelib\cseries\cseries_memory.h"
#include "baselib\synchronized_value_windows.h"
#include "foundation\baselib\datatypes\static_array.h"
#include "foundation\baselib\multithreading\synchronization\critical_section_windows.h"
#include "foundation\baselib\multithreading\synchronization\semaphore_windows.h"
#include "foundation\baselib\multithreading\synchronization\virtual_guard_block.h"
#include "foundation\baselib\multithreading\threads\thread_wrappers.h"
#include "foundation\threadlib\async\async_profile.h"
#include "foundation\threadlib\async\async_setup.h"
#include "foundation\threadlib\multithreading\datatypes\thread_safe_linked_list.h"

#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\foundation\\threadlib\\async\\async.cpp"

/* ---------- definitions */

class c_category_counter_visitor
{
public:
    c_category_counter_visitor(long category);
    void visit(t_thread_safe_list<s_async_task_element>::s_list_element * element);

    long m_category;
    long m_count;
};

class c_async_task_element_comparer
{
public:
    c_async_task_element_comparer(long thread_index);
    ~c_async_task_element_comparer(void);
    bool operator()(s_async_task_element const & a, s_async_task_element const & b);

    long m_thread_index;
    unsigned char m_padding[128];
};

/* ---------- private prototypes */

s_async_task_id async_add_task_to_work_list_ordered(s_async_thread_context * thread_context, t_thread_safe_list<s_async_task_element>::s_list_element * task_element);
s_async_task_id async_add_task_to_work_list_ordered_internal(s_async_thread_context * thread_context, t_thread_safe_list<s_async_task_element>::s_list_element * task_element, bool assign_new_id);
s_async_task_id async_add_task_to_work_list_ordered_with_new_id(s_async_thread_context * thread_context, t_thread_safe_list<s_async_task_element>::s_list_element * task_element);
t_thread_safe_list<s_async_task_element>::s_list_element * async_get_free_task_element_from_context_with_block(s_async_thread_context * thread_context, e_async_block_if_full blocking_behavior, bool * out_was_empty);

/* ---------- globals */

s_async_task_id const k_invalid_async_task_id = { -1 };

/* ---------- public code */

void async_initialize(void)
{
    async_setup_initialize();
}

void async_request_shutdown(void)
{
    long thread_count = async_setup_get_thread_count();
    for (long thread_index = 0; thread_index < thread_count; thread_index++)
    {
        c_async_completion_flag completion_flag;
        s_async_task_id task_id = async_task_add_sized_task_data_with_thread_index_unsafe(
            thread_index,
            0,
            0,
            NULL,
            0,
            async_exit_thread_callback,
            &completion_flag,
            _async_block_if_full_block,
            NULL);
        async_yield_until_done_simple(task_id, &completion_flag);
    }
}

void async_dispose(void)
{
    async_setup_dispose();
}

void async_idle(void)
{
    long thread_count = async_setup_get_thread_count();
    for (long thread_index = 0; thread_index < thread_count; thread_index++)
    {
        s_async_thread_context * thread_context = async_setup_get_context_for_thread(thread_index);
        thread_context->work_list_size.set(thread_context->work_list.size());
    }
}

bool async_category_in_queue(long category)
{
    bool in_queue = false;
    s_async_thread_context * thread_context = async_setup_get_context_for_category(category);
    c_category_counter_visitor counter(category);
    assert_tag_debug_untracked_jul_11_2011(135, thread_context!=NULL);
    thread_context->work_list.visit_list(&counter);
    in_queue = counter.m_count > 0;
    return in_queue;
}

c_category_counter_visitor::c_category_counter_visitor(long category)
{
    m_category = category;
    m_count = 0;
}

void c_category_counter_visitor::visit(t_thread_safe_list<s_async_task_element>::s_list_element * element)
{
    t_thread_safe_list<s_async_task_element>::s_list_element * current = element;
    while (current != NULL)
    {
        if (current->category == m_category)
        {
            m_count++;
        }
        current = current->next;
    }
}

bool async_task_change_priority(s_async_task_id task_id, long priority)
{
    bool result = false;
    long thread_index = -1;
    s_async_thread_context * thread_context = NULL;
    assert_tag_debug_untracked_jul_11_2011(152, async_task_id_is_valid(task_id));
    thread_index = async_get_thread_index_from_task_id(task_id);
    thread_context = async_setup_get_context_for_thread(thread_index);
    thread_context->work_list.lock();
    long item_index = async_get_local_index_from_task_id(task_id);
    t_thread_safe_list<s_async_task_element>::s_list_element * list_element = NULL;
    list_element = &thread_context->element_storage[item_index];
    if (list_element->task_id.m_id == task_id.m_id)
    {
        if (thread_context->work_list.remove_element_assumes_locked(list_element))
        {
            list_element->priority = priority;
            async_add_task_to_work_list_ordered(thread_context, list_element);
            result = true;
        }
    }
    thread_context->work_list.unlock();
    return result;
}

s_async_task_id async_task_add_simple_function(long priority, long category, e_async_completion (*work_callback)(void *), c_async_completion_flag * completion_flag)
{
    return async_task_add_sized_task_data_unsafe(priority, category, NULL, 0, work_callback, completion_flag, _async_block_if_full_block);
}

s_async_task_id async_task_add_sized_task_data_unsafe(
    long priority,
    long category,
    void const * task_data,
    long task_data_size,
    e_async_completion (*work_callback)(void *),
    c_async_completion_flag * completion_flag,
    e_async_block_if_full blocking_behavior)
{
    long thread_index = -1;
    assert_tag_debug_untracked_jul_11_2011(221, VALID_INDEX(category, k_maximum_async_category));
    thread_index = async_setup_get_thread_index_for_category(category);
    bool failed;
    s_async_task_id task_id = async_task_add_sized_task_data_with_thread_index_unsafe(
        thread_index,
        priority,
        category,
        task_data,
        task_data_size,
        work_callback,
        completion_flag,
        blocking_behavior,
        &failed);
    if (failed)
    {
        static volatile long category_index = -1;
        s_event_properties properties = { _event_error, 0, category_index };
        if (event_query(&properties))
        {
            long stored_category = event_process(
                &properties,
                "async: %s while trying to add a task of category %d with priority %d in async thread %d",
                (blocking_behavior == _async_block_if_full_block) ? "blocked" : "task list full",
                category,
                priority,
                thread_index);
            if (properties.category_index == -1)
            {
                event_store_category(stored_category, &category_index);
            }
        }
    }
    return task_id;
}

void async_yield_begin(c_async_completion_flag const * completion_flag)
{
    long thread_index = -1;
    s_async_thread_context * thread_context = NULL;
    assert_tag_debug_untracked_jul_11_2011(258, completion_flag);
    thread_index = completion_flag->get_internal_data();
    thread_context = async_setup_get_context_for_thread(thread_index);
    virtual_guard_block_enter(thread_context->yield_guard);
}

long c_async_completion_flag::get_internal_data(void) const
{
    return m_internal_data.peek();
}

void async_yield_end(c_async_completion_flag const * completion_flag)
{
    long thread_index = -1;
    s_async_thread_context * thread_context = NULL;
    assert_tag_debug_untracked_jul_11_2011(274, completion_flag);
    thread_index = completion_flag->get_internal_data();
    thread_context = async_setup_get_context_for_thread(thread_index);
    virtual_guard_block_leave(thread_context->yield_guard);
}

void async_yield_until_done_simple(s_async_task_id task_id, c_async_completion_flag const * completion_flag)
{
    async_yield_begin(completion_flag);
    while (!completion_flag->is_done())
    {
        thread_switch();
    }
    async_yield_end(completion_flag);
}

bool c_async_completion_flag::is_done(void) const
{
    return (bool)peek();
}

long async_get_thread_index_from_task_id(s_async_task_id task_id)
{
    long thread_index = (task_id.m_id >> 8) & 0xFF;
    assert_tag_debug_untracked_jul_11_2011(320, VALID_INDEX(thread_index, async_setup_get_thread_count()));
    return thread_index;
}

long async_get_local_index_from_task_id(s_async_task_id task_id)
{
    return task_id.m_id & 0xFF;
}

e_async_completion async_exit_thread_callback(void * context)
{
    return _async_completion_exit_thread;
}

s_async_task_id async_add_task_to_work_list_ordered(s_async_thread_context * thread_context, t_thread_safe_list<s_async_task_element>::s_list_element * task_element)
{
    return async_add_task_to_work_list_ordered_internal(thread_context, task_element, false);
}

s_async_task_id async_add_task_to_work_list_ordered_internal(s_async_thread_context * thread_context, t_thread_safe_list<s_async_task_element>::s_list_element * task_element, bool assign_new_id)
{
    assert_tag_debug_untracked_jul_11_2011(376, thread_context);
    assert_tag_debug_untracked_jul_11_2011(377, task_element);
    c_async_task_element_comparer element_comparer(thread_context->thread_index);
    s_async_task_id result = k_invalid_async_task_id;
    thread_context->work_list.lock();
    if (assign_new_id)
    {
        long task_id_number = async_setup_increment_total_tasks_added();
        long local_task_id = task_element - &thread_context->element_storage[0];
        assert_tag_debug_untracked_jul_11_2011(391, VALID_INDEX(local_task_id, thread_context->element_storage.get_count()));
        task_element->task_id = async_build_task_id(task_id_number, thread_context->thread_index, local_task_id);
    }
    result = task_element->task_id;
    thread_context->work_list.add_element_ordered_assumes_locked(task_element, element_comparer);
    thread_context->work_list.unlock();
    semaphore_release_internal(thread_context->semaphore, NULL);
    return result;
}

s_async_task_id async_build_task_id(long task_id_number, long thread_index, long local_task_id)
{
    s_async_task_id task_id = k_invalid_async_task_id;
    assert_tag_debug_untracked_jul_11_2011(308, async_setup_get_encoding_bit_count_for_thread_indices()<=k_async_task_id_thread_index_bits);
    task_id.m_id = (task_id_number << 16) | (thread_index << 8) | local_task_id;
    return task_id;
}

s_async_task_id async_add_task_to_work_list_ordered_with_new_id(s_async_thread_context * thread_context, t_thread_safe_list<s_async_task_element>::s_list_element * task_element)
{
    return async_add_task_to_work_list_ordered_internal(thread_context, task_element, true);
}

s_async_task_id async_task_add_sized_task_data_with_thread_index_unsafe(
    long thread_index,
    long priority,
    long category,
    void const * task_data,
    long task_data_size,
    e_async_completion (*work_callback)(void *),
    c_async_completion_flag * completion_flag,
    e_async_block_if_full blocking_behavior,
    bool * out_failed_to_add)
{
    s_async_thread_context * thread_context = NULL;
    s_async_task_id task_id = k_invalid_async_task_id;
    t_thread_safe_list<s_async_task_element>::s_list_element * task_element = NULL;
    c_async_profile_block block(async_profile_get_block_name(_async_profile_block_add_task));
    assert_tag_debug_untracked_jul_11_2011(453, (task_data==NULL && task_data_size==0) || (task_data && IN_RANGE_INCLUSIVE(task_data_size, 1, k_maximum_async_task_data_size)));
    assert_tag_debug_untracked_jul_11_2011(454, completion_flag);
    assert_tag_debug_untracked_jul_11_2011(455, VALID_INDEX(category, k_maximum_async_category));
    assert_tag_debug_untracked_jul_11_2011(456, VALID_INDEX(priority, k_maximum_async_priority));
    thread_context = async_setup_get_context_for_thread(thread_index);
    completion_flag->set(0);
    completion_flag->set_internal_data(thread_index);
    task_element = async_get_free_task_element_from_context_with_block(thread_context, blocking_behavior, out_failed_to_add);
    if (task_element != NULL)
    {
        csmemset(task_element->task_data, 0, sizeof(task_element->task_data));
        if (task_data != NULL)
        {
            csmemcpy(task_element->task_data, task_data, task_data_size);
        }
        task_element->completion_flag = completion_flag;
        task_element->priority = priority;
        task_element->work_callback = work_callback;
        task_element->category = category;
        task_id = async_add_task_to_work_list_ordered_with_new_id(thread_context, task_element);
    }
    else
    {
        completion_flag->set(1);
    }
    return task_id;
}

void c_async_completion_flag::set_internal_data(long data)
{
    m_internal_data.set(data);
}

void c_async_completion_flag::set(long value)
{
    m_flag.set(value);
}

t_thread_safe_list<s_async_task_element>::s_list_element * async_get_free_task_element_from_context_with_block(
    s_async_thread_context * thread_context,
    e_async_block_if_full blocking_behavior,
    bool * out_was_empty)
{
    t_thread_safe_list<s_async_task_element>::s_list_element * element = NULL;
    assert_tag_debug_untracked_jul_11_2011(338, VALID_INDEX(blocking_behavior, k_async_block_if_full_count));
    element = thread_context->free_list.get_and_remove_head_element();
    if (out_was_empty != NULL)
    {
        *out_was_empty = element == NULL;
    }
    while (element == NULL && blocking_behavior == _async_block_if_full_block)
    {
        thread_context->full_count.increment();
        if (thread_context->full_callback != NULL)
        {
            thread_context->full_callback();
        }
        thread_switch();
        element = thread_context->free_list.get_and_remove_head_element();
    }
    return element;
}
