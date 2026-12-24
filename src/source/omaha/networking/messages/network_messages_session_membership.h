#pragma once
#ifndef __NETWORK_MESSAGES_SESSION_MEMBERSHIP_H__
#define __NETWORK_MESSAGES_SESSION_MEMBERSHIP_H__

/* ---------- headers */

#include "omaha\game\player_configuration.h"
#include "omaha\game\players.h"
#include "omaha\input\controllers.h"
#include "omaha\memory\static_arrays.h"
#include "omaha\networking\session\network_session.h"
#include "omaha\networking\session\network_session_state.h"
#include "omaha\networking\transport\transport_security.h"

/* ---------- constants */

/* ---------- definitions */

struct s_network_message_membership_update_peer_properties
{
    unsigned char m_data[0x160];
};

struct s_network_message_membership_update
{
    s_transport_secure_identifier session_id;
    long update_number;
    unsigned char m_data_0C[11600 - 12];
};

struct s_network_message_peer_properties
{
    s_transport_secure_identifier session_id;
    s_transport_secure_address secure_address;
    unsigned char m_pad_2C[4];
    s_network_message_membership_update_peer_properties properties;
    bool has_peer_info;
    unsigned long peer_info_flags;
};

struct s_network_message_delegate_leadership
{
    s_transport_secure_identifier session_id;
    s_transport_secure_address desired_leader_address;
};

struct s_network_message_boot_machine
{
    s_transport_secure_identifier session_id;
    e_network_session_boot_reason reason;
    s_transport_secure_address peer_address;
};

struct s_network_message_player_add
{
    s_transport_secure_identifier session_id;
    e_output_user_index output_user_index;
    s_player_identifier player_identifier;
    long controller_index_unused;
    e_controller_index controller_index;
    unsigned char m_pad_1C[4];
    s_player_configuration_from_client configuration;
    s_player_voice_settings voice_settings;
};

struct s_network_message_player_refuse
{
    s_transport_secure_identifier session_id;
    s_player_identifier player_identifier;
    e_output_user_index output_user_index;
    e_network_join_refuse_reason refuse_reason;
};

struct s_network_message_player_remove
{
    s_transport_secure_identifier session_id;
    e_output_user_index output_user_index;
};

struct s_network_message_player_properties
{
    s_transport_secure_identifier session_id;
    e_output_user_index output_user_index;
    long player_update_number;
    e_controller_index controller_index;
    c_flags<e_player_configuration_from_client_update_bit, unsigned long, k_player_configuration_from_client_update_bit_count> update_flags;
    s_player_configuration_from_client configuration;
    unsigned long voice_flags;
    bool has_voice_settings;
    unsigned char m_pad_D5[3];
    s_player_voice_settings voice_settings;
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __NETWORK_MESSAGES_SESSION_MEMBERSHIP_H__
