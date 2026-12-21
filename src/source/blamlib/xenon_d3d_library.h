#pragma once
#ifndef __XENON_D3D_LIBRARY_H__
#define __XENON_D3D_LIBRARY_H__

/* ---------- headers */

#include <xtl.h>
#include <d3d9.h>
#include <d3dx9.h>
#include <xgraphics.h>

/* ---------- constants */

/* ---------- definitions */

namespace xenon_d3d
{
    struct D3DXMACRO;
    struct ID3DXConstantTable;
    struct s_shader_compile_params_ex;
    struct s_ideal_shader_cost;

    unsigned long GetTemporaryRegisterUsage(void const * shader_microcode);
    long SaveUPDBFile(_D3DXSHADER_COMPILE_PARAMETERSA * params);
    bool xenon_d3dx_shader_microcode_equal(void const * a, void const * b);
    long xenon_d3dx_compile_shader(
        void * src_data,
        unsigned long src_data_len,
        D3DXMACRO const * defines,
        ID3DXInclude * include,
        char const * function_name,
        char const * profile,
        unsigned long flags,
        ID3DXBuffer ** shader,
        ID3DXBuffer ** error_msgs,
        ::ID3DXConstantTable ** constant_table,
        bool * out_updb_flag,
        unsigned long * out_updb_size,
        s_shader_compile_params_ex const * params_ex,
        char const * updb_path);
    void estimate_ideal_shader_cost(void const * microcode, unsigned long pass, s_ideal_shader_cost * out_cost);
    void create_constant_table(unsigned long const * microcode, ID3DXConstantTable ** out_table);
    void release_constant_table(ID3DXConstantTable * table);

    long copy_surface(
        void * dst, unsigned int dst_pitch, unsigned int width, unsigned int height,
        _D3DFORMAT dst_format, tagPOINT const * dst_point,
        void const * src, unsigned int src_pitch, _D3DFORMAT src_format,
        tagRECT const * src_rect, unsigned long filter, float threshold);
    long compress_surface(
        void * dst, unsigned int dst_pitch, unsigned int width, unsigned int height,
        _D3DFORMAT dst_format, tagPOINT const * dst_point,
        void const * src, unsigned int src_pitch, _D3DFORMAT src_format,
        tagRECT const * src_rect, unsigned long filter, float threshold);
    long compress_volume(
        void * dst, unsigned int dst_row_pitch, unsigned int dst_slice_pitch,
        unsigned int width, unsigned int height, unsigned int depth,
        _D3DFORMAT dst_format, _XGPOINT3D const * dst_point,
        void const * src, unsigned int src_row_pitch, unsigned int src_slice_pitch,
        _D3DFORMAT src_format, _D3DBOX const * src_box, unsigned long filter, float threshold);

    unsigned long query_2d_texture_layout(
        unsigned long width, unsigned long height, unsigned long mip_levels,
        _D3DFORMAT format, unsigned long * out_mip_offsets, unsigned long * out_mip_tail_offsets);
    void get_texture_mipmap_info(
        void * texture_handle, long mip_level, bool * out_packed,
        unsigned int * out_gpu_format, unsigned int * out_block_width, unsigned int * out_block_height,
        unsigned int * out_width_in_blocks, unsigned int * out_height_in_blocks,
        unsigned int * out_bytes_per_block, unsigned int * out_row_pitch_in_blocks);
    unsigned int get_mipmap_offset(void * texture_handle, int slice_or_face, int mip_level);
    void * get_mipmap_buffer(void * texture_handle, int slice_or_face, int mip_level);
    bool for_every_block(
        void * texture_handle, long level_filter, long mip_level,
        void (*callback)(void *, unsigned long, void *, unsigned long, unsigned long), void * context);
    void * create_2d_texture(
        unsigned int width, unsigned int height, unsigned int levels,
        _D3DFORMAT format, unsigned int * out_bytes, void * pixel_buffer, unsigned int pixel_buffer_bytes);
    void * create_cube_texture(
        unsigned int edge_length, unsigned int levels,
        _D3DFORMAT format, unsigned int * out_bytes, void * pixel_buffer, unsigned int pixel_buffer_bytes);
    void * create_3d_texture(
        unsigned int width, unsigned int height, unsigned int depth, unsigned int levels,
        _D3DFORMAT format, unsigned int * out_bytes, void * pixel_buffer, unsigned int pixel_buffer_bytes);
    void * create_array_texture(
        unsigned int width, unsigned int height, unsigned int array_size, unsigned int levels,
        _D3DFORMAT format, unsigned int * out_bytes, void * pixel_buffer, unsigned int pixel_buffer_bytes);
    void * create_texture(
        unsigned int dimension, unsigned int width, unsigned int height, unsigned int depth_or_array,
        unsigned int levels, _D3DFORMAT format, unsigned int * out_bytes,
        void * pixel_buffer, unsigned int pixel_buffer_bytes);
    void release_texture(void * texture_handle, bool is_static);
    bool fixup_source_texture_for_xg_compression(
        void *& io_source, int width, int height, int & io_row_pitch,
        _D3DFORMAT & io_format, _XGTEXTURE_DESC & io_desc);
    float byteswap_xenon_float(float value);
    void copy_to_2d_texture(
        void * destination_texture_handle, int dest_mip_level, unsigned int dest_bytes,
        void * source, int source_width, int source_height, int source_pitch, _D3DFORMAT source_format);
    void copy_to_array_texture(
        void * destination_texture_handle, int dest_mip_level, int dest_array_index, unsigned int dest_bytes,
        void * source, int source_width, int source_height, int source_pitch, _D3DFORMAT source_format, unsigned long flags);
    void copy_to_cube_texture(
        void * destination_texture_handle, int dest_mip_level, int dest_face, unsigned int dest_bytes,
        void const * source, int source_width, int source_pitch, _D3DFORMAT source_format);
    void copy_to_3d_texture(
        void * destination_texture_handle, int dest_mip_level, unsigned int dest_bytes,
        void const * source, int source_width, int source_height, int source_depth,
        int source_row_pitch, int source_slice_pitch, _D3DFORMAT source_format);
    void tile_2d_texture(void * source_untiled_texture_handle, unsigned long source_bytes, void * destination_tiled_texture_handle, unsigned long destination_bytes);
    void tile_cube_or_array_texture(void * source_untiled_texture_handle, unsigned long source_bytes, void * destination_tiled_texture_handle, unsigned long destination_bytes, long array_or_face_count);
    void tile_3d_texture(void * source_untiled_texture_handle, unsigned long source_bytes, void * destination_tiled_texture_handle, unsigned long destination_bytes);
}

#endif // __XENON_D3D_LIBRARY_H__
