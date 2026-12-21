#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\sound\\sound_math.cpp"

/* ---------- headers */

#include "omaha\sound\sound_math.h"

/* ---------- constants */

static real const k_diagonal_component = 0.70710677f;

static vector3d const k_speaker_positions[k_number_of_positional_speakers_plus_center] =
{
    { { k_diagonal_component, k_diagonal_component, 0.0f } },
    { { k_diagonal_component, -k_diagonal_component, 0.0f } },
    { { -k_diagonal_component, k_diagonal_component, 0.0f } },
    { { -k_diagonal_component, -k_diagonal_component, 0.0f } },
    { { k_diagonal_component, 0.0f, 0.0f } },
};

/* ---------- definitions */

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

float calculate_individual_positional_speaker_gain(
    vector3d const * localized_and_normalized_sound_position,
    e_sound_speaker speaker_index,
    bool use_exp)
{
    float attenuation = 0.0f;

    assert_tag_debug_untracked_jul_11_2011(31, VALID_INDEX(speaker_index, k_number_of_positional_speakers_plus_center));
    if (VALID_INDEX(speaker_index, k_number_of_positional_speakers_plus_center))
    {
        float decay = 0.2f;
        vector3d difference;

        if (use_exp)
        {
            difference.n[0] = (localized_and_normalized_sound_position->n[0] - k_speaker_positions[speaker_index].n[0]) / 2.0f;
            difference.n[1] = (localized_and_normalized_sound_position->n[1] - k_speaker_positions[speaker_index].n[1]) / 2.0f;
            difference.n[2] = (localized_and_normalized_sound_position->n[2] - k_speaker_positions[speaker_index].n[2]) / 2.0f;
            attenuation = magnitude_squared3d(&difference);
            attenuation = PIN(attenuation, 0.0f, 1.0f);
        }
        else
        {
            difference.n[0] = localized_and_normalized_sound_position->n[0] - k_speaker_positions[speaker_index].n[0];
            difference.n[1] = localized_and_normalized_sound_position->n[1] - k_speaker_positions[speaker_index].n[1];
            difference.n[2] = localized_and_normalized_sound_position->n[2] - k_speaker_positions[speaker_index].n[2];
            attenuation = magnitude3d(&difference);
            attenuation = 1.0f - expf(-power(2.0f, attenuation) * decay);
        }
    }

    return 1.0f - attenuation;
}

float calculate_individual_positional_speaker_gain_vap(
    vector3d const * localized_and_normalized_sound_position,
    e_sound_speaker speaker_index)
{
    float gain = dot_product3d(localized_and_normalized_sound_position, &k_speaker_positions[speaker_index]);
    return PIN(gain, 0.0f, 1.0f);
}

void calculate_positional_speaker_gain(
    vector3d const * localized_and_normalized_sound_position,
    s_static_array<float, 4> * out_speaker_gains,
    bool use_exp)
{
    assert_tag_debug_untracked_jul_11_2011(78, localized_and_normalized_sound_position);
    assert_tag_debug_untracked_jul_11_2011(79, out_speaker_gains);

    s_static_array<float, 5> speaker_gains;
    calculate_positional_speaker_gain_internal(
        localized_and_normalized_sound_position,
        &speaker_gains,
        use_exp,
        k_number_of_positional_speakers);

    (*out_speaker_gains)[0] = speaker_gains[0];
    (*out_speaker_gains)[1] = speaker_gains[1];
    (*out_speaker_gains)[2] = speaker_gains[2];
    (*out_speaker_gains)[3] = speaker_gains[3];
}

void calculate_positional_plus_center_speaker_gain(
    vector3d const * localized_and_normalized_sound_position,
    s_static_array<float, 5> * out_speaker_gains,
    bool use_exp)
{
    assert_tag_debug_untracked_jul_11_2011(96, localized_and_normalized_sound_position);
    assert_tag_debug_untracked_jul_11_2011(97, out_speaker_gains);

    calculate_positional_speaker_gain_internal(
        localized_and_normalized_sound_position,
        out_speaker_gains,
        use_exp,
        k_number_of_positional_speakers_plus_center);
}

float calculate_distance_attenuation(
    s_sound_transmission_envelope const & envelope,
    float distance)
{
    float gain = envelope.points.empty() ? 1.0f : envelope.points.get_top()->gain;

    for (long index = 0, count = envelope.points.count(); index < count; index++)
    {
        s_sound_transmission_envelope::envelope_point const * point = &envelope.points[index];
        if (distance < point->distance)
        {
            if (index == 0 || realcmp(point->distance, envelope.points[index - 1].distance))
            {
                gain = point->gain;
            }
            else
            {
                s_sound_transmission_envelope::envelope_point const * previous_point = &envelope.points[index - 1];
                float t = (previous_point->distance * (point->distance - distance)) / (distance * (point->distance - previous_point->distance));
                gain = point->gain + (previous_point->gain - point->gain) * t;
            }
            break;
        }
    }

    return gain;
}

/* ---------- private code */

void calculate_positional_speaker_gain_internal(
    vector3d const * localized_and_normalized_sound_position,
    s_static_array<float, 5> * out_speaker_gains,
    bool use_exp,
    long speaker_count)
{
    assert_tag_debug_untracked_jul_11_2011(151, localized_and_normalized_sound_position);
    assert_tag_debug_untracked_jul_11_2011(152, out_speaker_gains);
    assert_tag_debug_untracked_jul_11_2011(153, speaker_count <= NUMBEROF(k_speaker_positions));

    for (long speaker_index = 0; speaker_index < speaker_count; speaker_index++)
    {
        (*out_speaker_gains)[speaker_index] = calculate_individual_positional_speaker_gain(
            localized_and_normalized_sound_position,
            static_cast<e_sound_speaker>(speaker_index),
            use_exp);
    }
}
