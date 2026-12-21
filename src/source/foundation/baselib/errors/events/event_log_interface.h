#pragma once
#ifndef __EVENT_LOG_INTERFACE_H__
#define __EVENT_LOG_INTERFACE_H__

/* ---------- headers */

/* ---------- constants */

enum e_event_log_index
{
    k_event_log_invalid = -1,
    _event_log_index_invalid = -1,
    _event_log_index_first = 0,
    k_maximum_event_logs = 32,
};

/* ---------- definitions */

/* ---------- prototypes */

inline e_event_log_index & operator++(e_event_log_index & value)
{
    value = static_cast<e_event_log_index>(value + 1);
    return value;
}

/* ---------- globals */

/* ---------- public code */

#endif // __EVENT_LOG_INTERFACE_H__

