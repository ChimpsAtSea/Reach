#pragma once
#ifndef __NETWORK_SESSION_STATE_H__
#define __NETWORK_SESSION_STATE_H__

/* ---------- headers */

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

enum e_host_selection_mode
{
    k_host_selection_mode_count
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

/* ---------- definitions */

struct s_network_session_find_host_results
{
    s_network_session_find_host_results(void);
    long get_best_host_peer_index(void);
    unsigned char m_data[0xE4];
};

struct s_network_election_decision
{
    unsigned char m_data[0x28];
};

extern void dump_election_decision(s_network_election_decision const * decision, unsigned long mask_a, unsigned long mask_b);

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __NETWORK_SESSION_STATE_H__
