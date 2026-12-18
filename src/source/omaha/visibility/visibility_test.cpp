/* ---------- headers */

#include "omaha\visibility\visibility_test.h"

/* ---------- constants */

/* ---------- definitions */

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

long visibility_volume_test_point(visibility_volume const * volume, real_point3d const * point)
{
    long flags = visibility_volume_build_vertex_flags(volume, point, true);
    if (flags != 0)
    {
        return 0;
    }
    else
    {
        return 2;
    }
}

long visibility_volume_build_vertex_flags(visibility_volume const * volume, real_point3d const * vertex, bool test_near_and_far)
{
    long flags = (plane3d_distance_to_point(&volume->planes[0], vertex) > 0.0f) ? 1 : 0;
    flags |= (plane3d_distance_to_point(&volume->planes[1], vertex) > 0.0f) ? 2 : 0;
    flags |= (plane3d_distance_to_point(&volume->planes[2], vertex) > 0.0f) ? 8 : 0;
    flags |= (plane3d_distance_to_point(&volume->planes[3], vertex) > 0.0f) ? 4 : 0;
    if (test_near_and_far)
    {
        flags |= (plane3d_distance_to_point(&volume->planes[4], vertex) > 0.0f) ? 16 : 0;
        flags |= (plane3d_distance_to_point(&volume->planes[5], vertex) > 0.0f) ? 32 : 0;
    }
    return flags;
}

long visibility_volume_test_box(visibility_volume const * volume, real_rectangle3d const * box, bool check_vertices)
{
    if (volume->bounds.x1 < box->x0)
    {
        return 0;
    }
    if (volume->bounds.y1 < box->y0)
    {
        return 0;
    }
    if (volume->bounds.z1 < box->z0)
    {
        return 0;
    }
    if (volume->bounds.x0 > box->x1)
    {
        return 0;
    }
    if (volume->bounds.y0 > box->y1)
    {
        return 0;
    }
    if (volume->bounds.z0 > box->z1)
    {
        return 0;
    }

    long inside_flags = 63;
    long outside_flags = 0;

    real_point3d corners[8];
    corners[0].x = corners[2].x = corners[4].x = corners[6].x = box->x0;
    corners[1].x = corners[3].x = corners[5].x = corners[7].x = box->x1;
    corners[0].y = corners[1].y = corners[4].y = corners[5].y = box->y0;
    corners[2].y = corners[3].y = corners[6].y = corners[7].y = box->y1;
    corners[0].z = corners[1].z = corners[2].z = corners[3].z = box->z0;
    corners[4].z = corners[5].z = corners[6].z = corners[7].z = box->z1;

    for (long i = 0; i < 8; i++)
    {
        long flags = visibility_volume_build_vertex_flags(volume, &corners[i], false);
        inside_flags &= flags;
        outside_flags |= flags;
    }

    if (outside_flags == 0)
    {
        return 2;
    }
    if (inside_flags != 0)
    {
        return 0;
    }

    if (check_vertices)
    {
        long vertex_flags = 63;
        for (long i = 0; i < 5; i++)
        {
            real_point3d const * point = &volume->vertices[i];
            long flags = (point->x <= box->x0) ? 1 : 0;
            flags |= (point->x >= box->x1) ? 2 : 0;
            flags |= (point->y <= box->y0) ? 8 : 0;
            flags |= (point->y >= box->y1) ? 4 : 0;
            flags |= (point->z <= box->z0) ? 16 : 0;
            flags |= (point->z >= box->z1) ? 32 : 0;
            vertex_flags &= flags;
        }
        if (vertex_flags != 0)
        {
            return 0;
        }
    }

    return 1;
}

long visibility_volume_test_triangle(visibility_volume const * volume, real_point3d const * p0, real_point3d const * p1, real_point3d const * p2)
{
    long all_flags = 63;

    long flags = visibility_volume_build_vertex_flags(volume, p0, false);
    if (flags == 0)
    {
        return 1;
    }
    all_flags &= flags;

    flags = visibility_volume_build_vertex_flags(volume, p1, false);
    if (flags == 0)
    {
        return 1;
    }
    all_flags &= flags;

    flags = visibility_volume_build_vertex_flags(volume, p2, false);
    if (flags == 0)
    {
        return 1;
    }
    all_flags &= flags;

    if (all_flags != 0)
    {
        return 0;
    }
    return 1;
}

long visibility_volume_test_sphere_old(visibility_volume const * volume, real_point3d const * center, float radius)
{
    if (volume->bounds.x1 < center->x - radius)
    {
        return 0;
    }
    if (volume->bounds.y1 < center->y - radius)
    {
        return 0;
    }
    if (volume->bounds.z1 < center->z - radius)
    {
        return 0;
    }
    if (volume->bounds.x0 > center->x + radius)
    {
        return 0;
    }
    if (volume->bounds.y0 > center->y + radius)
    {
        return 0;
    }
    if (volume->bounds.z0 > center->z + radius)
    {
        return 0;
    }

    float left_dist = plane3d_distance_to_point(&volume->planes[0], center);
    if (left_dist > radius)
    {
        return 0;
    }
    float right_plane_distance = plane3d_distance_to_point(&volume->planes[1], center);
    if (right_plane_distance > radius)
    {
        return 0;
    }
    float plane_2_distance = plane3d_distance_to_point(&volume->planes[2], center);
    if (plane_2_distance > radius)
    {
        return 0;
    }
    float top_distance = plane3d_distance_to_point(&volume->planes[3], center);
    if (top_distance > radius)
    {
        return 0;
    }
    float front_distance = plane3d_distance_to_point(&volume->planes[4], center);
    if (front_distance > radius)
    {
        return 0;
    }
    float back_distance = plane3d_distance_to_point(&volume->planes[5], center);
    if (back_distance > radius)
    {
        return 0;
    }

    if (left_dist < -radius &&
        right_plane_distance < -radius &&
        plane_2_distance < -radius &&
        top_distance < -radius &&
        back_distance < -radius)
    {
        return 2;
    }

    return 1;
}

/* ---------- private code */

