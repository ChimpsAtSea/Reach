#pragma once
#ifndef __NETWORK_MESSAGES_SIMULATION_SYNCHRONOUS_H__
#define __NETWORK_MESSAGES_SIMULATION_SYNCHRONOUS_H__

/* ---------- headers */

#include "omaha\game\player_control.h"
#include "omaha\game\players.h"
#include "omaha\memory\static_arrays.h"

/* ---------- constants */

enum e_network_synchronous_playback_control
{
    k_network_synchronous_playback_control_count
};

enum e_network_message_synchronous_join_catchup_type
{
    _network_message_synchronous_join_catchup_type_none = 0,
    k_network_message_synchronous_join_catchup_type_count = 6
};

/* ---------- definitions */

struct s_network_message_player_acknowledge
{
    c_flags_no_init<long, unsigned long, 16> m_unknown_00;
    c_flags_no_init<long, unsigned long, 16> m_unknown_04;
    s_player_identifier m_identifier;
    unsigned char m_data_10[136 - 16];
};

struct s_network_message_synchronous_update
{
    unsigned char simulation_update_data[32072];
    unsigned char metadata_data[16];
};

struct s_network_message_synchronous_playback_control
{
    e_network_synchronous_playback_control type;
    long identifier;
    unsigned long update_number;
};

struct s_network_message_synchronous_actions
{
    long m_unknown_00;
    long m_unknown_04;
    unsigned long m_unknown_08;
    s_static_array<s_player_action, 4> actions;
};

struct s_network_message_synchronous_acknowledge
{
    long m_unknown_00;
};

struct s_network_message_synchronous_join_catchup
{
    bool m_unknown_00;
    c_enum_no_init<e_network_message_synchronous_join_catchup_type, unsigned char, 0, 6, s_default_enum_string_resolver> m_type;
    unsigned char m_pad_02[0x14 - 0x02];
    void * m_buffer;
};

struct s_network_message_update_queue_element
{
    long m_unknown_00;
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __NETWORK_MESSAGES_SIMULATION_SYNCHRONOUS_H__
