#include "omaha\cseries\cseries.h"
#include "core\corelib\cseries\cseries_asserts.h"
#include "core\corelib\cseries\cseries_events.h"
#include "core\corelib\cseries\cseries_macros.h"
#include "foundation\baselib\datatypes\data_array.h"
#include "foundation\baselib\datatypes\static_string.h"
#include "foundation\baselib\memory\platform\platform_memory.h"
#include "omaha\animations\animation_manager.h"
#include "omaha\math\real_math.h"
#include "omaha\models\models.h"
#include "omaha\objects\objects.h"
#include "omaha\physics\havok_component.h"
#include "omaha\physics\havok_contact_points.h"
#include "omaha\profiler\profiler.h"
#include "omaha\saved_games\determinism_debug\determinism_debug_consumer_objects.h"
#include "omaha\saved_games\determinism_debug\determinism_debug_log.h"
#include "omaha\saved_games\determinism_debug\determinism_debug_manager.h"
#include "omaha\units\bipeds.h"
#include "omaha\units\units.h"
#include "omaha\units\vehicles.h"

#pragma push_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\saved_games\\determinism_debug\\determinism_debug_consumer_objects.cpp"

#undef assert
#define assert(expression) assert_tag_debug_untracked_jul_11_2011(__LINE__, expression)

extern "C" void * memcpy(void * destination, void const * source, unsigned int size);
extern "C" int memcmp(void const * buffer1, void const * buffer2, unsigned int size);
extern "C" void * memset(void * buffer, int c, unsigned int size);
extern void * memcpy_big_crossplatform_internal(void * destination, void const * source, size_t size);

#undef MASK
#define MASK(count) ((1U << (count)) - 1)
#define csmemcpy memcpy
#define csmemset memset

#define csmemcpy_fast_struct(dest, src, size) \
    do { \
        if ((size) > 100) { \
            memcpy_big_crossplatform_internal(dest, src, size); \
        } else { \
            assert_tag_debug_untracked_jul_11_2011(__LINE__, pointer_is_aligned(dest, 2)); \
            assert_tag_debug_untracked_jul_11_2011(__LINE__, pointer_is_aligned(src, 2)); \
            if (pointer_is_aligned(dest, 2) && pointer_is_aligned(src, 2)) { \
            } else { \
                do { \
                    static volatile long x_event_category_index = -1; \
                    s_event_properties properties = { _event_error, 0, x_event_category_index }; \
                    if (event_query(&properties)) { \
                        long event_id = event_process(&properties, "memory: memcpy_fast (or a variant) has been called with at least one unaligned parameter (%s, %d, 0x%x, 0x%x, 0x%x).  Falling back on memcpy.", __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, __LINE__, dest, src, size); \
                        if (properties.category_index == -1) { \
                            event_store_category(event_id, &x_event_category_index); \
                        } \
                    } \
                } while (0); \
                if ((size) > 100) { \
                    memcpy_big_crossplatform_internal(dest, src, size); \
                } else { \
                    memcpy(dest, src, size); \
                } \
                break; \
            } \
            { \
                unsigned long const dword_count = (size) >> 2; \
                for (unsigned long dword_index = 0; dword_index < dword_count; dword_index++) { \
                    ((unsigned long *)(dest))[dword_index] = ((unsigned long const *)(src))[dword_index]; \
                } \
            } \
        } \
    } while (0)

#define csmemcpy_fast(dest, src, size) \
    do { \
        assert_tag_debug_untracked_jul_11_2011(__LINE__, ((size)&MASK(2)) == 0); \
        if ((size) > 100) { \
            memcpy_big_crossplatform_internal(dest, src, size); \
        } else { \
            assert_tag_debug_untracked_jul_11_2011(__LINE__, pointer_is_aligned(dest, 2)); \
            assert_tag_debug_untracked_jul_11_2011(__LINE__, pointer_is_aligned(src, 2)); \
            if (!pointer_is_aligned(dest, 2) || !pointer_is_aligned(src, 2) || (((size)&MASK(2)) != 0)) { \
                do { \
                    static volatile long x_event_category_index = -1; \
                    s_event_properties properties = { _event_error, 0, x_event_category_index }; \
                    if (event_query(&properties)) { \
                        long event_id = event_process(&properties, "memory: memcpy_fast (or a variant) has been called with at least one unaligned parameter (%s, %d, 0x%x, 0x%x, 0x%x).  Falling back on memcpy.", __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, __LINE__, dest, src, size); \
                        if (properties.category_index == -1) { \
                            event_store_category(event_id, &x_event_category_index); \
                        } \
                    } \
                } while (0); \
                if ((size) > 100) { \
                    memcpy_big_crossplatform_internal(dest, src, size); \
                } else { \
                    memcpy(dest, src, size); \
                } \
                break; \
            } \
            { \
                unsigned long const dword_count = (size) >> 2; \
                for (unsigned long dword_index = 0; dword_index < dword_count; dword_index++) { \
                    ((unsigned long *)(dest))[dword_index] = ((unsigned long const *)(src))[dword_index]; \
                } \
            } \
        } \
    } while (0)

#define vwarn(expr, msg) \
    do { \
        if (expr) { \
            do { \
                static volatile long x_event_category_index = -1; \
                s_event_properties properties = { _event_critical, 0, x_event_category_index }; \
                if (event_query(&properties)) { \
                    long event_id = event_process(&properties, "vwarn: '%s'", (msg)); \
                    if (properties.category_index == -1) { \
                        event_store_category(event_id, &x_event_category_index); \
                    } \
                } \
            } while (0); \
            if (assert_is_debugger_present()) { \
                __debugbreak(); \
            } \
        } \
    } while (0)

