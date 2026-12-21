#ifndef __SOUND_MATH_H__
#define __SOUND_MATH_H__
#pragma once

/* ---------- headers */

#include "omaha\cseries\cseries.h"
#include "core\corelib\cseries\cseries_asserts.h"
#include "core\corelib\cseries\cseries_macros.h"
#include "omaha\math\real_math.h"
#include "foundation\baselib\datatypes\static_array.h"
#include "foundation\baselib\datatypes\static_stack.h"
#include <math.h>

/* ---------- constants */

#ifndef PIN
#define PIN(x, low, high) MIN(MAX((x), (low)), (high))
#endif

enum e_sound_speaker
{
    k_number_of_positional_speakers = 4,
    k_number_of_positional_speakers_plus_center = 5,
};

/* ---------- definitions */

struct s_sound_transmission_envelope
{
    static long const k_max_envelope_points = 6;
    struct envelope_point
    {
        float distance;
        float gain;
    };
    c_static_stack<envelope_point, k_max_envelope_points> points;
};

/* ---------- prototypes */

float power(float base, float exponent);
float calculate_individual_positional_speaker_gain(vector3d const * localized_and_normalized_sound_position, e_sound_speaker speaker_index, bool use_exp);
float calculate_individual_positional_speaker_gain_vap(vector3d const * localized_and_normalized_sound_position, e_sound_speaker speaker_index);
void calculate_positional_speaker_gain(vector3d const * localized_and_normalized_sound_position, s_static_array<float, 4> * out_speaker_gains, bool use_exp);
void calculate_positional_plus_center_speaker_gain(vector3d const * localized_and_normalized_sound_position, s_static_array<float, 5> * out_speaker_gains, bool use_exp);
float calculate_distance_attenuation(s_sound_transmission_envelope const & envelope, float distance);
void calculate_positional_speaker_gain_internal(vector3d const * localized_and_normalized_sound_position, s_static_array<float, 5> * out_speaker_gains, bool use_exp, long speaker_count);

/* ---------- globals */

/* ---------- public code */

#endif // __SOUND_MATH_H__

