/* ---------- headers */

#include "omaha\rasterizer\rasterizer_d3d_allocations.h"

#include <xgraphics.h>
#include <string.h>

#include "omaha\cseries\cseries.h"
#include "core\corelib\cseries\cseries_macros.h"
#include "core\corelib\cseries\cseries_asserts.h"
#include "core\corelib\cseries\cseries_events.h"
#include "foundation\baselib\errors\output\output_globals.h"
#include "foundation\baselib\memory\debug_memory\debug_memory_allocators.h"
#include "blamlib\cseries_xenon.h"
#include "omaha\rasterizer\rasterizer_xenon_d3d_helpers.h"

#ifndef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\rasterizer\\rasterizer_d3d_allocations.cpp"
#endif

/* ---------- constants */

/* ---------- definitions */

/* ---------- prototypes */

/* ---------- globals */

c_d3d_resource_tracker::s_allocation_info c_d3d_resource_tracker::m_allocated_vertex_declarations[c_d3d_resource_tracker::k_max_vertex_declarations];
c_d3d_resource_tracker::s_allocation_info c_d3d_resource_tracker::m_allocated_surfaces[c_d3d_resource_tracker::k_max_surfaces];
c_d3d_resource_tracker::s_allocation_info c_d3d_resource_tracker::m_allocated_textures[c_d3d_resource_tracker::k_max_textures];
c_d3d_resource_tracker::s_allocation_info c_d3d_resource_tracker::m_allocated_d3d_pixel_shaders[c_d3d_resource_tracker::k_max_pixel_shaders];
c_d3d_resource_tracker::s_allocation_info c_d3d_resource_tracker::m_allocated_d3d_vertex_shaders[c_d3d_resource_tracker::k_max_vertex_shaders];
c_d3d_resource_tracker::s_allocation_info c_d3d_resource_tracker::m_allocated_d3d_index_buffers[c_d3d_resource_tracker::k_max_index_buffers];
c_d3d_resource_tracker::s_allocation_info c_d3d_resource_tracker::m_allocated_d3d_vertex_buffers[c_d3d_resource_tracker::k_max_vertex_buffers];

D3DDevice * c_d3d_resource_allocator::m_d3d_device_ptr = NULL;
long c_d3d_resource_tracker::m_num_of_allocated_vertex_buffers = 0;
long c_d3d_resource_tracker::m_num_of_allocated_index_buffers = 0;
long c_d3d_resource_tracker::m_num_of_allocated_vertex_shaders = 0;
long c_d3d_resource_tracker::m_num_of_allocated_pixel_shaders = 0;
long c_d3d_resource_tracker::m_num_of_allocated_textures = 0;
long c_d3d_resource_tracker::m_num_of_allocated_surfaces = 0;
long c_d3d_resource_tracker::m_num_of_allocated_vertex_declarations = 0;
long c_d3d_resource_tracker::m_allocation_id_count = 0;

/* ---------- public code */

long c_d3d_resource_tracker::release_pixel_shaders_for_cache(void)
{
    long hr = 0;
    return hr;
}

long c_d3d_resource_tracker::release_vertex_shaders_for_cache(void)
{
    long hr = 0;
    return hr;
}

long c_d3d_resource_tracker::add_resource_helper(void * resource, s_allocation_info * allocations, long max_resources, long * count)
{
    assert_tag_debug_untracked_jul_11_2011(75, *count <= max_resources -1);
    allocations[*count].resource = resource;
    allocations[*count].allocation_id = m_allocation_id_count;
    *count += 1;
    m_allocation_id_count += 1;
    return *count;
}

long c_d3d_resource_tracker::remove_resource_helper(void const * resource, s_allocation_info * allocations, long * count)
{
    long found_index = NONE;
    for (long index = 0; index < *count; ++index)
    {
        if (allocations[index].resource == resource)
        {
            found_index = index;
            break;
        }
    }
    if (found_index != -1)
    {
        for (long shift_index = found_index; shift_index < *count - 1; ++shift_index)
        {
            memcpy(&allocations[shift_index], &allocations[shift_index + 1], sizeof(s_allocation_info));
        }
        *count -= 1;
        return *count;
    }
    else
    {
        return -1;
    }
}

long c_d3d_resource_tracker::add_vertex_shader(D3DVertexShader * shader)
{
    long result = add_resource_helper(shader, m_allocated_d3d_vertex_shaders, k_max_vertex_shaders, &m_num_of_allocated_vertex_shaders);
    return result;
}

long c_d3d_resource_tracker::add_pixel_shader(D3DPixelShader * shader)
{
    long result = add_resource_helper(shader, m_allocated_d3d_pixel_shaders, k_max_pixel_shaders, &m_num_of_allocated_pixel_shaders);
    return result;
}