long c_game_state_consumer_objects::determinism_debug_consumer_object_get_data(long object_index, void * data_out, long max_size)
{
    object_header_datum const * object_header = static_cast<object_header_datum const *>(datum_get(object_header_data, object_index));
    long final_data_size;
    void * data_start = data_out;
    prefetch(object_header);
#line 59
    csmemcpy_fast_struct(data_out, object_header, sizeof(object_header_datum));
    {
    object_header_datum * object_header_copy = static_cast<object_header_datum *>(data_out);
    object_header_copy->datum = NULL;
    object_header_copy->m_unknown_08 = 0;
    data_out = offset_pointer(data_out, sizeof(object_header_datum));
    prefetch_for_write(data_out, MIN(5120, max_size));

    long base_object_size = object_type_get_datum_size(static_cast<e_object_type>(object_header->type));
    prefetch_block(object_header->datum, base_object_size);
#line 86
    csmemcpy_fast(data_out, object_header->datum, base_object_size);

    {
    object_datum * object_copy = static_cast<object_datum *>(data_out);
    object_copy->object.flags.set(_object_has_havok_component_bit, false);
    object_copy->object.m_unknown_108 = NONE;

    if (TEST_BIT(_object_type_mask_unit, object_header->type))
    {
        object_datum * unit_copy = static_cast<object_datum *>(data_out);
        unit_copy->unit.m_unknown_338 = 0.0f;
        unit_copy->unit.m_unknown_33C = 0.0f;
    }
    if (TEST_BIT(_object_type_mask_weapon, object_header->type))
    {
        object_datum * weapon_copy = static_cast<object_datum *>(data_out);
        for (long slot_index = 0; slot_index < 2; slot_index++)
        {
            weapon_copy->weapon.m_unknown_240[slot_index].m_unknown_2C = NONE;
        }
        for (long barrel_index = 0; barrel_index < 2; barrel_index++)
        {
            weapon_copy->weapon.m_unknown_2A8[barrel_index].m_unknown_08 = NONE;
        }
        weapon_copy->weapon.m_unknown_2F4 = NONE;
        weapon_copy->weapon.m_unknown_328 = NONE;
        weapon_copy->weapon.m_unknown_32C = NONE;
    }
    if (TEST_BIT(_object_type_mask_biped, object_header->type))
    {
        object_datum * biped_copy = static_cast<object_datum *>(data_out);
        biped_copy->biped.flags.set(_biped_flag_bit_0, false);
        biped_copy->biped.flags.set(_biped_flag_bit_7, false);
    }
    if (TEST_BIT(_object_type_mask_vehicle, object_header->type))
    {
        object_datum * vehicle_copy = static_cast<object_datum *>(data_out);
        vehicle_copy->vehicle.m_unknown_D90 = NONE;
    }
    if (TEST_BIT(_object_type_mask_equipment, object_header->type))
    {
        object_datum * equipment_copy = static_cast<object_datum *>(data_out);
        equipment_copy->equipment.m_unknown_1E4 = NONE;
        equipment_copy->equipment.m_unknown_1E8 = NONE;
    }
    }
    data_out = offset_pointer(data_out, base_object_size);

    {
    object_datum const * object = object_header->datum;
    if (object->object.animation.size > 0)
    {
        c_animation_manager * animation_manager = static_cast<c_animation_manager *>(object_header_block_get(object_index, &object->object.animation));
#line 173
        csmemcpy_fast_struct(data_out, animation_manager, sizeof(c_animation_manager));
        static_cast<c_animation_manager *>(data_out)->clear_search_cache_function();
        data_out = offset_pointer(data_out, sizeof(c_animation_manager));
    }

    if (object->object.damage_sections.size > 0)
    {
        long damage_section_count = 0;
        void * object_damage_sections = object_header_block_get_with_count(object_index, &object->object.damage_sections, sizeof(s_object_damage_section), &damage_section_count);
#line 186
        csmemcpy_fast(data_out, object_damage_sections, object->object.damage_sections.size);
        for (long damage_section_index = 0; damage_section_index < damage_section_count; damage_section_index++)
        {
            s_object_damage_section * damage_section = &static_cast<s_object_damage_section *>(data_out)[damage_section_index];
            damage_section->m_unknown_14 = NONE;
        }
        data_out = offset_pointer(data_out, object->object.damage_sections.size);
    }

    if (object->object.regions.size > 0)
    {
        long region_count = 0;
        char * region_permutation_indices = NULL;
        object_region_information * region_information = NULL;
        object_get_region_information(object_index, &region_count, &region_permutation_indices, &region_information);
        prefetch_memory(region_permutation_indices, 0);
        prefetch_memory(region_permutation_indices, 128);
        prefetch_memory(region_information, 0);
        prefetch_memory(region_information, 128);
#line 218
        csmemcpy_fast_struct(data_out, &region_count, sizeof(region_count));
        data_out = offset_pointer(data_out, sizeof(region_count));
        {
        for (long region_index = 0; region_index < region_count; region_index++)
        {
            static_cast<char *>(data_out)[region_index] = region_permutation_indices[region_index];
        }
        {
        unsigned long aligned_size = align_up(region_count, 2);
        for (unsigned long byte_index = region_count; byte_index < aligned_size; byte_index++)
        {
            static_cast<char *>(data_out)[byte_index] = 0;
        }
        data_out = offset_pointer(data_out, aligned_size);
        }
        for (long region_index = 0; region_index < region_count; region_index++)
        {
#line 243
            csmemcpy_fast_struct(data_out, &region_information[region_index], sizeof(object_region_information));
            {
            object_region_information * region_information_copy = static_cast<object_region_information *>(data_out);
            region_information_copy->m_unknown_03 = 0;
            data_out = offset_pointer(data_out, sizeof(object_region_information));
            }
        }
        }
    }

    if (object->object.havok_component_index != NONE)
    {
        c_havok_component * havok_component = get_havok_component(object->object.havok_component_index);
        s_object_havok_component_data object_havok_component_data = { 0 };
        prefetch(havok_component);
        havok_component->calculate_heap_memory_usage(
            &object_havok_component_data.heap_memory_a,
            &object_havok_component_data.heap_memory_b,
            &object_havok_component_data.heap_memory_c,
            &object_havok_component_data.heap_memory_d);
        object_havok_component_data.object_index = havok_component->get_object_index();
        object_havok_component_data.controlling_rigid_body_index = havok_component->get_object_postion_controlling_rigid_body_index();
        object_havok_component_data.controlling_node_index = havok_component->get_object_postion_controlling_node_index();
        object_havok_component_data.has_dynamic_rigid_bodies = havok_component->has_dynamic_rigid_bodies();
        object_havok_component_data.has_dynamic_object_position_controlling_rigid_body = havok_component->has_dynamic_object_position_controlling_rigid_body();
        object_havok_component_data.is_connected_to_world = havok_component->is_connected_to_world();
        object_havok_component_data.records_contact_points = havok_component->records_contact_points();
        object_havok_component_data.was_constructed_active = havok_component->was_constructed_active();
        object_havok_component_data.is_keyframed = havok_component->is_keyframed();
        object_havok_component_data.is_sentinal = havok_component->is_sentinal();
        object_havok_component_data.is_constrained_to_world_bit = havok_component->is_constrained_to_world_bit();
        object_havok_component_data.is_one_body_object_space_component = havok_component->is_one_body_object_space_component();
        object_havok_component_data.is_physics_model_havok_component = havok_component->is_physics_model_havok_component();
        object_havok_component_data.has_phantom_shape_in_at_least_one_rigid_body = havok_component->has_phantom_shape_in_at_least_one_rigid_body();
        object_havok_component_data.using_rigid_body_no_phantom_power_version = havok_component->using_rigid_body_no_phantom_power_version();
        object_havok_component_data.rigid_body_count = havok_component->get_rigid_body_count();
        object_havok_component_data.maximum_rigid_body_size = havok_component->get_maximum_rigid_body_size();
        object_havok_component_data.bodies_in_phantoms_count = havok_component->get_bodies_in_phantoms_count();
        object_havok_component_data.contact_point_count = havok_object_contact_point_count(havok_component->get_object_index());
        object_havok_component_data.constraint_count = havok_component->get_constraint_count();
#line 292
        csmemcpy_fast_struct(data_out, &object_havok_component_data, sizeof(s_object_havok_component_data));
        data_out = offset_pointer(data_out, sizeof(s_object_havok_component_data));

        for (long rigid_body_index = 0; rigid_body_index < object_havok_component_data.rigid_body_count; rigid_body_index++)
        {
            s_rigid_body_data rigid_body_data = { 0 };
            havok_component->get_rigid_body_center_of_mass(rigid_body_index, &rigid_body_data.center_of_mass);
            havok_component->get_rigid_body_transform(rigid_body_index, &rigid_body_data.transform);
            havok_component->get_rigid_body_linear_velocity(rigid_body_index, &rigid_body_data.linear_velocity);
            havok_component->get_rigid_body_angular_velocity(rigid_body_index, &rigid_body_data.angular_velocity);
            havok_component->get_rigid_body_inverse_inertia_tensor(rigid_body_index, &rigid_body_data.inverse_inertia_tensor);
            rigid_body_data.mass = havok_component->get_rigid_body_mass(rigid_body_index);
            rigid_body_data.get_physics_model_rigid_body_index_count = havok_component->get_physics_model_rigid_body_index_count(rigid_body_index);
#line 307
            assert_tag_debug_untracked_jul_11_2011(307, VALID_COUNT(rigid_body_data.get_physics_model_rigid_body_index_count, NUMBEROF(rigid_body_data.physics_model_rigid_body_indices)));
            for (long i = 0; i < rigid_body_data.get_physics_model_rigid_body_index_count; i++)
            {
                rigid_body_data.physics_model_rigid_body_indices[i] = havok_component->get_physics_model_rigid_body_index(rigid_body_index, i);
            }
            rigid_body_data.pre_simulation_linear_velocity = *havok_component->get_rigid_body_pre_simulation_linear_velocity(rigid_body_index);
            rigid_body_data.pre_simulation_angular_velocity = *havok_component->get_rigid_body_pre_simulation_angular_velocity(rigid_body_index);
            rigid_body_data.pre_simulation_position = *havok_component->get_rigid_body_pre_simulation_position(rigid_body_index);
            rigid_body_data.has_infinite_inertia_tensor = havok_component->get_rigid_body_has_infinite_inertia_tensor(rigid_body_index);
            rigid_body_data.is_fixed = havok_component->get_rigid_body_is_fixed(rigid_body_index);
            rigid_body_data.is_keyframed = havok_component->get_rigid_body_is_keyframed(rigid_body_index);
            rigid_body_data.is_dynamic = havok_component->get_rigid_body_is_dynamic(rigid_body_index);
            rigid_body_data.radius = havok_component->rigid_body_calculate_radius(rigid_body_index);
            rigid_body_data.active = havok_component->is_active(rigid_body_index);
#line 330
            csmemcpy_fast_struct(data_out, &rigid_body_data, sizeof(s_rigid_body_data));
            data_out = offset_pointer(data_out, sizeof(s_rigid_body_data));
        }

        for (long bodies_in_phantom_index = 0; bodies_in_phantom_index < object_havok_component_data.bodies_in_phantoms_count; bodies_in_phantom_index++)
        {
            s_bodies_in_phantom_info bodies_in_phantom_info = { 0 };
            havok_component->get_bodies_in_phantom_info(bodies_in_phantom_index, &bodies_in_phantom_info.value_0, &bodies_in_phantom_info.value_4, &bodies_in_phantom_info.value_8);
#line 344
            csmemcpy_fast_struct(data_out, &bodies_in_phantom_info, sizeof(s_bodies_in_phantom_info));
            data_out = offset_pointer(data_out, sizeof(s_bodies_in_phantom_info));
        }

        {
        c_havok_contact_point_iterator contact_point_iterator(havok_component->get_object_index(), false);
        for (; contact_point_iterator.valid(); contact_point_iterator.next())
        {
            c_havok_contact_point * contact_point = contact_point_iterator.get_contact_point();
#line 352
            csmemcpy_fast_struct(data_out, contact_point, sizeof(c_havok_contact_point));
            {
            c_havok_contact_point * contact_point_copy = static_cast<c_havok_contact_point *>(data_out);
            contact_point_copy->set_impact_datum_index(NONE);
            data_out = offset_pointer(data_out, sizeof(c_havok_contact_point));
            }
        }
        }

        for (long constraint_index = 0; constraint_index < object_havok_component_data.constraint_count; constraint_index++)
        {
            s_constraint_info constraint_info = { 0 };
            constraint_info.reference = havok_component->get_physics_model_constraint_reference(constraint_index);
            havok_component->get_constraint_rigid_bodies(constraint_index,
                &constraint_info.rigid_body_a,
                &constraint_info.rigid_body_b,
                &constraint_info.rigid_body_c,
                &constraint_info.rigid_body_d);
            if (constraint_info.reference.type == 6)
            {
                csmemset(&constraint_info.pivot_a, 0, sizeof(real_point3d));
                csmemset(&constraint_info.pivot_b, 0, sizeof(real_point3d));
            }
            else
            {
                havok_component->get_constraint_pivots(constraint_index, &constraint_info.pivot_a, &constraint_info.pivot_b);
            }
            constraint_info.is_powered = havok_component->is_constraint_powered(constraint_index);
#line 382
            csmemcpy_fast_struct(data_out, &constraint_info, sizeof(s_constraint_info));
            data_out = offset_pointer(data_out, sizeof(s_constraint_info));
        }
    }

    s_object_definition const * object_definition = static_cast<s_object_definition const *>(tag_get('obje', object->object.definition_index));
    prefetch_memory(object_definition, 0);
    prefetch_memory(object_definition, 128);

    {
        long node_count = 0;
        real_orientation const * node_orientations = static_cast<real_orientation const *>(
            object_header_block_get_with_count(object_index, &object->object.node_orientations, sizeof(real_orientation), &node_count));
        if (node_count > 0)
        {
            unsigned long crc = fast_checksum_new();
            long size_to_prefetch = node_count * sizeof(real_orientation);
            prefetch_block(node_orientations, size_to_prefetch);
#line 559
            csmemcpy_fast_struct(data_out, &node_orientations[0], sizeof(real_orientation));
            data_out = offset_pointer(data_out, sizeof(real_orientation));
            if (object_definition->model_definition_index != NONE)
            {
                s_model_definition const * model_definition = static_cast<s_model_definition const *>(tag_get('hlmt', object_definition->model_definition_index));
                if (!model_definition->active_nodes.is_clear())
                {
                    c_big_flags_typed_no_init<long, 256> active_nodes = model_definition->active_nodes;
                    active_nodes.invert();
                    active_nodes.set_range(node_count, 255, false);
                    for (long node_index = 0; node_index < node_count; node_index++)
                    {
                        if (active_nodes.test(node_index))
                        {
                            crc = fast_checksum(crc, &node_orientations[node_index]);
                        }
                    }
                }
                else
                {
                    crc = fast_checksum_buffer(crc, node_orientations, object->object.node_orientations.size);
                }
            }
#line 587
            csmemcpy_fast_struct(data_out, &crc, sizeof(crc));
            data_out = offset_pointer(data_out, sizeof(crc));
        }
    }

    {
        long node_count = 0;
        real_orientation const * node_orientations = static_cast<real_orientation const *>(
            object_header_block_get_with_count(object_index, &object->object.original_node_orientations, sizeof(real_orientation), &node_count));
        if (node_count > 0)
        {
            unsigned long crc = fast_checksum_new();
            long size_to_prefetch = node_count * sizeof(real_orientation) + 128;
            prefetch_block(node_orientations, size_to_prefetch);
#line 604
            csmemcpy_fast_struct(data_out, &node_orientations[0], sizeof(real_orientation));
            data_out = offset_pointer(data_out, sizeof(real_orientation));
            if (object_definition->model_definition_index != NONE)
            {
                s_model_definition const * model_definition = static_cast<s_model_definition const *>(tag_get('hlmt', object_definition->model_definition_index));
                if (!model_definition->active_nodes.is_clear())
                {
                    c_big_flags_typed_no_init<long, 256> active_nodes = model_definition->active_nodes;
                    active_nodes.invert();
                    active_nodes.set_range(node_count, 255, false);
                    for (long node_index = 0; node_index < node_count; node_index++)
                    {
                        if (active_nodes.test(node_index))
                        {
                            crc = fast_checksum(crc, &node_orientations[node_index]);
                        }
                    }
                }
                else
                {
                    crc = fast_checksum_buffer(crc, node_orientations, object->object.original_node_orientations.size);
                }
            }
#line 632
            csmemcpy_fast_struct(data_out, &crc, sizeof(crc));
            data_out = offset_pointer(data_out, sizeof(crc));
        }
    }

    {
        long node_count = 0;
        real_matrix4x3 const * node_matrices = static_cast<real_matrix4x3 const *>(
            object_header_block_get_with_count(object_index, &object->object.node_matrices, sizeof(real_matrix4x3), &node_count));
        if (node_count > 0)
        {
            unsigned long crc = fast_checksum_new();
            long size_to_prefetch = node_count * sizeof(real_matrix4x3) + 128;
            prefetch_block(node_matrices, size_to_prefetch);
#line 649
            csmemcpy_fast_struct(data_out, &node_matrices[0], sizeof(real_matrix4x3));
            data_out = offset_pointer(data_out, sizeof(real_matrix4x3));
            if (object_definition->model_definition_index != NONE)
            {
                s_model_definition const * model_definition = static_cast<s_model_definition const *>(tag_get('hlmt', object_definition->model_definition_index));
                if (!model_definition->active_nodes.is_clear())
                {
                    c_big_flags_typed_no_init<long, 256> active_nodes = model_definition->active_nodes;
                    active_nodes.invert();
                    active_nodes.set_range(node_count, 255, false);
                    for (long node_index = 0; node_index < node_count; node_index++)
                    {
                        if (active_nodes.test(node_index))
                        {
                            crc = fast_checksum(crc, &node_matrices[node_index]);
                        }
                    }
                }
                else
                {
                    crc = fast_checksum_buffer(crc, node_matrices, object->object.node_matrices.size);
                }
            }
#line 677
            csmemcpy_fast_struct(data_out, &crc, sizeof(crc));
            data_out = offset_pointer(data_out, sizeof(crc));
        }
    }

    if (object->object.simulation_interpolation.size > 0)
    {
        void * interpolation_data_original = object_header_block_get(object_index, &object->object.simulation_interpolation);
#line 689
        csmemcpy_fast_struct(data_out, interpolation_data_original, 100);
        data_out = offset_pointer(data_out, 100);
    }

    if (TEST_BIT(_object_type_mask_mover, object_header->type))
    {
        object_datum const * mover = object_header->datum;
        if (mover->mover.action_state_storage.size > 0)
        {
            void * action_state = object_header_block_get(object_index, &mover->mover.action_state_storage);
#line 704
            csmemcpy_fast(data_out, action_state, mover->mover.action_state_storage.size);
            data_out = offset_pointer(data_out, mover->mover.action_state_storage.size);
        }
        if (mover->mover.motor_state.size > 0)
        {
            void * motor_state = object_header_block_get(object_index, &mover->mover.motor_state);
#line 713
            csmemcpy_fast(data_out, motor_state, mover->mover.motor_state.size);
            data_out = offset_pointer(data_out, mover->mover.motor_state.size);
        }
        if (mover->mover.motor_tasks.size > 0)
        {
            void * motor_tasks = object_header_block_get(object_index, &mover->mover.motor_tasks);
#line 722
            csmemcpy_fast(data_out, motor_tasks, mover->mover.motor_tasks.size);
            data_out = offset_pointer(data_out, mover->mover.motor_tasks.size);
        }
    }

    if (TEST_BIT(_object_type_mask_unit, object_header->type))
    {
        object_datum const * unit = object_header->datum;
        if (unit->unit.animation_storage.size > 0)
        {
            s_unit_animation const * unit_animation_original = static_cast<s_unit_animation const *>(
                object_header_block_get(object_index, &unit->unit.animation_storage));
            prefetch(unit_animation_original);
#line 739
            csmemcpy_fast_struct(data_out, unit_animation_original, sizeof(s_unit_animation));
            {
            s_unit_animation * unit_animation = static_cast<s_unit_animation *>(data_out);
            unit_animation->flags.set(_unit_animation_bit_5, false);
            unit_animation->flags.set(_unit_animation_bit_7, false);
            unit_animation->flags.set(_unit_animation_bit_8, false);
            unit_animation->m_unknown_04 = 0;
            data_out = offset_pointer(data_out, sizeof(s_unit_animation));
            }
        }
        if (unit->unit.speech_storage.size > 0)
        {
            s_unit_speech const * unit_speech_original = static_cast<s_unit_speech const *>(
                object_header_block_get(object_index, &unit->unit.speech_storage));
            prefetch(unit_speech_original);
#line 762
            csmemcpy_fast_struct(data_out, unit_speech_original, sizeof(s_unit_speech));
            {
            s_unit_speech * unit_speech = static_cast<s_unit_speech *>(data_out);
            unit_speech->m_unknown_58 = NONE;
            if (unit_speech->m_unknown_2C == 0)
            {
                csmemset(&unit_speech->m_unknown_2C, 0, 24);
                unit_speech->m_unknown_2C = 0;
            }
            data_out = offset_pointer(data_out, sizeof(s_unit_speech));
            }
        }
    }

    if (TEST_BIT(_object_type_mask_biped, object_header->type))
    {
        object_datum const * biped = object_header->datum;
        if (biped->object.animation.size > 0)
        {
            c_animation_manager const * animation_manager = static_cast<c_animation_manager const *>(
                object_header_block_get(object_index, &biped->object.animation));
            void * mixing_board_address = (void *)animation_manager->get_mixing_board_address();
#line 791
            csmemcpy_fast_struct(data_out, mixing_board_address, 1072);
            {
            unsigned char * mixing_board_copy = static_cast<unsigned char *>(data_out);
            csmemset(mixing_board_copy + 968, 0, 104);
            data_out = offset_pointer(data_out, 1072);
            }
        }
        if (biped->biped.last_node_matrices_storage.size > 0)
        {
            void * node_transforms = object_header_block_get(object_index, &biped->biped.last_node_matrices_storage);
            unsigned long crc = fast_checksum_new();
            long size_to_prefetch = biped->biped.last_node_matrices_storage.size + 128;
            prefetch_block(node_transforms, size_to_prefetch);
            crc = fast_checksum_buffer(crc, node_transforms, biped->biped.last_node_matrices_storage.size);
#line 814
            csmemcpy_fast_struct(data_out, &crc, sizeof(crc));
            data_out = offset_pointer(data_out, sizeof(crc));
        }
    }

    if (TEST_BIT(_object_type_mask_vehicle, object_header->type))
    {
        object_datum const * vehicle = object_header->datum;
        if (vehicle->vehicle.vehicle_physics_cache.size > 0)
        {
            long cache_count = 0;
            void * cache = object_header_block_get_with_count(object_index, &vehicle->vehicle.vehicle_physics_cache, sizeof(s_vehicle_physics_cache), &cache_count);
#line 832
            assert_tag_debug_untracked_jul_11_2011(832, (long)(sizeof(s_vehicle_physics_cache)*cache_count)==(long)vehicle->vehicle.vehicle_physics_cache.size);
#line 834
            csmemcpy_fast(data_out, cache, vehicle->vehicle.vehicle_physics_cache.size);
            data_out = offset_pointer(data_out, vehicle->vehicle.vehicle_physics_cache.size);
        }
        if (vehicle->object.animation.size > 0)
        {
            c_animation_manager const * animation_manager = static_cast<c_animation_manager const *>(
                object_header_block_get(object_index, &vehicle->object.animation));
            void * mixing_board_address = (void *)animation_manager->get_mixing_board_address();
#line 844
            csmemcpy_fast_struct(data_out, mixing_board_address, 676);
            data_out = offset_pointer(data_out, 676);
        }
    }

    if (TEST_BIT(_object_type_mask_giant, object_header->type))
    {
        object_datum const * giant = object_header->datum;
        if (giant->object.animation.size > 0)
        {
            c_animation_manager const * animation_manager = static_cast<c_animation_manager const *>(
                object_header_block_get(object_index, &giant->object.animation));
            void * mixing_board_address = (void *)animation_manager->get_mixing_board_address();
#line 860
            csmemcpy_fast_struct(data_out, mixing_board_address, 812);
            data_out = offset_pointer(data_out, 812);
        }
    }

    }
    }
    final_data_size = static_cast<unsigned char *>(data_out) - static_cast<unsigned char *>(data_start);
#line 868
    assert_tag_debug_untracked_jul_11_2011(868, final_data_size <= max_size);
    return final_data_size;
}

