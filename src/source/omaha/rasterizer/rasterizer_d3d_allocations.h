#pragma once
#ifndef __RASTERIZER_D3D_ALLOCATIONS_H__
#define __RASTERIZER_D3D_ALLOCATIONS_H__

/* ---------- headers */

#include <xtl.h>
#include <d3d9.h>

/* ---------- constants */

enum e_operator_dummy
{
    _operator_dummy = 0,
};

/* ---------- definitions */

class c_d3d_resource_tracker
{
public:
    enum
    {
        k_max_vertex_declarations = 960,
        k_max_surfaces = 768,
        k_max_textures = 6144,
        k_max_pixel_shaders = 6144,
        k_max_vertex_shaders = 4608,
        k_max_index_buffers = 4608,
        k_max_vertex_buffers = 12288,
    };

    struct s_allocation_info
    {
        long allocation_id;
        void * resource;
    };

    static long release_pixel_shaders_for_cache(void);
    static long release_vertex_shaders_for_cache(void);
    static long add_vertex_shader(D3DVertexShader * shader);
    static long add_pixel_shader(D3DPixelShader * shader);
    static long add_vertex_buffer(D3DVertexBuffer * buffer);
    static long add_index_buffer(D3DIndexBuffer * buffer);
    static long add_texture(D3DBaseTexture * texture);
    static long add_surface(D3DSurface * surface);
    static long add_vertex_declaration(D3DVertexDeclaration * declaration);
    static long remove_vertex_shader(D3DVertexShader * shader);
    static long remove_pixel_shader(D3DPixelShader * shader);
    static long remove_vertex_buffer(D3DVertexBuffer * buffer);
    static long remove_index_buffer(D3DIndexBuffer * buffer);
    static long remove_texture(D3DBaseTexture * texture);
    static long remove_surface(D3DSurface * surface);
    static long remove_vertex_declaration(D3DVertexDeclaration * declaration);
    static long release_all_allocated_vertex_shaders(void);
    static long release_all_allocated_pixel_shaders(void);
    static long release_all_allocated_vertex_buffers(void);
    static long release_all_allocated_index_buffers(void);
    static long release_all_allocated_surfaces(void);
    static long release_all_allocated_textures(void);
    static long release_all_allocated_vertex_declarations(void);
    static void get_allocated_resource_counts(
        long * out_vertex_shaders,
        long * out_pixel_shaders,
        long * out_vertex_buffers,
        long * out_index_buffers,
        long * out_surfaces,
        long * out_textures,
        long * out_vertex_declarations);

private:
    static long add_resource_helper(void * resource, s_allocation_info * allocations, long max_resources, long * count);
    static long remove_resource_helper(void const * resource, s_allocation_info * allocations, long * count);

    static s_allocation_info m_allocated_vertex_declarations[k_max_vertex_declarations];
    static s_allocation_info m_allocated_surfaces[k_max_surfaces];
    static s_allocation_info m_allocated_textures[k_max_textures];
    static s_allocation_info m_allocated_d3d_pixel_shaders[k_max_pixel_shaders];
    static s_allocation_info m_allocated_d3d_vertex_shaders[k_max_vertex_shaders];
    static s_allocation_info m_allocated_d3d_index_buffers[k_max_index_buffers];
    static s_allocation_info m_allocated_d3d_vertex_buffers[k_max_vertex_buffers];

    static long m_num_of_allocated_vertex_buffers;
    static long m_num_of_allocated_index_buffers;
    static long m_num_of_allocated_vertex_shaders;
    static long m_num_of_allocated_pixel_shaders;
    static long m_num_of_allocated_textures;
    static long m_num_of_allocated_surfaces;
    static long m_num_of_allocated_vertex_declarations;
    static long m_allocation_id_count;
};