long c_d3d_resource_tracker::add_vertex_buffer(D3DVertexBuffer * buffer)
{
    long result = add_resource_helper(buffer, m_allocated_d3d_vertex_buffers, k_max_vertex_buffers, &m_num_of_allocated_vertex_buffers);
    return result;
}

long c_d3d_resource_tracker::add_index_buffer(D3DIndexBuffer * buffer)
{
    long result = add_resource_helper(buffer, m_allocated_d3d_index_buffers, k_max_index_buffers, &m_num_of_allocated_index_buffers);
    return result;
}

long c_d3d_resource_tracker::add_texture(D3DBaseTexture * texture)
{
    long result = add_resource_helper(texture, m_allocated_textures, k_max_textures, &m_num_of_allocated_textures);
    return result;
}

long c_d3d_resource_tracker::add_surface(D3DSurface * surface)
{
    long result = add_resource_helper(surface, m_allocated_surfaces, k_max_surfaces, &m_num_of_allocated_surfaces);
    return result;
}

long c_d3d_resource_tracker::add_vertex_declaration(D3DVertexDeclaration * declaration)
{
    long result = add_resource_helper(declaration, m_allocated_vertex_declarations, k_max_vertex_declarations, &m_num_of_allocated_vertex_declarations);
    return result;
}

long c_d3d_resource_tracker::remove_vertex_shader(D3DVertexShader * shader)
{
    long result = remove_resource_helper(shader, m_allocated_d3d_vertex_shaders, &m_num_of_allocated_vertex_shaders);
    return result;
}

long c_d3d_resource_tracker::remove_pixel_shader(D3DPixelShader * shader)
{
    long result = remove_resource_helper(shader, m_allocated_d3d_pixel_shaders, &m_num_of_allocated_pixel_shaders);
    return result;
}

long c_d3d_resource_tracker::remove_vertex_buffer(D3DVertexBuffer * buffer)
{
    long result = remove_resource_helper(buffer, m_allocated_d3d_vertex_buffers, &m_num_of_allocated_vertex_buffers);
    return result;
}

long c_d3d_resource_tracker::remove_index_buffer(D3DIndexBuffer * buffer)
{
    long result = remove_resource_helper(buffer, m_allocated_d3d_index_buffers, &m_num_of_allocated_index_buffers);
    return result;
}

long c_d3d_resource_tracker::remove_texture(D3DBaseTexture * texture)
{
    long result = remove_resource_helper(texture, m_allocated_textures, &m_num_of_allocated_textures);
    return result;
}

long c_d3d_resource_tracker::remove_surface(D3DSurface * surface)
{
    long result = remove_resource_helper(surface, m_allocated_surfaces, &m_num_of_allocated_surfaces);
    return result;
}

long c_d3d_resource_tracker::remove_vertex_declaration(D3DVertexDeclaration * declaration)
{
    long result = remove_resource_helper(declaration, m_allocated_vertex_declarations, &m_num_of_allocated_vertex_declarations);
    return result;
}

long c_d3d_resource_tracker::release_all_allocated_vertex_shaders(void)
{
    long hr = 0;
    for (long index = 0; index < m_num_of_allocated_vertex_shaders; ++index)
    {
        hr |= static_cast<D3DResource *>(m_allocated_d3d_vertex_shaders[index].resource)->Release();
    }
    memset(m_allocated_d3d_vertex_shaders, 0, k_max_vertex_shaders * sizeof(void *));
    m_num_of_allocated_vertex_shaders = 0;
    return hr;
}

long c_d3d_resource_tracker::release_all_allocated_pixel_shaders(void)
{
    long hr = 0;
    for (long index = 0; index < m_num_of_allocated_pixel_shaders; ++index)
    {
        hr |= static_cast<D3DResource *>(m_allocated_d3d_pixel_shaders[index].resource)->Release();
    }
    memset(m_allocated_d3d_pixel_shaders, 0, k_max_pixel_shaders * sizeof(void *));
    m_num_of_allocated_pixel_shaders = 0;
    return hr;
}

long c_d3d_resource_tracker::release_all_allocated_vertex_buffers(void)
{
    long hr = 0;
    for (long index = 0; index < m_num_of_allocated_vertex_buffers; ++index)
    {
        hr |= static_cast<D3DResource *>(m_allocated_d3d_vertex_buffers[index].resource)->Release();
    }
    memset(m_allocated_d3d_vertex_buffers, 0, k_max_vertex_buffers * sizeof(void *));
    m_num_of_allocated_vertex_buffers = 0;
    return hr;
}

long c_d3d_resource_tracker::release_all_allocated_index_buffers(void)
{
    long hr = 0;
    for (long index = 0; index < m_num_of_allocated_index_buffers; ++index)
    {
        hr |= static_cast<D3DResource *>(m_allocated_d3d_index_buffers[index].resource)->Release();
    }
    memset(m_allocated_d3d_index_buffers, 0, k_max_index_buffers * sizeof(void *));
    m_num_of_allocated_index_buffers = 0;
    return hr;
}

