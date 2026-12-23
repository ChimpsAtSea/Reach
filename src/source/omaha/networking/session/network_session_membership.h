#pragma once
#ifndef __NETWORK_SESSION_MEMBERSHIP_H__
#define __NETWORK_SESSION_MEMBERSHIP_H__

/* ---------- headers */

#include "omaha\networking\transport\transport_security.h"

/* ---------- constants */

enum e_network_session_peer_state
{
    _network_session_peer_state_none = 0,
    _network_session_peer_state_reserved = 1,
    _network_session_peer_state_connected = 2,
    _network_session_peer_state_joining = 3,
    _network_session_peer_state_joined = 4,
    _network_session_peer_state_waiting = 5,
    _network_session_peer_state_established = 6,
    _network_session_peer_state_reestablishing = 8,
    k_network_session_peer_state_count
};

/* ---------- definitions */

struct s_network_session_peer
{
    s_transport_secure_address secure_address;
    unsigned char m_pad_24[0x08];
    unsigned long m_creation_timestamp;
};

class c_network_session_membership
{
public:
    bool has_membership(void) const;
    void reset_membership(void);
    void reset_transmitted_membership_state(void);
    long local_peer_index(void) const;
    void set_local_peer_index(long peer_index);
    bool is_host(void) const;
    s_network_session_peer const * get_local_peer(void) const;
    long host_peer_index(void) const;
    void set_host_peer_index(long peer_index);
    void set_host_transition_peer_index(long peer_index);
    void clear_update_number(void);
    void set_update_number(void);
    void update_creation_timestamp(long peer_index);
    bool is_peer_valid(long peer_index) const;
    bool is_peer_joined(long peer_index) const;
    bool is_peer_established(long peer_index) const;
    bool is_remote_peer(long peer_index) const;
    long get_peer_count(void) const;
    long get_player_count(void) const;
    long get_established_peer_count(void) const;
    long get_first_peer(void) const;
    long get_next_peer(long peer_index) const;
    long get_channel_index(long peer_index) const;
    long get_host_channel_index(void) const;
    unsigned long get_peer_valid_mask(void) const;
    s_network_session_peer * get_peer(long peer_index);
    s_network_session_peer * get_host_peer(void);
    s_transport_secure_address const * get_peer_address(long peer_index) const;
    long get_peer_from_secure_address(s_transport_secure_address const * address) const;
    bool add_peer(long peer_index, e_network_session_peer_state state, long joining_user_count, s_transport_secure_address const * secure_address, unsigned __int64 join_nonce);
    void remove_peer(long peer_index);
    void set_peer_connection_state(long peer_index, e_network_session_peer_state state);
    void set_peer_needs_reestablishment(long peer_index, bool needs_reestablishment);
    bool all_peers_have_connectivity_information(void) const;
    bool any_peer_has_full_connectivity(void) const;

    unsigned char m_pad_0000[0x08];
    long m_update_number;
    unsigned char m_pad_000C[0x5280 - 0x0C];
    long m_host_transition_peer_index;
    unsigned char m_pad_5284[0x0AF18 - 0x00160 - 0x5284];
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __NETWORK_SESSION_MEMBERSHIP_H__
