#pragma once
#ifndef __GAME_SOUND_H__
#define __GAME_SOUND_H__

/* ---------- headers */

#include "omaha\math\real_math.h"

/* ---------- constants */

/* ---------- definitions */

struct s_sound_azimuth_image
{
    float start_angle;
    float end_angle;
    float scale;
    float unused;
};

static s_sound_azimuth_image const k_indentity_azimuth_image =
{
    0.0f,
    k_2pi,
    1.0f,
    0.0f
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __GAME_SOUND_H__