void c_d3d_resource_allocator::set_d3d_device(D3DDevice * device)
{
    m_d3d_device_ptr = device;
}

long c_d3d_resource_allocator::create_d3d_vertex_buffer(
    unsigned int length,
    unsigned long usage,
    unsigned long fvf,
    unsigned long pool,
    D3DVertexBuffer ** out_buffer,
    void ** shared_handle)
{
    long hr = S_OK;
    if (m_d3d_device_ptr != NULL)
    {
        hr = m_d3d_device_ptr->CreateVertexBuffer(length, usage, fvf, static_cast<D3DPOOL>(pool), out_buffer, shared_handle);
        if (hr >= 0)
        {
            c_d3d_resource_tracker::add_vertex_buffer(*out_buffer);
        }
        else
        {
            static volatile long category = -1;
            s_event_properties properties = { _event_critical, 0, category };
            c_event_wrapper event_wrapper(&properties);
            if (event_query(&properties))
            {
                long event_id = event_wrapper.process("create_d3d_vertex_buffer failed");
                if (properties.category_index == -1)
                {
                    event_store_category(event_id, &category);
                }
            }
        }
    }
    return hr;
}

long c_d3d_resource_allocator::create_d3d_index_buffer(
    unsigned int length,
    unsigned long usage,
    _D3DFORMAT format,
    unsigned long pool,
    D3DIndexBuffer ** out_buffer,
    void ** shared_handle)
{
    long hr = S_OK;
    if (m_d3d_device_ptr != NULL)
    {
        hr = m_d3d_device_ptr->CreateIndexBuffer(length, usage, format, static_cast<D3DPOOL>(pool), out_buffer, shared_handle);
        if (hr >= 0)
        {
            c_d3d_resource_tracker::add_index_buffer(*out_buffer);
        }
        else
        {
            static volatile long category = -1;
            s_event_properties properties = { _event_critical, 0, category };
            c_event_wrapper event_wrapper(&properties);
            if (event_query(&properties))
            {
                long event_id = event_wrapper.process("create_d3d_index_buffer failed");
                if (properties.category_index == -1)
                {
                    event_store_category(event_id, &category);
                }
            }
        }
    }
    return hr;
}

long c_d3d_resource_allocator::create_vertex_shader(unsigned long const * function, D3DVertexShader ** out_shader)
{
    long hr = S_OK;
    if (m_d3d_device_ptr != NULL)
    {
        hr = m_d3d_device_ptr->CreateVertexShader(function, out_shader);
        if (hr >= 0)
        {
            c_d3d_resource_tracker::add_vertex_shader(*out_shader);
        }
        else
        {
            static volatile long category = -1;
            s_event_properties properties = { _event_error, 0, category };
            c_event_wrapper event_wrapper(&properties);
            if (event_query(&properties))
            {
                long event_id = event_wrapper.process("create_vertex_shader failed");
                if (properties.category_index == -1)
                {
                    event_store_category(event_id, &category);
                }
            }
        }
    }
    return hr;
}

long c_d3d_resource_allocator::create_pixel_shader(unsigned long const * function, D3DPixelShader ** out_shader)
{
    long hr = S_OK;
    if (m_d3d_device_ptr != NULL)
    {
        hr = m_d3d_device_ptr->CreatePixelShader(function, out_shader);
        if (hr >= 0)
        {
            c_d3d_resource_tracker::add_pixel_shader(*out_shader);
        }
        else
        {
            static volatile long category = -1;
            s_event_properties properties = { _event_error, 0, category };
            c_event_wrapper event_wrapper(&properties);
            if (event_query(&properties))
            {
                long event_id = event_wrapper.process("create_pixel_shader failed");
                if (properties.category_index == -1)
                {
                    event_store_category(event_id, &category);
                }
            }
        }
    }
    return hr;
}

long c_d3d_resource_allocator::create_vertex_declaration(_D3DVERTEXELEMENT9 const * elements, D3DVertexDeclaration ** out_declaration)
{
    long hr = S_OK;
    if (m_d3d_device_ptr != NULL)
    {
        hr = m_d3d_device_ptr->CreateVertexDeclaration(elements, out_declaration);
        if (hr >= 0)
        {
            c_d3d_resource_tracker::add_vertex_declaration(*out_declaration);
        }
        else
        {
            static volatile long category = -1;
            s_event_properties properties = { _event_error, 0, category };
            c_event_wrapper event_wrapper(&properties);
            if (event_query(&properties))
            {
                long event_id = event_wrapper.process("create_vertex_declaration failed");
                if (properties.category_index == -1)
                {
                    event_store_category(event_id, &category);
                }
            }
        }
    }
    return hr;
}

