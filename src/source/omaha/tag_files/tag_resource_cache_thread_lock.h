#pragma once
#ifndef __TAG_RESOURCE_CACHE_THREAD_LOCK_H__
#define __TAG_RESOURCE_CACHE_THREAD_LOCK_H__

/* ---------- headers */

#include "foundation\baselib\datatypes\static_array.h"
#include "foundation\baselib\multithreading\datatypes\read_write_lock.h"
#include "foundation\baselib\multithreading\primitives\synchronized_list_windows.h"
#include "foundation\baselib\multithreading\primitives\synchronized_pointer.h"
#include "foundation\threadlib\multithreading\datatypes\lockfree_event_queue.h"
#include "foundation\threadlib\multithreading\datatypes\reference_count.h"
#include "baselib\synchronized_value_windows.h"
#include "omaha\tag_files\tag_resource_cache_access_cache.h"
#include "omaha\tag_files\tag_resource_cache_dpc.h"

/* ---------- constants */

/* ---------- definitions */

class c_allocation_interface;

class c_tag_resource_cache_thread_lock_lock_freeish
{
public:
    enum
    {
        k_access_cache_count = 3
    };

    class c_synchronized_access_cache;

    struct __declspec(align(16)) s_access_cache_available_event : public s_synchronized_list_entry
    {
        c_synchronized_access_cache * threaded_access_cache;
    };

    class c_synchronized_access_cache
    {
    public:
        c_tag_resource_cache_file_access_cache * acquire(void) volatile;
        void acquire_for_publishing(s_access_cache_available_event * on_release_event);
        void allocate_dpc_event(void) volatile;
        bool wait_on_dpc_event(bool wait_blocking);
        s_access_cache_available_event * release(void) volatile;
        bool unlocked(void);
        void reset(void);

        c_tag_resource_cache_file_access_cache * get_access_cache(void)
        {
            return &m_access_cache;
        }

    private:
        c_tag_resource_cache_file_access_cache m_access_cache;
        c_tag_resource_cache_dpc_event m_dpc_event;
        c_interlocked_int32 m_reference_count;
        s_access_cache_available_event * m_fire_me_on_release_event;
    };

    c_tag_resource_cache_file_access_cache * acquire_access_cache(void) volatile;
    void release_access_cache_access(c_tag_resource_cache_file_access_cache * access_cache, bool allocate_dpc) volatile;
    void release_access_cache(c_tag_resource_cache_file_access_cache * access_cache) volatile;

    void initialize(void);
    static void dispose(void);
    void allocate_storage(unsigned long entry_count, c_allocation_interface * allocator);
    void initialize_for_new_map(unsigned long entry_count, c_allocation_interface * allocator);
    void free_storage(void);
    void dispose_from_old_map(void);
    void verify_safe_to_dispose(void);
    static void lock_for_async_update(void);
    static void unlock_for_async_update(void);
    bool can_update(void);
    void lock_for_blocking_update(void);
    void unlock_for_blocking_update(void);
    bool any_unlocked_access_cache(bool wait_blocking);
    c_tag_resource_cache_file_access_cache * acquire_unlocked_access_cache(bool wait_blocking);
    void release_unlocked_access_cache(c_tag_resource_cache_file_access_cache * access_cache);
    c_tag_resource_cache_file_access_cache * get_available_access_cache(void);
    void publish_access_cache(c_tag_resource_cache_file_access_cache * access_cache);
    long get_access_cache_count(void) const;
    void flush_all_access_caches(void);

private:
    void release_access_cache_internal(c_synchronized_access_cache volatile * synchronized_access_cache) volatile;
    c_synchronized_access_cache volatile * get_owned_access_cache(c_tag_resource_cache_file_access_cache * access_cache) volatile;
    c_synchronized_access_cache * get_owned_access_cache(c_tag_resource_cache_file_access_cache * access_cache);
    s_access_cache_available_event * allocate_on_release_event(c_synchronized_access_cache * synchronized_access_cache);
    void fire_on_release_event(s_access_cache_available_event * on_release_event) volatile;
    static void queue_access_cache(c_synchronized_access_cache * synchronized_access_cache, t_event_queue<s_access_cache_available_event, 3> volatile * queue);
    void set_dpc_event(long dpc_event) volatile;
    void get_dpc_event(long * out_dpc_event, bool * out_dpc_event_pending);
    static bool can_dequeue_access_cache(t_event_queue<s_access_cache_available_event, 3> * queue, bool wait_blocking);
    static c_synchronized_access_cache * dequeue_access_cache(t_event_queue<s_access_cache_available_event, 3> * queue, bool wait_blocking);

    c_synchronized_pointer<c_synchronized_access_cache> m_active_access_cache;
    t_event_queue<s_access_cache_available_event, 3> m_available_access_caches;
    t_event_queue<s_access_cache_available_event, 3> m_on_release_events;
    s_static_array<c_synchronized_access_cache, 3> m_access_cache_storage;
    c_reference_count<long> m_published_cache_count;
    c_read_write_lock m_read_write_lock;
    c_interlocked_int64 m_dpc_event;
    bool m_blocking_update;
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __TAG_RESOURCE_CACHE_THREAD_LOCK_H__

