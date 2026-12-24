#pragma once
#ifndef __NETWORK_SESSION_PARAMETERS_H__
#define __NETWORK_SESSION_PARAMETERS_H__

/* ---------- headers */

#include "omaha\game\game_options.h"
#include "omaha\memory\static_arrays.h"
#include "omaha\networking\logic\storage\game\network_storage_matchmaking_file_definitions.h"
#include "omaha\networking\session\network_session_parameters_base.h"
#include "omaha\networking\session\network_session_parameter_types.h"

/* ---------- constants */

enum e_life_cycle_state;

enum e_session_game_start_error
{
    _session_game_start_error_none = 0,
    _session_game_start_error_19 = 19,
    _session_game_start_error_20 = 20,
    k_session_game_start_error_count = 73
};

enum e_session_game_start_status
{
    _session_game_start_status_7 = 7,
    k_session_game_start_status_count = 9
};

enum e_network_session_map_status
{
    _network_session_map_status_0 = 0,
    _network_session_map_status_1 = 1,
    _network_session_map_status_2 = 2,
    _network_session_map_status_3 = 3,
    _network_session_map_status_4 = 4,
    k_network_session_map_status_count = 5
};

enum e_network_session_matchmaking_hopper_flags
{
    k_network_session_matchmaking_hopper_flags_count = 9
};

enum e_matchmaking_game_configuration_flags
{
    k_matchmaking_game_configuration_flags_count = 1
};

/* ---------- definitions */

struct s_network_session_parameter_speculative_migration;
class c_game_variant;
class c_map_variant;

struct s_network_session_parameter_map
{
    e_campaign_id campaign_id;
    e_map_id map_id;
    char scenario_path[128];
    unsigned char campaign_progression[112];
};

struct s_saved_film_reference
{
    unsigned char m_data[0x100];
};

struct s_saved_film_description
{
    s_saved_film_reference reference;
    unsigned char m_pad_100[0x10C];
    long campaign_id;
    long determinism_version;
    unsigned char m_pad_214[4];
    long field_218;
    long field_21C;
    long map_id;
};

struct s_network_session_parameter_game_start_status
{
    s_network_session_parameter_game_start_status(void);

    c_enum<e_session_game_start_status, char, 0, k_session_game_start_status_count> start_status;
    unsigned char m_pad_01[7];
    c_enum<e_session_game_start_error, char, 0, k_session_game_start_error_count> start_error;
    unsigned char m_pad_09[3];
    c_flags_no_init<long, unsigned long, 16> map_precache_mask;
    long map_precache_progress;
};

struct s_network_session_matchmaking_hopper_team_data
{
    c_enum_no_init<e_game_engine_team_options_model_override_type, unsigned char, 0, 5> model_override_type;
    unsigned char m_pad_01;
};

struct s_network_session_matchmaking_hopper
{
    c_flags_no_init<e_network_session_matchmaking_hopper_flags, unsigned short, k_network_session_matchmaking_hopper_flags_count> flags;
    unsigned short identifier;
    unsigned char hopper_type;
    unsigned char m_pad_05[3];
    long field_08;
    float field_0C;
    float field_10;
    unsigned char m_pad_14[0x34];
    c_flags_no_init<long, long, 1> field_48;
    unsigned char m_pad_4C[8];
    c_flags_no_init<e_multiplayer_team, unsigned long, 16> valid_teams;
    s_static_array<s_network_session_matchmaking_hopper_team_data, k_multiplayer_team_count> teams;
    c_enum_no_init<e_game_engine_team_options_model_override_type, unsigned char, 0, 5> model_override_type;
    c_flags_no_init<long, unsigned char, 1> field_69;
    unsigned char m_pad_6A[2];
    long field_6C;
    long field_70;
};

struct s_network_session_parameter_matchmaking_game_configuration
{
    c_flags_no_init<e_matchmaking_game_configuration_flags, unsigned char, k_matchmaking_game_configuration_flags_count> flags;
    unsigned char m_pad_01[3];
    s_matchmaking_game_configuration_data game_configuration;
};

struct s_network_session_matchmaking_hopper_list_entry
{
    unsigned short identifier;
    unsigned char m_pad_02[16];
    utf8 name[34];
};

struct s_network_session_matchmaking_hopper_list
{
    unsigned char m_pad_00[0x254];
    long count;
    s_network_session_matchmaking_hopper_list_entry entries[16];
};

class c_network_session_parameter_life_cycle :
    public c_network_session_parameter_base
{
public:
    bool set_state(e_life_cycle_state state);
    unsigned char m_pad_04[0xFC];
};

class c_network_session_parameter_ui_game_mode :
    public c_generic_network_session_parameter_data<e_gui_game_mode>
{
public:
    e_gui_game_mode const * get(void) const;
    bool set(e_gui_game_mode mode);
    unsigned char m_pad_04[0x74];
};