void * allocate_d3d_memory_tracked(unsigned long size, char const * description)
{
    void * memory = allocate_contiguous_memory_tracked_verbose(
        size,
        NULL,
        NONE,
        1028,
        1,
        __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__,
        396,
        "D3D",
        description,
        NULL);
    if (memory == NULL)
    {
        static volatile long category = -1;
        s_event_properties properties = { _event_critical, 0, category };
        if (event_query(&properties))
        {
            long event_id = event_process(&properties, "vwarn: '%s'", "allocate_d3d_memory_tracked failed");
            if (properties.category_index == -1)
            {
                event_store_category(event_id, &category);
            }
        }
        if (assert_is_debugger_present())
        {
            __debugbreak();
        }
    }
    return memory;
}

void free_d3d_memory_tracked(void * address)
{
    free_contiguous_memory_tracked_verbose(address, __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 406);
}

long c_d3d_resource_allocator::create_texture(
    unsigned int width,
    unsigned int height,
    unsigned int levels,
    unsigned long usage,
    _D3DFORMAT format,
    unsigned long pool,
    D3DTexture ** out_texture,
    unsigned long * out_size,
    unsigned char * preallocated_memory,
    unsigned long flags)
{
    long hr = S_OK;
    bool external_memory = (flags & 1) != 0;
    bool cpu_cached = external_memory && (flags & 2) == 0;
    unsigned long xg_usage = cpu_cached ? D3DUSAGE_CPU_CACHED_MEMORY : usage;
    xg_usage |= D3DUSAGE_RUNCOMMANDBUFFER_TIMESTAMP;
    D3DTexture * result_texture = new (__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 437, _operator_dummy) D3DTexture;
    unsigned int allocation_size = XGSetTextureHeader(width, height, levels, xg_usage, format, static_cast<D3DPOOL>(pool), 0, NONE, 0, result_texture, NULL, NULL);
    if (allocation_size > 0)
    {
        void * data = external_memory ? preallocated_memory : allocate_d3d_memory_tracked(allocation_size, "2d texture");
        if (data != NULL)
        {
            XGOffsetResourceAddress(result_texture, data);
            if (out_size != NULL)
            {
                *out_size = allocation_size;
            }
            if (!external_memory && preallocated_memory != NULL)
            {
                memcpy(data, preallocated_memory, allocation_size);
            }
            c_d3d_resource_tracker::add_texture(result_texture);
            *out_texture = result_texture;
        }
        else
        {
            if (false)
            {
                static volatile long category = -1;
                s_event_properties properties = { _event_critical, 0, category };
                if (event_query(&properties))
                {
                    long event_id = event_process(&properties, "vwarn: '%s'", "texture memory allocation failed");
                    if (properties.category_index == -1)
                    {
                        event_store_category(event_id, &category);
                    }
                }
                if (assert_is_debugger_present())
                {
                    __debugbreak();
                }
            }
        }
    }
    return hr;
}

long c_d3d_resource_allocator::create_cube_texture(
    unsigned int edge_length,
    unsigned int levels,
    unsigned long usage,
    _D3DFORMAT format,
    unsigned long pool,
    D3DCubeTexture ** out_texture,
    unsigned long * out_size,
    unsigned char * preallocated_memory,
    unsigned long flags)
{
    long hr = S_OK;
    bool external_memory = (flags & 1) != 0;
    unsigned long xg_usage = external_memory ? D3DUSAGE_CPU_CACHED_MEMORY : usage;
    xg_usage |= D3DUSAGE_RUNCOMMANDBUFFER_TIMESTAMP;
    D3DCubeTexture * result_texture = new (__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 492, _operator_dummy) D3DCubeTexture;
    unsigned int allocation_size = XGSetCubeTextureHeader(edge_length, levels, xg_usage, format, static_cast<D3DPOOL>(pool), 0, NONE, result_texture, NULL, NULL);
    if (allocation_size > 0)
    {
        external_memory = (flags & 1) != 0;
        void * data = external_memory ? preallocated_memory : allocate_d3d_memory_tracked(allocation_size, "cube texture");
        if (data != NULL)
        {
            XGOffsetResourceAddress(result_texture, data);
            if (out_size != NULL)
            {
                *out_size = allocation_size;
            }
            if (!external_memory && preallocated_memory != NULL)
            {
                memcpy(data, preallocated_memory, allocation_size);
            }
            c_d3d_resource_tracker::add_texture(result_texture);
            *out_texture = result_texture;
        }
        else
        {
            if (false)
            {
                static volatile long category = -1;
                s_event_properties properties = { _event_critical, 0, category };
                if (event_query(&properties))
                {
                    long event_id = event_process(&properties, "vwarn: '%s'", "texture memory allocation failed");
                    if (properties.category_index == -1)
                    {
                        event_store_category(event_id, &category);
                    }
                }
                if (assert_is_debugger_present())
                {
                    __debugbreak();
                }
            }
        }
    }
    return hr;
}

