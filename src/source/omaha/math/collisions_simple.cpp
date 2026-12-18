#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\math\\collisions_simple.cpp"
/* ---------- headers */

#include "omaha\math\collisions_simple.h"
#include "omaha\math\matrix_math.h"
#include "core\corelib\cseries\cseries_asserts.h"

/* ---------- constants */

/* ---------- definitions */

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

bool collision_point_in_sphere(real_point3d const * point, real_point3d const * sphere_center, real sphere_radius)
{
	assert_tag_debug_untracked_jul_11_2011(24, point!=NULL);
	assert_tag_debug_untracked_jul_11_2011(25, sphere_center!=NULL);
	return sphere_radius > k_real_epsilon ? point_in_sphere(point, sphere_center, sphere_radius) : false;
}

bool collision_point_in_cylinder(real_point3d const * point, real_matrix4x3 const * cylinder_matrix, real cylinder_radius, real cylinder_height, real * out_distance_to_axis)
{
	bool result = false;
	assert_tag_debug_untracked_jul_11_2011(48, point!=NULL);
	assert_tag_debug_untracked_jul_11_2011(49, cylinder_matrix!=NULL);
	if (cylinder_radius > k_real_epsilon && cylinder_height > k_real_epsilon)
	{
		vector3d normal = cylinder_matrix->up;
		plane3d mid_plane;
		plane3d_from_point_and_normal(&mid_plane, &cylinder_matrix->position, fast_normalize3d(&normal));
		real height_distance = fabs(plane3d_distance_to_point(&mid_plane, point));
		if (height_distance <= cylinder_height * 0.5)
		{
			vector3d axis = cylinder_matrix->up;
			fast_normalize3d(&axis);
			scale_vector3d(&axis, cylinder_height, &axis);
			real_point3d base = { 0.0f, 0.0f, -0.5f * cylinder_height };
			matrix4x3_transform_point(cylinder_matrix, &base, &base);
			real dist_squared = point_to_line_distance_squared3d(point, &base, &axis, NULL);
			if (dist_squared <= cylinder_radius * cylinder_radius)
			{
				result = true;
				if (out_distance_to_axis)
				{
					*out_distance_to_axis = square_root(dist_squared);
				}
			}
		}
	}
	return result;
}

bool collision_point_in_pill(real_point3d const * point, real_matrix4x3 const * pill_matrix, real pill_radius, real pill_height, real * out_distance_to_axis)
{
	bool result = false;
	assert_tag_debug_untracked_jul_11_2011(95, point!=NULL);
	assert_tag_debug_untracked_jul_11_2011(96, pill_matrix!=NULL);
	if (pill_radius > k_real_epsilon && pill_height >= 0.0f)
	{
		vector3d axis = pill_matrix->up;
		fast_normalize3d(&axis);
		scale_vector3d(&axis, pill_height, &axis);
		real_point3d base = { 0.0f, 0.0f, -0.5f * pill_height };
		matrix4x3_transform_point(pill_matrix, &base, &base);
		result = fast_vector_intersects_sphere(&base, &axis, point, pill_radius);
	}
	return result;
}

bool collision_point_in_box(real_point3d const * point, real_matrix4x3 const * box_matrix, real width, real length, real depth)
{
	bool result = false;
	assert_tag_debug_untracked_jul_11_2011(122, point!=NULL);
	assert_tag_debug_untracked_jul_11_2011(123, box_matrix!=NULL);
	if (width > k_real_epsilon && length > k_real_epsilon && depth > k_real_epsilon)
	{
		vector3d axis;
		axis = box_matrix->forward;
		plane3d plane_w;
		plane3d_from_point_and_normal(&plane_w, &box_matrix->position, fast_normalize3d(&axis));
		real dist_w = fabs(plane3d_distance_to_point(&plane_w, point));
		if (dist_w <= width * 0.5f)
		{
			axis = box_matrix->left;
			plane3d plane_l;
			plane3d_from_point_and_normal(&plane_l, &box_matrix->position, fast_normalize3d(&axis));
			real dist_l = fabs(plane3d_distance_to_point(&plane_l, point));
			if (dist_l <= length * 0.5f)
			{
				axis = box_matrix->up;
				plane3d plane_d;
				plane3d_from_point_and_normal(&plane_d, &box_matrix->position, fast_normalize3d(&axis));
				real dist_d = fabs(plane3d_distance_to_point(&plane_d, point));
				if (dist_d <= depth * 0.5f)
				{
					result = true;
				}
			}
		}
	}
	return result;
}

