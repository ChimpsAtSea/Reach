#pragma once
#ifndef __EVENT_LOG_CACHE_H__
#define __EVENT_LOG_CACHE_H__

/* ---------- headers */

#include "foundation\baselib\datatypes\flags.h"
#include "foundation\baselib\datatypes\static_array.h"
#include "foundation\baselib\datatypes\static_stack.h"
#include "foundation\baselib\errors\events\event_log_interface.h"

/* ---------- constants */

/* ---------- definitions */

class c_event_log_manager;

class c_event_log_cache
{
public:
    struct s_cache_entry
    {
        s_flags<e_event_log_index, unsigned long, 32> cached_logs;
        char const * message;
    };

    void initialize(c_event_log_manager * manager);
    void dispose(void);
    bool is_empty(void) const;
    bool get_enabled(void) const;
    bool is_space_available(long size) const;
    bool add_to_cache(long event_log_count, e_event_log_index const * event_log_indices, char const * string, bool * out_request_flush);
    void flush(void);
    unsigned long get_last_flush_time(void) const;

private:
    c_event_log_manager * m_manager;
    bool m_enabled;
    unsigned long m_last_flush_time;
    s_flags<e_event_log_index, unsigned long, 32> m_cached_log_mask;
    c_static_stack<s_cache_entry, 1024> m_entries;
    long m_string_buffer_size;
    s_static_array<char, 32768> m_string_buffer;
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __EVENT_LOG_CACHE_H__