long c_d3d_resource_allocator::create_volume_texture(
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
    unsigned long flags)
{
    long hr = S_OK;
    bool external_memory = (flags & 1) != 0;
    unsigned long xg_usage = external_memory ? D3DUSAGE_CPU_CACHED_MEMORY : usage;
    xg_usage |= D3DUSAGE_RUNCOMMANDBUFFER_TIMESTAMP;
    D3DVolumeTexture * result_texture = new (__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 552, _operator_dummy) D3DVolumeTexture;
    unsigned int allocation_size = XGSetVolumeTextureHeader(width, height, depth, levels, xg_usage, format, static_cast<D3DPOOL>(pool), 0, NONE, result_texture, NULL, NULL);
    if (allocation_size > 0)
    {
        external_memory = (flags & 1) != 0;
        void * data = external_memory ? preallocated_memory : allocate_d3d_memory_tracked(allocation_size, "volume texture");
        if (data != NULL)
        {
            XGOffsetResourceAddress(result_texture, data);
            if (out_size != NULL)
            {
                *out_size = allocation_size;
            }
            if (!external_memory && preallocated_memory != NULL)
            {
                memcpy(data, preallocated_memory, allocation_size);
            }
            c_d3d_resource_tracker::add_texture(result_texture);
            *out_texture = result_texture;
        }
        else
        {
            if (false)
            {
                static volatile long category = -1;
                s_event_properties properties = { _event_critical, 0, category };
                if (event_query(&properties))
                {
                    long event_id = event_process(&properties, "vwarn: '%s'", "texture memory allocation failed");
                    if (properties.category_index == -1)
                    {
                        event_store_category(event_id, &category);
                    }
                }
                if (assert_is_debugger_present())
                {
                    __debugbreak();
                }
            }
        }
    }
    return hr;
}

long c_d3d_resource_allocator::create_depth_stencil_surface(
    unsigned int width,
    unsigned int height,
    _D3DFORMAT format,
    _D3DMULTISAMPLE_TYPE multi_sample,
    unsigned long multi_sample_quality,
    int discard,
    D3DSurface ** out_surface,
    void const * parameters)
{
    long hr = S_OK;
    if (m_d3d_device_ptr != NULL)
    {
        hr = m_d3d_device_ptr->CreateDepthStencilSurface(
            width,
            height,
            format,
            multi_sample,
            multi_sample_quality,
            discard,
            out_surface,
            static_cast<D3DSURFACE_PARAMETERS const *>(parameters));
        if (hr >= 0)
        {
            c_d3d_resource_tracker::add_surface(*out_surface);
        }
    }
    return hr;
}

long c_d3d_resource_allocator::create_render_target(
    unsigned int width,
    unsigned int height,
    _D3DFORMAT format,
    _D3DMULTISAMPLE_TYPE multi_sample,
    unsigned long multi_sample_quality,
    int lockable,
    D3DSurface ** out_surface,
    void const * parameters)
{
    long hr = S_OK;
    if (m_d3d_device_ptr != NULL)
    {
        hr = m_d3d_device_ptr->CreateRenderTarget(
            width,
            height,
            format,
            multi_sample,
            multi_sample_quality,
            lockable,
            out_surface,
            static_cast<D3DSURFACE_PARAMETERS const *>(parameters));
        if (hr >= 0)
        {
            c_d3d_resource_tracker::add_surface(*out_surface);
        }
    }
    return hr;
}

long c_d3d_resource_allocator::create_array_texture(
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
    unsigned long flags)
{
    long hr = S_OK;
    D3DArrayTexture * result_texture = new (__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 652, _operator_dummy) D3DArrayTexture;
    unsigned long xg_usage = usage;
    xg_usage |= D3DUSAGE_RUNCOMMANDBUFFER_TIMESTAMP;
    unsigned int allocation_size = XGSetArrayTextureHeader(width, height, array_size, levels, xg_usage, format, static_cast<D3DPOOL>(pool), 0, NONE, 0, result_texture, NULL, NULL);
    if (allocation_size > 0)
    {
        bool external_memory = (flags & 1) != 0;
        void * data = external_memory ? preallocated_memory : allocate_d3d_memory_tracked(allocation_size, "array texture");
        if (data != NULL)
        {
            XGOffsetResourceAddress(result_texture, data);
            if (out_size != NULL)
            {
                *out_size = allocation_size;
            }
            if (!external_memory && preallocated_memory != NULL)
            {
                memcpy(data, preallocated_memory, allocation_size);
            }
            c_d3d_resource_tracker::add_texture(result_texture);
            *out_texture = result_texture;
        }
        else
        {
            if (false)
            {
                static volatile long category = -1;
                s_event_properties properties = { _event_critical, 0, category };
                if (event_query(&properties))
                {
                    long event_id = event_process(&properties, "vwarn: '%s'", "texture memory allocation failed");
                    if (properties.category_index == -1)
                    {
                        event_store_category(event_id, &category);
                    }
                }
                if (assert_is_debugger_present())
                {
                    __debugbreak();
                }
            }
        }
    }
    return hr;
}

