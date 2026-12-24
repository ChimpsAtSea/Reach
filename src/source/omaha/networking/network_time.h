#pragma once
#ifndef __NETWORK_TIME_H__
#define __NETWORK_TIME_H__

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

struct s_network_time_globals
{
    bool clock_paused;
    unsigned char m_pad_01[3];
    unsigned long time;
};

/* ---------- prototypes */

extern long network_time_since(unsigned long timestamp);
extern unsigned long network_time_get(void);
extern unsigned long network_time_get_exact(void);
extern long network_time_difference_msec(unsigned long start_time, unsigned long end_time);

/* ---------- globals */

extern s_network_time_globals network_time_globals;

/* ---------- public code */

#endif // __NETWORK_TIME_H__
