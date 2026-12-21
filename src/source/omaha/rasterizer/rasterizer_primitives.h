#pragma once
#ifndef __RASTERIZER_PRIMITIVES_H__
#define __RASTERIZER_PRIMITIVES_H__

/* ---------- headers */

#include <xtl.h>
#include <xgraphics.h>

/* ---------- constants */

enum e_primitive_type
{
    _primitive_type_point_list = 0,
    _primitive_type_line_list = 1,
    _primitive_type_line_strip = 2,
    _primitive_type_triangle_list = 3,
    _primitive_type_triangle_fan = 4,
    _primitive_type_triangle_strip = 5,
    _primitive_type_quad_list = 6,
    _primitive_type_rect_list = 7,
    k_primitive_type_count = 8,
};

enum e_tessellation_primitive_type
{
    k_tessellation_primitive_type_7 = 7,
};

/* ---------- definitions */

class c_rasterizer_index_buffer
{
public:
    e_primitive_type get_primitive_type(void) const;
    D3DIndexBuffer * get_d3d_buffer(void) const;

private:
    unsigned char m_primitive_type;
};

class c_rasterizer
{
public:
    static void draw_primitive(e_primitive_type type, long start_vertex, long primitive_count);
    static void draw_primitive_up(e_primitive_type type, unsigned long primitive_count, void const * vertex_data, unsigned long vertex_stride);
    static void draw_vertices(e_primitive_type type, long start_vertex, long vertex_count);
    static void primitive_reset_enable(bool enable);
    static void draw_indexed_primitive(c_rasterizer_index_buffer const * indices, long base_vertex_index, long num_vertices, long min_index, long index_count);
    static void draw_indexed_tessellated_primitive(c_rasterizer_index_buffer const * indices, e_tessellation_primitive_type tessellation_primitive_type, long base_vertex_index, long min_index, long index_count);

private:
    static D3DDevice * g_device;
};

/* ---------- prototypes */

D3DPRIMITIVETYPE rasterizer_get_platform_primitive_type(e_primitive_type primitive_type);

/* ---------- globals */

extern D3DPRIMITIVETYPE g_primitive_types[k_primitive_type_count];
extern D3DTESSPRIMITIVETYPE g_tessellation_primitive_types[9];

/* ---------- public code */

#endif // __RASTERIZER_PRIMITIVES_H__