long c_d3d_resource_allocator::create_off_screen_plain_surface(
    unsigned int width,
    unsigned int height,
    _D3DFORMAT format,
    D3DSurface ** out_surface)
{
    return S_OK;
}

void c_d3d_resource_allocator::verify_d3d_resource_is_unlocked(D3DResource * d3d_resource)
{
    assert_tag_debug_untracked_jul_11_2011(883, !d3d_resource_is_locked_volatile(d3d_resource));
}

long c_d3d_resource_allocator::release_d3d_vertex_buffer(D3DVertexBuffer * buffer)
{
    long hr = S_OK;
    if (buffer != NULL)
    {
        verify_d3d_resource_is_unlocked(buffer);
        long remaining = c_d3d_resource_tracker::remove_vertex_buffer(buffer);
        if (remaining == NONE)
        {
            static volatile long category = -1;
            s_event_properties properties = { _event_warning, 0, category };
            c_event_wrapper event_wrapper(&properties);
            if (event_query(&properties))
            {
                long event_id = event_wrapper.process("vertex buffer %x not found in resource tracker", buffer);
                if (properties.category_index == -1)
                {
                    event_store_category(event_id, &category);
                }
            }
        }
        hr = buffer->Release();
    }
    return hr;
}

long c_d3d_resource_allocator::release_d3d_index_buffer(D3DIndexBuffer * buffer)
{
    long hr = S_OK;
    if (buffer != NULL)
    {
        verify_d3d_resource_is_unlocked(buffer);
        long remaining = c_d3d_resource_tracker::remove_index_buffer(buffer);
        if (remaining == NONE)
        {
            static volatile long category = -1;
            s_event_properties properties = { _event_warning, 0, category };
            c_event_wrapper event_wrapper(&properties);
            if (event_query(&properties))
            {
                long event_id = event_wrapper.process("index buffer %x not found in resource tracker", buffer);
                if (properties.category_index == -1)
                {
                    event_store_category(event_id, &category);
                }
            }
        }
        hr = buffer->Release();
    }
    return hr;
}

long c_d3d_resource_allocator::release_vertex_shader(D3DVertexShader * shader)
{
    long hr = S_OK;
    if (shader != NULL)
    {
        verify_d3d_resource_is_unlocked(shader);
        long remaining = c_d3d_resource_tracker::remove_vertex_shader(shader);
        if (remaining == NONE)
        {
            static volatile long category = -1;
            s_event_properties properties = { _event_warning, 0, category };
            c_event_wrapper event_wrapper(&properties);
            if (event_query(&properties))
            {
                long event_id = event_wrapper.process("vertex shader %x not found in resource tracker", shader);
                if (properties.category_index == -1)
                {
                    event_store_category(event_id, &category);
                }
            }
        }
        hr = shader->Release();
    }
    return hr;
}

long c_d3d_resource_allocator::release_pixel_shader(D3DPixelShader * shader)
{
    long hr = S_OK;
    if (shader != NULL)
    {
        verify_d3d_resource_is_unlocked(shader);
        long remaining = c_d3d_resource_tracker::remove_pixel_shader(shader);
        if (remaining == NONE)
        {
            static volatile long category = -1;
            s_event_properties properties = { _event_warning, 0, category };
            c_event_wrapper event_wrapper(&properties);
            if (event_query(&properties))
            {
                long event_id = event_wrapper.process("pixel shader %x not found in resource tracker", shader);
                if (properties.category_index == -1)
                {
                    event_store_category(event_id, &category);
                }
            }
        }
        hr = shader->Release();
    }
    return hr;
}

long c_d3d_resource_allocator::release_texture(D3DBaseTexture * texture, bool release_physical_memory)
{
    long hr = S_OK;
    if (texture != NULL)
    {
        verify_d3d_resource_is_unlocked(texture);
        long remaining = c_d3d_resource_tracker::remove_texture(texture);
        if (remaining == NONE)
        {
            static volatile long category = -1;
            s_event_properties properties = { _event_warning, 0, category };
            c_event_wrapper event_wrapper(&properties);
            if (event_query(&properties))
            {
                long event_id = event_wrapper.process("texture %x not found in resource tracker", texture);
                if (properties.category_index == -1)
                {
                    event_store_category(event_id, &category);
                }
            }
        }
        if ((texture->Common & D3DCOMMON_D3DCREATED) == 0)
        {
            if (release_physical_memory)
            {
                D3DBaseTexture * base_texture = texture;
                void * physical_address = reinterpret_cast<void *>(base_texture->Format.BaseAddress << 12);
                free_d3d_memory_tracked(physical_address);
            }
            delete texture;
        }
        else
        {
            hr = texture->Release();
        }
    }
    return hr;
}

