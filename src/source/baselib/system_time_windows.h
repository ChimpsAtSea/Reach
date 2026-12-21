#pragma once
#ifndef __SYSTEM_TIME_WINDOWS_H__
#define __SYSTEM_TIME_WINDOWS_H__

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

/* ---------- prototypes */

__int64 system_seconds_since_1970(void);
unsigned long system_seconds_since_1970_UNSAFE(void);
__int64 system_performance_timer_frequency(void);
__int64 system_performance_timer_get(void);

/* ---------- globals */

/* ---------- public code */

#endif // __SYSTEM_TIME_WINDOWS_H__
