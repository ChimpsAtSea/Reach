#pragma once
#ifndef __PROFILER_STOPWATCH_H__
#define __PROFILER_STOPWATCH_H__

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

class c_stop_watch
{
public:
    c_stop_watch(void);
    c_stop_watch(bool start_paused);
    __int64 start(void);
    __int64 hold(void);
    __int64 reset(void);
    __int64 stop(void);
    bool paused(void) const;
    static __int64 cycles_per_second(void);
    static float cycles_to_seconds(__int64 cycles);
    __int64 total_elapsed_time_in_cycles(void) const;
    float total_elapsed_time_in_seconds(void) const;

private:
    __int64 get_current_delta(void) const;
    static __int64 get_absolute_time(void);

    __int64 m_elapsed_time; // +0x00
    __int64 m_start_time;   // +0x08
    bool m_paused;          // +0x10
};

class c_default_stop_watch_traits;

template<typename t_traits>
class c_stop_watch_template
{
public:
    c_stop_watch_template(void);
    __int64 hold(void);
    __int64 reset(void);
    float total_elapsed_time_in_seconds(void) const;

private:
    __int64 m_elapsed_time;
    __int64 m_start_time;
    bool m_paused;
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __PROFILER_STOPWATCH_H__
