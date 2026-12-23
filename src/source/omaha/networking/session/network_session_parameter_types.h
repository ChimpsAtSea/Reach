#ifndef __NETWORK_SESSION_PARAMETER_TYPES_H__
#define __NETWORK_SESSION_PARAMETER_TYPES_H__
#pragma once

/* ---------- headers */

#include "omaha\memory\static_arrays.h"

/* ---------- constants */

enum e_network_session_parameter_type
{
    _network_session_parameter_0 = 0,
    _network_session_parameter_1 = 1,
    _network_session_parameter_2 = 2,
    _network_session_parameter_3 = 3,
    _network_session_parameter_5 = 5,
    _network_session_parameter_6 = 6,
    _network_session_parameter_7 = 7,
    _network_session_parameter_8 = 8,
    _network_session_parameter_9 = 9,
    _network_session_parameter_10 = 10,
    _network_session_parameter_11 = 11,
    _network_session_parameter_12 = 12,
    _network_session_parameter_13 = 13,
    _network_session_parameter_14 = 14,
    _network_session_parameter_15 = 15,
    _network_session_parameter_16 = 16,
    _network_session_parameter_17 = 17,
    _network_session_parameter_18 = 18,
    _network_session_parameter_19 = 19,
    _network_session_parameter_22 = 22,
    _network_session_parameter_23 = 23,
    _network_session_parameter_27 = 27,
    _network_session_parameter_28 = 28,
    _network_session_parameter_29 = 29,
    _network_session_parameter_30 = 30,
    _network_session_parameter_31 = 31,
    _network_session_parameter_32 = 32,
    _network_session_parameter_33 = 33,
    _network_session_parameter_34 = 34,
    _network_session_parameter_35 = 35,
    _network_session_parameter_36 = 36,
    _network_session_parameter_37 = 37,
    _network_session_parameter_38 = 38,
    _network_session_parameter_39 = 39,
    _network_session_parameter_40 = 40,
    _network_session_parameter_41 = 41,
    _network_session_parameter_42 = 42,
    _network_session_parameter_43 = 43,
    _network_session_parameter_44 = 44,
    k_network_session_parameter_type_count = 53, // $0DF in mangled = 0x35 = 53!
};

/* ---------- definitions */

typedef c_flags<e_network_session_parameter_type, unsigned __int64, k_network_session_parameter_type_count> t_network_session_parameter_mask;
typedef c_flags_no_init<e_network_session_parameter_type, unsigned __int64, k_network_session_parameter_type_count> t_network_session_parameter_mask_no_init;

/* ---------- globals */

static t_network_session_parameter_mask const k_network_session_parameter_high_priority_mask =
    t_network_session_parameter_mask_no_init::make_flag(_network_session_parameter_0) |
    t_network_session_parameter_mask_no_init::make_flag(_network_session_parameter_1) |
    t_network_session_parameter_mask_no_init::make_flag(_network_session_parameter_2) |
    t_network_session_parameter_mask_no_init::make_flag(_network_session_parameter_3);

static t_network_session_parameter_mask const k_network_session_parameters_activities_mask =
    t_network_session_parameter_mask(0ULL);

static t_network_session_parameter_mask const k_network_session_parameters_campaign_mask =
    t_network_session_parameter_mask_no_init::make_flag(_network_session_parameter_6) |
    t_network_session_parameter_mask_no_init::make_flag(_network_session_parameter_8) |
    t_network_session_parameter_mask_no_init::make_flag(_network_session_parameter_9) |
    t_network_session_parameter_mask_no_init::make_flag(_network_session_parameter_10) |
    t_network_session_parameter_mask_no_init::make_flag(_network_session_parameter_11) |
    t_network_session_parameter_mask_no_init::make_flag(_network_session_parameter_12) |
    t_network_session_parameter_mask_no_init::make_flag(_network_session_parameter_17) |
    t_network_session_parameter_mask_no_init::make_flag(_network_session_parameter_13) |
    t_network_session_parameter_mask_no_init::make_flag(_network_session_parameter_14) |
    t_network_session_parameter_mask_no_init::make_flag(_network_session_parameter_15) |
    t_network_session_parameter_mask_no_init::make_flag(_network_session_parameter_16) |
    t_network_session_parameter_mask_no_init::make_flag(_network_session_parameter_7);

