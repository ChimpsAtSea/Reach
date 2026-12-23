#pragma once
#ifndef __PLAYER_GRADE_DEFINITIONS_H__
#define __PLAYER_GRADE_DEFINITIONS_H__

/* ---------- headers */

#include "omaha\math\integer_math.h"

/* ---------- constants */

enum
{
    k_player_grade_count = 21
};

static long const k_player_grade_bits = required_encoding_bits_for_count(k_player_grade_count);

#endif // __PLAYER_GRADE_DEFINITIONS_H__