bool collision_point_in_cone(real_point3d const * point, real_matrix4x3 const * cone_matrix, vector3d const * cone_axis, real cone_length, real cone_radius, real * out_axial_distance, real * out_radial_distance)
{
	bool result;
	assert_tag_debug_untracked_jul_11_2011(173, point!=NULL);
	assert_tag_debug_untracked_jul_11_2011(174, cone_matrix!=NULL);
	assert_tag_debug_untracked_jul_11_2011(175, cone_axis!=NULL);
	if ((fabs(cone_axis->i) > k_real_epsilon || fabs(cone_axis->j) > k_real_epsilon || fabs(cone_axis->k) > k_real_epsilon) && cone_length > k_real_epsilon && cone_radius > k_real_epsilon)
	{
		real half_angle = 2.0f * arctangent(cone_radius, cone_length);
		real cos_angle = cosine(half_angle);
		result = point_in_cone3d(point, &cone_matrix->position, cone_axis, cone_length, cos_angle);
		if (result && (out_axial_distance != NULL || out_radial_distance != NULL))
		{
			vector3d delta;
			vector_from_points3d(&cone_matrix->position, point, &delta);
			if (out_axial_distance != NULL)
			{
				*out_axial_distance = dot_product3d(&delta, cone_axis);
			}
			if (out_radial_distance != NULL)
			{
				*out_radial_distance = point_to_line_distance3d(point, &cone_matrix->position, cone_axis);
			}
		}
	}
	else
	{
		result = false;
	}
	return result;
}

/* ---------- private code */

/* ---------- reverse engineering */

// bool collision_point_in_sphere(union real_point3d const *, union real_point3d const *, float);
// bool collision_point_in_cylinder(union real_point3d const *, struct real_matrix4x3const *, float, float, float *);
// bool collision_point_in_pill(union real_point3d const *, struct real_matrix4x3const *, float, float, float *);
// bool collision_point_in_box(union real_point3d const *, struct real_matrix4x3const *, float, float, float);
// bool collision_point_in_cone(union real_point3d const *, struct real_matrix4x3const *, union vector3d const *, float, float, float *, float *);

//bool collision_point_in_sphere(union real_point3d const *, union real_point3d const *, float)
//{
//    mangled_ppc("?collision_point_in_sphere@@YA_NPBTreal_point3d@@0M@Z");
//};

//bool collision_point_in_cylinder(union real_point3d const *, struct real_matrix4x3const *, float, float, float *)
//{
//    mangled_ppc("?collision_point_in_cylinder@@YA_NPBTreal_point3d@@PBUreal_matrix4x3@@MMPAM@Z");
//};

//bool collision_point_in_pill(union real_point3d const *, struct real_matrix4x3const *, float, float, float *)
//{
//    mangled_ppc("?collision_point_in_pill@@YA_NPBTreal_point3d@@PBUreal_matrix4x3@@MMPAM@Z");
//};

//bool collision_point_in_box(union real_point3d const *, struct real_matrix4x3const *, float, float, float)
//{
//    mangled_ppc("?collision_point_in_box@@YA_NPBTreal_point3d@@PBUreal_matrix4x3@@MMM@Z");
//};

//bool collision_point_in_cone(union real_point3d const *, struct real_matrix4x3const *, union vector3d const *, float, float, float *, float *)
//{
//    mangled_ppc("?collision_point_in_cone@@YA_NPBTreal_point3d@@PBUreal_matrix4x3@@PBTvector3d@@MMPAM3@Z");
//};

