#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\rasterizer\\rasterizer_primitives.cpp"

/* ---------- headers */

#include "omaha\cseries\cseries.h"
#include "core\corelib\cseries\cseries_asserts.h"
#include "core\corelib\cseries\cseries_macros.h"
#include "omaha\rasterizer\rasterizer_primitives.h"

/* ---------- constants */

/* ---------- definitions */

/* ---------- prototypes */

/* ---------- globals */

D3DPRIMITIVETYPE g_primitive_types[k_primitive_type_count] =
{
    D3DPT_POINTLIST,
    D3DPT_LINELIST,
    D3DPT_LINESTRIP,
    D3DPT_TRIANGLELIST,
    D3DPT_TRIANGLEFAN,
    D3DPT_TRIANGLESTRIP,
    D3DPT_QUADLIST,
    D3DPT_RECTLIST,
};

D3DTESSPRIMITIVETYPE g_tessellation_primitive_types[9] =
{
    (D3DTESSPRIMITIVETYPE)2,
    (D3DTESSPRIMITIVETYPE)3,
    (D3DTESSPRIMITIVETYPE)4,
    (D3DTESSPRIMITIVETYPE)5,
    (D3DTESSPRIMITIVETYPE)6,
    (D3DTESSPRIMITIVETYPE)13,
    (D3DTESSPRIMITIVETYPE)16,
    (D3DTESSPRIMITIVETYPE)17,
    (D3DTESSPRIMITIVETYPE)18,
};

/* ---------- public code */

void c_rasterizer::draw_primitive(e_primitive_type type, long start_vertex, long primitive_count)
{
    g_device->SetIndices(0);
    vassert_tag_debug_untracked_jul_11_2011(57, g_device->DrawPrimitive(g_primitive_types[type], start_vertex, primitive_count) == S_OK, "g_device->DrawPrimitive(g_primitive_types[type], start_vertex, primitive_count)");
}

void c_rasterizer::draw_primitive_up(e_primitive_type type, unsigned long primitive_count, void const * vertex_data, unsigned long vertex_stride)
{
    vassert_tag_debug_untracked_jul_11_2011(66, g_device->DrawPrimitiveUP(g_primitive_types[type], primitive_count, vertex_data, vertex_stride) == S_OK, "g_device->DrawPrimitiveUP(g_primitive_types[type], primitive_count, vertex_data, vertex_stride)");
}

void c_rasterizer::draw_vertices(e_primitive_type type, long start_vertex, long vertex_count)
{
    g_device->SetIndices(0);
    vassert_tag_debug_untracked_jul_11_2011(77, g_device->DrawVertices(g_primitive_types[type], start_vertex, vertex_count) == S_OK, "g_device->DrawVertices(g_primitive_types[type], start_vertex, vertex_count)");
}

void c_rasterizer::primitive_reset_enable(bool enable)
{
    g_device->SetRenderState(D3DRS_PRIMITIVERESETENABLE, enable);
}

void c_rasterizer::draw_indexed_primitive(c_rasterizer_index_buffer const * indices, long base_vertex_index, long num_vertices, long min_index, long index_count)
{
    long triangle_count = (indices->get_primitive_type() == _primitive_type_triangle_strip) ? (index_count - 2) : (index_count / 3);
    assert_tag_debug_untracked_jul_11_2011(100, indices->get_primitive_type()==_primitive_type_triangle_strip||indices->get_primitive_type()==_primitive_type_triangle_list);
    vassert_tag_debug_untracked_jul_11_2011(102, g_device->SetIndices(indices->get_d3d_buffer()) == S_OK, "g_device->SetIndices(indices->get_d3d_buffer())");
    vassert_tag_debug_untracked_jul_11_2011(104, g_device->DrawIndexedPrimitive(g_primitive_types[indices->get_primitive_type()], base_vertex_index, 0, num_vertices, min_index, triangle_count) == S_OK, "g_device->DrawIndexedPrimitive(g_primitive_types[indices->get_primitive_type()], base_vertex_index, 0, num_vertices, min_index, triangle_count)");
}

