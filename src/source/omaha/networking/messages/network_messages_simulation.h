#pragma once
#ifndef __NETWORK_MESSAGES_SIMULATION_H__
#define __NETWORK_MESSAGES_SIMULATION_H__

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

struct s_network_message_view_establishment
{
    long mode;
    long identifier;
    bool has_remote;
    long remote_identifier;
    unsigned char m_data_10[0x4C - 0x10];
    bool m_unknown_4C;
    unsigned long m_unknown_50;
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __NETWORK_MESSAGES_SIMULATION_H__
