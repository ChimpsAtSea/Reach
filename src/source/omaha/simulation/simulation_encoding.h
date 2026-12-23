#ifndef __SIMULATION_ENCODING_H__
#define __SIMULATION_ENCODING_H__
#pragma once

/* ---------- headers */

#include "omaha\game\player_configuration.h"
#include "omaha\game\players.h"
#include "omaha\input\controllers.h"

/* ---------- constants */

enum e_simulation_player_update_type
{
    _simulation_player_update_type_left_game = 0,
    _simulation_player_update_type_swap = 1,
    _simulation_player_update_type_remove = 2,
    _simulation_player_update_type_added = 3,
    _simulation_player_update_type_configuration = 4,
    k_simulation_player_update_type_count = 5
};

/* ---------- definitions */

class c_bitstream;

struct simulation_machine_update
{
    c_flags_no_init<long, unsigned long, 16> machine_valid_mask;
    s_machine_identifier machine_identifiers[16];
};

struct simulation_player_update
{
    simulation_player_update(void);

    long player_index;
    s_player_identifier player_identifier;
    e_simulation_player_update_type update_type;
    s_machine_identifier machine_identifier;
    unsigned char m_pad_16[2];
    e_input_user_index machine_input_user_index;
    e_controller_index machine_controller_index;
    bool player_left_game;
    bool joined_in_progress;
    unsigned char m_pad_22[6];
    s_player_configuration configuration;
    long swap_player_index;
    s_player_identifier swap_player_identifier;
    unsigned char m_pad_11C[4];
};

/* ---------- prototypes */

extern void simulation_player_update_encode(c_bitstream * bitstream, simulation_player_update const * update);
extern bool simulation_player_update_decode(c_bitstream * bitstream, simulation_player_update * update);

/* ---------- globals */

/* ---------- public code */

#endif // __SIMULATION_ENCODING_H__
