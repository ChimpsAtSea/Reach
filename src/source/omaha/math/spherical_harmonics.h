#pragma once
#ifndef __SPHERICAL_HARMONICS_H__
#define __SPHERICAL_HARMONICS_H__

/* ---------- headers */

#include "omaha\math\real_math.h"
#include "omaha\math\color_math.h"

/* ---------- constants */

/* ---------- definitions */

namespace SH_MATH_UTILITY
{
    struct matrix4x4
    {
        float m[4][4];
    };
}

/* ---------- prototypes */

extern float * sh_eval_direction(float * out, unsigned long order, vector3d const * dir);
extern float * sh_rotate(float * out, unsigned long order, matrix3x3 const * mat, float const * in);
extern float * sh_rotate_z(float * out, unsigned long order, float angle, float const * in);
extern float * sh_scale(float * out, unsigned long order, float const * in, float scale);
extern float * sh_add(float * out, unsigned long order, float const * a, float const * b);
extern float * sh_scale_add(float * out, unsigned long order, float const * a, float scale, float const * b);
extern float sh_dot(unsigned long order, float const * a, float const * b);
extern float sh_dot_order3(float const * a, float const * b);
extern bool sh_eval_directional_light(unsigned long order, vector3d const * dir, float r, float g, float b, float * out_r, float * out_g, float * out_b);
extern bool sh_eval_spherical_light(unsigned long order, vector3d const * dir, float radius, float r, float g, float b, float * out_r, float * out_g, float * out_b);
extern bool sh_eval_cone_light(unsigned long order, vector3d const * dir, float angle, float r, float g, float b, float * out_r, float * out_g, float * out_b);
extern bool sh_eval_hemisphere_light(unsigned long order, vector3d const * dir, rgb_color sky_color, rgb_color ground_color, float * out_r, float * out_g, float * out_b);
extern float ravi_order_3(vector3d const * dir, float * sh);
extern float sh_reconstruct_order_3(vector3d const * dir, float * sh);
extern float ravi_order_1(float * sh);

namespace SH_MATH_UTILITY
{
    extern void simp_mat_mul(unsigned long dim, float const * mat, float const * in, float * out);
    extern float cos_wt_int(unsigned long order);
    extern void compute_cap_int(unsigned long order, float angle, float * out);
    extern void build_light_rot_vec(unsigned long order, matrix4x4 const * mat, float * out);
}

/* ---------- globals */

/* ---------- public code */

#endif // __SPHERICAL_HARMONICS_H__
