#pragma once
#ifndef __REAL_VALUE_COMPRESSION_H__
#define __REAL_VALUE_COMPRESSION_H__

/* ---------- headers */

#include "omaha\math\real_math.h"
#include "omaha\math\matrix_math.h"

/* ---------- constants */

/* ---------- definitions */

class c_dword_unit_vector
{
public:
    void get_real_vector3d(vector3d * vector) const;
    void set_real_vector3d(vector3d const * vector);
    unsigned long get_raw_long(void) const;

private:
    unsigned long m_value;
};

class c_word_quantized_position
{
public:
    void get_real_point3d(real_rectangle3d const * bounds, real_point3d * point) const;
    void set_real_point3d(real_rectangle3d const * bounds, real_point3d const * point);

private:
    unsigned short m_x;
    unsigned short m_y;
    unsigned short m_z;
};

class c_short_quaternion
{
public:
    void get_real_quaternion(real32_quaternion * quaternion) const;
    void set_real_quaternion(real32_quaternion * quaternion);
    void get_real_matrix4x3(real_matrix4x3 * matrix) const;
    void set_real_matrix4x3(real_matrix4x3 const * matrix);

private:
    short m_i;
    short m_j;
    short m_k;
    short m_w;
};

/* ---------- prototypes */

extern unsigned char compress_real_to_int8(real z);
extern unsigned char compress_real_to_int8_clamp(real z);
extern short compress_real_to_short_int16_clamp(real z);
extern unsigned short compress_real_to_word_int16_clamp(real z);
extern real uncompress_word_to_real_normalized(unsigned short z);
extern unsigned long compress_real_vector4d_normalized_to_UDec4(vector4d const * v);
extern void uncompress_UDec4_to_real_vector4d_normalized(unsigned long compressed, vector4d * v);
extern unsigned long compress_real_vector3d_normalized_to_DHenN3(vector3d const * v);
extern void uncompress_DHenN3_to_real_vector3d_normalized(unsigned long compressed, vector3d * v);
extern unsigned long compress_real_vector3d_to_DHen3(vector3d const * v);
extern unsigned long compress_real_vector3d_to_UHenDN3(vector3d const * v);
extern void uncompress_DHen3_to_real_vector3d(unsigned long compressed, vector3d * v);
extern void uncompress_UHenDN3_to_real_vector3d(unsigned long compressed, vector3d * v);
extern real uncompress_int8_to_real(unsigned char compressed);
extern real uncompress_int16_to_real(short compressed);

/* ---------- globals */

/* ---------- public code */

#endif // __REAL_VALUE_COMPRESSION_H__

