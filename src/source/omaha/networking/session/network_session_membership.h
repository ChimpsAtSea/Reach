#pragma once
#ifndef __NETWORK_SESSION_MEMBERSHIP_H__
#define __NETWORK_SESSION_MEMBERSHIP_H__

/* ---------- headers */

#include "omaha\cseries\cseries.h"
#include "omaha\game\player_configuration.h"
#include "omaha\game\players.h"
#include "omaha\input\controllers.h"
#include "omaha\memory\static_arrays.h"
#include "omaha\game\players.h"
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

struct s_network_message_membership_update;
struct s_network_message_membership_update_peer_properties;

struct s_network_session_peer
{
    s_transport_secure_address secure_address;
    e_network_session_peer_state connection_state;
    unsigned char m_pad_28[0x04];
    unsigned long m_creation_timestamp;
    unsigned char m_pad_30[0x04];
    wchar_t name[16];
    unsigned char m_pad_54[0x164 - 0x54];
    long player_indices[4];
    unsigned char m_pad_174[4];
};

struct s_network_session_player
{
    unsigned long desired_configuration_version;
    s_player_identifier player_identifier;
    long peer_index;
    e_input_user_index peer_user_index;
    unsigned char m_pad_14[0x08];
    e_controller_index controller_index;
    s_player_configuration configuration;
    unsigned char m_pad_108[0x118 - 0x108];
};

class c_network_session_membership
{
public:
    bool has_membership(void) const;
    void reset_membership(void);
    void reset_transmitted_membership_state(void);
    long local_peer_index(void) const;
    void set_local_peer_index(long peer_index);
    bool is_host(void) const
    {
        bool result = false;
        if (has_membership() && m_host_peer_index != NONE)
        {
            result = m_local_peer_index == m_host_peer_index;
        }
        return result;
    }
    s_network_session_peer const * get_local_peer(void) const;
    long host_peer_index(void) const;
    long host_transition_peer_index(void) const
    {
        return m_host_transition_peer_index;
    }
    long leader_peer_index(void) const;
    void set_host_peer_index(long peer_index);
    void set_host_transition_peer_index(long peer_index);
    void set_leader_peer_index(long peer_index);
    long update_number(void) const;
    void clear_update_number(void);
    void set_update_number(void);
    void set_membership_update_number(long peer_index, long update_number);
    void reset_membership_update_received(void)
    {
        m_membership_update_received = false;
    }
    bool completed_first_player_update(void) const
    {
        return m_completed_first_player_update;
    }
    void update_creation_timestamp(long peer_index);
    bool is_peer_valid(long peer_index) const;
    bool is_peer_joined(long peer_index) const;
    bool is_peer_established(long peer_index) const
    {
        return get_peer(peer_index)->connection_state == _network_session_peer_state_reestablishing;
    }
    bool is_remote_peer(long peer_index) const;
    long get_peer_count(void) const;
    long get_player_count(void) const;
    long get_established_peer_count(void) const;
    long get_first_peer(void) const;
    long get_next_peer(long peer_index) const;
    long get_channel_index(long peer_index) const;
    long get_host_channel_index(void) const;
    c_flags<long, unsigned long, 16> get_peer_valid_flags(void) const
    {
        return m_peer_valid_flags;
    }
    unsigned long get_peer_valid_mask(void) const;
    s_network_session_peer const * get_peers(void) const
    {
        return m_peers;
    }
    s_network_session_peer * get_peer(long peer_index);
    s_network_session_peer const * get_peer(long peer_index) const;
    s_network_session_peer * get_host_peer(void);
    s_network_session_peer const * get_host_peer(void) const;
    s_transport_secure_address const * get_peer_address(long peer_index) const
    {
        s_transport_secure_address const * result = NULL;
        result = &get_peer(peer_index)->secure_address;
        return result;
    }
    long get_peer_from_secure_address(s_transport_secure_address const * address) const;
    long get_peer_from_incoming_address(transport_address const * address) const;
    long get_peer_from_managed_channel(long channel_index) const;
    bool host_exists_at_incoming_address(transport_address const * address) const;
    unsigned __int64 get_join_nonce(long peer_index) const;
    e_network_session_peer_state get_peer_connection_state(long peer_index) const;
    void set_peer_address(long peer_index, s_transport_secure_address const * secure_address);
    bool set_peer_properties(long peer_index, s_network_message_membership_update_peer_properties const * properties, bool a3, unsigned long a4);
    bool handle_membership_update(s_network_message_membership_update const * message);
    bool add_player_to_player_add_queue(
        s_player_identifier const * identifier,
        long peer_index,
        e_output_user_index user_index,
        long controller_index_unused,
        e_controller_index controller_index,
        s_player_configuration_from_client const * client_config,
        s_player_voice_settings const * voice_settings);
    void remove_player_from_player_add_queue(s_player_identifier const * identifier);
    void remove_player(long player_index);
    bool set_player_properties(
        long player_index,
        long a2,
        e_controller_index controller_index,
        c_flags<e_player_configuration_from_client_update_bit, unsigned long, k_player_configuration_from_client_update_bit_count> update_flags,
        s_player_configuration_from_client const * client_config,
        bool a7,
        unsigned long a8,
        s_player_voice_settings const * voice_settings);
    bool add_peer(long peer_index, e_network_session_peer_state state, long joining_user_count, s_transport_secure_address const * secure_address, unsigned __int64 join_nonce);
    void remove_peer(long peer_index);
    void set_peer_connection_state(long peer_index, e_network_session_peer_state state);
    void set_peer_needs_reestablishment(long peer_index, bool needs_reestablishment);
    bool all_peers_have_connectivity_information(void) const;
    bool any_peer_has_full_connectivity(void) const;

    c_flags<long, unsigned long, 16> get_player_valid_flags(void) const
    {
        return m_player_valid_flags;
    }
    unsigned long get_player_valid_mask(void) const;
    s_network_session_player const * get_players(void) const
    {
        return m_players;
    }
    s_network_session_player const * get_player(long player_index) const;
    bool is_player_valid(long player_index) const;
    long get_first_player(void) const;
    long get_next_player(long player_index) const;

    unsigned char m_pad_0000[0x08];
    long m_update_number;
    unsigned char m_pad_000C[0x04];
    long m_host_peer_index;
    unsigned char m_pad_0014[0x002C - 0x0014];
    c_flags<long, unsigned long, 16> m_peer_valid_flags;
    s_network_session_peer m_peers[16];
    unsigned char m_pad_17B0[0x17B4 - (0x0030 + 16 * 0x178)];
    c_flags<long, unsigned long, 16> m_player_valid_flags;
    s_network_session_player m_players[16];
    unsigned char m_pad_2938[0x527C - (0x17B8 + 16 * 0x118)];
    bool m_membership_update_received;
    bool m_completed_first_player_update;
    unsigned char m_pad_527E[2];
    long m_host_transition_peer_index;
    long m_local_peer_index;
    unsigned char m_pad_5288[0x56D8 - 0x5288];
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __NETWORK_SESSION_MEMBERSHIP_H__
