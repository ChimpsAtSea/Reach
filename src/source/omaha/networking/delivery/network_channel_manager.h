#pragma once
#ifndef __NETWORK_CHANNEL_MANAGER_H__
#define __NETWORK_CHANNEL_MANAGER_H__

/* ---------- headers */

#include "omaha\networking\transport\transport_security.h"

/* ---------- constants */

enum e_network_channel_manager_owner
{
    _network_channel_manager_owner_none = -1,
    k_network_channel_manager_owner_count = 4
};

/* ---------- definitions */

class c_network_channel_manager
{
public:
    long channel_acquire(e_network_channel_manager_owner owner, s_transport_secure_address const * address);
    void channel_release(e_network_channel_manager_owner owner, long channel_index);
    bool channel_dead(e_network_channel_manager_owner owner, long channel_index) const;
    bool channel_connected(e_network_channel_manager_owner owner, long channel_index) const;
    void channel_initiate_connection(e_network_channel_manager_owner owner, long channel_index);
    bool channel_secure_connection_established(e_network_channel_manager_owner owner, long channel_index) const;
    void clear_security_flags(void);
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __NETWORK_CHANNEL_MANAGER_H__
