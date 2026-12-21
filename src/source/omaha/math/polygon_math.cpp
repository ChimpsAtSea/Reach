#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\math\\polygon_math.cpp"

/* ---------- headers */

#include "omaha\cseries\cseries.h"
#include "core\corelib\cseries\cseries_asserts.h"
#include "core\corelib\cseries\cseries_macros.h"
#include "omaha\math\real_math.h"
#include "omaha\math\polygon_math.h"
#include "omaha\math\ear_triangulation.h"

/* ---------- constants */

/* ---------- definitions */

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

bool triangle_is_cw(real_point3d const * p0, real_point3d const * p1, real_point3d const * p2, vector3d const * up)
{
    vector3d edge_a;
    vector3d edge_b;
    vector3d normal;
    subtract_vectors3d(reinterpret_cast<vector3d const *>(p1), reinterpret_cast<vector3d const *>(p0), &edge_a);
    subtract_vectors3d(reinterpret_cast<vector3d const *>(p2), reinterpret_cast<vector3d const *>(p0), &edge_b);
    cross_product3d(&edge_a, &edge_b, &normal);
    normalize3d(&normal);
    return dot_product3d(&normal, up) < -k_real_epsilon;
}

bool triangle_is_cw2d(
    real_point2d const * p0,
    real_point2d const * p1,
    real_point2d const * p2)
{
    vector3d edge_a;
    vector3d edge_b;
    vector3d normal;

    vector_from_points2d(p0, p1, reinterpret_cast<vector2d *>(&edge_a));
    vector_from_points2d(p0, p2, reinterpret_cast<vector2d *>(&edge_b));
    edge_a.k = 0.0f;
    edge_b.k = 0.0f;
    cross_product3d(&edge_a, &edge_b, &normal);
    normalize3d(&normal);

    return dot_product3d(&normal, global_up3d) < -k_real_epsilon;
}

void enlarge_polygon3d(
    real_point3d const * points_in,
    real_point3d * points_out,
    short num_points,
    vector3d const * up_vector,
    real offset)
{
    assert_tag_debug_untracked_jul_11_2011(59, points_in!=points_out);

    for (long index = 0; index < num_points; index++)
    {
        long p0 = (index > 0) ? (index - 1) : (num_points - 1);
        long p2 = (index + 1 < num_points) ? (index + 1) : 0;

        vector3d a;
        vector3d b;
        vector3d bisector;
        vector3d ortho;

        subtract_vectors3d(reinterpret_cast<vector3d const *>(&points_in[index]), reinterpret_cast<vector3d const *>(&points_in[p0]), &a);
        subtract_vectors3d(reinterpret_cast<vector3d const *>(&points_in[index]), reinterpret_cast<vector3d const *>(&points_in[p2]), &b);
        normalize3d(&a);
        normalize3d(&b);
        add_vectors3d(&a, &b, &bisector);
        cross_product3d(up_vector, &bisector, &ortho);
        cross_product3d(up_vector, &ortho, &bisector);
        normalize3d(&bisector);

        bool reverse = !triangle_is_cw(&points_in[p0], &points_in[index], &points_in[p2], up_vector);
        point_from_line3d(&points_in[index], &bisector, reverse ? -offset : offset, &points_out[index]);
    }
}

long find_ear(real_point2d const * points, short num_points, short const * indices, short count, bool invert)
{
    long ear = NONE;
    real best_area = k_real_min;
    for (long index = 0; index < count; index++)
    {
        bool valid_ear = false;
        long pt_left = indices[(index > 0) ? (index - 1) : (count - 1)];
        long pt_anchor = indices[index];
        long pt_end = indices[(index + 1 < count) ? (index + 1) : 0];
        vassert_tag_debug_untracked_jul_11_2011(113, VALID_INDEX(pt_left, num_points), "VALID_INDEX(point_index_left, num_points)");
        vassert_tag_debug_untracked_jul_11_2011(114, VALID_INDEX(pt_anchor, num_points), "VALID_INDEX(point_index, num_points)");
        vassert_tag_debug_untracked_jul_11_2011(115, VALID_INDEX(pt_end, num_points), "VALID_INDEX(point_index_right, num_points)");
        valid_ear = (invert == triangle_is_cw2d(&points[pt_left], &points[pt_anchor], &points[pt_end]));
        for (long check = 0; valid_ear && check < count; check++)
        {
            long test_point = indices[check];
            if (test_point != pt_anchor && test_point != pt_left && test_point != pt_end)
            {
                real v, u;
                valid_ear = !point_in_triangle2d(&points[test_point], &points[pt_left], &points[pt_anchor], &points[pt_end], &v, &u);
            }
        }
        if (valid_ear)
        {
            real min_cross = 0.5f * k_real_min;
            vector2d edges[3];
            vector_from_points2d(&points[pt_left], &points[pt_anchor], &edges[0]);
            vector_from_points2d(&points[pt_anchor], &points[pt_end], &edges[1]);
            vector_from_points2d(&points[pt_end], &points[pt_left], &edges[2]);
            for (long j = 0; j < 3; j++)
            {
                if (normalize2d(&edges[j]) == 0.0f)
                {
                    valid_ear = false;
                    break;
                }
            }
            if (valid_ear)
            {
                for (long k = 0; k < 3; k++)
                {
                    real c = cross_product2d(&edges[k], &edges[(k + 1) % 3]);
                    min_cross = (min_cross > c) ? min_cross : c;
                }
                if (min_cross > best_area)
                {
                    best_area = min_cross;
                    ear = index;
                }
            }
        }
    }
    return ear;
}

