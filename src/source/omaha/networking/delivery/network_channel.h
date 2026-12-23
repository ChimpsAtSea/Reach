#pragma once
#ifndef __NETWORK_CHANNEL_H__
#define __NETWORK_CHANNEL_H__

/* ---------- headers */

/* ---------- constants */

enum e_network_channel_state
{
    _network_channel_state_none = 0,
    _network_channel_state_empty = 1,
    _network_channel_state_closed = 2,
    _network_channel_state_connecting = 3,
    _network_channel_state_established = 4,
    _network_channel_state_connected = 5,
    k_network_channel_state_count
};

/* ---------- definitions */

class c_network_channel
{
public:
    e_network_channel_state get_state(void) const;
    bool connected(void) const
    {
        return get_state() == _network_channel_state_connected;
    }
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __NETWORK_CHANNEL_H__