class c_d3d_resource_allocator
{
public:
    static void set_d3d_device(D3DDevice * device);
    static long create_d3d_vertex_buffer(
        unsigned int length,
        unsigned long usage,
        unsigned long fvf,
        unsigned long pool,
        D3DVertexBuffer ** out_buffer,
        void ** shared_handle);
    static long create_d3d_index_buffer(
        unsigned int length,
        unsigned long usage,
        _D3DFORMAT format,
        unsigned long pool,
        D3DIndexBuffer ** out_buffer,
        void ** shared_handle);
    static long create_vertex_shader(unsigned long const * function, D3DVertexShader ** out_shader);
    static long create_pixel_shader(unsigned long const * function, D3DPixelShader ** out_shader);
    static long create_vertex_declaration(_D3DVERTEXELEMENT9 const * elements, D3DVertexDeclaration ** out_declaration);
    static long create_texture(
        unsigned int width,
        unsigned int height,
        unsigned int levels,
        unsigned long usage,
        _D3DFORMAT format,
        unsigned long pool,
        D3DTexture ** out_texture,
        unsigned long * out_size,
        unsigned char * preallocated_memory,
        unsigned long flags);
    static long create_cube_texture(
        unsigned int edge_length,
        unsigned int levels,
        unsigned long usage,
        _D3DFORMAT format,
        unsigned long pool,
        D3DCubeTexture ** out_texture,
        unsigned long * out_size,
        unsigned char * preallocated_memory,
        unsigned long flags);
    static long create_volume_texture(
        unsigned int width,
        unsigned int height,
        unsigned int depth,
        unsigned int levels,
        unsigned long usage,
        _D3DFORMAT format,
        unsigned long pool,
        D3DVolumeTexture ** out_texture,
        unsigned long * out_size,
        unsigned char * preallocated_memory,
        unsigned long flags);
    static long create_depth_stencil_surface(
        unsigned int width,
        unsigned int height,
        _D3DFORMAT format,
        _D3DMULTISAMPLE_TYPE multi_sample,
        unsigned long multi_sample_quality,
        int discard,
        D3DSurface ** out_surface,
        void const * parameters);
    static long create_render_target(
        unsigned int width,
        unsigned int height,
        _D3DFORMAT format,
        _D3DMULTISAMPLE_TYPE multi_sample,
        unsigned long multi_sample_quality,
        int lockable,
        D3DSurface ** out_surface,
        void const * parameters);
    static long create_array_texture(
        unsigned int width,
        unsigned int height,
        unsigned int array_size,
        unsigned int levels,
        unsigned long usage,
        _D3DFORMAT format,
        unsigned long pool,
        D3DArrayTexture ** out_texture,
        unsigned long * out_size,
        unsigned char * preallocated_memory,
        unsigned long flags);
    static long create_off_screen_plain_surface(
        unsigned int width,
        unsigned int height,
        _D3DFORMAT format,
        D3DSurface ** out_surface);
    static void verify_d3d_resource_is_unlocked(D3DResource * d3d_resource);
    static long release_d3d_vertex_buffer(D3DVertexBuffer * buffer);
    static long release_d3d_index_buffer(D3DIndexBuffer * buffer);
    static long release_vertex_shader(D3DVertexShader * shader);
    static long release_pixel_shader(D3DPixelShader * shader);
    static long release_texture(D3DBaseTexture * texture, bool release_physical_memory);
    static long release_vertex_declaration(D3DVertexDeclaration * declaration);
    static long release_surface(D3DSurface * surface);
    static long release_all_d3d_resources(void);

private:
    static D3DDevice * m_d3d_device_ptr;
};

/* ---------- prototypes */

extern void * allocate_d3d_memory_tracked(unsigned long size, char const * description);
extern void free_d3d_memory_tracked(void * address);
extern void d3d_resource_tracker_output_allocated_resource_counts(void);
extern void * operator new(unsigned int size, char const * file, long line, enum e_operator_dummy dummy);

/* ---------- globals */

/* ---------- public code */

#endif // __RASTERIZER_D3D_ALLOCATIONS_H__
