#pragma once
#ifndef __NETWORK_MESSAGE_GATEWAY_H__
#define __NETWORK_MESSAGE_GATEWAY_H__

/* ---------- headers */

#include "omaha\networking\transport\transport_address.h"

/* ---------- constants */

enum e_network_message_type
{
    _network_message_type_join_refuse = 11,
    _network_message_type_host_disband = 14,
    _network_message_type_host_handoff = 16,
    _network_message_type_peer_handoff = 17,
    _network_message_type_peer_establish = 18,
    _network_message_type_host_establish = 19,
    _network_message_type_host_reestablish = 20,
    _network_message_type_peer_reestablish = 21,
    _network_message_type_boot_machine = 22,
    _network_message_type_host_election = 23,
    _network_message_type_time_synchronize = 25,
    _network_message_type_player_refuse = 31,
    k_network_message_type_count
};

/* ---------- definitions */

class c_network_message_gateway
{
public:
    bool send_message_directed(transport_address const * outgoing_address, e_network_message_type message_type, long data_length, void const * data);
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __NETWORK_MESSAGE_GATEWAY_H__
