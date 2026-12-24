#pragma once
#ifndef __NETWORK_MESSAGE_HANDLER_H__
#define __NETWORK_MESSAGE_HANDLER_H__

/* ---------- headers */

#include "omaha\networking\messages\network_message_gateway.h"

/* ---------- constants */

/* ---------- definitions */

struct transport_address;
class c_network_link;
class c_network_message_type_collection;
class c_network_channel_manager;
class c_network_session_manager;
class c_network_channel;

struct s_network_message_ping;
struct s_network_message_pong;
struct s_network_message_broadcast_search;
struct s_network_message_broadcast_reply;
struct s_network_message_join_request;
struct s_network_message_peer_connect;
struct s_network_message_join_abort;
struct s_network_message_join_refuse;
struct s_network_message_leave_session;
struct s_network_message_leave_acknowledge;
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
struct s_network_message_time_synchronize;
struct s_network_message_membership_update;
struct s_network_message_peer_properties;
struct s_network_message_delegate_leadership;
struct s_network_message_boot_machine;
struct s_network_message_player_add;
struct s_network_message_player_refuse;
struct s_network_message_player_remove;
struct s_network_message_player_properties;
struct s_network_message_parameters_update;
struct s_network_message_parameters_request;
struct s_network_message_security;
struct s_network_message_view_establishment;
struct s_network_message_player_acknowledge;
struct s_network_message_synchronous_update;
struct s_network_message_synchronous_playback_control;
struct s_network_message_synchronous_actions;
struct s_network_message_synchronous_acknowledge;
struct s_network_message_synchronous_join_catchup;
struct s_network_message_distributed_game_results;
struct s_network_message_update_queue_element;
struct s_network_message_connect_request;
struct s_network_message_connect_refuse;
struct s_network_message_connect_establish;
struct s_network_message_connect_closed;
struct s_network_message_test;
struct s_network_message_test_force_host_machine_name;

