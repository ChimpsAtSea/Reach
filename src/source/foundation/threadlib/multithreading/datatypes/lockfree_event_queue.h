#pragma once
#ifndef __LOCKFREE_EVENT_QUEUE_H__
#define __LOCKFREE_EVENT_QUEUE_H__

/* ---------- headers */

#include "foundation\baselib\datatypes\static_array.h"
#include "foundation\baselib\multithreading\primitives\synchronized_list_windows.h"

/* ---------- constants */

enum e_event_queue_chain_order
{
    _event_queue_chain_order_fifo = 0,
    _event_queue_chain_order_lifo = 1,
    k_event_queue_chain_order_count = 2
};

/* ---------- definitions */

template<typename t_event_type, long k_maximum_count>
class __declspec(align(32)) t_event_queue
{
public:
    void initialize(void);
    void initialize_limited(long limit_count);
    void reset(void);
    t_event_type * try_to_allocate_event(void);
    void queue_event(t_event_type * event);
    t_event_type * acquire_top_event(void);
    t_event_type * release_chain_top_event(t_event_type * chain);
    t_event_type * requeue_chain_top_event(t_event_type * chain);
    bool valid_event(void const * event) const;
    void assert_valid_chain(s_synchronized_list_entry * event_chain) const;
    t_event_type * acquire_event_chain(e_event_queue_chain_order desired_order);

private:
    s_static_array<t_event_type, k_maximum_count> m_events;
    s_synchronized_list_header m_pending_list;
    s_synchronized_list_header m_free_list;
    bool m_initialized;
    long m_limit_count;
    char const * m_name;
};

#include "foundation\threadlib\multithreading\datatypes\lockfree_event_queue.inl"

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __LOCKFREE_EVENT_QUEUE_H__
