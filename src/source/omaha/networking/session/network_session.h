#pragma once
#ifndef __NETWORK_SESSION_H__
#define __NETWORK_SESSION_H__

/* ---------- headers */

#include "omaha\game\players.h"
#include "omaha\memory\static_arrays.h"
#include "omaha\networking\delivery\network_channel_manager.h"
#include "omaha\networking\messages\network_message_gateway.h"
#include "omaha\networking\session\network_session_membership.h"
#include "omaha\networking\session\network_session_parameters.h"
#include "omaha\networking\session\network_session_state.h"
#include "omaha\networking\transport\transport_security.h"

#pragma push_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\networking\\session\\network_session.h"

/* ---------- constants */

enum e_network_session_type
{
    k_network_session_type_count
};

enum e_network_session_class
{
    _network_session_class_offline = 0,
    _network_session_class_system_link = 1,
    _network_session_class_xbox_live = 3,
    k_network_session_class_count = 4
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

struct s_network_election_decision;
struct s_network_message_join_request;
struct s_network_message_peer_connect;
struct s_network_message_parameters_update;
struct s_network_message_parameters_request;
struct s_network_message_security;
struct s_network_message_time_synchronize;
struct s_network_message_session_disband;
struct s_network_message_session_boot;
struct s_network_message_host_handoff;
struct s_network_message_peer_handoff;
struct s_network_message_host_transition;
struct s_network_message_host_reestablish;
struct s_network_message_host_decline;
struct s_network_message_peer_reestablish;
struct s_network_message_peer_establish;
struct s_network_message_election;
struct s_network_message_election_refuse;
struct s_network_message_membership_update;
struct s_network_message_peer_properties;
struct s_network_message_delegate_leadership;
struct s_network_message_boot_machine;
struct s_network_message_player_add;
struct s_network_message_player_refuse;
struct s_network_message_player_remove;
struct s_network_message_player_properties;
class c_network_channel;

enum e_network_session_boot_reason
{
    _network_session_boot_reason_0 = 0,
    _network_session_boot_reason_2 = 2,
    k_network_session_boot_reason_count
};

/* ---------- definitions */

struct s_network_session_join_request
{
    union
    {
        unsigned char m_data[1792];
        struct
        {
            unsigned __int64 join_nonce;
            long joining_peer_count;
        };
    };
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
    unsigned long election_peer_mask;
    unsigned long peer_reestablish_mask;
    unsigned long m_field_1c;
};

struct s_network_session_election_state_data
{
    unsigned long start_time;
    unsigned long ping_time;
    long local_index;
    s_network_election_decision current_decision;
    unsigned long responded_mask_a;
    unsigned long responded_mask_b;
    unsigned long peer_connect_time[16];
};

struct s_local_user_player_add
{
    s_player_identifier identifier;
    e_network_join_refuse_reason refuse_reason;
    long m_field_0C;
};

struct c_network_session_security
{
    bool handle_message(long peer_index, s_network_message_security const * message);
    unsigned char m_data[4];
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
    long get_local_session_membership_update_number(void) const;
    long get_peer_channel_index(long peer_index) const;
    bool observing_channel(long channel_index) const;
    long find_peer_index_by_machine_identifier(s_machine_identifier const * machine_identifier) const;
    bool host_boot_machine(long peer_index, e_network_session_boot_reason reason);
    void describe_status(char * buffer, long buffer_length) const;
    long managed_session_index(void) const
    {
        assert_tag_debug_untracked_jul_11_2011(1072, m_managed_session_index != NONE);
        return m_managed_session_index;
    }
    void disband_and_reestablish_as_host(e_disband_and_reestablish_policy policy);
    void set_speculative_host_migration_enabled(bool enabled);
    bool set_mode_based_maximum_player_count(long maximum_player_count);
    bool set_privacy_details(e_network_session_privacy privacy, e_network_session_closed_status closed_status, long a3, long a4);

    char const * get_id_string(void) const;
    char const * get_state_string(void) const;
    char const * get_peer_description(long peer_index) const;
    e_network_session_class session_class(void) const;
    e_network_channel_manager_owner channel_manager_owner(void) const;
    e_network_session_state current_local_state(void) const;
    c_network_session_membership const * get_session_membership(void) const;
    c_network_session_membership const * get_session_membership_unsafe(void) const;
    bool is_host(void) const;
    bool host_established(void) const
    {
        return current_local_state() == _network_session_state_host_established;
    }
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

