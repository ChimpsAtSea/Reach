#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\profiler\\profiler_stopwatch.cpp"

/* ---------- headers */

#include "omaha\profiler\profiler_stopwatch.h"
#include "core\corelib\cseries\cseries_asserts.h"

#include <ppcintrinsics.h>

/* ---------- constants */

/* ---------- definitions */

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

c_stop_watch::c_stop_watch(void)
{
    m_elapsed_time = 0;
    m_start_time = get_absolute_time();
    m_paused = false;
}

c_stop_watch::c_stop_watch(bool start_paused)
{
    m_elapsed_time = 0;
    m_start_time = get_absolute_time();
    m_paused = start_paused;
}

__int64 c_stop_watch::start(void)
{
    __int64 result = total_elapsed_time_in_cycles();
    if (m_paused)
    {
        m_paused = false;
        m_start_time = get_absolute_time();
    }
    return result;
}

__int64 c_stop_watch::hold(void)
{
    if (!m_paused)
    {
        m_elapsed_time += get_current_delta();
        m_paused = true;
    }
    return m_elapsed_time;
}

__int64 c_stop_watch::reset(void)
{
    __int64 result = stop();
    start();
    return result;
}

__int64 c_stop_watch::stop(void)
{
    __int64 result = hold();
    m_elapsed_time = 0;
    return result;
}

bool c_stop_watch::paused(void) const
{
    return m_paused;
}

__int64 c_stop_watch::get_current_delta(void) const
{
    __int64 delta = 0;
    assert_tag_debug_untracked_jul_11_2011(85, !m_paused);
    delta = get_absolute_time() - m_start_time;
    if (delta < 0)
    {
        delta = 0;
    }
    return delta;
}

__int64 c_stop_watch::get_absolute_time(void)
{
    __int64 result = 0;
    result = __mftb();
    return result;
}

__int64 c_stop_watch::cycles_per_second(void)
{
    __int64 result = 1000;
    result = 49875000;
    return result;
}

float c_stop_watch::cycles_to_seconds(__int64 cycles)
{
    __int64 rate = cycles_per_second();
    __int64 whole = cycles / rate;
    __int64 remainder = cycles - whole * rate;
    float seconds = (float)remainder / (float)rate;
    seconds += (float)whole;
    return seconds;
}

__int64 c_stop_watch::total_elapsed_time_in_cycles(void) const
{
    __int64 total = m_elapsed_time;
    if (!m_paused)
    {
        total += get_current_delta();
    }
    return total;
}

float c_stop_watch::total_elapsed_time_in_seconds(void) const
{
    __int64 cycles = total_elapsed_time_in_cycles();
    float seconds = cycles_to_seconds(cycles);
    return seconds;
}

/* ---------- private code */

/* ---------- reverse engineering */

