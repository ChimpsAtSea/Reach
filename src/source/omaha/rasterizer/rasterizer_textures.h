#pragma once
#ifndef __RASTERIZER_TEXTURES_H__
#define __RASTERIZER_TEXTURES_H__

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

struct bitmap_data;
struct D3DBaseTexture;

class c_rasterizer_texture_ref
{
public:
    c_rasterizer_texture_ref(void);
    c_rasterizer_texture_ref(c_rasterizer_texture_ref const & other);
    c_rasterizer_texture_ref & operator=(c_rasterizer_texture_ref other);

    static c_rasterizer_texture_ref allocate(bitmap_data const * bitmap);
    static void release(c_rasterizer_texture_ref & texture);
    static void initialize_xenon_texture_header(bitmap_data const * bitmap, struct D3DBaseTexture * texture);

    void clear(void);
    bool valid(void) const;
    void copy_from_bitmap(bitmap_data const * bitmap);

private:
    long m_datum_index;
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __RASTERIZER_TEXTURES_H__
