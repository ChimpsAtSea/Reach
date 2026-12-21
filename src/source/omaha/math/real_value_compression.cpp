/* ---------- headers */

#include "omaha\math\real_value_compression.h"
#include "core\corelib\cseries\cseries_asserts.h"
#include "core\corelib\cseries\cseries_events.h"
#include "baselib\system_time_xenon.h"
#include "omaha\cseries\cseries_strings.h"

#define XMASSERT(Expression) ((VOID)((Expression) || (XMAssert(#Expression, "C:\\SD\\Reach\\Publishing\\Main\\external_libraries\\xdk\\include\\xbox\\xnamathconvert.inl", __LINE__), 0)))
#include <xtl.h>
#include <xnamath.h>

#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\math\\real_value_compression.cpp"

/* ---------- constants */

#define NONE (-1)
#define PIN(x, lo, hi) __min(__max((x), (lo)), (hi))
#define ROUND(x) ((x) + (real_sgn(x) * 0.5f))

/* ---------- public code */

void c_dword_unit_vector::get_real_vector3d(vector3d * vector) const
{
    uncompress_DHenN3_to_real_vector3d_normalized(m_value, vector);
    normalize3d(vector);
}

void c_dword_unit_vector::set_real_vector3d(vector3d const * vector)
{
    m_value = compress_real_vector3d_normalized_to_DHenN3(vector);
}

unsigned long c_dword_unit_vector::get_raw_long(void) const
{
    return m_value;
}

void c_word_quantized_position::get_real_point3d(real_rectangle3d const * bounds, real_point3d * point) const
{
    real delta_x = bounds->x1 - bounds->x0;
    real delta_y = bounds->y1 - bounds->y0;
    real delta_z = bounds->z1 - bounds->z0;
    ::set_real_point3d(point, bounds->x0, bounds->y0, bounds->z0);
    if (delta_x > 0.0f)
    {
        point->x = bounds->x0 + (((real)m_x / 65535.0f) * delta_x);
    }
    if (delta_y > 0.0f)
    {
        point->y = bounds->y0 + (((real)m_y / 65535.0f) * delta_y);
    }
    if (delta_z > 0.0f)
    {
        point->z = bounds->z0 + (((real)m_z / 65535.0f) * delta_z);
    }
}

void c_word_quantized_position::set_real_point3d(real_rectangle3d const * bounds, real_point3d const * point)
{
    real delta_x = bounds->x1 - bounds->x0;
    real delta_y = bounds->y1 - bounds->y0;
    real delta_z = bounds->z1 - bounds->z0;
    m_z = 0;
    m_y = 0;
    m_x = 0;
    if (delta_x > 0.0f)
    {
        m_x = (unsigned short)(PIN((point->x - bounds->x0) / delta_x, 0.0f, 1.0f) * 65535.0f);
    }
    if (delta_y > 0.0f)
    {
        m_y = (unsigned short)(PIN((point->y - bounds->y0) / delta_y, 0.0f, 1.0f) * 65535.0f);
    }
    if (delta_z > 0.0f)
    {
        m_z = (unsigned short)(PIN((point->z - bounds->z0) / delta_z, 0.0f, 1.0f) * 65535.0f);
    }
}

void c_short_quaternion::get_real_quaternion(real32_quaternion * quaternion) const
{
    quaternion->v.i = (real)m_i / 32767.0f;
    quaternion->v.j = (real)m_j / 32767.0f;
    quaternion->v.k = (real)m_k / 32767.0f;
    quaternion->w = (real)m_w / 32767.0f;
    quaternion_normalize(quaternion);
    vassert_tag_debug_untracked_jul_11_2011(
        92,
        valid_real_quaternion(quaternion),
        c_string_builder("%s: assert_valid_real_quaternion(%f, %f, %f / %f)", "quaternion", quaternion->v.i, quaternion->v.j, quaternion->v.k, quaternion->w));
}

void c_short_quaternion::set_real_quaternion(real32_quaternion * quaternion)
{
    quaternion_normalize(quaternion);
    vassert_tag_debug_untracked_jul_11_2011(
        99,
        valid_real_quaternion(quaternion),
        c_string_builder("%s: assert_valid_real_quaternion(%f, %f, %f / %f)", "quaternion", quaternion->v.i, quaternion->v.j, quaternion->v.k, quaternion->w));
    m_i = (short)(quaternion->v.i * 32767.0f);
    m_j = (short)(quaternion->v.j * 32767.0f);
    m_k = (short)(quaternion->v.k * 32767.0f);
    m_w = (short)(quaternion->w * 32767.0f);
}

void c_short_quaternion::get_real_matrix4x3(real_matrix4x3 * matrix) const
{
    real32_quaternion q;
    get_real_quaternion(&q);
    matrix4x3_rotation_from_quaternion(matrix, &q);
}

void c_short_quaternion::set_real_matrix4x3(real_matrix4x3 const * matrix)
{
    real32_quaternion q;
    matrix3x3_rotation_to_quaternion(&matrix->matrix3x3, &q);
    set_real_quaternion(&q);
}

unsigned char compress_real_to_int8(real z)
{
    assert_tag_debug_untracked_jul_11_2011(128, z>=0.0f && z<=1.0f);
    return (unsigned char)(long)ROUND(z * 255.0f);
}

unsigned char compress_real_to_int8_clamp(real z)
{
    return (unsigned char)(long)ROUND(PIN(z, 0.0f, 1.0f) * 255.0f);
}

short compress_real_to_short_int16_clamp(real z)
{
    return (short)(long)ROUND(floor(PIN(z, -1.0f, 1.0f) * 32767.5f));
}

