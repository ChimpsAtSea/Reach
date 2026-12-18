#pragma once
#ifndef __COLLISIONS_SIMPLE_H__
#define __COLLISIONS_SIMPLE_H__

/* ---------- headers */

#include "omaha\math\real_math.h"

/* ---------- constants */

/* ---------- definitions */

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

extern bool collision_point_in_sphere(real_point3d const * point, real_point3d const * sphere_center, real sphere_radius);
extern bool collision_point_in_cylinder(real_point3d const * point, real_matrix4x3 const * cylinder_matrix, real cylinder_radius, real cylinder_height, real * out_distance_to_axis);
extern bool collision_point_in_pill(real_point3d const * point, real_matrix4x3 const * pill_matrix, real pill_radius, real pill_height, real * out_distance_to_axis);
extern bool collision_point_in_box(real_point3d const * point, real_matrix4x3 const * box_matrix, real width, real length, real depth);
extern bool collision_point_in_cone(real_point3d const * point, real_matrix4x3 const * cone_matrix, vector3d const * cone_axis, real cone_length, real cone_radius, real * out_axial_distance, real * out_radial_distance);

#endif // __COLLISIONS_SIMPLE_H__

