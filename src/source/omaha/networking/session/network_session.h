#pragma once
#ifndef __NETWORK_SESSION_H__
#define __NETWORK_SESSION_H__

/* ---------- headers */

#include "omaha\memory\static_arrays.h"
#include "omaha\networking\delivery\network_channel_manager.h"
#include "omaha\networking\messages\network_message_gateway.h"
#include "omaha\networking\session\network_session_membership.h"
#include "omaha\networking\session\network_session_parameters.h"
#include "omaha\networking\session\network_session_state.h"
#include "omaha\networking\transport\transport_security.h"

/* ---------- constants */

enum e_network_session_type
{
    k_network_session_type_count
};

enum e_network_session_class
{
    k_network_session_class_count
};

enum e_network_session_privacy
{
    k_network_session_privacy_count
};

enum e_network_session_closed_status
{
    _network_session_closed_none = 0,
    _network_session_closed_in_game = 1,
    _network_session_closed_2 = 2,
    _network_session_closed_3 = 3,
    _network_session_closed_5 = 5,
    k_network_session_closed_status_count
};

enum e_disband_and_reestablish_policy
{
    _disband_and_reestablish_policy_0 = 0,
    k_disband_and_reestablish_policy_count
};

/* ---------- definitions */

struct s_network_session_join_request
{
    unsigned char m_data[1792];
};

struct s_network_session_peer_creating_state_data
{
    e_transport_platform platform;
    bool has_nonce;
    unsigned __int64 join_nonce;
    s_network_session_join_request join_request;
};

struct s_network_session_peer_joining_state_data
{
    e_transport_platform platform;
    s_transport_secure_address secure_address;
    transport_address address;
    bool has_nonce;
    unsigned __int64 join_nonce;
    s_network_session_join_request join_request;
    unsigned long join_time;
    unsigned long join_secure_connection_timestamp;
    bool throttle_checked;
    bool throttling;
    unsigned long initial_update_timestamp;
    unsigned char m_pad_758[8];
};

struct s_network_session_peer_join_abort_state_data
{
    s_transport_secure_address secure_address;
    transport_address address;
    s_transport_secure_address local_address;
    unsigned __int64 join_nonce;
    unsigned long m_field_68;
    unsigned long start_time;
    unsigned char m_pad_70[8];
};

struct s_network_session_peer_established_state_data
{
    e_peer_reestablish_state m_field_00;
    unsigned long start_time;
};

struct s_network_session_peer_leaving_state_data
{
    e_peer_reestablish_state reestablish_state;
    unsigned long start_time;
    unsigned long m_field_08;
};

struct s_network_session_host_established_state_data
{
    unsigned long m_field_00;
    unsigned long m_field_04;
};

struct s_network_session_host_disband_state_data
{
    unsigned char m_data[0x10];
};

struct s_network_session_host_handoff_state_data
{
    bool host_leaving;
    unsigned long eligible_peers;
    long mode;
    bool m_field_0c;
    bool settled;
    unsigned long m_field_10;
    unsigned long start_time;
    long selected_peer_index;
    bool handoff_sent;
    unsigned long handoff_time;
    unsigned long ack_mask;
    bool transitioning;
    unsigned long transition_time;
};

struct s_network_session_host_reestablish_state_data
{
    long state;
    bool host_leaving;
    bool host_migration;
    long original_host_peer_index;
    unsigned long start_time;
    unsigned long m_field_10;
    unsigned long m_field_14;
    unsigned long m_field_18;
    unsigned long m_field_1c;
};

struct s_network_session_election_decision_full
{
    s_transport_secure_address m_host_address;
    long peer_count;
    s_transport_secure_address current_peers[16];
    unsigned long disconnected_peers;
    unsigned long peer_masks[16];
};

struct s_network_session_election_state_data
{
    unsigned long start_time;
    unsigned long ping_time;
    long local_index;
    s_network_session_election_decision_full current_decision;
    unsigned long responded_mask_a;
    unsigned long responded_mask_b;
    unsigned long peer_connect_time[16];
};

class c_network_session
{
public:
    enum e_disconnection_context
    {
        _disconnection_context_default = 0,
        _disconnection_context_reestablish = 1,
    };

    enum e_session_message_transmission_type
    {
        _session_message_transmission_reliable = 0,
        _session_message_transmission_unreliable = 2,
    };

    enum e_connection_state_reset_type
    {
        _connection_state_reset_none = 0,
        _connection_state_reset_disconnect = 1,
    };

    static char const * get_type_string(e_network_session_type type);
    c_network_session_parameters * get_session_parameters(void);
    c_network_session_parameters const * get_session_parameters(void) const;
    long get_session_membership_update_number(void) const;
    void disband_and_reestablish_as_host(e_disband_and_reestablish_policy policy);
    void set_speculative_host_migration_enabled(bool enabled);
    bool set_mode_based_maximum_player_count(long maximum_player_count);
    bool set_privacy_details(e_network_session_privacy privacy, e_network_session_closed_status closed_status, long a3, long a4);

