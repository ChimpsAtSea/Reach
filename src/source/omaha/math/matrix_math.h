#pragma once
#ifndef __MATRIX_MATH_H__
#define __MATRIX_MATH_H__

/* ---------- headers */

#include "omaha\math\real_math.h"

/* ---------- constants */

/* ---------- definitions */

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

extern real_point3d * matrix4x3_transform_point(real_matrix4x3 const * m, real_point3d const * p, real_point3d * result);
extern void matrix4x3_rotation_from_quaternion(real_matrix4x3 * matrix, real32_quaternion const * quaternion);
extern real32_quaternion * matrix3x3_rotation_to_quaternion(matrix3x3 const * __restrict matrix, real32_quaternion * __restrict quaternion);

#endif // __MATRIX_MATH_H__