bool vector_intersects_polygon3d(
    real_point3d const * world_pos,
    vector3d const * world_ray,
    real_point3d const * points,
    short num_points,
    vector3d const * normal,
    real_point3d * hit_point,
    real * min_distsq)
{
    c_ear_triangulation<32> triangulation;
    bool intersected = false;

    assert_tag_debug_untracked_jul_11_2011(188, points);
    assert_tag_debug_untracked_jul_11_2011(189, world_pos);
    assert_tag_debug_untracked_jul_11_2011(190, world_ray);
    assert_tag_debug_untracked_jul_11_2011(191, hit_point);
    assert_tag_debug_untracked_jul_11_2011(192, min_distsq);

    if (triangulation.calculate(points, num_points, normal))
    {
        s_ear_triangle triangles[30];
        long triangle_count = triangulation.get_data(triangles, 30);

        for (long index = 0; index < triangle_count; index++)
        {
            s_ear_triangle const * triangle = &triangles[index];
            real dist;

            if (vector_intersects_triangle3d(
                    world_pos,
                    world_ray,
                    &points[triangle->i0],
                    &points[triangle->i1],
                    &points[triangle->i2],
                    &dist,
                    NULL,
                    NULL))
            {
                real distsq = (dist * dist) * magnitude_squared3d(world_ray);
                if (distsq < *min_distsq)
                {
                    point_from_line3d(world_pos, world_ray, dist, hit_point);
                    *min_distsq = distsq;
                    intersected = true;
                }
            }
        }
    }

    return intersected;
}

bool polygon2d_find_closest_point(
    real_point2d const * polygon_points,
    short num_points,
    real_point2d const * test_point,
    real_point2d * closest_point_out,
    short * out_edge_index,
    real * out_t)
{
    real min_distsq = k_real_max;
    real edge_distsq;

    assert_tag_debug_untracked_jul_11_2011(239, closest_point_out);

    for (short edge_index = 0; edge_index < num_points; edge_index++)
    {
        short next_edge = (edge_index + 1 < num_points) ? (edge_index + 1) : 0;
        vector2d edge_vector;
        real_point2d candidate;
        real t;

        vector_from_points2d(&polygon_points[edge_index], &polygon_points[next_edge], &edge_vector);
        closest_point_on_line2d(test_point, &polygon_points[edge_index], &edge_vector, &candidate, &t);

        vector2d delta;
        vector_from_points2d(test_point, &candidate, &delta);
        edge_distsq = magnitude_squared2d(&delta);

        if (edge_distsq < min_distsq)
        {
            min_distsq = edge_distsq;
            *closest_point_out = candidate;
            if (out_edge_index)
            {
                *out_edge_index = edge_index;
            }
            if (out_t)
            {
                *out_t = t;
            }
        }
    }

    return min_distsq < k_real_max;
}

bool polygon2d_line_segment_intersection(
    real_point2d const * polygon_points,
    long num_points,
    real_point2d const * start,
    real_point2d const * end,
    real * closest_t)
{
    bool hit = false;
    real best_t = 1.0f;

    assert_tag_debug_untracked_jul_11_2011(284, num_points>2);
    assert_tag_debug_untracked_jul_11_2011(285, polygon_points);
    assert_tag_debug_untracked_jul_11_2011(286, start && end);

    vector2d vector;
    vector_from_points2d(start, end, &vector);
    assert_tag_debug_untracked_jul_11_2011(289, magnitude_squared2d(&vector)>k_real_epsilon);

    for (long index = 0; index < num_points; index++)
    {
        real_point2d start_vertex = polygon_points[index];
        vector2d edge_vector;
        vector_from_points2d(&start_vertex, &polygon_points[(index + 1) % num_points], &edge_vector);

        real t_ray;
        real t_seg_pos;
        if (ray_intersection2d(start, &vector, &start_vertex, &edge_vector, &t_ray, &t_seg_pos))
        {
            if (t_ray > -k_real_epsilon &&
                t_ray < 1.0f + k_real_epsilon &&
                t_seg_pos > -k_real_epsilon &&
                t_seg_pos < 1.0f + k_real_epsilon)
            {
                hit = true;
                if (!closest_t)
                {
                    break;
                }
                else
                {
                    best_t = (t_ray > best_t) ? best_t : t_ray;
                }
            }
        }
        else
        {
            if (fabs(dot_product2d(&vector, &edge_vector)) < k_real_epsilon &&
                point_to_ray_distance2d(start, &start_vertex, &edge_vector) < k_real_epsilon)
            {
                if (closest_t)
                {
                    best_t = point_to_line_distance2d(start, &start_vertex, &edge_vector) / magnitude2d(&vector);
                }
                hit = true;
                break;
            }
        }
    }

    if (closest_t)
    {
        *closest_t = best_t;
    }

    return hit;
}