class c_network_message_handler
{
public:
    bool initialize_handler(
        c_network_link * link,
        c_network_message_type_collection const * message_types,
        c_network_message_gateway * message_gateway);
    void register_session_manager(c_network_session_manager * session_manager);
    void register_channel_manager(c_network_channel_manager * channel_manager);
    void destroy_handler(void);
    void handle_out_of_band_message(
        transport_address const * incoming_address,
        unsigned long incoming_flags,
        e_network_message_type message_type,
        long message_storage_size,
        void const * message_storage);
    void handle_channel_message(
        c_network_channel * channel,
        unsigned long incoming_flags,
        e_network_message_type message_type,
        long message_storage_size,
        void const * message_storage);

private:
    void handle_ping(transport_address const * incoming_address, unsigned long incoming_flags, s_network_message_ping const * message);
    static void handle_pong(transport_address const * incoming_address, unsigned long incoming_flags, s_network_message_pong const * message);
    void handle_broadcast_search(transport_address const * incoming_address, unsigned long incoming_flags, s_network_message_broadcast_search const * message);
    static void handle_broadcast_reply(transport_address const * incoming_address, unsigned long incoming_flags, s_network_message_broadcast_reply const * message);
    void handle_join_request(transport_address const * incoming_address, unsigned long incoming_flags, s_network_message_join_request const * message);
    void handle_peer_connect(transport_address const * incoming_address, unsigned long incoming_flags, s_network_message_peer_connect const * message);
    void handle_join_abort(transport_address const * incoming_address, unsigned long incoming_flags, s_network_message_join_abort const * message);
    void handle_join_refuse(transport_address const * incoming_address, unsigned long incoming_flags, s_network_message_join_refuse const * message);
    void handle_leave_session(transport_address const * incoming_address, unsigned long incoming_flags, s_network_message_leave_session const * message);
    void handle_leave_acknowledge(transport_address const * incoming_address, unsigned long incoming_flags, s_network_message_leave_acknowledge const * message);
    void handle_session_disband(transport_address const * incoming_address, unsigned long incoming_flags, s_network_message_session_disband const * message);
    void handle_session_boot(transport_address const * incoming_address, unsigned long incoming_flags, s_network_message_session_boot const * message);
    void handle_host_handoff(c_network_channel * channel, unsigned long incoming_flags, s_network_message_host_handoff const * message);
    void handle_peer_handoff(c_network_channel * channel, unsigned long incoming_flags, s_network_message_peer_handoff const * message);
    void handle_host_transition(c_network_channel * channel, unsigned long incoming_flags, s_network_message_host_transition const * message);
    void handle_host_reestablish(transport_address const * incoming_address, unsigned long incoming_flags, s_network_message_host_reestablish const * message);
    void handle_host_decline(c_network_channel * channel, unsigned long incoming_flags, s_network_message_host_decline const * message);
    void handle_peer_reestablish(c_network_channel * channel, unsigned long incoming_flags, s_network_message_peer_reestablish const * message);
    void handle_peer_establish(c_network_channel * channel, unsigned long incoming_flags, s_network_message_peer_establish const * message);
    void handle_election(transport_address const * incoming_address, unsigned long incoming_flags, s_network_message_election const * message);
    void handle_election_refuse(transport_address const * incoming_address, unsigned long incoming_flags, s_network_message_election_refuse const * message);
    void handle_time_synchronize(transport_address const * incoming_address, unsigned long incoming_flags, s_network_message_time_synchronize const * message);
    void handle_membership_update(c_network_channel * channel, unsigned long incoming_flags, s_network_message_membership_update const * message);
    void handle_peer_properties(c_network_channel * channel, unsigned long incoming_flags, s_network_message_peer_properties const * message);
    void handle_delegate_leadership(c_network_channel * channel, unsigned long incoming_flags, s_network_message_delegate_leadership const * message);
    void handle_boot_machine(c_network_channel * channel, unsigned long incoming_flags, s_network_message_boot_machine const * message);
    void handle_player_add(c_network_channel * channel, unsigned long incoming_flags, s_network_message_player_add const * message);
    void handle_player_refuse(c_network_channel * channel, unsigned long incoming_flags, s_network_message_player_refuse const * message);
    void handle_player_remove(c_network_channel * channel, unsigned long incoming_flags, s_network_message_player_remove const * message);
    void handle_player_properties(c_network_channel * channel, unsigned long incoming_flags, s_network_message_player_properties const * message);
    void handle_parameters_update(c_network_channel * channel, unsigned long incoming_flags, s_network_message_parameters_update const * message);
    void handle_parameters_request(c_network_channel * channel, unsigned long incoming_flags, s_network_message_parameters_request const * message);
    void handle_security(c_network_channel * channel, unsigned long incoming_flags, s_network_message_security const * message);
    static void handle_view_establishment(c_network_channel * channel, unsigned long incoming_flags, s_network_message_view_establishment const * message);
    static void handle_player_acknowledge(c_network_channel * channel, unsigned long incoming_flags, s_network_message_player_acknowledge const * message);
    static void handle_synchronous_update(c_network_channel * channel, unsigned long incoming_flags, s_network_message_synchronous_update const * message);
    static void handle_synchronous_playback_control(c_network_channel * channel, unsigned long incoming_flags, s_network_message_synchronous_playback_control const * message);
    static void handle_synchronous_actions(c_network_channel * channel, unsigned long incoming_flags, s_network_message_synchronous_actions const * message);
    static void handle_synchronous_acknowledge(c_network_channel * channel, unsigned long incoming_flags, s_network_message_synchronous_acknowledge const * message);
    static void handle_synchronous_join_catchup(c_network_channel * channel, unsigned long incoming_flags, s_network_message_synchronous_join_catchup const * message);
    static void handle_distributed_game_results(c_network_channel * channel, unsigned long incoming_flags, s_network_message_distributed_game_results const * message);
    static void handle_update_queue_element(c_network_channel * channel, unsigned long incoming_flags, s_network_message_update_queue_element const * message, long payload_size, void const * payload);
    static void handle_client_wiped_game_engine_state(c_network_channel * channel, unsigned long incoming_flags);
    void handle_connect_request(transport_address const * incoming_address, unsigned long incoming_flags, s_network_message_connect_request const * message);
    static void handle_connect_refuse(c_network_channel * channel, unsigned long incoming_flags, s_network_message_connect_refuse const * message);
    static void handle_connect_establish(c_network_channel * channel, unsigned long incoming_flags, s_network_message_connect_establish const * message);
    static void handle_connect_closed(c_network_channel * channel, unsigned long incoming_flags, s_network_message_connect_closed const * message);
    static void handle_test(c_network_channel * channel, unsigned long incoming_flags, s_network_message_test const * message);
    static void handle_test_force_host_machine_name(c_network_channel * channel, unsigned long incoming_flags, s_network_message_test_force_host_machine_name const * message);

    bool m_initialized;
    c_network_link * m_link;
    c_network_message_type_collection const * m_message_types;
    c_network_message_gateway * m_message_gateway;
    c_network_channel_manager * m_channel_manager;
    c_network_session_manager * m_session_manager;
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __NETWORK_MESSAGE_HANDLER_H__
