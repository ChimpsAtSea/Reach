#pragma once
#ifndef __PLAYERS_H__
#define __PLAYERS_H__

/* ---------- headers */

#include "foundation\baselib\datatypes\data_array.h"
#include "omaha\game\player_configuration.h"
#include "omaha\input\controllers.h"
#include "omaha\math\real_math.h"
#include "omaha\memory\static_arrays.h"

/* ---------- constants */

enum
{
    k_maximum_machines = 16,
    k_network_maximum_machines_per_session = 16,
    k_network_maximum_players_per_session = 16,
};

enum e_output_user_index
{
    k_output_user_none = -1,
    _output_user_0 = 0,
    k_number_of_output_users = 4
};

enum e_player_flags
{
    _player_active_in_game_bit = 0,
    _player_left_game_bit = 1,
    _player_flag_3 = 3,
    k_player_flag_count = 20
};

/* ---------- definitions */

struct game_player_options;
struct s_player_configuration;

struct s_player_identifier
{
    unsigned char data[8];
};

struct s_machine_identifier
{
    unsigned char data[6];
};

struct player_datum
{
    long m_identifier;
    c_flags_no_init<e_player_flags, unsigned long, k_player_flag_count> flags;
    s_player_identifier player_identifier;
    long left_game_time;
    s_machine_identifier machine_identifier;
    short machine_index;
    e_input_user_index machine_input_user_index;
    e_controller_index machine_controller_index;
    unsigned char pad_24[0x04];
    long unit_index;
    unsigned char pad_2C[0x198 - 0x2C];
    s_player_configuration configuration;
    unsigned char pad_280[0x28C - 0x280];
    long m_unknown_28C;
    unsigned char pad_290[0x2A0 - 0x290];
    long m_unknown_2A0;
    unsigned char pad_2A4[0x2A8 - 0x2A4];
    bool m_unknown_2A8;
    unsigned char pad_2A9[0x4D4 - 0x2A9];
    real_point3d desired_respawn_position;
    vector3d desired_respawn_facing;
    unsigned char pad_4EC[0x4F4 - 0x4EC];
    long respawn_target_player_index;
    bool has_desired_respawn_transform;
};

class c_player_in_game_iterator
{
public:
    void begin(void);
    bool next(void);
    player_datum * get_datum(void);

private:
    c_data_iterator<player_datum> m_iterator;
};

/* ---------- prototypes */

extern long player_index_from_absolute_player_index(long absolute_player_index);
extern bool player_identifier_compare(s_player_identifier const * a, s_player_identifier const * b);
extern bool game_engine_boot_player_safe(long booting_player_index, long booted_player_index);
extern void game_engine_player_activated(long player_index);
extern char const * player_identifier_get_string(s_player_identifier const * player_identifier);
extern long player_new(long absolute_player_index, game_player_options const * options, bool joined_in_progress);
extern void player_rejoined_game(long player_index, game_player_options const * options, bool joined_in_progress);
extern void player_left_game(long player_index);
extern void player_delete(long player_index);
extern void player_swap(long player1_index, long player2_index);
extern void player_set_configuration(long player_index, s_player_configuration const * configuration);
extern void players_get_machines(unsigned long * out_machine_valid_mask, s_machine_identifier * out_machine_identifiers);
extern bool players_get_local_machine(s_machine_identifier * out_machine_identifier);
extern void players_set_local_machine(s_machine_identifier const * machine_identifier);
extern void players_set_machines(unsigned long machine_valid_mask, s_machine_identifier const * machine_identifiers);

/* ---------- globals */

extern __declspec(thread) s_data_array * player_data;

/* ---------- public code */

#endif // __PLAYERS_H__
