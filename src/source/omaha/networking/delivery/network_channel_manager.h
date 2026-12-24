#pragma once
#ifndef __NETWORK_CHANNEL_MANAGER_H__
#define __NETWORK_CHANNEL_MANAGER_H__

/* ---------- headers */

#include "omaha\networking\transport\transport_security.h"

/* ---------- constants */

enum e_network_channel_manager_owner
{
    _network_channel_manager_owner_none = -1,
    _network_channel_manager_owner_simulation = 4,
    k_network_channel_manager_owner_count = 5
};

enum e_network_channel_owner_state
{
    _network_channel_owner_state_0 = 0,
    _network_channel_owner_state_1 = 1,
    _network_channel_owner_state_2 = 2,
    k_network_channel_owner_state_count
};

/* ---------- definitions */

enum e_network_message_type;

class c_network_channel;
struct s_network_message_connect_request;

struct s_network_managed_channel_status
{
    char const * state_description;
    unsigned char m_pad_04[0x20 - 0x04];
    float average_rtt_ms;
    unsigned char m_pad_24[0x84 - 0x24];
};

class c_network_channel_owner
{
public:
    virtual bool desire_channel_heartbeat(long channel_index) const = 0;
    virtual e_network_channel_owner_state channel_get_state(long channel_index) const = 0;
    virtual bool attempt_channel_reconnection(long channel_index, bool allow_reconnection) const = 0;
    virtual void notify_channel_connection(long channel_index, unsigned long connection_identifier, bool connected) = 0;
    virtual void notify_channel_died(long channel_index) = 0;
    virtual long get_player_count(void) const { return 0; }
    virtual bool channel_connects_to_tracked_peer(long channel_index) const { return false; }
};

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
    void register_owner(e_network_channel_manager_owner owner, c_network_channel_owner * channel_owner);
    void deregister_owner(e_network_channel_manager_owner owner, c_network_channel_owner const * channel_owner);
    void update_owner(e_network_channel_manager_owner owner, long channel_index);
    long channel_find_by_machine_identifier(e_network_channel_manager_owner owner, s_transport_unique_identifier const * identifier) const;
    long channel_find_by_network_channel(e_network_channel_manager_owner owner, c_network_channel const * channel) const;
    bool channel_currently_alive(e_network_channel_manager_owner owner, long channel_index) const;
    bool channel_send_message(e_network_channel_manager_owner owner, long channel_index, bool a3, bool a4, e_network_message_type message_type, long data_length, void const * data);
    c_network_channel * channel_get_network_channel(e_network_channel_manager_owner owner, long channel_index);
    bool get_channel_status(long channel_index, s_network_managed_channel_status * status);
    void handle_connect_request(transport_address const * address, s_network_message_connect_request const * message);

    static long get_packet_minimum_game_data_bytes(void);
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __NETWORK_CHANNEL_MANAGER_H__
