#pragma once
#ifndef __TIFF_FILE_H__
#define __TIFF_FILE_H__

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

struct s_file_reference;
struct bitmap_data;
union short_rectangle2d;
enum e_surface;

/* ---------- prototypes */

extern bool tiff_get_bounds(s_file_reference const * file, unsigned long * width, unsigned long * height);
extern char const * tiff_export(s_file_reference const * file, bitmap_data * bitmap);
extern char const * tiff_import(s_file_reference const * file, bitmap_data ** bitmap, short_rectangle2d const * bounds, short desired_format);
extern char const * tiff_export_raw(s_file_reference const * file, bitmap_data * bitmap);
extern char const * tiff_export_begin_tiled(s_file_reference const * file, long width, long height, long tile_width, long tile_height, short samples_per_pixel, short bits_per_sample, bool has_alpha, void ** out_handle);
extern bool tiff_export_add_tile_from_surface(void * handle, e_surface source_surface, e_surface dest_surface, long dest_left, long dest_top, long source_left, long source_top, long width, long height);
extern char const * tiff_export_end_tiled(void * handle);
extern void tiff_swizzle_bitmap_color(bitmap_data const * bitmap);

/* ---------- globals */

/* ---------- public code */

#endif // __TIFF_FILE_H__
