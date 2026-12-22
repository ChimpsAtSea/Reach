#pragma once
#ifndef __CSERIES_EVENTS_H__
#define __CSERIES_EVENTS_H__

/* ---------- headers */

#include <vadefs.h>

/* ---------- constants */

enum e_event_level
{
    k_event_level_none = -1,
    _event_verbose = 0,
    _event_status = 1,
    _event_message = 2,
    _event_warning = 3,
    _event_error = 4,
    _event_critical = 5,
    k_event_level_count = 6,
    k_event_level_default = _event_message,
};

/* ---------- definitions */

struct s_event_properties
{
    enum e_event_level level;
    long context;
    long category_index;
};

class c_event_wrapper
{
public:
    c_event_wrapper(s_event_properties const * properties);
    long process(char const * format, ...);

private:
    long m_unknown;
};

/* ---------- prototypes */

bool event_level_query(e_event_level level);
bool event_query(s_event_properties const * properties);
long event_process(s_event_properties const * properties, char const * format, ...);
long event_process_va(s_event_properties const * properties, char const * format, va_list arglist);
void event_store_category(long arg1, long volatile * arg2);
void event_context_push(char const * arg1, unsigned long arg2, char const * arg3);
void event_context_pop(void);
extern void events_enabled_main_loop_pregame(void);

/* ---------- globals */

/* ---------- public code */

#endif // __CSERIES_EVENTS_H__
