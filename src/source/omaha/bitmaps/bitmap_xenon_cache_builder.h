#pragma once
#ifndef __BITMAP_XENON_CACHE_BUILDER_H__
#define __BITMAP_XENON_CACHE_BUILDER_H__

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

struct bitmap_data;
union argb_color;
union real_point2d;

/* ---------- prototypes */

extern void const * bitmap_xenon_get_mipmap_buffer(void * texture_header, int mip_level, int slice);
extern union argb_color bitmap_2d_xenon_get_real_pixel(struct bitmap_data const * bitmap, void * bitmap_hardware_format, union real_point2d const * point, long face_or_slice, long mipmap_index, bool clamp);
extern void bitmap_xenon_copy_mipmap(struct bitmap_data const * source, struct bitmap_data const * dest, short mipmap);

/* ---------- globals */

/* ---------- public code */

#endif // __BITMAP_XENON_CACHE_BUILDER_H__