static t_network_session_parameter_mask const k_network_session_parameters_survival_mask =
    k_network_session_parameters_campaign_mask;

static t_network_session_parameter_mask const k_network_session_parameters_matchmaking_mask =
    t_network_session_parameter_mask_no_init::make_flag(_network_session_parameter_22) |
    t_network_session_parameter_mask_no_init::make_flag(_network_session_parameter_23) |
    t_network_session_parameter_mask_no_init::make_flag(_network_session_parameter_27) |
    t_network_session_parameter_mask_no_init::make_flag(_network_session_parameter_28) |
    t_network_session_parameter_mask_no_init::make_flag(_network_session_parameter_29) |
    t_network_session_parameter_mask_no_init::make_flag(_network_session_parameter_30) |
    t_network_session_parameter_mask_no_init::make_flag(_network_session_parameter_31) |
    t_network_session_parameter_mask_no_init::make_flag(_network_session_parameter_32) |
    t_network_session_parameter_mask_no_init::make_flag(_network_session_parameter_33) |
    t_network_session_parameter_mask_no_init::make_flag(_network_session_parameter_34) |
    t_network_session_parameter_mask_no_init::make_flag(_network_session_parameter_35) |
    t_network_session_parameter_mask_no_init::make_flag(_network_session_parameter_36) |
    t_network_session_parameter_mask_no_init::make_flag(_network_session_parameter_37) |
    t_network_session_parameter_mask_no_init::make_flag(_network_session_parameter_38) |
    t_network_session_parameter_mask_no_init::make_flag(_network_session_parameter_39) |
    t_network_session_parameter_mask_no_init::make_flag(_network_session_parameter_40) |
    t_network_session_parameter_mask_no_init::make_flag(_network_session_parameter_41) |
    t_network_session_parameter_mask_no_init::make_flag(_network_session_parameter_42) |
    t_network_session_parameter_mask_no_init::make_flag(_network_session_parameter_43) |
    t_network_session_parameter_mask_no_init::make_flag(_network_session_parameter_44);

static t_network_session_parameter_mask const k_network_session_parameters_multiplayer_mask =
    t_network_session_parameter_mask_no_init::make_flag(_network_session_parameter_6) |
    t_network_session_parameter_mask_no_init::make_flag(_network_session_parameter_8) |
    t_network_session_parameter_mask_no_init::make_flag(_network_session_parameter_9) |
    t_network_session_parameter_mask_no_init::make_flag(_network_session_parameter_12) |
    t_network_session_parameter_mask_no_init::make_flag(_network_session_parameter_17) |
    t_network_session_parameter_mask_no_init::make_flag(_network_session_parameter_18) |
    t_network_session_parameter_mask_no_init::make_flag(_network_session_parameter_7) |
    t_network_session_parameter_mask_no_init::make_flag(_network_session_parameter_5);

static t_network_session_parameter_mask const k_network_session_parameters_map_editor_mask =
    k_network_session_parameters_multiplayer_mask;

static t_network_session_parameter_mask const k_network_session_parameters_theatre_mask =
    t_network_session_parameter_mask_no_init::make_flag(_network_session_parameter_6) |
    t_network_session_parameter_mask_no_init::make_flag(_network_session_parameter_19);

static t_network_session_parameter_mask const k_network_session_parameters_game_settings_mask =
    k_network_session_parameters_activities_mask |
    k_network_session_parameters_campaign_mask |
    k_network_session_parameters_matchmaking_mask |
    k_network_session_parameters_multiplayer_mask |
    k_network_session_parameters_map_editor_mask |
    k_network_session_parameters_theatre_mask |
    k_network_session_parameters_survival_mask;

#endif // __NETWORK_SESSION_PARAMETER_TYPES_H__
