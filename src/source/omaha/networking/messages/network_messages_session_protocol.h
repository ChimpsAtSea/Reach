#pragma once
#ifndef __NETWORK_MESSAGES_SESSION_PROTOCOL_H__
#define __NETWORK_MESSAGES_SESSION_PROTOCOL_H__

/* ---------- headers */

#include "omaha\networking\session\network_session.h"
#include "omaha\networking\session\network_session_state.h"
#include "omaha\networking\transport\transport_security.h"

/* ---------- constants */

/* ---------- definitions */

struct s_network_message_join_request
{
    unsigned short protocol_version;
    unsigned char m_pad_02[2];
    long executable_version_min;
    long executable_version_max;
    long executable_type;
    s_transport_secure_identifier session_id;
    s_network_session_join_request join_request;
};

struct s_network_message_peer_connect
{
    unsigned short protocol_version;
    unsigned char m_pad_02[2];
    s_transport_secure_identifier session_id;
    unsigned char m_pad_0C[4];
    unsigned __int64 join_nonce;
};

struct s_network_message_join_abort
{
    s_transport_secure_identifier session_id;
    unsigned __int64 join_nonce;
    bool m_unknown_10;
    unsigned char m_pad_11[7];
};

struct s_network_message_join_refuse
{
    s_transport_secure_identifier session_id;
    long reason;
};

struct s_network_message_leave_session
{
    s_transport_secure_identifier session_id;
};

struct s_network_message_leave_acknowledge
{
    s_transport_secure_identifier session_id;
};

struct s_network_message_session_disband
{
    s_transport_secure_identifier session_id;
};

struct s_network_message_session_boot
{
    s_transport_secure_identifier session_id;
    e_network_session_boot_reason reason;
};

struct s_network_message_host_handoff
{
    s_transport_secure_identifier session_id;
    s_transport_secure_address m_unknown_08;
    short m_unknown_2C;
};

struct s_network_message_peer_handoff
{
    s_transport_secure_identifier session_id;
    s_transport_secure_address m_unknown_08;
    short m_unknown_2C;
};

struct s_network_message_host_transition
{
    s_transport_secure_identifier session_id;
    s_network_session_parameter_speculative_migration speculative_migration;
};

struct s_network_message_host_reestablish
{
    s_transport_secure_identifier session_id;
    s_transport_session_description description;
    e_transport_platform platform;
};

struct s_network_message_host_decline
{
    s_transport_secure_identifier session_id;
    bool peer_exists;
    bool session_exists;
    bool has_host;
    bool m_unknown_0B;
    s_transport_secure_address host_address;
};

struct s_network_message_peer_reestablish
{
    s_transport_secure_identifier session_id;
};

struct s_network_message_peer_establish
{
    s_transport_secure_identifier session_id;
};

struct s_network_message_election
{
    s_transport_secure_identifier session_id;
    s_network_election_decision decision;
};

struct s_network_message_election_refuse
{
    s_transport_secure_identifier session_id;
    e_network_election_refuse_reason reason;
    bool has_alternate;
    s_transport_secure_address alternate;
};

struct s_network_message_time_synchronize
{
    s_transport_secure_identifier session_id;
    unsigned long client_timestamp[2];
    unsigned long authority_timestamp[2];
    long m_unknown_18;
};

/* ---------- prototypes */

extern char const * network_message_join_refuse_get_reason_string(long reason);
extern char const * network_message_election_refuse_get_reason_string(long reason);

/* ---------- globals */

/* ---------- public code */

#endif // __NETWORK_MESSAGES_SESSION_PROTOCOL_H__
