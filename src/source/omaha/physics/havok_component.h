#pragma once
#ifndef __HAVOK_COMPONENT_H__
#define __HAVOK_COMPONENT_H__

/* ---------- headers */

#include "omaha\math\real_math.h"

/* ---------- constants */

enum e_rigid_body_size
{
    k_rigid_body_size_count = 0,
};

/* ---------- definitions */

struct s_physics_model_constraint_reference
{
    short type;
    short index;
};

struct s_object_havok_component_data
{
    long heap_memory_a;
    long heap_memory_b;
    long heap_memory_c;
    long heap_memory_d;
    long object_index;
    short controlling_rigid_body_index;
    short controlling_node_index;
    bool has_dynamic_rigid_bodies;
    bool has_dynamic_object_position_controlling_rigid_body;
    bool is_connected_to_world;
    bool records_contact_points;
    bool was_constructed_active;
    bool is_keyframed;
    bool is_sentinal;
    bool is_constrained_to_world_bit;
    bool is_one_body_object_space_component;
    bool is_physics_model_havok_component;
    bool has_phantom_shape_in_at_least_one_rigid_body;
    bool using_rigid_body_no_phantom_power_version;
    long rigid_body_count;
    e_rigid_body_size maximum_rigid_body_size;
    long bodies_in_phantoms_count;
    long contact_point_count;
    long constraint_count;
};

struct s_rigid_body_data
{
    real_point3d center_of_mass;
    real_matrix4x3 transform;
    vector3d linear_velocity;
    vector3d angular_velocity;
    matrix3x3 inverse_inertia_tensor;
    float mass;
    long get_physics_model_rigid_body_index_count;
    long physics_model_rigid_body_indices[64];
    vector3d pre_simulation_linear_velocity;
    vector3d pre_simulation_angular_velocity;
    real_point3d pre_simulation_position;
    unsigned char m_unknown_1A8;
    bool has_infinite_inertia_tensor;
    bool is_fixed;
    bool is_keyframed;
    bool is_dynamic;
    float radius;
    bool active;
    unsigned char pad1B5[3];
};

struct s_bodies_in_phantom_info
{
    long value_0;
    long value_4;
    long value_8;
};

struct s_constraint_info
{
    s_physics_model_constraint_reference reference;
    long rigid_body_a;
    long rigid_body_c;
    long rigid_body_b;
    long rigid_body_d;
    real_point3d pivot_a;
    real_point3d pivot_b;
    bool is_powered;
    unsigned char pad2D[3];
};

class c_havok_component
{
public:
    long calculate_heap_memory_usage(long *, long *, long *, long *) const;
    long const get_object_index(void) const;
    short const get_object_postion_controlling_rigid_body_index(void) const;
    short const get_object_postion_controlling_node_index(void) const;
    bool has_dynamic_rigid_bodies(void) const;
    bool has_dynamic_object_position_controlling_rigid_body(void) const;
    bool is_connected_to_world(void) const;
    bool const records_contact_points(void) const;
    bool const was_constructed_active(void) const;
    bool const is_keyframed(void) const;
    bool const is_sentinal(void) const;
    bool const is_constrained_to_world_bit(void) const;
    bool const is_one_body_object_space_component(void) const;
    bool const is_physics_model_havok_component(void) const;
    bool const has_phantom_shape_in_at_least_one_rigid_body(void) const;
    bool const using_rigid_body_no_phantom_power_version(void) const;
    long get_rigid_body_count(void) const;
    e_rigid_body_size get_maximum_rigid_body_size(void) const;
    long get_bodies_in_phantoms_count(void) const;
    long get_constraint_count(void) const;
    void get_rigid_body_center_of_mass(long rigid_body_index, real_point3d * center_of_mass) const;
    void get_rigid_body_transform(long rigid_body_index, real_matrix4x3 * transform) const;
    void get_rigid_body_linear_velocity(long rigid_body_index, vector3d * linear_velocity) const;
    void get_rigid_body_angular_velocity(long rigid_body_index, vector3d * angular_velocity) const;
    void get_rigid_body_inverse_inertia_tensor(long rigid_body_index, matrix3x3 * inverse_inertia_tensor) const;
    float get_rigid_body_mass(long rigid_body_index) const;
    long get_physics_model_rigid_body_index_count(long rigid_body_index) const;
    long get_physics_model_rigid_body_index(long rigid_body_index, long index) const;
    vector3d const * get_rigid_body_pre_simulation_linear_velocity(long rigid_body_index) const;
    vector3d const * get_rigid_body_pre_simulation_angular_velocity(long rigid_body_index) const;
    real_point3d const * get_rigid_body_pre_simulation_position(long rigid_body_index) const;
    bool get_rigid_body_has_infinite_inertia_tensor(long rigid_body_index) const;
    bool get_rigid_body_is_fixed(long rigid_body_index) const;
    bool get_rigid_body_is_keyframed(long rigid_body_index) const;
    bool get_rigid_body_is_dynamic(long rigid_body_index) const;
    float rigid_body_calculate_radius(long rigid_body_index) const;
    bool is_active(long rigid_body_index) const;
    void get_bodies_in_phantom_info(long index, long * out1, long * out2, long * out3) const;
    s_physics_model_constraint_reference get_physics_model_constraint_reference(long constraint_index) const;
    void get_constraint_rigid_bodies(long constraint_index, long * rb1, long * rb2, long * rb3, long * rb4) const;
    void get_constraint_pivots(long constraint_index, real_point3d * pivot_a, real_point3d * pivot_b) const;
    bool is_constraint_powered(long constraint_index) const;

private:
    unsigned char m_data[144];
};

/* ---------- prototypes */

extern c_havok_component * get_havok_component(long havok_component_index);

#endif // __HAVOK_COMPONENT_H__
