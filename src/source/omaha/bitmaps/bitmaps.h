#pragma once
#ifndef __BITMAPS_H__
#define __BITMAPS_H__

/* ---------- headers */

#include "omaha\bitmaps\bitmap_tag_definition.h"
#include "omaha\math\real_math.h"

/* ---------- constants */

/* ---------- definitions */

union argb_color;

struct fRGBA
{
    real r;
    real g;
    real b;
    real a;

    fRGBA(void);
    fRGBA(real rgb, real alpha);
    fRGBA(real red, real green, real blue, real alpha);
    fRGBA(union argb_color color);

    void set(real red, real green, real blue, real alpha);
    void scale(fRGBA other);
    void add(fRGBA const & other);
    void abs_pow(fRGBA const & exponent);
    void log(void);
    fRGBA times(real factor) const;
    void from_argb_32bit_with_curve(unsigned long argb, char curve);
    unsigned long to_clamped_argb_32bit_with_curve(char curve) const;
    fRGBA apply_curve(char curve) const;
    fRGBA remove_curve(char curve) const;
    void exp(fRGBA const & base);
    fRGBA abs(void) const;
};

struct hRGBA
{
    unsigned short r;
    unsigned short g;
    unsigned short b;
    unsigned short a;

    fRGBA to_fRGBA(void) const;
};

/* ---------- prototypes */

extern char const * bitmap_type_get_string(short type);
extern bool bitmap_format_is_valid(short format);
extern char const * bitmap_format_get_string(short format);
extern short bitmap_format_get_bits_per_pixel(short format);
extern short bitmap_format_get_bytes_per_block(short format);
extern void bitmap_format_get_string(long format, char * buffer, long buffer_size);
extern bool bitmap_format_is_compressed(short format);
extern bool bitmap_format_is_default_srgb(short format);
extern void bitmap_2d_initialize(bitmap_data * bitmap, short width, short height, short mipmap_count, short format, unsigned short flags, bool allocate_only, bool pc_style);
extern void bitmap_cube_map_initialize(bitmap_data * bitmap, short width, short mipmap_count, short format, unsigned short flags, bool allocate_only, bool pc_style);
extern bitmap_data * bitmap_2d_new_PC_STYLE(short width, short height, short mipmap_count, short format, unsigned short flags);
extern bitmap_data * bitmap_2d_new(short width, short height, short mipmap_count, short format, unsigned short flags);
extern bitmap_data * bitmap_3d_new(short width, short height, short depth, short mipmap_count, short format, unsigned short flags);
extern bitmap_data * bitmap_cube_map_new(short width, short mipmap_count, short format, unsigned short flags);
extern void bitmap_rebuild(bitmap_data * bitmap);
extern void bitmap_changed(bitmap_data * bitmap);
extern void bitmap_delete(bitmap_data * bitmap);
extern void * bitmap_2d_address(bitmap_data const * bitmap, short x, short y, short mipmap_index);
extern void * bitmap_3d_address(bitmap_data const * bitmap, short x, short y, short z, short mipmap_index);
extern void * bitmap_cube_map_address(bitmap_data const * bitmap, short x, short y, short face_index, short mipmap_index);
extern void * bitmap_mipmap_address(bitmap_data const * bitmap, short mipmap_index);
extern unsigned long bitmap_format_to_a8r8g8b8(short format, void const * mipmap_address, long offset, e_bitmap_curve source_curve, e_bitmap_curve target_curve);
extern unsigned long bitmap_2d_get_pixel(bitmap_data const * bitmap, real_point2d const * point, real lod);
extern unsigned long bitmap_get_pixel_internal(void const * base_address, long pixel_data_size, unsigned char * mipmap_address, short x, short y, short width, short height, short format, unsigned short flags, e_bitmap_curve source_curve, e_bitmap_curve target_curve);
extern void bitmap_cube_map_get_vector(bitmap_data const * bitmap, long face, long x, long y, vector3d * vector);
extern unsigned long bitmap_cube_map_get_pixel(bitmap_data const * bitmap, vector3d const * vector, real lod);
extern void bitmap_3d_slice_extract(bitmap_data const * source_bitmap, short source_mipmap_index, short source_slice_index, bitmap_data const * slice_bitmap);
extern void bitmap_3d_slice_insert(bitmap_data const * slice_bitmap, bitmap_data const * destination_bitmap, short destination_mipmap_index, short destination_slice_index);
extern void bitmap_cube_map_face_extract(bitmap_data const * source_bitmap, short source_mipmap_index, short source_face_index, bitmap_data const * face_bitmap);
extern void bitmap_cube_map_face_insert(bitmap_data const * face_bitmap, bitmap_data const * destination_bitmap, short destination_mipmap_index, short destination_face_index);
extern unsigned long bitmap_mipmap_calculate_dimension(unsigned long dimension, unsigned long mipmap_index);
extern unsigned long bitmap_mipmap_calculate_pixel_count(e_bitmap_type type, unsigned long width, unsigned long height, unsigned long depth, unsigned long mipmap_index);
extern unsigned long bitmap_calculate_pixel_count(e_bitmap_type type, unsigned long width, unsigned long height, unsigned long depth, unsigned long mipmap_count_including_highest, unsigned long starting_mipmap_index, unsigned long one_past_last_mipmap_index);
extern long bitmap_get_pixel_count(bitmap_data const * bitmap);
extern long bitmap_get_pixel_data_size(bitmap_data const * bitmap);
extern short bitmap_mipmap_get_width(bitmap_data const * bitmap, short mipmap_index);
extern short bitmap_mipmap_get_height(bitmap_data const * bitmap, short mipmap_index);
extern short bitmap_mipmap_get_depth(bitmap_data const * bitmap, short mipmap_index);
extern long bitmap_mipmap_get_pixel_count(bitmap_data const * bitmap, short mipmap_index);
extern long bitmap_mipmap_get_pixel_data_size(bitmap_data const * bitmap, short mipmap_index);
extern long bitmap_mipmap_get_row_pitch(bitmap_data const * bitmap, short mipmap_index);
extern long bitmap_mipmap_get_d3d_row_pitch(bitmap_data const * bitmap, short mipmap_index);
extern long bitmap_mipmap_get_d3d_slice_pitch(bitmap_data const * bitmap, short mipmap_index);
extern long bitmap_size_get_mipmap_pixel_size(short width, short height, short depth, short bitmap_format, short row_byte_alignment, short mipmap_index);
extern long bitmap_size_get_total_pixel_size(short width, short height, short depth, short bitmap_format, short row_byte_alignment, short mipmap_count_excluding_highest);
extern bool bitmap_verify(bitmap_data const * bitmap, bool for_import);
extern bool bitmap_format_type_valid_width(short format, short type, short width);
extern bool bitmap_format_type_valid_height(short format, short type, short height);
extern bool bitmap_format_type_valid_depth(short format, short type, short depth);
extern char const * bitmap_cache_usage_get_string(e_bitmap_cache_usage cache_usage);

/* ---------- globals */

/* ---------- public code */

#endif // __BITMAPS_H__
