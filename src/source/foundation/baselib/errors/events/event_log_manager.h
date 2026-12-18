#pragma once
#ifndef __EVENT_LOG_MANAGER_H__
#define __EVENT_LOG_MANAGER_H__

/* ---------- headers */

#include "foundation\baselib\errors\events\event_log_interface.h"

/* ---------- constants */

/* ---------- definitions */

class c_event_log_manager
{
public:
    enum e_write_buffer_mode
    {
        _write_buffer_mode_cache = 0,
    };

    bool log_is_valid(e_event_log_index event_log_index) const;
    void begin_writing(e_event_log_index event_log_index);
    void write_to_log(e_event_log_index event_log_index, e_write_buffer_mode buffer_mode, char const * string);
    void flush_all_open_logs(void);
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __EVENT_LOG_MANAGER_H__