class c_network_session_parameter_initial_participants :
    public c_network_session_parameter_base
{
public:
    bool get(game_machine_options const ** machine_options, game_player_options const ** player_options) const;
    bool set(game_machine_options const * machine_options, game_player_options const * player_options);
    unsigned char m_pad_04[0x224C];
};

class c_network_session_parameter_game_variant :
    public c_network_session_parameter_base
{
public:
    c_game_variant const * get(void) const;
    bool set(c_game_variant const * variant);
    unsigned char m_pad_04[0x290E8];
};

class c_network_session_parameter_map_variant :
    public c_network_session_parameter_base
{
public:
    c_map_variant const * get(void) const;
    bool set(c_map_variant const * variant);
    unsigned char m_pad_04[0x29440];
};

enum e_parameter_change_request_source
{
    _parameter_change_request_source_peer = 0,
    _parameter_change_request_source_leader = 1,
    k_parameter_change_request_source_count
};

struct s_network_message_parameters_update;
struct s_network_message_parameters_request;

class c_network_session_parameters
{
public:
    bool initial_update_received(void) const;
    void set_initial_update_received(void);
    void update(void);
    t_network_session_parameter_mask get_valid_parameter_mask(void) const;
    bool parameter_valid(e_network_session_parameter_type type) const;
    bool handle_update(s_network_message_parameters_update const * message);
    bool handle_change_request(e_parameter_change_request_source source, s_network_message_parameters_request const * message, long peer_index);
    void reset_peer_state(long peer_index);

    unsigned char m_pad_00000[0x00080];
    c_network_session_parameter_life_cycle m_life_cycle; // 0x00080
    c_network_session_parameter_ui_game_mode m_ui_game_mode; // 0x00180
    c_generic_network_session_parameter<s_network_session_parameter_map> m_map; // 0x001F8
    unsigned char m_pad_001FC[0x00458 - 0x001FC];
    c_network_session_parameter_initial_participants m_initial_participants; // 0x00458
    c_generic_network_session_parameter<unsigned __int64> m_game_instance; // 0x026A8
    unsigned char m_pad_026AC[0x02728 - 0x026AC];
    c_generic_network_session_parameter<long> m_random_seed; // 0x02728
    unsigned char m_pad_0272C[0x027A0 - 0x0272C];
    c_generic_network_session_parameter<e_language> m_language; // 0x027A0
    unsigned char m_pad_027A4[0x02818 - 0x027A4];
    c_generic_network_session_parameter<long> m_determinism_version; // 0x02818
    unsigned char m_pad_0281C[0x02890 - 0x0281C];
    c_generic_network_session_parameter<e_network_game_simulation_protocol> m_simulation_protocol; // 0x02890
    unsigned char m_pad_02894[0x02908 - 0x02894];
    c_generic_network_session_parameter<e_campaign_difficulty_level> m_campaign_difficulty; // 0x02908
    unsigned char m_pad_0290C[0x02980 - 0x0290C];
    c_generic_network_session_parameter<c_flags<e_game_skulls, unsigned long, k_game_skulls_count> > m_campaign_active_skulls; // 0x02980
    unsigned char m_pad_02984[0x029F8 - 0x02984];
    c_generic_network_session_parameter<e_campaign_metagame_scoring> m_campaign_metagame_scoring; // 0x029F8
    unsigned char m_pad_029FC[0x02A70 - 0x029FC];
    c_generic_network_session_parameter<short> m_campaign_insertion_point; // 0x02A70
    unsigned char m_pad_02A74[0x02B5C - 0x02A74];
    c_network_session_parameter_game_variant m_game_variant; // 0x02B5C
    c_network_session_parameter_map_variant m_map_variant; // 0x2BC48
    c_generic_network_session_parameter<s_saved_film_description> m_saved_film_description; // 0x5508C
    unsigned char m_pad_55090[0x55544 - 0x55090];
    c_generic_network_session_parameter<s_network_session_parameter_game_start_status> m_game_start_status; // 0x55544
    unsigned char m_pad_55548[0x580BC - 0x55548];
    c_generic_network_session_parameter<s_network_session_matchmaking_hopper_list> m_matchmaking_hopper_list; // 0x580BC
    unsigned char m_pad_580C0[0x59350 - 0x580C0];
    c_generic_network_session_parameter<s_network_session_matchmaking_hopper> m_matchmaking_hopper; // 0x59350
    unsigned char m_pad_59354[0x594A8 - 0x59354];
    c_generic_network_session_parameter<bool> m_end_game; // 0x594A8
    unsigned char m_pad_594AC[0x5BA28 - 0x594AC];
    c_generic_network_session_parameter<s_network_session_parameter_matchmaking_game_configuration> m_matchmaking_game_configuration; // 0x5BA28
    unsigned char m_pad_5BA2C[0x5BD38 - 0x5BA2C];
    c_network_session_parameter_quality m_quality; // 0x5BD38
    unsigned char m_pad_5BD3C[0x67408 - 0x0AF18 - 0x5BD38 - sizeof(c_network_session_parameter_quality)];
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __NETWORK_SESSION_PARAMETERS_H__