    char const * get_id_string(void) const;
    char const * get_peer_description(long peer_index) const;
    e_network_session_class session_class(void) const;
    e_network_channel_manager_owner channel_manager_owner(void) const;
    e_network_session_state current_local_state(void) const;
    c_network_session_membership const * get_session_membership(void) const;
    bool is_host(void) const;
    bool established(void) const;
    bool established_or_electing(void) const;
    bool disconnected(void) const;
    bool leaving_session(void) const;
    bool peer_joining(void) const;
    bool is_peer_joining_this_session(void) const;
    bool waiting_for_initial_update(void) const;
    void set_default_session_parameters(void);
    void find_and_rate_hosts(
        e_host_selection_mode selection_mode,
        c_flags<e_network_session_find_host_flags, unsigned char, k_network_session_find_host_flag_count> flags,
        e_network_session_find_host_log_level log_level,
        long min_peer_count,
        c_flags<long, unsigned long, 16> allowed_peers,
        c_flags<long, unsigned long, 16> preferred_peers,
        bool use_posse,
        s_network_session_find_host_results * results) const;

private:
    void change_local_state_internal(e_network_session_state new_state, long state_data_size, void const * state_data);
    void change_local_state_peer_creating(e_transport_platform platform, bool has_nonce, unsigned __int64 join_nonce, s_network_session_join_request const * join_request);
    void change_local_state_peer_joining(long peer_index, s_transport_secure_address const * secure_address, transport_address const * address, bool has_nonce, unsigned __int64 join_nonce, s_network_session_join_request const * join_request);
    void change_local_state_peer_join_abort(void);
    void change_local_state_peer_established(void);
    void change_local_state_peer_leaving(void);
    void change_local_state_host_established(void);
    void change_local_state_host_disband(void);
    void change_local_state_host_handoff(long peer_index, bool leave, bool a3);
    void change_local_state_host_reestablish(bool host_leaving, unsigned long reestablish_peers, bool host_migration, s_network_session_parameter_speculative_migration const * speculative_migration);
    void change_local_state_election(void);

    void idle_peer_creating(void);
    void idle_peer_established(void);
    void idle_peer_joining(void);
    void idle_peer_join_abort(void);
    void idle_peer_leaving(void);
    void idle_host_disband(void);
    void idle_host_handoff(void);
    void idle_host_reestablish(void);
    void idle_election(void);
    void idle_observer_state(void);

    void check_to_send_peer_join_request(void);
    void check_to_send_peer_join_abort(void);
    void check_to_send_time_synchronization(void);
    e_peer_reestablish_state check_to_send_peer_reestablish(e_peer_reestablish_state state);
    void check_to_send_peer_leave_request(void);
    void check_to_send_host_reestablish(void);
    void check_to_send_membership_update(void);
    void initiate_leave_protocol(bool leave);
    void disconnect(e_disconnection_context context);
    void reset_local_host_state(bool a1);
    void handle_disconnection(void);
    void disband_peer(long peer_index);
    void handoff_remove_peer_from_consideration(long peer_index);
    e_host_selection_mode get_host_selection_mode(bool a1, bool * a2);
    void reset_connection_state(e_connection_state_reset_type reset_type);
    bool send_message_to_peer(e_session_message_transmission_type transmission_type, long peer_index, e_network_message_type message_type, long data_length, void const * data) const;
    void send_message_to_all_peers(e_session_message_transmission_type transmission_type, e_network_message_type message_type, long data_length, void const * data) const;

    unsigned char m_pad_00000[0x00144];
    c_network_message_gateway * m_message_gateway;
    c_network_channel_manager * m_channel_manager;
    unsigned char m_pad_0014C[0x00154 - 0x0014C];
    e_network_session_type m_session_type;
    unsigned char m_pad_00158[0x00160 - 0x00158];
    c_network_session_membership m_session_membership;
    c_network_session_parameters m_session_parameters;
    e_network_session_state m_local_state;
    unsigned char m_pad_6740C[4];
    union
    {
        s_network_session_peer_creating_state_data peer_creating;
        s_network_session_peer_joining_state_data peer_joining;
        s_network_session_peer_join_abort_state_data peer_join_abort;
        s_network_session_peer_established_state_data peer_established;
        s_network_session_peer_leaving_state_data peer_leaving;
        s_network_session_host_established_state_data host_established;
        s_network_session_host_disband_state_data host_disband;
        s_network_session_host_handoff_state_data host_handoff;
        s_network_session_host_reestablish_state_data host_reestablish;
        s_network_session_election_state_data election;
        unsigned char raw[0x760];
    } m_local_state_data;
    unsigned char m_pad_67B70[0x67B88 - 0x67B70];
    long m_managed_session_index;
    long m_disconnection_reason;
    unsigned char m_pad_67B90[0x67BA0 - 0x67B90];
    unsigned long m_host_migration_timestamp;
};

#endif // __NETWORK_SESSION_H__