long c_d3d_resource_allocator::release_vertex_declaration(D3DVertexDeclaration * declaration)
{
    long hr = S_OK;
    if (declaration != NULL)
    {
        verify_d3d_resource_is_unlocked(declaration);
        long remaining = c_d3d_resource_tracker::remove_vertex_declaration(declaration);
        if (remaining == NONE)
        {
            static volatile long category = -1;
            s_event_properties properties = { _event_warning, 0, category };
            c_event_wrapper event_wrapper(&properties);
            if (event_query(&properties))
            {
                long event_id = event_wrapper.process("vertex declaration %x not found in resource tracker", declaration);
                if (properties.category_index == -1)
                {
                    event_store_category(event_id, &category);
                }
            }
        }
        hr = declaration->Release();
    }
    return hr;
}

long c_d3d_resource_allocator::release_surface(D3DSurface * surface)
{
    long hr = S_OK;
    if (surface != NULL)
    {
        verify_d3d_resource_is_unlocked(surface);
        c_d3d_resource_tracker::remove_surface(surface);
        hr = surface->Release();
    }
    return hr;
}

long c_d3d_resource_tracker::release_all_allocated_surfaces(void)
{
    long hr = 0;
    for (long index = 0; index < m_num_of_allocated_surfaces; ++index)
    {
        hr |= static_cast<D3DResource *>(m_allocated_surfaces[index].resource)->Release();
    }
    memset(m_allocated_surfaces, 0, k_max_surfaces * sizeof(void *));
    m_num_of_allocated_surfaces = 0;
    return hr;
}

long c_d3d_resource_tracker::release_all_allocated_textures(void)
{
    long hr = 0;
    for (long index = 0; index < m_num_of_allocated_textures; ++index)
    {
        hr |= static_cast<D3DResource *>(m_allocated_textures[index].resource)->Release();
    }
    memset(m_allocated_textures, 0, k_max_textures * sizeof(void *));
    m_num_of_allocated_textures = 0;
    return hr;
}

long c_d3d_resource_tracker::release_all_allocated_vertex_declarations(void)
{
    long hr = 0;
    for (long index = 0; index < m_num_of_allocated_vertex_declarations; ++index)
    {
        hr |= static_cast<D3DResource *>(m_allocated_vertex_declarations[index].resource)->Release();
    }
    memset(m_allocated_vertex_declarations, 0, k_max_vertex_declarations * sizeof(void *));
    m_num_of_allocated_vertex_declarations = 0;
    return hr;
}

void c_d3d_resource_tracker::get_allocated_resource_counts(
    long * out_vertex_shaders,
    long * out_pixel_shaders,
    long * out_vertex_buffers,
    long * out_index_buffers,
    long * out_surfaces,
    long * out_textures,
    long * out_vertex_declarations)
{
    if (out_vertex_shaders != NULL)
    {
        *out_vertex_shaders = m_num_of_allocated_vertex_shaders;
    }
    if (out_pixel_shaders != NULL)
    {
        *out_pixel_shaders = m_num_of_allocated_pixel_shaders;
    }
    if (out_vertex_buffers != NULL)
    {
        *out_vertex_buffers = m_num_of_allocated_vertex_buffers;
    }
    if (out_index_buffers != NULL)
    {
        *out_index_buffers = m_num_of_allocated_index_buffers;
    }
    if (out_surfaces != NULL)
    {
        *out_surfaces = m_num_of_allocated_surfaces;
    }
    if (out_textures != NULL)
    {
        *out_textures = m_num_of_allocated_textures;
    }
    if (out_vertex_declarations != NULL)
    {
        *out_vertex_declarations = m_num_of_allocated_vertex_declarations;
    }
}

