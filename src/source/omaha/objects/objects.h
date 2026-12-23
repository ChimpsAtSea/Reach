#pragma once
#ifndef __OBJECTS_H__
#define __OBJECTS_H__

/* ---------- headers */

#include "foundation\baselib\datatypes\data_array.h"
#include "omaha\memory\static_arrays.h"
#include "omaha\objects\object_types.h"

/* ---------- constants */

enum e_object_data_flags
{
    _object_created_above_ground_bit = 0,
    _object_has_havok_component_bit = 29,
    k_object_data_flag_count = 32,
};

struct s_object_data_flags_string_resolver;

/* ---------- definitions */

struct object_header_block_reference
{
    short size;
    short offset;
};

struct s_object_damage_section
{
    unsigned char pad0[0x14];
    long m_unknown_14;
};

struct object_region_information
{
    unsigned char pad0[3];
    unsigned char m_unknown_03;
};

struct object_header_datum
{
    unsigned short identifier;
    unsigned short pad2;
    unsigned char type;
    unsigned char pad5[3];
    long m_unknown_08;
    union object_datum * datum;
};

struct s_object_data
{
    long definition_index;
    c_flags_no_init<e_object_data_flags, unsigned long, k_object_data_flag_count, s_object_data_flags_string_resolver> flags;
    unsigned char pad08[0x80];
    c_object_identifier m_object_identifier;
    unsigned char pad90[0x3C];
    long havok_component_index;
    unsigned char padD0[0x38];
    long m_unknown_108;
    unsigned char pad10C[0x68];
    object_header_block_reference node_orientations;
    object_header_block_reference original_node_orientations;
    object_header_block_reference node_matrices;
    object_header_block_reference regions;
    unsigned char pad184[4];
    object_header_block_reference damage_sections;
    unsigned char pad18C[4];
    object_header_block_reference animation;
    unsigned char pad194[4];
    object_header_block_reference simulation_interpolation;
    unsigned char pad19C[0x10];
};

struct s_mover_datum_layout
{
    unsigned char pad0[0x1AC];
    object_header_block_reference motor_tasks;
    object_header_block_reference motor_state;
    object_header_block_reference action_state_storage;
};

struct s_equipment_datum_layout
{
    unsigned char pad0[0x1E4];
    long m_unknown_1E4;
    long m_unknown_1E8;
};

struct s_weapon_slot_unknown_240
{
    unsigned char pad[0x2C];
    long m_unknown_2C;
    unsigned char pad30[4];
};

struct s_weapon_slot_unknown_2A8
{
    unsigned char pad[0x08];
    long m_unknown_08;
};

struct s_weapon_datum_layout
{
    unsigned char pad0[0x240];
    s_weapon_slot_unknown_240 m_unknown_240[2];
    s_weapon_slot_unknown_2A8 m_unknown_2A8[2];
    unsigned char pad2C0[0x34];
    long m_unknown_2F4;
    unsigned char pad2F8[0x30];
    long m_unknown_328;
    long m_unknown_32C;
};

struct s_unit_data_offsets
{
    unsigned char pad0[0x338];
    float m_unknown_338;
    float m_unknown_33C;
    unsigned char pad340[0x220];
    object_header_block_reference animation_storage;
    object_header_block_reference speech_storage;
};

struct s_biped_data_offsets
{
    unsigned char pad0[0x9B8];
    c_flags_no_init<enum e_biped_flag, unsigned long, 17, s_default_enum_string_resolver> flags;
    unsigned char pad9BC[0x114];
    object_header_block_reference last_node_matrices_storage;
};

struct s_vehicle_data_offsets
{
    unsigned char pad0[0xD90];
    long m_unknown_D90;
    unsigned char padD94[0x2C];
    object_header_block_reference vehicle_physics_cache;
};

union object_datum
{
    s_object_data object;
    s_mover_datum_layout mover;
    s_equipment_datum_layout equipment;
    s_weapon_datum_layout weapon;
    s_unit_data_offsets unit;
    s_biped_data_offsets biped;
    s_vehicle_data_offsets vehicle;
    s_object_data giant;
};

struct s_object_definition
{
    unsigned char pad0[0x70];
    long model_definition_index;
};

/* ---------- globals */

extern __declspec(thread) s_data_array * object_header_data;

/* ---------- prototypes */

extern void * object_header_block_get(long object_index, object_header_block_reference const * reference);
extern void * object_header_block_get_with_count(long object_index, object_header_block_reference const * reference, unsigned int element_size, long * out_count);
extern void object_get_region_information(long object_index, long * out_count, char ** out_permutations, object_region_information ** out_information);
extern void object_delete_immediately(long object_index);
extern char const * object_describe(long object_index);

#endif // __OBJECTS_H__