unsigned long c_game_state_consumer_objects::determinism_debug_consumer_object_get_checksum(unsigned long checksum, long object_index)
{
    long buffer_size = determinism_debug_manager_get_scratch_space_size();
    void * buf = determinism_debug_manager_get_scratch_space();
    long data_size = determinism_debug_consumer_object_get_data(object_index, buf, buffer_size);
    checksum = fast_checksum_buffer(checksum, buf, data_size);
    return checksum;
}

long c_game_state_consumer_objects::get_item_size(s_game_state_consumer_iterator const * iterator)
{
    long size = 0;
    c_data_iterator<object_header_datum> * data_iterator = NULL;
    object_header_datum * object_header = NULL;
    assert_tag_debug_untracked_jul_11_2011(897, iterator);
    data_iterator = c_game_state_consumer_datum_array<object_header_datum>::get_data_iterator(iterator);
    object_header = data_iterator->get_datum();
    size = object_type_get_datum_size(static_cast<e_object_type>(object_header->type));
    return size;
}

void c_game_state_consumer_objects::describe_item(s_game_state_consumer_iterator const * iterator, c_static_string<128> * description_out)
{
    c_data_iterator<object_header_datum> * data_iterator = NULL;
    long object_index = NONE;
    assert_tag_debug_untracked_jul_11_2011(913, iterator);
    assert_tag_debug_untracked_jul_11_2011(914, description_out);
    data_iterator = c_game_state_consumer_datum_array<object_header_datum>::get_data_iterator(iterator);
    object_index = data_iterator->get_index();
    description_out->set(object_describe(object_index));
}

