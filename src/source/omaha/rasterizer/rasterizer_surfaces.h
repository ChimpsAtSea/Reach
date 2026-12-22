#pragma once
#ifndef __RASTERIZER_SURFACES_H__
#define __RASTERIZER_SURFACES_H__

/* ---------- headers */

#include "omaha\rasterizer\rasterizer_surface_declarations.h"

/* ---------- constants */

/* ---------- definitions */

struct D3DTexture;

class c_render_surface
{
public:
    D3DTexture * get_d3d_texture(void);
};

class c_render_surfaces_interface
{
public:
    static c_render_surface * get_render_surface(e_surface surface);
};

class c_surface
{
public:
    static long get_surface_width(e_surface surface);
    static long get_surface_height(e_surface surface);
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __RASTERIZER_SURFACES_H__
