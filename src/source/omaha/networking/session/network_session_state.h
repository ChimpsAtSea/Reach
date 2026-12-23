#pragma once
#ifndef __NETWORK_SESSION_STATE_H__
#define __NETWORK_SESSION_STATE_H__

/* ---------- headers */

#include "omaha\networking\network_configuration.h"
#include "omaha\networking\transport\transport_security.h"

/* ---------- constants */

enum e_network_session_state
{
    _network_session_state_none = 0,
    _network_session_state_peer_creating = 1,
    _network_session_state_peer_joining = 2,
    _network_session_state_peer_join_abort = 3,
    _network_session_state_peer_established = 4,
    _network_session_state_peer_leaving = 5,
    _network_session_state_host_established = 6,
    _network_session_state_host_disband = 7,
    _network_session_state_host_handoff = 8,
    _network_session_state_host_reestablish = 9,
    _network_session_state_election = 10,
    k_network_session_state_count
};

enum e_network_session_find_host_flags
{
    _network_session_find_host_leaving_bit = 1,
    k_network_session_find_host_flag_count = 2
};

enum e_network_session_find_host_log_level
{
    _network_session_find_host_log_normal = 2,
};

enum e_peer_reestablish_state
{
    _peer_reestablish_state_none = 0,
};

enum e_network_join_refuse_reason
{
    _network_join_refuse_reason_none = 0,
    _network_join_refuse_reason_4 = 4,
    _network_join_refuse_reason_9 = 9,
    _network_join_refuse_reason_10 = 10,
    _network_join_refuse_reason_11 = 11,
    _network_join_refuse_reason_17 = 17,
    _network_join_refuse_reason_25 = 25,
    _network_join_refuse_reason_26 = 26,
    _network_join_refuse_reason_27 = 27,
    k_network_join_refuse_reason_count
};

enum e_network_election_refuse_reason
{
    _network_election_refuse_reason_none = 0,
    _network_election_refuse_reason_1 = 1,
    _network_election_refuse_reason_2 = 2,
    _network_election_refuse_reason_3 = 3,
    _network_election_refuse_reason_4 = 4,
    _network_election_refuse_reason_5 = 5,
    _network_election_refuse_reason_6 = 6,
    _network_election_refuse_reason_8 = 8,
    _network_election_refuse_reason_9 = 9,
    _network_election_refuse_reason_10 = 10,
    k_network_election_refuse_reason_count
};

/* ---------- definitions */

struct s_network_session_find_host_results
{
    s_network_session_find_host_results(void);
    long get_best_host_peer_index(void);
    unsigned char m_data[0xE4];
};

struct s_network_election_decision
{
    s_transport_secure_address host_address;
    long current_peer_count;
    s_transport_secure_address current_peers[16];
    unsigned long disconnected_peers;
    unsigned long peer_masks[16];
};

extern void dump_election_decision(s_network_election_decision const * decision, unsigned long mask_a, unsigned long mask_b);

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __NETWORK_SESSION_STATE_H__