e_primitive_type c_rasterizer_index_buffer::get_primitive_type(void) const
{
    return static_cast<e_primitive_type>(m_primitive_type);
}

D3DPRIMITIVETYPE rasterizer_get_platform_primitive_type(e_primitive_type primitive_type)
{
    assert_tag_debug_untracked_jul_11_2011(110, VALID_INDEX(primitive_type, NUMBEROF(g_primitive_types)));
    return g_primitive_types[primitive_type];
}

void c_rasterizer::draw_indexed_tessellated_primitive(c_rasterizer_index_buffer const * indices, e_tessellation_primitive_type tessellation_primitive_type, long base_vertex_index, long min_index, long index_count)
{
    D3DIndexBuffer * d3d_index_buffer_ptr;

    if (tessellation_primitive_type == k_tessellation_primitive_type_7)
    {
        D3DIndexBuffer d3d_index_buffer;
        D3DIndexBuffer * local_ptr = &d3d_index_buffer;
        D3DIndexBuffer const * source_buffer = indices->get_d3d_buffer();

        XGSetIndexBufferHeader(index_count * 3 * sizeof(unsigned long), 0, static_cast<D3DFORMAT>(6), static_cast<D3DPOOL>(0), 0, local_ptr);
        XGOffsetResourceAddress(local_ptr, reinterpret_cast<void *>(source_buffer->Address + min_index * 4));
        d3d_index_buffer_ptr = local_ptr;

        vassert_tag_debug_untracked_jul_11_2011(135, g_device->SetIndices(d3d_index_buffer_ptr) == S_OK, "g_device->SetIndices(d3d_index_buffer_ptr)");
        vassert_tag_debug_untracked_jul_11_2011(136, g_device->DrawIndexedTessellatedPrimitive(g_tessellation_primitive_types[tessellation_primitive_type], base_vertex_index, 0, index_count) == S_OK, "g_device->DrawIndexedTessellatedPrimitive(g_tessellation_primitive_types[tessellation_primitive_type], base_vertex_index, 0, index_count)");
        vassert_tag_debug_untracked_jul_11_2011(137, g_device->SetIndices(0) == S_OK, "g_device->SetIndices(0)");
    }
    else
    {
        d3d_index_buffer_ptr = indices->get_d3d_buffer();

        vassert_tag_debug_untracked_jul_11_2011(142, g_device->SetIndices(d3d_index_buffer_ptr) == S_OK, "g_device->SetIndices(d3d_index_buffer_ptr)");
        vassert_tag_debug_untracked_jul_11_2011(143, g_device->DrawIndexedTessellatedPrimitive(g_tessellation_primitive_types[tessellation_primitive_type], base_vertex_index, min_index, index_count) == S_OK, "g_device->DrawIndexedTessellatedPrimitive(g_tessellation_primitive_types[tessellation_primitive_type], base_vertex_index, min_index, index_count)");
        vassert_tag_debug_untracked_jul_11_2011(144, g_device->SetIndices(0) == S_OK, "g_device->SetIndices(0)");
    }
}

/* ---------- private code */

/* ---------- reverse engineering */

// enum _D3DPRIMITIVETYPE *g_primitive_types; // "?g_primitive_types@@3PAW4_D3DPRIMITIVETYPE@@A"
// enum _D3DTESSPRIMITIVETYPE *g_tessellation_primitive_types; // "?g_tessellation_primitive_types@@3PAW4_D3DTESSPRIMITIVETYPE@@A"