bool point_in_polygon2d_with_epsilon(
    real_point2d const * point,
    real epsilon,
    long count,
    real_point2d const * points)
{
    return point_in_polygon2d_with_stride(point, epsilon, count, sizeof(real_point2d), points);
}

bool point_in_polygon2d_with_stride(real_point2d const * point, real epsilon, long count, long stride, void const * points)
{
    short winding = 0;
    for (short index = 0; index < count; index++)
    {
        real_point2d const * vertex0 = reinterpret_cast<real_point2d const *>(reinterpret_cast<unsigned char const *>(points) + index * stride);
        real_point2d const * vertex1 = reinterpret_cast<real_point2d const *>(reinterpret_cast<unsigned char const *>(points) + ((index == count - 1) ? 0 : (index + 1)) * stride);
        if (vertex0->y <= point->y)
        {
            if (vertex1->y > point->y)
            {
                if (is_left(vertex0, vertex1, point) > -epsilon)
                {
                    winding++;
                }
            }
        }
        else
        {
            if (vertex1->y <= point->y)
            {
                if (is_left(vertex0, vertex1, point) < epsilon)
                {
                    winding--;
                }
            }
        }
    }
    return winding != 0;
}

real is_left(
    real_point2d const * p0,
    real_point2d const * p1,
    real_point2d const * p2)
{
    return (p1->x - p0->x) * (p2->y - p0->y) - (p2->x - p0->x) * (p1->y - p0->y);
}

bool point_in_polygon2d(
    real_point2d const * point,
    long count,
    real_point2d const * points)
{
    return point_in_polygon2d_with_stride(point, 0.0f, count, sizeof(real_point2d), points);
}

bool polygon2d_circle_intersection(
    real_point2d const * polygon_points,
    long num_points,
    real_point2d const * center,
    real radius)
{
    bool hit = false;

    if (point_in_polygon2d(center, num_points, polygon_points))
    {
        hit = true;
    }
    else
    {
        for (long index = 0; index < num_points; index++)
        {
            if (point_in_circle(&polygon_points[index], center, radius))
            {
                hit = true;
                break;
            }

            vector2d edge;
            vector_from_points2d(&polygon_points[index], &polygon_points[(index + 1) % num_points], &edge);
            if (point_in_pill2d(center, &polygon_points[index], &edge, radius))
            {
                hit = true;
                break;
            }
        }
    }

    return hit;
}

real point_to_ray_distance2d(
    real_point2d const * point,
    real_point2d const * ray_origin,
    vector2d const * ray_direction)
{
    vector2d v;
    vector_from_points2d(ray_origin, point, &v);
    real ray_direction_magnitude = magnitude2d(ray_direction);
    assert_decomp(ray_direction_magnitude>k_real_epsilon, "c:\\sd\\reach\\publishing\\main\\shared\\engine\\source\\omaha\\math\\real_math.inl", 1169);
    return fabs(cross_product2d(&v, ray_direction) / ray_direction_magnitude);
}

real point_to_line_distance2d(
    real_point2d const * point,
    real_point2d const * line_point,
    vector2d const * line_vector)
{
    real distance_squared = point_to_line_distance_squared2d(point, line_point, line_vector);
    real distance = square_root(distance_squared);
    return distance;
}

bool point_in_circle(
    real_point2d const * point,
    real_point2d const * center,
    real radius)
{
    return distance_squared2d(point, center) <= (radius * radius);
}

/* ---------- private code */

/* ---------- reverse engineering */

