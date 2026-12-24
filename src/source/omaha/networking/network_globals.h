#pragma once
#ifndef __NETWORK_GLOBALS_H__
#define __NETWORK_GLOBALS_H__

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

struct s_network_globals
{
    unsigned char m_pad_00[379];
    bool m_send_logging_enabled;
};

/* ---------- prototypes */

/* ---------- globals */

extern s_network_globals network_globals;

/* ---------- public code */

#endif // __NETWORK_GLOBALS_H__
