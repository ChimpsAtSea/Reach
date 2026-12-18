#pragma once
#ifndef __VISIBILITY_TEST_H__
#define __VISIBILITY_TEST_H__

/* ---------- headers */

#include "omaha\math\real_math.h"

/* ---------- constants */

/* ---------- definitions */

struct visibility_volume
{
    unsigned char projection[128];
    real_point3d vertices[5];
    real_rectangle3d bounds;
    plane3d planes[6];
};

/* ---------- prototypes */

long visibility_volume_test_point(visibility_volume const * volume, real_point3d const * point);
long visibility_volume_build_vertex_flags(visibility_volume const * volume, real_point3d const * vertex, bool test_near_and_far);
long visibility_volume_test_box(visibility_volume const * volume, real_rectangle3d const * box, bool check_vertices);
long visibility_volume_test_triangle(visibility_volume const * volume, real_point3d const * p0, real_point3d const * p1, real_point3d const * p2);
long visibility_volume_test_sphere_old(visibility_volume const * volume, real_point3d const * center, float radius);

/* ---------- globals */

/* ---------- public code */

#endif // __VISIBILITY_TEST_H__

