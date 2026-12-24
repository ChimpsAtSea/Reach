#pragma once
#ifndef __NETWORK_MESSAGE_GATEWAY_H__
#define __NETWORK_MESSAGE_GATEWAY_H__

/* ---------- headers */

#include "omaha\networking\transport\transport_address.h"

/* ---------- constants */

enum e_network_message_type
{
    _network_message_type_ping = 0,
    _network_message_type_pong = 1,
    _network_message_type_broadcast_search = 2,
    _network_message_type_broadcast_reply = 3,
    _network_message_type_connect_request = 4,
    _network_message_type_connect_refuse = 5,
    _network_message_type_connect_establish = 6,
    _network_message_connect_establish = 6,
    _network_message_type_connect_closed = 7,
    _network_message_type_join_request = 8,
    _network_message_type_peer_connect = 9,
    _network_message_type_join_abort = 10,
    _network_message_type_join_refuse = 11,
    _network_message_type_leave_session = 12,
    _network_message_type_leave_acknowledge = 13,
    _network_message_type_session_disband = 14,
    _network_message_type_host_disband = 14,
    _network_message_type_session_boot = 15,
    _network_message_type_host_handoff = 16,
    _network_message_type_peer_handoff = 17,
    _network_message_type_host_transition = 18,
    _network_message_type_host_reestablish = 19,
    _network_message_type_host_establish = 19,
    _network_message_type_host_decline = 20,
    _network_message_type_peer_reestablish = 21,
    _network_message_type_peer_establish = 22,
    _network_message_type_election = 23,
    _network_message_type_host_election = 23,
    _network_message_type_election_refuse = 24,
    _network_message_type_time_synchronize = 25,
    _network_message_type_membership_update = 26,
    _network_message_type_peer_properties = 27,
    _network_message_type_delegate_leadership = 28,
    _network_message_type_boot_machine = 29,
    _network_message_type_player_add = 30,
    _network_message_type_player_refuse = 31,
    _network_message_type_player_remove = 32,
    _network_message_type_player_properties = 33,
    _network_message_type_parameters_update = 34,
    _network_message_type_parameters_request = 35,
    _network_message_type_security = 36,
    _network_message_type_view_establishment = 37,
    _network_message_type_player_acknowledge = 38,
    _network_message_type_synchronous_update = 39,
    _network_message_type_synchronous_playback_control = 40,
    _network_message_type_synchronous_actions = 41,
    _network_message_type_synchronous_acknowledge = 42,
    _network_message_type_synchronous_join_catchup = 43,
    _network_message_type_distributed_game_results = 44,
    _network_message_type_update_queue_element = 45,
    _network_message_type_client_wiped_game_engine_state = 46,
    _network_message_type_test = 47,
    _network_message_type_test_force_host_machine_name = 48,
    k_network_message_type_count = 49
};

/* ---------- definitions */

class c_network_message_handler;

class c_network_message_gateway
{
public:
    void attach_handler(c_network_message_handler * handler);
    bool send_message_broadcast(e_network_message_type message_type, long data_length, void const * data);
    bool send_message_directed(transport_address const * outgoing_address, e_network_message_type message_type, long data_length, void const * data);
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __NETWORK_MESSAGE_GATEWAY_H__
