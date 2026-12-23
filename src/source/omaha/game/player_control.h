#pragma once
#ifndef __PLAYER_CONTROL_H__
#define __PLAYER_CONTROL_H__

/* ---------- headers */

#include "omaha\memory\static_arrays.h"

/* ---------- constants */

enum e_player_action_flags
{
    k_player_action_flag_count = 24
};

/* ---------- definitions */

typedef c_flags<e_player_action_flags, unsigned long, k_player_action_flag_count> t_player_action_flags;

static t_player_action_flags const k_player_action_primary_mask(0x0000000F);
static t_player_action_flags const k_player_action_secondary_mask(0x000000F0);
static t_player_action_flags const k_player_action_tertiary_mask(0x00000F00);
static t_player_action_flags const k_player_action_quaternary_mask(0x0000F000);
static t_player_action_flags const k_player_action_meta_mask(0x00010000);
static t_player_action_flags const k_player_action_latch_mask(0x00810000);

#endif // __PLAYER_CONTROL_H__