// public: static void c_rasterizer::draw_primitive(enum e_primitive_type, long, long);
// public: static void c_rasterizer::draw_primitive_up(enum e_primitive_type, unsigned long, void const *, unsigned long);
// public: static void c_rasterizer::draw_vertices(enum e_primitive_type, long, long);
// public: static void c_rasterizer::primitive_reset_enable(bool);
// public: static void c_rasterizer::draw_indexed_primitive(class c_rasterizer_index_buffer const *, long, long, long, long);
// public: enum e_primitive_type c_rasterizer_index_buffer::get_primitive_type(void) const;
// enum _D3DPRIMITIVETYPE rasterizer_get_platform_primitive_type(enum e_primitive_type);
// public: static void c_rasterizer::draw_indexed_tessellated_primitive(class c_rasterizer_index_buffer const *, enum e_tessellation_primitive_type, long, long, long);
// D3DDevice_SetRenderState;
// public: long D3DDevice::DrawVertices(enum _D3DPRIMITIVETYPE, unsigned int, unsigned int);
// public: long D3DDevice::DrawIndexedPrimitive(enum _D3DPRIMITIVETYPE, int, unsigned int, unsigned int, unsigned int, unsigned int);
// public: long D3DDevice::DrawIndexedTessellatedPrimitive(enum _D3DTESSPRIMITIVETYPE, int, unsigned int, unsigned int);

//public: static void c_rasterizer::draw_primitive(enum e_primitive_type, long, long)
//{
//    mangled_ppc("?draw_primitive@c_rasterizer@@SAXW4e_primitive_type@@JJ@Z");
//};

//public: static void c_rasterizer::draw_primitive_up(enum e_primitive_type, unsigned long, void const *, unsigned long)
//{
//    mangled_ppc("?draw_primitive_up@c_rasterizer@@SAXW4e_primitive_type@@KPBXK@Z");
//};

//public: static void c_rasterizer::draw_vertices(enum e_primitive_type, long, long)
//{
//    mangled_ppc("?draw_vertices@c_rasterizer@@SAXW4e_primitive_type@@JJ@Z");
//};

//public: static void c_rasterizer::primitive_reset_enable(bool)
//{
//    mangled_ppc("?primitive_reset_enable@c_rasterizer@@SAX_N@Z");
//};

//public: static void c_rasterizer::draw_indexed_primitive(class c_rasterizer_index_buffer const *, long, long, long, long)
//{
//    mangled_ppc("?draw_indexed_primitive@c_rasterizer@@SAXPBVc_rasterizer_index_buffer@@JJJJ@Z");
//};

//public: enum e_primitive_type c_rasterizer_index_buffer::get_primitive_type(void) const
//{
//    mangled_ppc("?get_primitive_type@c_rasterizer_index_buffer@@QBA?AW4e_primitive_type@@XZ");
//};

//enum _D3DPRIMITIVETYPE rasterizer_get_platform_primitive_type(enum e_primitive_type)
//{
//    mangled_ppc("?rasterizer_get_platform_primitive_type@@YA?AW4_D3DPRIMITIVETYPE@@W4e_primitive_type@@@Z");
//};

//public: static void c_rasterizer::draw_indexed_tessellated_primitive(class c_rasterizer_index_buffer const *, enum e_tessellation_primitive_type, long, long, long)
//{
//    mangled_ppc("?draw_indexed_tessellated_primitive@c_rasterizer@@SAXPBVc_rasterizer_index_buffer@@W4e_tessellation_primitive_type@@JJJ@Z");
//};

//D3DDevice_SetRenderState
//{
//    mangled_ppc("D3DDevice_SetRenderState");
//};

//public: long D3DDevice::DrawVertices(enum _D3DPRIMITIVETYPE, unsigned int, unsigned int)
//{
//    mangled_ppc("?DrawVertices@D3DDevice@@QAAJW4_D3DPRIMITIVETYPE@@II@Z");
//};

//public: long D3DDevice::DrawIndexedPrimitive(enum _D3DPRIMITIVETYPE, int, unsigned int, unsigned int, unsigned int, unsigned int)
//{
//    mangled_ppc("?DrawIndexedPrimitive@D3DDevice@@QAAJW4_D3DPRIMITIVETYPE@@HIIII@Z");
//};

//public: long D3DDevice::DrawIndexedTessellatedPrimitive(enum _D3DTESSPRIMITIVETYPE, int, unsigned int, unsigned int)
//{
//    mangled_ppc("?DrawIndexedTessellatedPrimitive@D3DDevice@@QAAJW4_D3DTESSPRIMITIVETYPE@@HII@Z");
//};