unsigned short compress_real_to_word_int16_clamp(real z)
{
    return (unsigned short)(long)ROUND(floor(PIN(z, 0.0f, 1.0f) * 65535.0f));
}

real uncompress_word_to_real_normalized(unsigned short z)
{
    return (real)z / 65535.0f;
}

unsigned long compress_real_vector4d_normalized_to_UDec4(vector4d const * v)
{
    assert_tag_debug_untracked_jul_11_2011(159, v);
    if (v->i < -k_real_epsilon || v->i > 1.0f + k_real_epsilon ||
        v->j < -k_real_epsilon || v->j > 1.0f + k_real_epsilon ||
        v->k < -k_real_epsilon || v->k > 1.0f + k_real_epsilon)
    {
        static unsigned long last_time = 0;
        if (system_milliseconds() > last_time + 1000)
        {
            static volatile long x_event_category_index = NONE;
            s_event_properties props = { _event_error, 0, x_event_category_index };
            c_event_wrapper event(&props);
            if (event_query(&props))
            {
                long category = event.process("the normalized position is out of bound, tell the importer guy to fix this bug.");
                if (props.category_index == NONE)
                {
                    event_store_category(category, &x_event_category_index);
                }
            }
            last_time = system_milliseconds();
        }
    }
    real clamp_x = PIN(v->i, 0.0f, 1.0f);
    unsigned long packed_x = (unsigned long)(clamp_x * 1023.0f) & 0x3FF;
    real pin_y = PIN(v->j, 0.0f, 1.0f);
    unsigned long yi = (unsigned long)(pin_y * 1023.0f) & 0x3FF;
    real clamped_z = PIN(v->k, 0.0f, 1.0f);
    unsigned long z_bits = (unsigned long)(clamped_z * 1023.0f) & 0x3FF;
    real clamped_w = PIN(v->l, 0.0f, 1.0f);
    unsigned long w = (unsigned long)(clamped_w * 3.0f);
    return (w << 30) | (z_bits << 20) | (yi << 10) | (packed_x & 0x3FF);
}

void uncompress_UDec4_to_real_vector4d_normalized(unsigned long compressed, vector4d * v)
{
    v->i = (real)(compressed & 0x3FF) / 1023.0f;
    v->j = (real)((compressed >> 10) & 0x3FF) / 1023.0f;
    v->k = (real)((compressed >> 20) & 0x3FF) / 1023.0f;
    v->l = (real)(compressed >> 30) / 3.0f;
}

unsigned long compress_real_vector3d_normalized_to_DHenN3(vector3d const * v)
{
    assert_tag_debug_untracked_jul_11_2011(223, v);
    assert_tag_debug_untracked_jul_11_2011(225, v->i>=-1.0f-k_real_epsilon && v->i<=+1.0f+k_real_epsilon);
    assert_tag_debug_untracked_jul_11_2011(226, v->j>=-1.0f-k_real_epsilon && v->j<=+1.0f+k_real_epsilon);
    assert_tag_debug_untracked_jul_11_2011(227, v->k>=-1.0f-k_real_epsilon && v->k<=+1.0f+k_real_epsilon);
    _XMDHENN3 out;
    XMVECTOR vec = XMVectorSet(
        real_pin(v->i, -1.0f, 1.0f),
        real_pin(v->j, -1.0f, 1.0f),
        real_pin(v->k, -1.0f, 1.0f),
        1.0f);
    XMStoreDHenN3(&out, vec);
    return out.v;
}

void uncompress_DHenN3_to_real_vector3d_normalized(unsigned long compressed, vector3d * v)
{
    XMVECTOR vec = XMLoadDHenN3(reinterpret_cast<_XMDHENN3 const *>(&compressed));
    set_real_vector3d(v, XMVectorGetX(vec), XMVectorGetY(vec), XMVectorGetZ(vec));
}

unsigned long compress_real_vector3d_to_DHen3(vector3d const * v)
{
    assert_tag_debug_untracked_jul_11_2011(252, v);
    _XMDHEN3 compressed;
    XMVECTOR vector = XMVectorSet(v->i, v->j, v->k, 1.0f);
    XMStoreDHen3(&compressed, vector);
    return compressed.v;
}

unsigned long compress_real_vector3d_to_UHenDN3(vector3d const * v)
{
    assert_tag_debug_untracked_jul_11_2011(262, v);
    _XMUHENDN3 compressed;
    XMVECTOR vector = XMVectorSet(v->i, v->j, v->k, 1.0f);
    XMStoreUHenDN3(&compressed, vector);
    return compressed.v;
}

void uncompress_DHen3_to_real_vector3d(unsigned long compressed, vector3d * v)
{
    XMVECTOR vec = XMLoadDHen3(reinterpret_cast<_XMDHEN3 const *>(&compressed));
    set_real_vector3d(v, XMVectorGetX(vec), XMVectorGetY(vec), XMVectorGetZ(vec));
}

void uncompress_UHenDN3_to_real_vector3d(unsigned long compressed, vector3d * v)
{
    XMVECTOR vec = XMLoadUHenDN3(reinterpret_cast<_XMUHENDN3 const *>(&compressed));
    set_real_vector3d(v, XMVectorGetX(vec), XMVectorGetY(vec), XMVectorGetZ(vec));
}

real uncompress_int8_to_real(unsigned char compressed)
{
    return (real)compressed / 255.0f;
}

real uncompress_int16_to_real(short compressed)
{
    return ((real)compressed * 2.0f + 1.0f) / 65535.0f;
}