unsigned long c_game_state_consumer_objects::get_deterministic_item_checksum(unsigned long checksum, long item_index, void const * game_state_base_address)
{
    checksum = determinism_debug_consumer_object_get_checksum(checksum, item_index);
    return checksum;
}

void c_game_state_consumer_objects::get_deterministic_item_data(long index, void const * game_state_base_address, void * data_out, long max_size, long * size_out)
{
    static long profile_index = profiler_add_new_definition("objects_get_det_item_data", 0, __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 941);
    c_profile_instance profile(profile_index);
    if (g_profiler_collection_enabled)
    {
        profile.begin();
    }
    assert_tag_debug_untracked_jul_11_2011(943, index != NONE);
    assert_tag_debug_untracked_jul_11_2011(944, game_state_base_address);
    assert_tag_debug_untracked_jul_11_2011(945, data_out);
    assert_tag_debug_untracked_jul_11_2011(946, size_out);
    *size_out = determinism_debug_consumer_object_get_data(index, data_out, max_size);
}

bool c_game_state_consumer_objects::compare_deterministic_item_data(long item_1_index, long item_1_size, void const * item_1_data, long item_2_index, long item_2_size, void const * item_2_data)
{
    bool result = false;
    long byte_offset = 0;
    assert_tag_debug_untracked_jul_11_2011(964, item_1_index != NONE);
    assert_tag_debug_untracked_jul_11_2011(965, item_1_size > 0);
    assert_tag_debug_untracked_jul_11_2011(966, item_1_data);
    assert_tag_debug_untracked_jul_11_2011(967, item_2_index != NONE);
    assert_tag_debug_untracked_jul_11_2011(968, item_2_size > 0);
    assert_tag_debug_untracked_jul_11_2011(969, item_2_data);
    assert_tag_debug_untracked_jul_11_2011(970, item_1_size == item_2_size);

    result = memcmp(item_1_data, item_2_data, item_1_size) == 0;
    if (!result)
    {

    static object_header_datum const * const original_object_header_1 = static_cast<object_header_datum const *>(item_1_data);
    static object_header_datum const * const original_object_header_2 = static_cast<object_header_datum const *>(item_2_data);

    unsigned char type_1 = original_object_header_1->type;
    unsigned char type_2 = original_object_header_2->type;
    if (type_1 != type_2)
    {
        determinism_log_status(_determinism_log_status_level_error, "object header compare: types differ [%d != %d]", type_1, type_2);
        vwarn(true, "object header compare: types differ");
        goto compare_done;
    }

    for (unsigned long byte_index = 0; byte_index < sizeof(object_header_datum); byte_index++)
    {
        if (static_cast<unsigned char const *>(item_1_data)[byte_index] != static_cast<unsigned char const *>(item_2_data)[byte_index])
        {
            determinism_log_status(_determinism_log_status_level_error, "object header compare: byte index %d address %p", byte_index, static_cast<unsigned char const *>(item_1_data) + byte_index);
            vwarn(true, "object header compare: offset");
            goto compare_done;
        }
    }

    byte_offset += sizeof(object_header_datum);
    item_1_data = offset_pointer(item_1_data, sizeof(object_header_datum));
    item_2_data = offset_pointer(item_2_data, sizeof(object_header_datum));

    {
    object_datum const * object_1 = static_cast<object_datum const *>(item_1_data);
    object_datum const * object_2 = static_cast<object_datum const *>(item_2_data);
    e_object_type object_1_type = object_1->object.m_object_identifier.get_type();
    e_object_type object_2_type = object_2->object.m_object_identifier.get_type();
    if (object_1_type != object_2_type)
    {
        determinism_log_status(_determinism_log_status_level_error, "object compare: object types differ [%d != %d]", object_1_type, object_2_type);
        vwarn(true, "object compare: object types differ");
        goto compare_done;
    }
    else
    {

    long base_object_size = object_type_get_datum_size(object_1_type);
    for (long byte_index = 0; byte_index < base_object_size; byte_index++)
    {
        if (static_cast<unsigned char const *>(item_1_data)[byte_index] != static_cast<unsigned char const *>(item_2_data)[byte_index])
        {
            determinism_log_status(_determinism_log_status_level_error, "object (type %d) compare: byte index %d address %p", object_1_type, byte_index, static_cast<unsigned char const *>(item_1_data) + byte_index);
            vwarn(true, "object compare: offset");
        }
    }
    byte_offset += base_object_size;
    item_1_data = offset_pointer(item_1_data, base_object_size);
    item_2_data = offset_pointer(item_2_data, base_object_size);

    if (object_1->object.animation.size > 0)
    {
        unsigned char const * animation_data_1 = static_cast<unsigned char const *>(item_1_data);
        unsigned char const * animation_data_2 = static_cast<unsigned char const *>(item_2_data);
        assert_tag_debug_untracked_jul_11_2011(1044, object_1->object.animation.size==object_2->object.animation.size);
        for (unsigned long byte_index = 0; byte_index < sizeof(c_animation_manager); byte_index++)
        {
            if (animation_data_1[byte_index] != animation_data_2[byte_index])
            {
                determinism_log_status(_determinism_log_status_level_error, "object animation managers differ: byte index %d address %p", byte_index, &animation_data_1[byte_index]);
                vwarn(true, "object animation managers differ: offset");
            }
        }
        byte_offset += sizeof(c_animation_manager);
        item_1_data = offset_pointer(item_1_data, sizeof(c_animation_manager));
        item_2_data = offset_pointer(item_2_data, sizeof(c_animation_manager));
    }

    if (object_1->object.damage_sections.size > 0)
    {
        unsigned char const * block_1 = static_cast<unsigned char const *>(item_1_data);
        unsigned char const * block_2 = static_cast<unsigned char const *>(item_2_data);
        assert_tag_debug_untracked_jul_11_2011(1066, object_1->object.damage_sections.size==object_2->object.damage_sections.size);
        for (long byte_index = 0; byte_index < object_1->object.damage_sections.size; byte_index++)
        {
            if (block_1[byte_index] != block_2[byte_index])
            {
                determinism_log_status(_determinism_log_status_level_error, "object damage sections differ: byte index %d address %p", byte_index, &block_1[byte_index]);
                vwarn(true, "object damage sections differ: offset");
            }
        }
        byte_offset += object_1->object.damage_sections.size;
        item_1_data = offset_pointer(item_1_data, object_1->object.damage_sections.size);
        item_2_data = offset_pointer(item_2_data, object_2->object.damage_sections.size);
    }

    if (object_1->object.regions.size > 0)
    {
        long const * region_count_1 = static_cast<long const *>(item_1_data);
        long const * region_count_2 = static_cast<long const *>(item_2_data);
        if (*region_count_1 != *region_count_2)
        {
            determinism_log_status(_determinism_log_status_level_error, "object region count differ: %d != %d", *region_count_1, *region_count_2);
            vwarn(true, "object region count differ: offset");
            byte_offset += sizeof(long);
            item_1_data = offset_pointer(item_1_data, sizeof(long));
            item_2_data = offset_pointer(item_2_data, sizeof(long));
            byte_offset += align_up(*region_count_1, 2);
            item_1_data = offset_pointer(item_1_data, align_up(*region_count_1, 2));
            item_2_data = offset_pointer(item_2_data, align_up(*region_count_2, 2));
            byte_offset += *region_count_1 * sizeof(object_region_information);
            item_1_data = offset_pointer(item_1_data, *region_count_1 * sizeof(object_region_information));
            item_2_data = offset_pointer(item_2_data, *region_count_2 * sizeof(object_region_information));
        }
        else
        {
            byte_offset += sizeof(long);
            item_1_data = offset_pointer(item_1_data, sizeof(long));
            item_2_data = offset_pointer(item_2_data, sizeof(long));
            char const * perm_1 = static_cast<char const *>(item_1_data);
            char const * perm_2 = static_cast<char const *>(item_2_data);
            for (long region_index = 0; region_index < *region_count_1; region_index++)
            {
                if (perm_1[region_index] != perm_2[region_index])
                {
                    determinism_log_status(_determinism_log_status_level_error, "object region permutation index %d differs: %d != %d", region_index, perm_1[region_index], perm_2[region_index]);
                    vwarn(true, "object region permutation indices: offset");
                }
            }
            long perm_size = align_up(*region_count_1, 2);
            byte_offset += perm_size;
            item_1_data = offset_pointer(item_1_data, perm_size);
            item_2_data = offset_pointer(item_2_data, perm_size);
            for (long region_index = 0; region_index < *region_count_1; region_index++)
            {
                object_region_information const * data_1 = static_cast<object_region_information const *>(item_1_data);
                object_region_information const * data_2 = static_cast<object_region_information const *>(item_2_data);
                if (memcmp(data_1, data_2, sizeof(object_region_information)) != 0)
                {
                    determinism_log_status(_determinism_log_status_level_error, "object region information index %d differs", region_index);
                    vwarn(true, "object region information: offset");
                }
                byte_offset += sizeof(object_region_information);
                item_1_data = offset_pointer(item_1_data, sizeof(object_region_information));
                item_2_data = offset_pointer(item_2_data, sizeof(object_region_information));
            }
        }
    }

    if (object_1->object.havok_component_index != NONE)
    {
        s_object_havok_component_data const * havok_1 = static_cast<s_object_havok_component_data const *>(item_1_data);
        s_object_havok_component_data const * havok_2 = static_cast<s_object_havok_component_data const *>(item_2_data);
        bool compare_havok_children = true;
        if (object_2->object.havok_component_index == NONE)
        {
            compare_havok_children = false;
            determinism_log_status(_determinism_log_status_level_error, "object havok component presence differs: object_1 has a component, object_2 does not.");
            vwarn(true, "object havok component presence differs");
            byte_offset += sizeof(s_object_havok_component_data);
            item_1_data = offset_pointer(item_1_data, sizeof(s_object_havok_component_data));
        }
        else
        {
            for (unsigned long byte_index = 0; byte_index < sizeof(s_object_havok_component_data); byte_index++)
            {
                if (reinterpret_cast<unsigned char const *>(havok_1)[byte_index] != reinterpret_cast<unsigned char const *>(havok_2)[byte_index])
                {
                    determinism_log_status(_determinism_log_status_level_error, "object havok component data differ: byte index %d address %p", byte_index, reinterpret_cast<unsigned char const *>(havok_1) + byte_index);
                    vwarn(true, "object havok component data differ");
                }
            }
            byte_offset += sizeof(s_object_havok_component_data);
            item_1_data = offset_pointer(item_1_data, sizeof(s_object_havok_component_data));
            item_2_data = offset_pointer(item_2_data, sizeof(s_object_havok_component_data));
        }

        if (compare_havok_children)
        {
            if (havok_1->rigid_body_count != havok_2->rigid_body_count)
            {
                determinism_log_status(_determinism_log_status_level_error, "object havok rigid_body_count differ: %d != %d", havok_1->rigid_body_count, havok_2->rigid_body_count);
                vwarn(true, "object rigid body count differ");
                byte_offset += havok_1->rigid_body_count * sizeof(s_rigid_body_data);
                item_1_data = offset_pointer(item_1_data, havok_1->rigid_body_count * sizeof(s_rigid_body_data));
                item_2_data = offset_pointer(item_2_data, havok_2->rigid_body_count * sizeof(s_rigid_body_data));
            }
            else
            {
                for (long rigid_body_index = 0; rigid_body_index < havok_1->rigid_body_count; rigid_body_index++)
                {
                    unsigned char const * rigid_body_data_1 = static_cast<unsigned char const *>(item_1_data);
                    unsigned char const * rigid_body_data_2 = static_cast<unsigned char const *>(item_2_data);
                    for (unsigned long byte_index = 0; byte_index < sizeof(s_rigid_body_data); byte_index++)
                    {
                        if (rigid_body_data_1[byte_index] != rigid_body_data_2[byte_index])
                        {
                            determinism_log_status(_determinism_log_status_level_error, "object havok component data differ (rigid body %d): byte index %d address %p", rigid_body_index, byte_index, &rigid_body_data_1[byte_index]);
                            vwarn(true, "object havok component data differ (rigid body)");
                        }
                    }
                    byte_offset += sizeof(s_rigid_body_data);
                    item_1_data = offset_pointer(item_1_data, sizeof(s_rigid_body_data));
                    item_2_data = offset_pointer(item_2_data, sizeof(s_rigid_body_data));
                }
            }

            if (havok_1->bodies_in_phantoms_count != havok_2->bodies_in_phantoms_count)
            {
                determinism_log_status(_determinism_log_status_level_error, "object havok bodies_in_phantoms_count differ: %d != %d", havok_1->bodies_in_phantoms_count, havok_2->bodies_in_phantoms_count);
                vwarn(true, "object bodies_in_phamtoms_count differ");
                byte_offset += havok_1->bodies_in_phantoms_count * sizeof(s_bodies_in_phantom_info);
                item_1_data = offset_pointer(item_1_data, havok_1->bodies_in_phantoms_count * sizeof(s_bodies_in_phantom_info));
                item_2_data = offset_pointer(item_2_data, havok_2->bodies_in_phantoms_count * sizeof(s_bodies_in_phantom_info));
            }
            else
            {
                for (long bip_index = 0; bip_index < havok_1->bodies_in_phantoms_count; bip_index++)
                {
                    unsigned char const * phantom_data_1 = static_cast<unsigned char const *>(item_1_data);
                    unsigned char const * phantom_data_2 = static_cast<unsigned char const *>(item_2_data);
                    for (unsigned long byte_index = 0; byte_index < sizeof(s_bodies_in_phantom_info); byte_index++)
                    {
                        if (phantom_data_1[byte_index] != phantom_data_2[byte_index])
                        {
                            determinism_log_status(_determinism_log_status_level_error, "object havok component data differ (body in phantom %d): byte index %d address %p", bip_index, byte_index, &phantom_data_1[byte_index]);
                            vwarn(true, "object havok component data differ (body in phantom)");
                        }
                    }
                    byte_offset += sizeof(s_bodies_in_phantom_info);
                    item_1_data = offset_pointer(item_1_data, sizeof(s_bodies_in_phantom_info));
                    item_2_data = offset_pointer(item_2_data, sizeof(s_bodies_in_phantom_info));
                }
            }

            if (havok_1->contact_point_count != havok_2->contact_point_count)
            {
                determinism_log_status(_determinism_log_status_level_error, "object havok contact_point_count differ: %d != %d", havok_1->contact_point_count, havok_2->contact_point_count);
                vwarn(true, "object contact_point_count differ");
                byte_offset += havok_1->contact_point_count * sizeof(c_havok_contact_point);
                item_1_data = offset_pointer(item_1_data, havok_1->contact_point_count * sizeof(c_havok_contact_point));
                item_2_data = offset_pointer(item_2_data, havok_2->contact_point_count * sizeof(c_havok_contact_point));
            }
            else
            {
                for (long cp_index = 0; cp_index < havok_1->contact_point_count; cp_index++)
                {
                    unsigned char const * contact_point_data_1 = static_cast<unsigned char const *>(item_1_data);
                    unsigned char const * contact_point_data_2 = static_cast<unsigned char const *>(item_2_data);
                    for (unsigned long byte_index = 0; byte_index < sizeof(c_havok_contact_point); byte_index++)
                    {
                        if (contact_point_data_1[byte_index] != contact_point_data_2[byte_index])
                        {
                            determinism_log_status(_determinism_log_status_level_error, "object havok component data differ (contact points %d): byte index %d address %p", cp_index, byte_index, &contact_point_data_2[byte_index]);
                            vwarn(true, "object havok component data differ (contact point)");
                        }
                    }
                    byte_offset += sizeof(c_havok_contact_point);
                    item_1_data = offset_pointer(item_1_data, sizeof(c_havok_contact_point));
                    item_2_data = offset_pointer(item_2_data, sizeof(c_havok_contact_point));
                }
            }

            if (havok_1->constraint_count != havok_2->constraint_count)
            {
                determinism_log_status(_determinism_log_status_level_error, "object havok constraint_count differ: %d != %d", havok_1->constraint_count, havok_2->constraint_count);
                vwarn(true, "object constraint_count differ");
                byte_offset += havok_1->constraint_count * sizeof(s_constraint_info);
                item_1_data = offset_pointer(item_1_data, havok_1->constraint_count * sizeof(s_constraint_info));
                item_2_data = offset_pointer(item_2_data, havok_2->constraint_count * sizeof(s_constraint_info));
            }
            else
            {
                for (long constraint_index = 0; constraint_index < havok_1->constraint_count; constraint_index++)
                {
                    unsigned char const * constraint_1 = static_cast<unsigned char const *>(item_1_data);
                    unsigned char const * constraint_2 = static_cast<unsigned char const *>(item_2_data);
                    for (unsigned long byte_index = 0; byte_index < sizeof(s_constraint_info); byte_index++)
                    {
                        if (constraint_1[byte_index] != constraint_2[byte_index])
                        {
                            determinism_log_status(_determinism_log_status_level_error, "object havok component data differ (constraint %d): byte index %d address %p", constraint_index, byte_index, &constraint_1[byte_index]);
                            vwarn(true, "object havok component data differ (constraint)");
                        }
                    }
                    byte_offset += sizeof(s_constraint_info);
                    item_1_data = offset_pointer(item_1_data, sizeof(s_constraint_info));
                    item_2_data = offset_pointer(item_2_data, sizeof(s_constraint_info));
                }
            }
        }
    }

    if (object_1->object.node_orientations.size > 0)
    {
        real_orientation const * orientation_data_1 = static_cast<real_orientation const *>(item_1_data);
        real_orientation const * orientation_data_2 = static_cast<real_orientation const *>(item_2_data);
        if (memcmp(orientation_data_1, orientation_data_2, sizeof(real_orientation)) != 0)
        {
            determinism_log_status(_determinism_log_status_level_error, "object root original node orientation differs");
            vwarn(true, "object root original node orientation differs");
        }
        byte_offset += sizeof(real_orientation);
        item_1_data = offset_pointer(item_1_data, sizeof(real_orientation));
        item_2_data = offset_pointer(item_2_data, sizeof(real_orientation));

        unsigned long matrices_crc_1 = *static_cast<unsigned long const *>(item_1_data);
        unsigned long matrices_crc_2 = *static_cast<unsigned long const *>(item_2_data);
        if (matrices_crc_1 != matrices_crc_2)
        {
            determinism_log_status(_determinism_log_status_level_error, "original node matrices crc differs");
            vwarn(true, "original node matrices crc differs");
        }
        byte_offset += sizeof(unsigned long);
        item_1_data = offset_pointer(item_1_data, sizeof(unsigned long));
        item_2_data = offset_pointer(item_2_data, sizeof(unsigned long));
    }

    if (object_1->object.original_node_orientations.size > 0)
    {
        real_orientation const * original_node_1 = static_cast<real_orientation const *>(item_1_data);
        real_orientation const * original_node_2 = static_cast<real_orientation const *>(item_2_data);
        if (memcmp(original_node_1, original_node_2, sizeof(real_orientation)) != 0)
        {
            determinism_log_status(_determinism_log_status_level_error, "object root node orientation differs");
            vwarn(true, "object root node orientation differs");
        }
        byte_offset += sizeof(real_orientation);
        item_1_data = offset_pointer(item_1_data, sizeof(real_orientation));
        item_2_data = offset_pointer(item_2_data, sizeof(real_orientation));

        unsigned long crc_1 = *static_cast<unsigned long const *>(item_1_data);
        unsigned long crc_2 = *static_cast<unsigned long const *>(item_2_data);
        if (crc_1 != crc_2)
        {
            determinism_log_status(_determinism_log_status_level_error, "object node orientations crc differs");
            vwarn(true, "object node orientations crc differs");
        }
        byte_offset += sizeof(unsigned long);
        item_1_data = offset_pointer(item_1_data, sizeof(unsigned long));
        item_2_data = offset_pointer(item_2_data, sizeof(unsigned long));
    }

    if (object_1->object.node_matrices.size > 0)
    {
        real_matrix4x3 const * node_matrix_1 = static_cast<real_matrix4x3 const *>(item_1_data);
        real_matrix4x3 const * node_matrix_2 = static_cast<real_matrix4x3 const *>(item_2_data);
        if (memcmp(node_matrix_1, node_matrix_2, sizeof(real_matrix4x3)) != 0)
        {
            determinism_log_status(_determinism_log_status_level_error, "object root node matrix differs");
            vwarn(true, "object root node matrix differs");
        }
        byte_offset += sizeof(real_matrix4x3);
        item_1_data = offset_pointer(item_1_data, sizeof(real_matrix4x3));
        item_2_data = offset_pointer(item_2_data, sizeof(real_matrix4x3));

        unsigned long crc_1 = *static_cast<unsigned long const *>(item_1_data);
        unsigned long crc_2 = *static_cast<unsigned long const *>(item_2_data);
        if (crc_1 != crc_2)
        {
            determinism_log_status(_determinism_log_status_level_error, "object node matrices crc differs");
            vwarn(true, "object node matrices crc differs");
        }
        byte_offset += sizeof(unsigned long);
        item_1_data = offset_pointer(item_1_data, sizeof(unsigned long));
        item_2_data = offset_pointer(item_2_data, sizeof(unsigned long));
    }

    if (object_1->object.simulation_interpolation.size > 0)
    {
        unsigned char const * interpolation_data_1 = static_cast<unsigned char const *>(item_1_data);
        unsigned char const * interpolation_data_2 = static_cast<unsigned char const *>(item_2_data);
        assert_tag_debug_untracked_jul_11_2011(1560, object_1->object.simulation_interpolation.size==object_2->object.simulation_interpolation.size);
        for (unsigned long byte_index = 0; byte_index < 100; byte_index++)
        {
            if (interpolation_data_1[byte_index] != interpolation_data_2[byte_index])
            {
                determinism_log_status(_determinism_log_status_level_error, "object simulation interpolation state differ: byte index %d address %p", byte_index, &interpolation_data_1[byte_index]);
                vwarn(true, "object simulation interpolation state differ: offset");
            }
        }
        byte_offset += 100;
        item_1_data = offset_pointer(item_1_data, 100);
        item_2_data = offset_pointer(item_2_data, 100);
    }

    if (TEST_BIT(_object_type_mask_mover, object_1_type))
    {
        object_datum const * mover_1 = object_1;
        object_datum const * mover_2 = object_2;
        if (mover_1->mover.action_state_storage.size > 0)
        {
            unsigned char const * action_state_1 = static_cast<unsigned char const *>(item_1_data);
            unsigned char const * action_state_2 = static_cast<unsigned char const *>(item_2_data);
            assert_tag_debug_untracked_jul_11_2011(1587, mover_1->mover.action_state_storage.size==mover_2->mover.action_state_storage.size);
            for (long byte_index = 0; byte_index < mover_1->mover.action_state_storage.size; byte_index++)
            {
                if (action_state_1[byte_index] != action_state_2[byte_index])
                {
                    determinism_log_status(_determinism_log_status_level_error, "mover action states differ: byte index %d address %p", byte_index, &action_state_1[byte_index]);
                    vwarn(true, "mover action states differ: offset");
                }
            }
            byte_offset += mover_1->mover.action_state_storage.size;
            item_1_data = offset_pointer(item_1_data, mover_1->mover.action_state_storage.size);
            item_2_data = offset_pointer(item_2_data, mover_1->mover.action_state_storage.size);
        }
        if (mover_1->mover.motor_state.size > 0)
        {
            unsigned char const * motor_state_1 = static_cast<unsigned char const *>(item_1_data);
            unsigned char const * motor_state_2 = static_cast<unsigned char const *>(item_2_data);
            assert_tag_debug_untracked_jul_11_2011(1609, mover_1->mover.motor_state.size==mover_2->mover.motor_state.size);
            for (long byte_index = 0; byte_index < mover_1->mover.motor_state.size; byte_index++)
            {
                if (motor_state_1[byte_index] != motor_state_2[byte_index])
                {
                    determinism_log_status(_determinism_log_status_level_error, "mover motor program states differ: byte index %d address %p", byte_index, &motor_state_1[byte_index]);
                    vwarn(true, "mover motor program states differ: offset");
                }
            }
            byte_offset += mover_1->mover.motor_state.size;
            item_1_data = offset_pointer(item_1_data, mover_1->mover.motor_state.size);
            item_2_data = offset_pointer(item_2_data, mover_1->mover.motor_state.size);
        }
        if (mover_1->mover.motor_tasks.size > 0)
        {
            unsigned char const * motor_tasks_1 = static_cast<unsigned char const *>(item_1_data);
            unsigned char const * motor_tasks_2 = static_cast<unsigned char const *>(item_2_data);
            assert_tag_debug_untracked_jul_11_2011(1631, mover_1->mover.motor_tasks.size==mover_2->mover.motor_tasks.size);
            for (long byte_index = 0; byte_index < mover_1->mover.motor_tasks.size; byte_index++)
            {
                if (motor_tasks_1[byte_index] != motor_tasks_2[byte_index])
                {
                    determinism_log_status(_determinism_log_status_level_error, "mover motor tasks differ: byte index %d address %p", byte_index, &motor_tasks_1[byte_index]);
                    vwarn(true, "mover motor tasks differ: offset");
                }
            }
            byte_offset += mover_1->mover.motor_tasks.size;
            item_1_data = offset_pointer(item_1_data, mover_1->mover.motor_tasks.size);
            item_2_data = offset_pointer(item_2_data, mover_1->mover.motor_tasks.size);
        }
    }

    if (TEST_BIT(_object_type_mask_unit, object_1_type))
    {
        object_datum const * unit_1 = object_1;
        object_datum const * unit_2 = object_2;
        if (unit_1->unit.animation_storage.size > 0)
        {
            unsigned char const * data_1 = static_cast<unsigned char const *>(item_1_data);
            unsigned char const * data_2 = static_cast<unsigned char const *>(item_2_data);
            assert_tag_debug_untracked_jul_11_2011(1660, unit_1->unit.animation_storage.size==unit_2->unit.animation_storage.size);
            for (unsigned long byte_index = 0; byte_index < sizeof(s_unit_animation); byte_index++)
            {
                if (data_1[byte_index] != data_2[byte_index])
                {
                    determinism_log_status(_determinism_log_status_level_error, "unit animations differ: byte index %d address %p", byte_index, &data_1[byte_index]);
                    vwarn(true, "unit animations differ: offset");
                }
            }
            byte_offset += sizeof(s_unit_animation);
            item_1_data = offset_pointer(item_1_data, sizeof(s_unit_animation));
            item_2_data = offset_pointer(item_2_data, sizeof(s_unit_animation));
        }
        if (unit_1->unit.speech_storage.size > 0)
        {
            unsigned char const * speech_1 = static_cast<unsigned char const *>(item_1_data);
            unsigned char const * speech_2 = static_cast<unsigned char const *>(item_2_data);
            assert_tag_debug_untracked_jul_11_2011(1683, unit_1->unit.speech_storage.size==unit_2->unit.speech_storage.size);
            for (unsigned long byte_index = 0; byte_index < sizeof(s_unit_speech); byte_index++)
            {
                if (speech_1[byte_index] != speech_2[byte_index])
                {
                    determinism_log_status(_determinism_log_status_level_error, "unit speech differ: byte index %d address %p", byte_index, &speech_1[byte_index]);
                    vwarn(true, "unit speech differ: offset");
                }
            }
            byte_offset += sizeof(s_unit_speech);
            item_1_data = offset_pointer(item_1_data, sizeof(s_unit_speech));
            item_2_data = offset_pointer(item_2_data, sizeof(s_unit_speech));
        }
    }

    if (TEST_BIT(_object_type_mask_biped, object_1_type))
    {
        object_datum const * biped_1 = object_1;
        object_datum const * biped_2 = object_2;
        if (biped_1->object.animation.size > 0)
        {
            unsigned char const * mixing_board_1 = static_cast<unsigned char const *>(item_1_data);
            unsigned char const * mixing_board_2 = static_cast<unsigned char const *>(item_2_data);
            assert_tag_debug_untracked_jul_11_2011(1712, biped_1->object.animation.size==biped_2->object.animation.size);
            for (unsigned long byte_index = 0; byte_index < 1072; byte_index++)
            {
                if (mixing_board_1[byte_index] != mixing_board_2[byte_index])
                {
                    determinism_log_status(_determinism_log_status_level_error, "biped mixing board state differ: byte index %d address %p", byte_index, &mixing_board_1[byte_index]);
                    vwarn(true, "biped mixing board state differ: offset");
                }
            }
            byte_offset += 1072;
            item_1_data = offset_pointer(item_1_data, 1072);
            item_2_data = offset_pointer(item_2_data, 1072);
        }
        if (biped_1->biped.last_node_matrices_storage.size > 0)
        {
            unsigned long last_node_crc_1 = *static_cast<unsigned long const *>(item_1_data);
            unsigned long last_node_crc_2 = *static_cast<unsigned long const *>(item_2_data);
            if (last_node_crc_1 != last_node_crc_2)
            {
                determinism_log_status(_determinism_log_status_level_error, "biped last_node_matrices_storage crc differs!");
                vwarn(true, "biped last_node_matrices_storage crc differs!");
            }
            byte_offset += sizeof(unsigned long);
            item_1_data = offset_pointer(item_1_data, sizeof(unsigned long));
            item_2_data = offset_pointer(item_2_data, sizeof(unsigned long));
        }
    }

    if (TEST_BIT(_object_type_mask_vehicle, object_1_type))
    {
        object_datum const * vehicle_1 = object_1;
        object_datum const * vehicle_2 = object_2;
        if (vehicle_1->vehicle.vehicle_physics_cache.size > 0)
        {
            unsigned char const * vehicle_cache_1 = static_cast<unsigned char const *>(item_1_data);
            unsigned char const * vehicle_cache_2 = static_cast<unsigned char const *>(item_2_data);
            assert_tag_debug_untracked_jul_11_2011(1758, vehicle_1->vehicle.vehicle_physics_cache.size==vehicle_2->vehicle.vehicle_physics_cache.size);
            for (long byte_index = 0; byte_index < vehicle_1->vehicle.vehicle_physics_cache.size; byte_index++)
            {
                if (vehicle_cache_1[byte_index] != vehicle_cache_2[byte_index])
                {
                    determinism_log_status(_determinism_log_status_level_error, "vehicle physics cache state differs: byte index %d address %p", byte_index, &vehicle_cache_1[byte_index]);
                    vwarn(true, "vehicle physics cache state differ: offset");
                }
            }
            byte_offset += vehicle_1->vehicle.vehicle_physics_cache.size;
            item_1_data = offset_pointer(item_1_data, vehicle_1->vehicle.vehicle_physics_cache.size);
            item_2_data = offset_pointer(item_2_data, vehicle_1->vehicle.vehicle_physics_cache.size);
        }
        if (vehicle_1->object.animation.size > 0)
        {
            unsigned char const * mixing_board_1 = static_cast<unsigned char const *>(item_1_data);
            unsigned char const * mixing_board_2 = static_cast<unsigned char const *>(item_2_data);
            assert_tag_debug_untracked_jul_11_2011(1781, vehicle_1->object.animation.size==vehicle_2->object.animation.size);
            for (unsigned long byte_index = 0; byte_index < 676; byte_index++)
            {
                if (mixing_board_1[byte_index] != mixing_board_2[byte_index])
                {
                    determinism_log_status(_determinism_log_status_level_error, "vehicle mixing board state differ: byte index %d address %p", byte_index, &mixing_board_1[byte_index]);
                    vwarn(true, "vehicle mixing board state differ: offset");
                }
            }
            byte_offset += 676;
            item_1_data = offset_pointer(item_1_data, 676);
            item_2_data = offset_pointer(item_2_data, 676);
        }
    }

    if (TEST_BIT(_object_type_mask_giant, object_1_type))
    {
        object_datum const * giant_1 = object_1;
        object_datum const * giant_2 = object_2;
        if (giant_1->object.animation.size > 0)
        {
            unsigned char const * giant_mixing_1 = static_cast<unsigned char const *>(item_1_data);
            unsigned char const * giant_mixing_2 = static_cast<unsigned char const *>(item_2_data);
            assert_tag_debug_untracked_jul_11_2011(1809, giant_1->object.animation.size==giant_2->object.animation.size);
            for (unsigned long byte_index = 0; byte_index < 812; byte_index++)
            {
                if (giant_mixing_1[byte_index] != giant_mixing_2[byte_index])
                {
                    determinism_log_status(_determinism_log_status_level_error, "giant mixing board state differ: byte index %d address %p", byte_index, &giant_mixing_1[byte_index]);
                    vwarn(true, "giant mixing board state differ: offset");
                }
            }
            byte_offset += 812;
            item_1_data = offset_pointer(item_1_data, 812);
            item_2_data = offset_pointer(item_2_data, 812);
        }
    }

    if (byte_offset != item_1_size)
    {
        determinism_log_status(_determinism_log_status_level_error, "object compare: mismatch compared byte count, could be a bug, or a mismatch in the sample size due to e.g. havok rebuilding w/ fewer rigid bodies.");
        vwarn(true, "object compare: mismatch compared byte count");
    }
    }
    }

    }

compare_done:
    return result;
}
