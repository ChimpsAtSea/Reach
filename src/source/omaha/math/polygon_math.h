#pragma once
#ifndef __POLYGON_MATH_H__
#define __POLYGON_MATH_H__

/* ---------- headers */

#include "omaha\math\real_math.h"

/* ---------- constants */

/* ---------- definitions */

/* ---------- prototypes */

bool triangle_is_cw(real_point3d const * p0, real_point3d const * p1, real_point3d const * p2, vector3d const * up);
bool triangle_is_cw2d(real_point2d const * p0, real_point2d const * p1, real_point2d const * p2);
void enlarge_polygon3d(real_point3d const * points_in, real_point3d * points_out, short num_points, vector3d const * up_vector, real offset);
long find_ear(real_point2d const * points, short num_points, short const * indices, short count, bool invert);
bool vector_intersects_polygon3d(real_point3d const * world_pos, vector3d const * world_ray, real_point3d const * points, short num_points, vector3d const * normal, real_point3d * hit_point, real * min_distsq);
bool polygon2d_find_closest_point(real_point2d const * polygon_points, short num_points, real_point2d const * test_point, real_point2d * closest_point_out, short * out_edge_index, real * out_t);
bool polygon2d_line_segment_intersection(real_point2d const * polygon_points, long num_points, real_point2d const * start, real_point2d const * end, real * closest_t);
bool point_in_polygon2d_with_epsilon(real_point2d const * point, real epsilon, long count, real_point2d const * points);
bool point_in_polygon2d_with_stride(real_point2d const * point, real epsilon, long count, long stride, void const * points);
real is_left(real_point2d const * p0, real_point2d const * p1, real_point2d const * p2);
bool point_in_polygon2d(real_point2d const * point, long count, real_point2d const * points);
bool polygon2d_circle_intersection(real_point2d const * polygon_points, long num_points, real_point2d const * center, real radius);
real point_to_ray_distance2d(real_point2d const * point, real_point2d const * ray_origin, vector2d const * ray_direction);
real point_to_line_distance2d(real_point2d const * point, real_point2d const * line_point, vector2d const * line_vector);
bool point_in_circle(real_point2d const * point, real_point2d const * center, real radius);

/* ---------- globals */

/* ---------- public code */

#endif // __POLYGON_MATH_H__