    bool channel_is_authoritative(c_network_channel * channel) const;
    bool handle_leave_internal(long peer_index);
    void acknowledge_join_request(transport_address const * address, e_network_join_refuse_reason refuse_reason);
    void host_connection_refused(transport_address const * address, e_network_join_refuse_reason refuse_reason);
    bool waiting_for_host_connection(transport_address const * address) const;
    e_network_join_refuse_reason can_accept_player_join_request(
        s_player_identifier const * identifier,
        long peer_index,
        e_output_user_index user_index,
        unsigned __int64 join_nonce,
        bool a5,
        bool a6,
        bool a7,
        bool a8) const;

    bool handle_join_request(transport_address const * address, s_network_message_join_request const * message);
    bool join_abort(transport_address const * address, unsigned __int64 join_nonce, bool a3);
    bool join_abort_in_progress(transport_address const * address) const;
    void join_abort_successful(transport_address const * address);
    void handle_peer_connect(transport_address const * address, s_network_message_peer_connect const * message);
    bool handle_leave_request(transport_address const * address);
    void handle_leave_acknowledgement(transport_address const * address);
    bool handle_parameters_update(s_network_message_parameters_update const * message);
    bool handle_parameters_request(c_network_channel * channel, s_network_message_parameters_request const * message);
    bool handle_security(c_network_channel * channel, s_network_message_security const * message);
    void boot_peer_for_security_failure(long peer_index);
    bool handle_time_synchronize(transport_address const * address, s_network_message_time_synchronize const * message);
    bool handle_session_disband(transport_address const * address, s_network_message_session_disband const * message);
    bool handle_session_boot(transport_address const * address, s_network_message_session_boot const * message);
    bool handle_host_handoff(s_network_message_host_handoff const * message);
    bool handle_peer_handoff(c_network_channel * channel, s_network_message_peer_handoff const * message);
    bool handle_host_transition(s_network_message_host_transition const * message);
    bool handle_host_reestablish(transport_address const * address, s_network_message_host_reestablish const * message);
    bool handle_host_decline(c_network_channel * channel, s_network_message_host_decline const * message);
    bool handle_peer_reestablish(c_network_channel * channel, s_network_message_peer_reestablish const * message);
    bool handle_peer_establish(c_network_channel * channel, s_network_message_peer_establish const * message);
    bool handle_election(
        transport_address const * address,
        s_network_message_election const * message,
        e_network_election_refuse_reason * out_refuse_reason,
        bool * out_accepted,
        s_transport_secure_address * out_host_address);
    bool handle_election_refuse(transport_address const * address, s_network_message_election_refuse const * message);
    bool handle_membership_update(s_network_message_membership_update const * message);
    bool handle_peer_properties(c_network_channel * channel, s_network_message_peer_properties const * message);
    bool handle_delegate_leadership(c_network_channel * channel, s_network_message_delegate_leadership const * message);
    bool handle_boot_machine(c_network_channel * channel, s_network_message_boot_machine const * message);
    bool handle_player_add(c_network_channel * channel, s_network_message_player_add const * message);
    bool handle_player_refuse(c_network_channel * channel, s_network_message_player_refuse const * message);
    bool handle_player_remove(c_network_channel * channel, s_network_message_player_remove const * message);
    bool handle_player_properties(c_network_channel * channel, s_network_message_player_properties const * message);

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
    void handle_boot(e_network_session_boot_reason reason);
    bool boot_peer(long peer_index, e_network_session_boot_reason reason);
    void time_set(long time_offset_msec);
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
    unsigned char m_pad_05838[0x05840 - 0x05838];
    c_network_session_membership m_committed_membership;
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
    unsigned char m_pad_67B70[4];
    unsigned long m_time_synchronized_timestamp;
    unsigned char m_pad_67B78[0x67B88 - 0x67B78];
    long m_managed_session_index;
    long m_disconnection_reason;
    unsigned char m_pad_67B90[0x67BA0 - 0x67B90];
    unsigned long m_host_migration_timestamp;
    unsigned char m_pad_67BA4[0x67BD8 - 0x67BA4];
    s_local_user_player_add m_local_user_player_add[4];
    c_network_session_security m_session_security;
};

#pragma pop_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")

#endif // __NETWORK_SESSION_H__
