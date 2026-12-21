#pragma push_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\foundation\\threadlib/multithreading/datatypes/lockfree_event_queue.inl"

#include "core\corelib\cseries\cseries_asserts.h"
#include "core\corelib\cseries\cseries_macros.h"
#include "core\corelib\cseries\cseries_memory.h"

template<typename t_event_type, long k_maximum_count>
void t_event_queue<t_event_type, k_maximum_count>::initialize(void)
{
    initialize_limited(k_maximum_count);
}

template<typename t_event_type, long k_maximum_count>
void t_event_queue<t_event_type, k_maximum_count>::initialize_limited(long limit_count)
{
    assert_tag_debug_untracked_jul_11_2011(39, !m_initialized);
    assert_tag_debug_untracked_jul_11_2011(40, VALID_COUNT(limit_count, k_maximum_count));

    synchronized_list_initialize(&m_pending_list);
    synchronized_list_initialize(&m_free_list);

    for (long index = 0; index < s_static_array<t_event_type, k_maximum_count>::get_count(); index++)
    {
        synchronized_list_entry_clear(&m_events[index]);
    }

    m_initialized = true;
    m_limit_count = limit_count;

    if (m_limit_count > 0)
    {
        s_static_array<s_synchronized_list_entry *, k_maximum_count> entries;
        long push_count = 0;
        for (long index = m_limit_count - 1; index >= 0; index--)
        {
            entries[push_count] = &m_events[index];
            push_count++;
        }
        synchronized_list_push_multiple(&m_free_list, push_count, entries.get_elements());
    }
}

template<typename t_event_type, long k_maximum_count>
void t_event_queue<t_event_type, k_maximum_count>::reset(void)
{
    assert_tag_debug_untracked_jul_11_2011(94, m_initialized);

    t_event_type * chain = acquire_event_chain(_event_queue_chain_order_fifo);
    while (chain != NULL)
    {
        chain = release_chain_top_event(chain);
    }
}

template<typename t_event_type, long k_maximum_count>
bool t_event_queue<t_event_type, k_maximum_count>::valid_event(void const * event) const
{
    bool valid = true;
    valid = valid && m_initialized;
    valid = valid && event != NULL;
    valid = valid && event >= &m_events[0];
    valid = valid && event <= &m_events[s_static_array<t_event_type, k_maximum_count>::get_count() - 1];
    valid = valid && pointer_is_aligned(event, 4);
    return valid;
}

template<typename t_event_type, long k_maximum_count>
void t_event_queue<t_event_type, k_maximum_count>::assert_valid_chain(s_synchronized_list_entry * event_chain) const
{
    for (s_synchronized_list_entry * test_event = event_chain; test_event != NULL; test_event = synchronized_list_entry_next(test_event))
    {
        assert_tag_debug_untracked_jul_11_2011(160, valid_event(test_event));
    }
}

template<typename t_event_type, long k_maximum_count>
t_event_type * t_event_queue<t_event_type, k_maximum_count>::try_to_allocate_event(void)
{
    t_event_type * new_event = static_cast<t_event_type *>(synchronized_list_pop(&m_free_list));
    assert_tag_debug_untracked_jul_11_2011(200, m_initialized);
    assert_tag_debug_untracked_jul_11_2011(202, new_event==NULL || valid_event(new_event));
    return new_event;
}

template<typename t_event_type, long k_maximum_count>
void t_event_queue<t_event_type, k_maximum_count>::queue_event(t_event_type * event)
{
    assert_tag_debug_untracked_jul_11_2011(210, m_initialized);
    assert_tag_debug_untracked_jul_11_2011(211, valid_event(event));
    synchronized_list_push(&m_pending_list, event);
}

template<typename t_event_type, long k_maximum_count>
t_event_type * t_event_queue<t_event_type, k_maximum_count>::acquire_top_event(void)
{
    t_event_type * event = static_cast<t_event_type *>(synchronized_list_pop(&m_pending_list));
    assert_tag_debug_untracked_jul_11_2011(224, m_initialized);
    if (event != NULL)
    {
        assert_tag_debug_untracked_jul_11_2011(230, valid_event(event));
        synchronized_list_entry_set(event, NULL);
        assert_valid_chain(event);
    }
    return event;
}

template<typename t_event_type, long k_maximum_count>
t_event_type * t_event_queue<t_event_type, k_maximum_count>::acquire_event_chain(e_event_queue_chain_order desired_order)
{
    s_synchronized_list_entry * flushed_chain = synchronized_list_flush(&m_pending_list);
    t_event_type * event_chain = static_cast<t_event_type *>(flushed_chain);

    assert_tag_debug_untracked_jul_11_2011(248, m_initialized);
    assert_tag_debug_untracked_jul_11_2011(249, VALID_INDEX(desired_order, k_event_queue_chain_order_count));

    if (event_chain != NULL)
    {
        assert_tag_debug_untracked_jul_11_2011(253, valid_event(event_chain));
        assert_valid_chain(flushed_chain);

        if (desired_order == _event_queue_chain_order_lifo)
        {
            s_synchronized_list_entry * current = flushed_chain;
            s_synchronized_list_entry * prev = NULL;
            s_synchronized_list_entry * next = NULL;
            while (current != NULL)
            {
                next = synchronized_list_entry_next(current);
                synchronized_list_entry_set(current, prev);
                prev = current;
                current = next;
            }
            flushed_chain = prev;
            event_chain = static_cast<t_event_type *>(flushed_chain);
            assert_tag_debug_untracked_jul_11_2011(275, valid_event(event_chain));
            assert_valid_chain(flushed_chain);
        }
    }

    return event_chain;
}

template<typename t_event_type, long k_maximum_count>
t_event_type * t_event_queue<t_event_type, k_maximum_count>::release_chain_top_event(t_event_type * chain)
{
    s_synchronized_list_entry * top_event = chain;
    s_synchronized_list_entry * next_entry = synchronized_list_entry_next(top_event);
    t_event_type * next_event = static_cast<t_event_type *>(next_entry);

    assert_tag_debug_untracked_jul_11_2011(292, valid_event(chain));
    assert_tag_debug_untracked_jul_11_2011(293, next_event==NULL || valid_event(next_event));

    synchronized_list_push(&m_free_list, top_event);
    return next_event;
}

template<typename t_event_type, long k_maximum_count>
t_event_type * t_event_queue<t_event_type, k_maximum_count>::requeue_chain_top_event(t_event_type * chain)
{
    s_synchronized_list_entry * top_event = chain;
    s_synchronized_list_entry * next_entry = synchronized_list_entry_next(top_event);
    t_event_type * next_event = static_cast<t_event_type *>(next_entry);

    assert_tag_debug_untracked_jul_11_2011(308, valid_event(chain));
    assert_tag_debug_untracked_jul_11_2011(309, next_event==NULL || valid_event(next_event));

    synchronized_list_push(&m_pending_list, top_event);
    return next_event;
}

#pragma pop_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
