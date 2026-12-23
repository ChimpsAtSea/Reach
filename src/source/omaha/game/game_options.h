#pragma once
#ifndef __GAME_OPTIONS_H__
#define __GAME_OPTIONS_H__

/* ---------- headers */

#include "foundation\baselib\datatypes\static_array.h"
#include "omaha\game\game_engine_variant.h"
#include "omaha\game\player_configuration.h"
#include "omaha\game\players.h"
#include "omaha\input\controllers.h"
#include "omaha\memory\static_arrays.h"
#include "omaha\memory\wrapped_arrays.h"
#include "omaha\networking\logic\storage\game\network_storage_matchmaking_file_definitions.h"
#include "omaha\scenario\scenario_map_variant.h"

/* ---------- constants */

enum e_game_mode
{
    _game_mode_none = 0,
    _game_mode_campaign = 1,
    _game_mode_multiplayer = 2,
    _game_mode_mainmenu = 3,
    _game_mode_shared = 4,
    k_game_mode_count = 5
};

enum e_gui_game_mode
{
    k_gui_game_mode_none = -1,
    _gui_game_mode_campaign = 0,
    _gui_game_mode_matchmaking = 1,
    _gui_game_mode_multiplayer = 2,
    _gui_game_mode_forge = 3,
    _gui_game_mode_theater = 4,
    _gui_game_mode_firefight = 5,
    _gui_game_mode_custom_game_6 = 6,
    k_gui_game_mode_count = 7
};

enum e_language
{
    k_language_count = 12
};

enum e_campaign_id
{
    k_campaign_id_none = -1
};

enum e_map_id
{
    k_map_id_none = -1
};

enum e_campaign_difficulty_level
{
    k_campaign_difficulty_levels_count = 4
};

enum e_campaign_metagame_scoring
{
    k_metagame_scoring_count = 3
};

enum e_game_skulls
{
    k_game_skulls_count = 17
};

enum e_game_engine_team_options_model_override_type
{
    k_game_engine_team_options_model_override_type_count = 5
};

enum e_game_matchmaking_options_flags
{
    _game_matchmaking_options_flag_0 = 0,
    _game_matchmaking_options_flag_1 = 1,
    _game_matchmaking_options_flag_2 = 2,
    _game_matchmaking_options_flag_3 = 3,
    _game_matchmaking_options_flag_4 = 4,
    _game_matchmaking_options_flag_5 = 5,
    k_game_matchmaking_options_flags_count = 6
};

enum e_network_game_simulation_protocol
{
    k_network_game_simulation_protocol_count = 3
};

enum
{
    k_max_campaign_insertion_points = 12,
    k_maximum_players = 16
};

/* ---------- definitions */

struct s_matchmaking_game_configuration_data
{
    long values[5];
};

struct s_game_matchmaking_team_options
{
    e_game_engine_team_options_model_override_type model_override_type;
};

struct s_game_matchmaking_options
{
    s_game_matchmaking_options(void);

    c_flags_no_init<e_game_matchmaking_options_flags, unsigned char, k_game_matchmaking_options_flags_count> flags;
    unsigned short hopper_identifier;
    unsigned char hopper_type;
    wchar_t hopper_name[32];
    unsigned char m_pad_46[2];
    long field_48;
    float field_4C;
    float field_50;
    c_flags_no_init<long, unsigned char, 1> field_54;
    unsigned char m_pad_55[3];
    c_flags_no_init<long, long, 1> field_58;
    long field_5C;
    long field_60;
    c_flags_no_init<e_multiplayer_team, unsigned long, 16> team_flags;
    s_static_array<s_game_matchmaking_team_options, k_multiplayer_team_count> teams;
    e_game_engine_team_options_model_override_type model_override_type;
    long season_id;
    s_matchmaking_game_configuration_data game_configuration;
};

struct game_machine_options
{
    unsigned char m_pad_00[0x64];
    bool valid;
    unsigned char identifier[6];
    unsigned char m_pad_6B;
};

struct game_player_options
{
    game_player_options(void);

    bool valid;
    bool player_left_game;
    unsigned char m_pad_02[2];
    long player_left_game_time;
    c_enum<e_input_user_index, char, _input_user_0, k_number_of_input_users> input_user_index;
    unsigned char m_pad_09[3];
    e_controller_index controller_index;
    s_machine_identifier machine_identifier;
    s_player_identifier identifier;
    unsigned char m_pad_1E[2];
    s_player_configuration configuration;
};

struct s_game_options
{
    s_game_options(void);

    e_game_mode game_mode;
    long simulation_protocol;
    long game_network_type;
    long m_pad_0C;
    unsigned __int64 game_instance;
    long random_seed;
    e_language language;
    c_enum<e_gui_game_mode, char, -1, 7> gui_game_mode;
    long determinism_version;
    c_game_variant game_variant;
    e_campaign_id campaign_id;
    e_map_id map_id;
    char scenario_path[260];
    char campaign_insertion_zone_set_name[128];
    unsigned char m_pad_F9B8[4];
    long field_F9BC;
    bool record_saved_film;
    unsigned char m_pad_F9C1[3];
    long film_playback_field_21C;
    long film_playback_field_218;
    e_campaign_difficulty_level campaign_difficulty;
    short campaign_insertion_point;
    unsigned char m_pad_F9D2[2];
    e_campaign_metagame_scoring metagame_scoring;
    bool metagame_enabled;
    unsigned char m_pad_F9D9[3];
    c_flags<e_game_skulls, unsigned long, k_game_skulls_count> active_skulls;
    unsigned char campaign_progression[112];
    bool matchmaking_enabled;
    unsigned char m_pad_FA51[3];
    s_game_matchmaking_options matchmaking_options;
    c_opaque_data<c_map_variant, 55728, 4> map_variant;
    union
    {
        game_machine_options machine_options;
        struct
        {
            unsigned long machine_valid_mask;
            s_machine_identifier machine_identifiers[16];
            bool local_machine_exists;
            s_machine_identifier local_machine_identifier;
            unsigned char pad_6B;
        } machines;
    };
    unsigned char m_pad_1D514[4];
    s_static_array<game_player_options, k_maximum_players> players;
};

/* ---------- prototypes */

extern c_flags_no_init<e_multiplayer_team, unsigned long, 16> const & matchmaking_valid_teams_mask(void); // placeholder if needed
extern e_multiplayer_team operator++(e_multiplayer_team & value, int);
extern void game_options_new(s_game_options * options);
extern bool game_options_verify(s_game_options const * options, char * error_string, long error_string_length);
extern s_game_options const * game_options_get(void);
extern void game_options_validate(s_game_options * options);
extern bool game_options_valid(void);
extern s_game_options const * game_options_get(void);

#endif // __GAME_OPTIONS_H__
