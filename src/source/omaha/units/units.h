#pragma once
#ifndef __UNITS_H__
#define __UNITS_H__

/* ---------- headers */

#include "omaha\memory\static_arrays.h"

/* ---------- constants */

enum e_unit_control_flags
{
    _unit_control_bit_0 = 0,
    _unit_control_bit_3 = 3,
    _unit_control_bit_9 = 9,
    _unit_control_bit_11 = 11,
    _unit_control_bit_12 = 12,
    _unit_control_bit_18 = 18,
    _unit_control_bit_24 = 24,
    _unit_control_bit_30 = 30,
    _unit_control_bit_34 = 34,
    _unit_control_bit_39 = 39,
    _unit_control_bit_40 = 40,
    _unit_control_bit_41 = 41,
    _unit_control_bit_42 = 42,
    _unit_control_bit_46 = 46,
    k_unit_control_flag_count = 47
};

/* ---------- definitions */

enum e_unit_animation_flags
{
    _unit_animation_bit_5 = 5,
    _unit_animation_bit_7 = 7,
    _unit_animation_bit_8 = 8,
    k_unit_animation_flag_count = 13,
};

struct s_unit_animation
{
    c_flags_no_init<e_unit_animation_flags, unsigned short, k_unit_animation_flag_count, s_default_enum_string_resolver> flags;
    unsigned char pad2[2];
    long m_unknown_04;
    unsigned char pad8[72];
};

struct s_unit_speech
{
    unsigned char pad0[0x2C];
    long m_unknown_2C;
    unsigned char pad30[0x14];
    unsigned char pad44[0x14];
    long m_unknown_58;
};

typedef c_flags_no_init<e_unit_control_flags, unsigned __int64, k_unit_control_flag_count> t_unit_control_flags_no_init;

static t_unit_control_flags_no_init const k_unit_control_motion_mask =
    t_unit_control_flags_no_init::make_mask_from_range(_unit_control_bit_0, _unit_control_bit_24);

static t_unit_control_flags_no_init const k_unit_control_weapon_mask =
    t_unit_control_flags_no_init::make_mask_from_range(_unit_control_bit_30, _unit_control_bit_46);

static t_unit_control_flags_no_init const k_unit_control_latch_mask =
    t_unit_control_flags_no_init::make_flag(_unit_control_bit_18) |
    t_unit_control_flags_no_init::make_flag(_unit_control_bit_41) |
    t_unit_control_flags_no_init::make_flag(_unit_control_bit_42) |
    t_unit_control_flags_no_init::make_flag(_unit_control_bit_3) |
    t_unit_control_flags_no_init::make_flag(_unit_control_bit_12) |
    t_unit_control_flags_no_init::make_flag(_unit_control_bit_11) |
    t_unit_control_flags_no_init::make_flag(_unit_control_bit_40) |
    t_unit_control_flags_no_init::make_flag(_unit_control_bit_34) |
    t_unit_control_flags_no_init::make_flag(_unit_control_bit_39) |
    t_unit_control_flags_no_init::make_flag(_unit_control_bit_9);

#endif // __UNITS_H__
