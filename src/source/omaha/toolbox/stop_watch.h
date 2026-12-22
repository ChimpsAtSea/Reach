#pragma once
#ifndef __STOP_WATCH_H__
#define __STOP_WATCH_H__

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

class c_default_stop_watch_traits
{
public:
    static __int64 get_absolute_time(void);
    static __int64 cycles_per_second(void);
};

template<typename t_traits>
class c_stop_watch_template
{
public:
    c_stop_watch_template(void);
    __int64 hold(void);
    float total_elapsed_time_in_seconds(void) const;

private:
    __int64 m_elapsed_time;
    __int64 m_start_time;
    bool m_paused;
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __STOP_WATCH_H__
