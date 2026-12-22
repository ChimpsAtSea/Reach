#pragma once
#ifndef __BITMAP_TAG_DEFINITION_H__
#define __BITMAP_TAG_DEFINITION_H__

/* ---------- headers */

#include "omaha\rasterizer\rasterizer_textures.h"

/* ---------- constants */

enum e_bitmap_type
{
    _bitmap_type_2d = 0,
    _bitmap_type_2d_texture = _bitmap_type_2d,
    _bitmap_type_3d = 1,
    _bitmap_type_3d_texture = _bitmap_type_3d,
    _bitmap_type_cube_map = 2,
    _bitmap_type_array = 3,
    _bitmap_type_interface = _bitmap_type_array,
    k_bitmap_type_count = 4,
};

enum e_bitmap_format
{
    _bitmap_format_a8 = 0,
    _bitmap_format_y8,
    _bitmap_format_ay8,
    _bitmap_format_a8y8,
    _bitmap_format_unused1,
    _bitmap_format_unused2,
    _bitmap_format_r5g6b5,
    _bitmap_format_unused3,
    _bitmap_format_a1r5g5b5,
    _bitmap_format_a4r4g4b4,
    _bitmap_format_x8r8g8b8,
    _bitmap_format_a8r8g8b8,
    _bitmap_format_unused4,
    _bitmap_format_unused5,
    _bitmap_format_dxt1,
    _bitmap_format_dxt3,
    _bitmap_format_dxt5,
    _bitmap_format_a4r4g4b4_font,
    _bitmap_format_unused6,
    _bitmap_format_unused7,
    _bitmap_format_software_rgbfp32,
    _bitmap_format_unused8,
    _bitmap_format_v8u8,
    _bitmap_format_g8b8,
    _bitmap_format_abgrfp32,
    _bitmap_format_abgrfp16,
    _bitmap_format_16f_mono,
    _bitmap_format_16f_red,
    _bitmap_format_q8w8v8u8,
    _bitmap_format_a2r10g10b10,
    _bitmap_format_a16b16g16r16,
    _bitmap_format_v16u16,
    _bitmap_format_l16,
    _bitmap_format_r16g16,
    _bitmap_format_abgr16,
    _bitmap_format_dxt3a,
    _bitmap_format_dxt5a,
    _bitmap_format_dxt3a_1111,
    _bitmap_format_dxn,
    _bitmap_format_ctx1,
    _bitmap_format_dxt3a_alpha,
    _bitmap_format_dxt3a_mono,
    _bitmap_format_dxt5a_alpha,
    _bitmap_format_dxt5a_mono,
    _bitmap_format_dxn_mono_alpha,
    _bitmap_format_dxt5_red,
    _bitmap_format_dxt5_green,
    _bitmap_format_dxt5_blue,
    _bitmap_format_depth24,
    k_bitmap_format_count,
};

enum e_bitmap_flag
{
    _bitmap_power_of_two_dimensions_bit = 0,
    _bitmap_is_compressed_bit = 1,
    _bitmap_compressed_bit = _bitmap_is_compressed_bit,
    _bitmap_palettized_bit = 2,
    _bitmap_unknown3_bit = 3,
    _bitmap_disable_tiling_bit = 4,
    _bitmap_unknown7_bit = 7,
    k_num_bitmap_flags = 8,
};

enum e_bitmap_more_flag
{
    _bitmap_xenon_pitch_bit = 1,
    _bitmap_xenon_byte_order_bit = 2,
    _bitmap_xenon_tiled_bit = 3,
    _bitmap_created_correctly_bit = 4,
    _bitmap_xenon_mips_in_separate_allocation_bit = 5,
};

enum e_bitmap_curve
{
    _bitmap_curve_unknown = 0,
    _bitmap_curve_xrgb = 1,
    _bitmap_curve_gamma_2_0 = 2,
    _bitmap_curve_linear = 3,
    _bitmap_curve_offset_log = 4,
    _bitmap_curve_srgb = 5,
    k_bitmap_curve_count,
};

enum e_bitmap_cache_usage
{
    _bitmap_cache_usage_default = 0,
    k_bitmap_cache_usage_count = 20,
};

/* ---------- definitions */

struct bitmap_data
{
    bitmap_data(void);
    bitmap_data(bitmap_data const & other);

    short width;
    short height;
    char depth;
    unsigned char more_flags;
    char type;
    unsigned char pad7;
    unsigned short format;
    unsigned char flags;
    unsigned char padB;
    short registration_point_x;
    short registration_point_y;
    char mipmap_count_excluding_highest;
    unsigned char curve;
    short pad12;
    long pixels_offset;
    long pixels_size;
    long hardware_format_index;
    long unknown20;
    c_rasterizer_texture_ref internal_hardware_format;
    void * base_address;
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __BITMAP_TAG_DEFINITION_H__
