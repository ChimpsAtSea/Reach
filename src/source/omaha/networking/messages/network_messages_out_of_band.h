#pragma once
#ifndef __NETWORK_MESSAGES_OUT_OF_BAND_H__
#define __NETWORK_MESSAGES_OUT_OF_BAND_H__

/* ---------- headers */

#include "omaha\networking\logic\network_life_cycle.h"

/* ---------- constants */

/* ---------- definitions */

struct s_network_message_ping
{
    unsigned short id;
    unsigned long timestamp;
    long m_unknown_08;
};

struct s_network_message_pong
{
    unsigned short id;
    unsigned long timestamp;
    long m_unknown_08;
};

struct s_network_message_broadcast_search
{
    unsigned short protocol_version;
    unsigned char m_pad_02[6];
    unsigned __int64 nonce;
};

struct s_network_message_broadcast_reply
{
    unsigned short protocol_version;
    unsigned char m_pad_02[6];
    unsigned __int64 nonce;
    s_network_session_status_data status;
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __NETWORK_MESSAGES_OUT_OF_BAND_H__