void d3d_resource_tracker_output_allocated_resource_counts(void)
{
    long vertex_shaders = NONE;
    long pixel_shaders = NONE;
    long vertex_buffers = NONE;
    long index_buffers = NONE;
    long surfaces = NONE;
    long textures = NONE;
    long vertex_declarations = NONE;
    c_d3d_resource_tracker::get_allocated_resource_counts(
        &vertex_shaders,
        &pixel_shaders,
        &vertex_buffers,
        &index_buffers,
        &surfaces,
        &textures,
        &vertex_declarations);
    if (vertex_shaders == 0 &&
        pixel_shaders == 0 &&
        vertex_buffers == 0 &&
        index_buffers == 0 &&
        surfaces == 0 &&
        textures == 0 &&
        vertex_declarations == 0)
    {
        static volatile long category = -1;
        s_event_properties properties = { _event_message, 0, category };
        c_event_wrapper event_wrapper(&properties);
        if (event_query(&properties))
        {
            long event_id = event_wrapper.process("RESOURCES released all!\n");
            if (properties.category_index == -1)
            {
                event_store_category(event_id, &category);
            }
        }
        return;
    }
    {
        static volatile long category = -1;
        s_event_properties properties = { _event_warning, 0, category };
        c_event_wrapper event_wrapper(&properties);
        if (event_query(&properties))
        {
            long event_id = event_wrapper.process("RESOURCES:            COUNT:\n");
            if (properties.category_index == -1)
            {
                event_store_category(event_id, &category);
            }
        }
    }
    {
        static volatile long category = -1;
        s_event_properties properties = { _event_warning, 0, category };
        c_event_wrapper event_wrapper(&properties);
        if (event_query(&properties))
        {
            long event_id = event_wrapper.process("vertex_shaders        %d\n", vertex_shaders);
            if (properties.category_index == -1)
            {
                event_store_category(event_id, &category);
            }
        }
    }
    {
        static volatile long category = -1;
        s_event_properties properties = { _event_warning, 0, category };
        c_event_wrapper event_wrapper(&properties);
        if (event_query(&properties))
        {
            long event_id = event_wrapper.process("pixel_shaders         %d\n", pixel_shaders);
            if (properties.category_index == -1)
            {
                event_store_category(event_id, &category);
            }
        }
    }
    {
        static volatile long category = -1;
        s_event_properties properties = { _event_warning, 0, category };
        c_event_wrapper event_wrapper(&properties);
        if (event_query(&properties))
        {
            long event_id = event_wrapper.process("vertex_buffers        %d\n", vertex_buffers);
            if (properties.category_index == -1)
            {
                event_store_category(event_id, &category);
            }
        }
    }
    {
        static volatile long category = -1;
        s_event_properties properties = { _event_warning, 0, category };
        c_event_wrapper event_wrapper(&properties);
        if (event_query(&properties))
        {
            long event_id = event_wrapper.process("index_buffers         %d\n", index_buffers);
            if (properties.category_index == -1)
            {
                event_store_category(event_id, &category);
            }
        }
    }
    {
        static volatile long category = -1;
        s_event_properties properties = { _event_warning, 0, category };
        c_event_wrapper event_wrapper(&properties);
        if (event_query(&properties))
        {
            long event_id = event_wrapper.process("surfaces              %d\n", surfaces);
            if (properties.category_index == -1)
            {
                event_store_category(event_id, &category);
            }
        }
    }
    {
        static volatile long category = -1;
        s_event_properties properties = { _event_warning, 0, category };
        c_event_wrapper event_wrapper(&properties);
        if (event_query(&properties))
        {
            long event_id = event_wrapper.process("textures              %d\n", textures);
            if (properties.category_index == -1)
            {
                event_store_category(event_id, &category);
            }
        }
    }
    {
        static volatile long category = -1;
        s_event_properties properties = { _event_warning, 0, category };
        c_event_wrapper event_wrapper(&properties);
        if (event_query(&properties))
        {
            long event_id = event_wrapper.process("vertex_declarations   %d\n", vertex_declarations);
            if (properties.category_index == -1)
            {
                event_store_category(event_id, &category);
            }
        }
    }
    output_message("RESOURCES:            COUNT:\n");
    output_message("vertex_shaders        %d\n", vertex_shaders);
    output_message("pixel_shaders         %d\n", pixel_shaders);
    output_message("vertex_buffers        %d\n", vertex_buffers);
    output_message("index_buffers         %d\n", index_buffers);
    output_message("surfaces              %d\n", surfaces);
    output_message("textures              %d\n", textures);
    output_message("vertex_declarations   %d\n", vertex_declarations);
}

long c_d3d_resource_allocator::release_all_d3d_resources(void)
{
    long hr = S_OK;
    hr |= c_d3d_resource_tracker::release_all_allocated_vertex_shaders();
    hr |= c_d3d_resource_tracker::release_all_allocated_pixel_shaders();
    hr |= c_d3d_resource_tracker::release_all_allocated_vertex_buffers();
    hr |= c_d3d_resource_tracker::release_all_allocated_index_buffers();
    hr |= c_d3d_resource_tracker::release_all_allocated_surfaces();
    hr |= c_d3d_resource_tracker::release_all_allocated_textures();
    hr |= c_d3d_resource_tracker::release_all_allocated_vertex_declarations();
    return hr;
}

void * operator new(unsigned int size, char const * file, long line, enum e_operator_dummy dummy)
{
    return debug_malloc(size, _debug_memory_none, file, line, NONE, NULL, NULL, NULL);
}
