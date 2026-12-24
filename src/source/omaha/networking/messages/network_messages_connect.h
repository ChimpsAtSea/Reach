#pragma once
#ifndef __NETWORK_MESSAGES_CONNECT_H__
#define __NETWORK_MESSAGES_CONNECT_H__

/* ---------- headers */

#include "omaha\networking\delivery\network_channel.h"

/* ---------- constants */

/* ---------- definitions */

struct s_network_message_connect_request
{
    unsigned char m_data[8];
};

struct s_network_message_connect_refuse
{
    unsigned long identifier;
    long reason;
};

struct s_network_message_connect_establish
{
    unsigned long identifier;
    unsigned long remote_identifier;
};

struct s_network_message_connect_closed
{
    unsigned long identifier;
    unsigned long m_unknown_04;
    e_network_channel_closure_reason reason;
};

/* ---------- prototypes */

extern char const * network_message_connect_refuse_get_reason_string(long reason);

/* ---------- globals */

/* ---------- public code */

#endif // __NETWORK_MESSAGES_CONNECT_H__