// bool triangle_is_cw(union real_point3d const *, union real_point3d const *, union real_point3d const *, union vector3d const *);
// bool triangle_is_cw2d(union real_point2d const *, union real_point2d const *, union real_point2d const *);
// void enlarge_polygon3d(union real_point3d const *, union real_point3d *, short, union vector3d const *, float);
// long find_ear(union real_point2d const *, short, short const *, short, bool);
// bool vector_intersects_polygon3d(union real_point3d const *, union vector3d const *, union real_point3d const *, short, union vector3d const *, union real_point3d *, float *);
// bool polygon2d_find_closest_point(union real_point2d const *, short, union real_point2d const *, union real_point2d *, short *, float *);
// bool polygon2d_line_segment_intersection(union real_point2d const *, long, union real_point2d const *, union real_point2d const *, float *);
// bool point_in_polygon2d_with_epsilon(union real_point2d const *, float, long, union real_point2d const *);
// bool point_in_polygon2d_with_stride(union real_point2d const *, float, long, long, void const *);
// float is_left(union real_point2d const *, union real_point2d const *, union real_point2d const *);
// bool point_in_polygon2d(union real_point2d const *, long, union real_point2d const *);
// bool polygon2d_circle_intersection(union real_point2d const *, long, union real_point2d const *, float);
// float point_to_ray_distance2d(union real_point2d const *, union real_point2d const *, union vector2d const *);
// float point_to_line_distance2d(union real_point2d const *, union real_point2d const *, union vector2d const *);
// bool point_in_circle(union real_point2d const *, union real_point2d const *, float);

//bool triangle_is_cw(union real_point3d const *, union real_point3d const *, union real_point3d const *, union vector3d const *)
//{
//    mangled_ppc("?triangle_is_cw@@YA_NPBTreal_point3d@@00PBTvector3d@@@Z");
//};

//bool triangle_is_cw2d(union real_point2d const *, union real_point2d const *, union real_point2d const *)
//{
//    mangled_ppc("?triangle_is_cw2d@@YA_NPBTreal_point2d@@00@Z");
//};

//void enlarge_polygon3d(union real_point3d const *, union real_point3d *, short, union vector3d const *, float)
//{
//    mangled_ppc("?enlarge_polygon3d@@YAXPBTreal_point3d@@PAT1@FPBTvector3d@@M@Z");
//};

//long find_ear(union real_point2d const *, short, short const *, short, bool)
//{
//    mangled_ppc("?find_ear@@YAJPBTreal_point2d@@FPBFF_N@Z");
//};

//bool vector_intersects_polygon3d(union real_point3d const *, union vector3d const *, union real_point3d const *, short, union vector3d const *, union real_point3d *, float *)
//{
//    mangled_ppc("?vector_intersects_polygon3d@@YA_NPBTreal_point3d@@PBTvector3d@@0F1PAT1@PAM@Z");
//};

//bool polygon2d_find_closest_point(union real_point2d const *, short, union real_point2d const *, union real_point2d *, short *, float *)
//{
//    mangled_ppc("?polygon2d_find_closest_point@@YA_NPBTreal_point2d@@F0PAT1@PAFPAM@Z");
//};

//bool polygon2d_line_segment_intersection(union real_point2d const *, long, union real_point2d const *, union real_point2d const *, float *)
//{
//    mangled_ppc("?polygon2d_line_segment_intersection@@YA_NPBTreal_point2d@@J00PAM@Z");
//};

//bool point_in_polygon2d_with_epsilon(union real_point2d const *, float, long, union real_point2d const *)
//{
//    mangled_ppc("?point_in_polygon2d_with_epsilon@@YA_NPBTreal_point2d@@MJ0@Z");
//};

//bool point_in_polygon2d_with_stride(union real_point2d const *, float, long, long, void const *)
//{
//    mangled_ppc("?point_in_polygon2d_with_stride@@YA_NPBTreal_point2d@@MJJPBX@Z");
//};

//float is_left(union real_point2d const *, union real_point2d const *, union real_point2d const *)
//{
//    mangled_ppc("?is_left@@YAMPBTreal_point2d@@00@Z");
//};

//bool point_in_polygon2d(union real_point2d const *, long, union real_point2d const *)
//{
//    mangled_ppc("?point_in_polygon2d@@YA_NPBTreal_point2d@@J0@Z");
//};

//bool polygon2d_circle_intersection(union real_point2d const *, long, union real_point2d const *, float)
//{
//    mangled_ppc("?polygon2d_circle_intersection@@YA_NPBTreal_point2d@@J0M@Z");
//};

//float point_to_ray_distance2d(union real_point2d const *, union real_point2d const *, union vector2d const *)
//{
//    mangled_ppc("?point_to_ray_distance2d@@YAMPBTreal_point2d@@0PBTvector2d@@@Z");
//};

//float point_to_line_distance2d(union real_point2d const *, union real_point2d const *, union vector2d const *)
//{
//    mangled_ppc("?point_to_line_distance2d@@YAMPBTreal_point2d@@0PBTvector2d@@@Z");
//};

//bool point_in_circle(union real_point2d const *, union real_point2d const *, float)
//{
//    mangled_ppc("?point_in_circle@@YA_NPBTreal_point2d@@0M@Z");
//};

