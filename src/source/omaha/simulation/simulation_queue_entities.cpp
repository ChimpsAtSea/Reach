/* ---------- headers */

#include <string.h>

#include "omaha\cseries\cseries.h"
#include "core\corelib\cseries\cseries_asserts.h"
#include "core\corelib\cseries\cseries_events.h"
#include "foundation\baselib\datatypes\data_array.h"
#include "omaha\game\game_time.h"
#include "omaha\game\player_control.h"
#include "omaha\game\player_rewards\player_grade_definitions.h"
#include "omaha\main\main_game.h"
#include "omaha\memory\bitstream.h"
#include "omaha\memory\static_arrays.h"
#include "omaha\networking\session\network_session_parameter_types.h"
#include "omaha\networking\session\network_session_parameters_matchmaking.h"
#include "omaha\objects\objects.h"
#include "omaha\simulation\simulation.h"
#include "omaha\simulation\simulation_entity_database.h"
#include "omaha\simulation\simulation_entity_encoding.h"
#include "omaha\simulation\simulation_object_glue.h"
#include "omaha\simulation\simulation_queue.h"
#include "omaha\simulation\simulation_queue_entities.h"
#include "omaha\simulation\simulation_type_collection.h"
#include "omaha\simulation\simulation_world.h"
#include "omaha\sound\game_sound.h"
#include "omaha\units\units.h"

#pragma push_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\simulation\\simulation_queue_entities.cpp"

#undef assert
#define assert(expression) assert_tag_debug_untracked_jul_11_2011(__LINE__, expression)

/* ---------- public code */

bool simulation_queue_entity_creation_allocate(
    s_simulation_queue_entity_data * entity_data,
    t_simulation_entity_update_mask initial_update_mask,
    c_simulation_queue_element ** out_element,
    long * out_simulation_object_glue_index)
{
    bool success = false;
    long simulation_object_glue_index = NONE;
    c_simulation_queue_element * allocated_element = NULL;

    assert_tag_debug_untracked_jul_11_2011(111, game_is_distributed());
    assert_tag_debug_untracked_jul_11_2011(112, !game_is_playback());

    simulation_object_glue_index = simulation_object_glue_create();
    if (simulation_object_glue_index == NONE)
    {
        generate_event(
            _event_error,
            "networking:simulation:queue:entities: failed to create object glue index for entity creation (entity type %d)",
            entity_data->entity_type);
    }
    else
    {
        c_simulation_type_collection * collection = simulation_get_type_collection();
        c_simulation_entity_definition * definition = collection->get_entity_definition(entity_data->entity_type);
        long size = 0;
        unsigned char buffer[k_simulation_entity_creation_size];

        definition->prepare_creation_data_for_gameworld(
            entity_data->creation_data_size,
            entity_data->creation_data);
        definition->prepare_state_data_for_gameworld(
            initial_update_mask,
            entity_data->state_data_size,
            entity_data->state_data);

        if (!encode_simulation_queue_creation_to_buffer(
                buffer,
                sizeof(buffer),
                simulation_object_glue_index,
                entity_data,
                initial_update_mask,
                &size))
        {
            generate_event(
                _event_error,
                "networking:simulation:queue:entities: failed to encode entity creation to buffer type %d",
                entity_data->entity_type);
        }
        else
        {
            c_simulation_world * world = simulation_get_world();
            world->simulation_queue_allocate(_simulation_queue_element_type_entity_creation, size, &allocated_element);
            if (allocated_element == NULL)
            {
                if (game_time_initialized() && (game_time_get_paused() || game_time_get_speed() == 0.0f))
                {
                    generate_event(
                        _event_warning,
                        "networking:simulation:queue:entities: failed to allocate element for entity %d/%d (creation)",
                        entity_data->entity_type,
                        size);
                }
                else
                {
                    generate_event(
                        _event_critical,
                        "networking:simulation:queue:entities: failed to allocate element for entity %d/%d (creation)",
                        entity_data->entity_type,
                        size);
                }
            }
            else
            {
                memcpy(allocated_element->m_data, buffer, size);
                success = true;
            }
        }
    }

    if (!success)
    {
        if (simulation_object_glue_index != NONE)
        {
            simulation_object_glue_delete(simulation_object_glue_index);
        }
        if (allocated_element != NULL)
        {
            c_simulation_world * world = simulation_get_world();
            world->simulation_queue_free(allocated_element);
        }
    }
    else
    {
        *out_element = allocated_element;
        *out_simulation_object_glue_index = simulation_object_glue_index;
    }

    return success;
}

void simulation_queue_entity_creation_insert(c_simulation_queue_element * simulation_queue_element)
{
    c_simulation_world * world = simulation_get_world();
    assert_tag_debug_untracked_jul_11_2011(194, simulation_queue_element->m_type == _simulation_queue_element_type_entity_creation);
    world->simulation_queue_enqueue(simulation_queue_element);
}

void simulation_queue_entity_creation_apply(c_simulation_queue_element const * element)
{
    assert_tag_debug_untracked_jul_11_2011(204, element);
    assert_tag_debug_untracked_jul_11_2011(205, element->m_type == _simulation_queue_element_type_entity_creation);

    if (game_is_distributed())
    {
        s_simulation_queue_decoded_creation_data decoded_creation_data;
        memset(&decoded_creation_data, 0, sizeof(decoded_creation_data));

        if (!decode_simulation_queue_creation_from_buffer(
                static_cast<unsigned char *>(element->m_data),
                element->m_data_size,
                &decoded_creation_data))
        {
            generate_event(_event_error, "networking:simulation:queue: failed to decode creation");
        }
        else
        {
            c_simulation_type_collection * type_collection = simulation_get_type_collection();
            c_simulation_entity_definition * entity_definition =
                type_collection->get_entity_definition(decoded_creation_data.entity_type);
            bool success = true;

            assert_tag_debug_untracked_jul_11_2011(227, decoded_creation_data.simulation_object_glue_index != NONE);

            if (game_is_playback())
            {
                long created_simulation_object_glue_index =
                    simulation_object_glue_create_at_index(decoded_creation_data.simulation_object_glue_index);
                assert_tag_debug_untracked_jul_11_2011(239, created_simulation_object_glue_index != NONE);
                assert_tag_debug_untracked_jul_11_2011(
                    240,
                    created_simulation_object_glue_index == decoded_creation_data.simulation_object_glue_index);

                if (created_simulation_object_glue_index != decoded_creation_data.simulation_object_glue_index ||
                    created_simulation_object_glue_index == NONE)
                {
                    generate_event(
                        _event_error,
                        "networking:simulation:queue:entities: failed to create object glue index (during playback) for entity type %d",
                        decoded_creation_data.entity_type);
                    success = false;
                }
            }

            if (success)
            {
                success = entity_definition->create_game_entity(
                    decoded_creation_data.simulation_object_glue_index,
                    decoded_creation_data.creation_data_size,
                    decoded_creation_data.creation_data,
                    decoded_creation_data.initial_update_mask,
                    decoded_creation_data.state_data_size,
                    decoded_creation_data.state_data);
                if (!success)
                {
                    generate_event(
                        _event_warning,
                        "networking:simulation:queue:entities: failed to create game entity for entity type %d",
                        decoded_creation_data.entity_type);
                }
            }
        }
    }
}

s_simulation_queue_decoded_creation_data::s_simulation_queue_decoded_creation_data(void)
{
}

bool simulation_queue_entity_update_allocate(
    s_simulation_queue_entity_data * entity_data,
    long simulation_object_glue_index,
    t_simulation_entity_update_mask update_mask,
    bool out_of_order,
    c_simulation_queue_element ** out_element)
{
    bool success = false;
    c_simulation_queue_element * allocated_element = NULL;

    assert_tag_debug_untracked_jul_11_2011(282, game_is_distributed());
    assert_tag_debug_untracked_jul_11_2011(283, !game_is_playback());
    assert_tag_debug_untracked_jul_11_2011(284, entity_data->entity_index != NONE);
    assert_tag_debug_untracked_jul_11_2011(285, simulation_object_glue_index != NONE);
    assert_tag_debug_untracked_jul_11_2011(286, simulation_object_glue_index_valid(simulation_object_glue_index));

    if (entity_data->entity_index == NONE)
    {
        generate_event(
            _event_error,
            "networking:simulation:queue:entities: attempting to enqueue update with bad entity index (type %d)",
            entity_data->entity_type);
    }
    else if (simulation_object_glue_index == NONE)
    {
        generate_event(
            _event_error,
            "networking:simulation:queue:entities: attempting to enqueue update with bad object glue index (type %d)",
            entity_data->entity_type);
    }
    else
    {
        c_simulation_type_collection * type_collection = simulation_get_type_collection();
        c_simulation_entity_definition * entity_definition = type_collection->get_entity_definition(entity_data->entity_type);
        long bytes_written = 0;
        unsigned char buffer[k_simulation_entity_update_size];

        entity_definition->prepare_state_data_for_gameworld(
            update_mask,
            entity_data->state_data_size,
            entity_data->state_data);

        if (!encode_simulation_queue_update_to_buffer(
                buffer,
                sizeof(buffer),
                entity_data,
                simulation_object_glue_index,
                update_mask,
                out_of_order,
                &bytes_written))
        {
            generate_event(
                _event_error,
                "networking:simulation:queue failed to encode update type %d",
                entity_data->entity_type);
        }
        else
        {
            c_simulation_world * world = simulation_get_world();
            world->simulation_queue_allocate(_simulation_queue_element_type_entity_update, bytes_written, &allocated_element);
            if (allocated_element == NULL)
            {
                if (game_time_initialized() && (game_time_get_paused() || game_time_get_speed() == 0.0f))
                {
                    generate_event(
                        _event_warning,
                        "networking:simulation:queue:entities: failed to allocate element for entity %d/%d (update)",
                        entity_data->entity_type,
                        bytes_written);
                }
                else
                {
                    generate_event(
                        _event_critical,
                        "networking:simulation:queue:entities: failed to allocate element for entity %d/%d (update)",
                        entity_data->entity_type,
                        bytes_written);
                }
            }
            else
            {
                memcpy(allocated_element->m_data, buffer, bytes_written);
                success = true;
            }
        }
    }

    if (!success)
    {
        if (allocated_element != NULL)
        {
            c_simulation_world * world = simulation_get_world();
            world->simulation_queue_free(allocated_element);
        }
    }
    else
    {
        *out_element = allocated_element;
    }

    return success;
}

void simulation_queue_entity_update_insert(c_simulation_queue_element * simulation_queue_element)
{
    c_simulation_world * world = simulation_get_world();
    assert_tag_debug_untracked_jul_11_2011(371, simulation_queue_element->m_type == _simulation_queue_element_type_entity_update);
    world->simulation_queue_enqueue(simulation_queue_element);
}

void simulation_queue_entity_update_apply(c_simulation_queue_element const * element)
{
    assert_tag_debug_untracked_jul_11_2011(381, element);
    assert_tag_debug_untracked_jul_11_2011(382, element->m_type == _simulation_queue_element_type_entity_update);

    if (game_is_distributed())
    {
        s_simulation_queue_decoded_update_data decoded_update_data;
        memset(&decoded_update_data, 0, sizeof(decoded_update_data));

        if (!decode_simulation_queue_update_from_buffer(
                static_cast<unsigned char *>(element->m_data),
                element->m_data_size,
                &decoded_update_data))
        {
            generate_event(_event_error, "networking:simulation:queue: failed to decode update");
        }
        else
        {
            c_simulation_type_collection * type_collection = simulation_get_type_collection();
            c_simulation_entity_definition * entity_definition =
                type_collection->get_entity_definition(decoded_update_data.entity_type);

            if (decoded_update_data.out_of_order)
            {
                if (!entity_definition->update_game_entity_with_out_of_order_data(
                        decoded_update_data.simulation_object_glue_index,
                        decoded_update_data.update_mask,
                        decoded_update_data.update_data_size,
                        decoded_update_data.update_data))
                {
                    generate_event(
                        _event_warning,
                        "networking:simulation:queue:entities: failed to apply out-of-order update to game entity (type %d 0x%8X)",
                        decoded_update_data.entity_type,
                        decoded_update_data.simulation_object_glue_index);
                }
            }
            else
            {
                if (!entity_definition->update_game_entity(
                        decoded_update_data.simulation_object_glue_index,
                        decoded_update_data.update_mask,
                        decoded_update_data.update_data_size,
                        decoded_update_data.update_data))
                {
                    generate_event(
                        _event_warning,
                        "networking:simulation:queue:entities: failed to apply update to game entity (type %d 0x%8X)",
                        decoded_update_data.entity_type,
                        decoded_update_data.simulation_object_glue_index);
                }
            }
        }
    }
}

s_simulation_queue_decoded_update_data::s_simulation_queue_decoded_update_data(void)
{
}

void simulation_queue_entity_deletion_insert(s_simulation_entity const * entity, bool force_cleanup)
{
    bool success = false;
    long encoded_size = 0;
    unsigned char encoded_buffer[512];
    c_bitstream bitstream(encoded_buffer, sizeof(encoded_buffer));

    assert_tag_debug_untracked_jul_11_2011(444, entity);
    assert_tag_debug_untracked_jul_11_2011(445, game_is_distributed());
    assert_tag_debug_untracked_jul_11_2011(446, !game_is_playback());
    assert_tag_debug_untracked_jul_11_2011(447, entity->entity_index != NONE);
    assert_tag_debug_untracked_jul_11_2011(448, entity->simulation_object_glue_index != NONE);
    assert_tag_debug_untracked_jul_11_2011(449, simulation_object_glue_index_valid(entity->simulation_object_glue_index));

    bitstream.begin_writing(1);
    simulation_queue_entity_encode_header(&bitstream, entity->entity_type, entity->simulation_object_glue_index);
    bitstream.write_bool("force-cleanup", force_cleanup);
    bitstream.finish_writing(NULL);
    encoded_size = bitstream.get_space_used_in_bytes();

    if (bitstream.error_occurred())
    {
        generate_event(
            _event_error,
            "networking:simulation:queue: failed to encode deletion for type %d",
            entity->entity_type);
    }
    else
    {
        c_simulation_world * world = simulation_get_world();
        c_simulation_queue_element * element = NULL;
        world->simulation_queue_allocate(_simulation_queue_element_type_entity_deletion, encoded_size, &element);
        if (element == NULL)
        {
            if (game_time_initialized() && (game_time_get_paused() || game_time_get_speed() == 0.0f))
            {
                generate_event(
                    _event_warning,
                    "networking:simulation:queue: failed to allocate element for entity %d/%d (deletion)",
                    entity->entity_type,
                    encoded_size);
            }
            else
            {
                generate_event(
                    _event_critical,
                    "networking:simulation:queue: failed to allocate element for entity %d/%d (deletion)",
                    entity->entity_type,
                    encoded_size);
            }
        }
        else
        {
            memcpy(element->m_data, encoded_buffer, encoded_size);
            world->simulation_queue_enqueue(element);
            success = true;
        }
    }
}

void simulation_queue_entity_deletion_apply(c_simulation_queue_element const * element)
{
    c_simulation_entity_type_enum entity_type(static_cast<e_simulation_entity_type>(NONE));
    long simulation_object_glue_index = NONE;
    c_bitstream bitstream(static_cast<unsigned char *>(element->m_data), element->m_data_size);

    assert_tag_debug_untracked_jul_11_2011(503, element);
    assert_tag_debug_untracked_jul_11_2011(504, element->m_type == _simulation_queue_element_type_entity_deletion);
    assert_tag_debug_untracked_jul_11_2011(505, game_is_distributed());

    bitstream.begin_reading();
    if (!simulation_queue_entity_decode_header(&bitstream, &entity_type, &simulation_object_glue_index))
    {
        generate_event(_event_error, "networking:simulation:queue:entities: failed to decode header for deletion");
    }
    else
    {
        bool force_cleanup = bitstream.read_bool("force-cleanup");
        c_simulation_type_collection * collection = simulation_get_type_collection();
        c_simulation_entity_definition * definition = collection->get_entity_definition(entity_type);
        long object_index_to_delete = NONE;

        if (simulation_object_glue_index != NONE)
        {
            long object_index = simulation_object_glue_get_object_index(simulation_object_glue_index);
            if (object_index != NONE)
            {
                if (force_cleanup && definition->entity_type_is_gameworld_object())
                {
                    object_index_to_delete = object_index;
                }
                if (!definition->delete_game_entity(simulation_object_glue_index))
                {
                    generate_event(
                        _event_warning,
                        "networking:simulation:queue:entities: failed to delete game entity object glue 0x%8X",
                        simulation_object_glue_index);
                }
            }
            else
            {
                generate_event(
                    _event_status,
                    "networking:simulation:queue:entities: simulation_object_glue_index 0x%08X didn't have a valid associated world index (deletion).",
                    simulation_object_glue_index);
            }

            if (object_index_to_delete != NONE)
            {
                generate_event(
                    _event_message,
                    "networking:simulation:queue:entities: force cleanup on object 0x%08X entity type %d object glue 0x%08X [object count %d]",
                    object_index_to_delete,
                    entity_type,
                    simulation_object_glue_index,
                    object_header_data->actual_count);
                object_delete_immediately(object_index_to_delete);
            }

            simulation_object_glue_delete(simulation_object_glue_index);
        }
        else
        {
            generate_event(_event_status, "networking:simulation:queue:entities: simulation_object_glue_index is NONE (deletion).");
        }
    }
    bitstream.finish_reading();
}

void simulation_queue_entity_promotion_insert(s_simulation_entity const * entity)
{
    long encoded_size = 0;
    unsigned char encoded_buffer[512];
    c_bitstream bitstream(encoded_buffer, sizeof(encoded_buffer));

    assert_tag_debug_untracked_jul_11_2011(586, entity);
    assert_tag_debug_untracked_jul_11_2011(587, game_is_distributed());
    assert_tag_debug_untracked_jul_11_2011(588, !game_is_playback());
    assert_tag_debug_untracked_jul_11_2011(589, simulation_object_glue_index_valid(entity->simulation_object_glue_index));

    bitstream.begin_writing(1);
    simulation_queue_entity_encode_header(&bitstream, entity->entity_type, entity->simulation_object_glue_index);
    bitstream.finish_writing(NULL);
    encoded_size = bitstream.get_space_used_in_bytes();

    if (bitstream.error_occurred())
    {
        generate_event(
            _event_error,
            "networking:simulation:queue: failed to encode promotion for entity type %d",
            entity->entity_type);
    }
    else
    {
        c_simulation_world * world = simulation_get_world();
        c_simulation_queue_element * element = NULL;
        world->simulation_queue_allocate(_simulation_queue_element_type_entity_promotion, encoded_size, &element);
        if (element == NULL)
        {
            if (game_time_initialized() && (game_time_get_paused() || game_time_get_speed() == 0.0f))
            {
                generate_event(
                    _event_warning,
                    "networking:simulation:queue: failed to allocate element for entity %d/%d (promotion)",
                    entity->entity_type,
                    encoded_size);
            }
            else
            {
                generate_event(
                    _event_critical,
                    "networking:simulation:queue: failed to allocate element for entity %d/%d (promotion)",
                    entity->entity_type,
                    encoded_size);
            }
        }
        else
        {
            memcpy(element->m_data, encoded_buffer, encoded_size);
            world->simulation_queue_enqueue(element);
        }
    }
}

void simulation_queue_entity_promotion_apply(c_simulation_queue_element const * element)
{
    assert_tag_debug_untracked_jul_11_2011(636, element);
    assert_tag_debug_untracked_jul_11_2011(637, element->m_type == _simulation_queue_element_type_entity_promotion);

    if (game_is_distributed())
    {
        c_simulation_entity_type_enum entity_type(static_cast<e_simulation_entity_type>(NONE));
        long simulation_object_glue_index = NONE;
        c_bitstream bitstream(static_cast<unsigned char *>(element->m_data), element->m_data_size);

        bitstream.begin_reading();
        if (!simulation_queue_entity_decode_header(&bitstream, &entity_type, &simulation_object_glue_index))
        {
            generate_event(_event_error, "networking:simulation:queue:entities: failed to decode entity promotion header");
        }
        else
        {
            if (!simulation_object_glue_index_valid(simulation_object_glue_index))
            {
                generate_event(
                    _event_warning,
                    "networking:simulation:queue:entities: can't promote object glue 0x%8X (type %d) as the gamestate is no longer valid",
                    simulation_object_glue_index,
                    entity_type);
            }
            else
            {
                c_simulation_type_collection * type_collection = simulation_get_type_collection();
                c_simulation_entity_definition * entity_definition = type_collection->get_entity_definition(entity_type);
                if (!entity_definition->promote_game_entity_to_authority(simulation_object_glue_index))
                {
                    generate_event(
                        _event_error,
                        "networking:simulation:queue:entities: failed to promote game entity type %d 0x%8X",
                        entity_type,
                        simulation_object_glue_index);
                    game_is_playback();
                }
            }
        }
        bitstream.finish_reading();
    }
}

void simulation_queue_entity_encode_header(
    c_bitstream * bitstream,
    e_simulation_entity_type entity_type,
    long simulation_object_glue_index)
{
    assert_tag_debug_untracked_jul_11_2011(692, bitstream);
    assert_tag_debug_untracked_jul_11_2011(693, simulation_object_glue_index != NONE);
    bitstream->write_integer("entity-type", entity_type, k_simulation_entity_type_bits);
    simulation_object_glue_index_encode(bitstream, simulation_object_glue_index);
}

bool simulation_queue_entity_decode_header(
    c_bitstream * bitstream,
    c_simulation_entity_type_enum * entity_type,
    long * simulation_object_glue_index)
{
    bool success = false;
    assert_tag_debug_untracked_jul_11_2011(708, bitstream);
    assert_tag_debug_untracked_jul_11_2011(709, entity_type);
    assert_tag_debug_untracked_jul_11_2011(710, simulation_object_glue_index);

    *entity_type = static_cast<e_simulation_entity_type>(bitstream->read_integer("entity-type", k_simulation_entity_type_bits));
    simulation_object_glue_index_decode(bitstream, simulation_object_glue_index);

    if (*entity_type < 0 || *entity_type >= k_simulation_entity_type_count)
    {
        generate_event(
            _event_error,
            "networking:simulation:queue:entities: decoded an out of range entity type %d",
            *entity_type);
    }
    else if (*simulation_object_glue_index == NONE)
    {
        generate_event(
            _event_error,
            "networking:simulation:queue:entities: decoded a bad object glue index %d",
            *simulation_object_glue_index);
    }
    else if (bitstream->error_occurred())
    {
        generate_event(_event_error, "networking:simulation:queue:entities: header decode failed with bitstream error");
    }
    else
    {
        success = true;
    }

    return success;
}

bool encode_simulation_queue_creation_to_buffer(
    unsigned char * encoded_buffer,
    long encoded_buffer_size,
    long simulation_object_glue_index,
    s_simulation_queue_entity_data const * entity_data,
    t_simulation_entity_update_mask initial_update_mask,
    long * out_encoded_size)
{
    bool success = false;
    c_bitstream bitstream(encoded_buffer, encoded_buffer_size);
    c_simulation_type_collection * type_collection = simulation_get_type_collection();
    c_simulation_entity_definition * entity_definition = type_collection->get_entity_definition(entity_data->entity_type);

    assert_tag_debug_untracked_jul_11_2011(748, simulation_object_glue_index != NONE);

    bitstream.begin_writing(1);
    simulation_queue_entity_encode_header(&bitstream, entity_data->entity_type, simulation_object_glue_index);
    bitstream.write_qword("initial-update-mask", initial_update_mask.get_unsafe(), 64);

    entity_definition->entity_creation_encode(
        entity_data->creation_data_size,
        entity_data->creation_data,
        NULL,
        &bitstream,
        false);

    if (!initial_update_mask.is_clear())
    {
        t_simulation_entity_update_mask update_mask_written;
        s_entity_update_encode_data encode_data;
        bool successful_encode = false;

        encode_data.is_creation = true;
        encode_data.update_mask = initial_update_mask;
        encode_data.out_update_mask = &update_mask_written;
        encode_data.m_unknown_1C = NULL;
        encode_data.set_entity_index(NONE);
        encode_data.entity_type = entity_data->entity_type;
        encode_data.state_data_size = entity_data->state_data_size;
        encode_data.state_data = entity_data->state_data;
        encode_data.bitstream = &bitstream;
        encode_data.m_unknown_28 = 0;
        encode_data.m_unknown_2C = false;

        successful_encode = entity_definition->entity_update_encode(&encode_data);
        assert_tag_debug_untracked_jul_11_2011(782, successful_encode);
        assert_tag_debug_untracked_jul_11_2011(786, update_mask_written==initial_update_mask);
    }

    bitstream.finish_writing(NULL);
    *out_encoded_size = bitstream.get_space_used_in_bytes();
    success = !bitstream.error_occurred();
    return success;
}

bool decode_simulation_queue_creation_from_buffer(
    unsigned char * encoded_buffer,
    long encoded_size,
    s_simulation_queue_decoded_creation_data * decoded_creation_data)
{
    bool success = false;
    c_simulation_type_collection * type_collection = simulation_get_type_collection();
    c_bitstream bitstream(encoded_buffer, encoded_size);

    bitstream.begin_reading();
    if (!simulation_queue_entity_decode_header(
            &bitstream,
            &decoded_creation_data->entity_type,
            &decoded_creation_data->simulation_object_glue_index))
    {
        generate_event(_event_error, "networking:simulation:queue:entities: failed to decode header for creation");
    }
    else
    {
        c_simulation_entity_definition * entity_definition = NULL;
        decoded_creation_data->initial_update_mask.set_unsafe(bitstream.read_qword("initial-update-mask", 64));
        entity_definition = type_collection->get_entity_definition(decoded_creation_data->entity_type);
        decoded_creation_data->creation_data_size = entity_definition->creation_data_size();
        decoded_creation_data->state_data_size = entity_definition->state_data_size();

        if (decoded_creation_data->creation_data_size > sizeof(decoded_creation_data->creation_data))
        {
            generate_event(
                _event_error,
                "networking:simulation:queue:entities: decoded invalid creation payload size %d for entity creation",
                decoded_creation_data->creation_data_size);
        }
        else if (decoded_creation_data->state_data_size > sizeof(decoded_creation_data->state_data))
        {
            generate_event(
                _event_error,
                "networking:simulation:queue:entities: decoded invalid update data payload size %d for entity creation",
                decoded_creation_data->state_data_size);
        }
        else
        {
            success = entity_definition->entity_creation_decode(
                decoded_creation_data->creation_data_size,
                decoded_creation_data->creation_data,
                &bitstream,
                false);
            if (!success)
            {
                generate_event(_event_warning, "networking:simulation:queue:entities: failed to decode entity creation");
            }
            else
            {
                if (!decoded_creation_data->initial_update_mask.is_clear())
                {
                    t_simulation_entity_update_mask update_mask_read;
                    s_entity_update_decode_data decode_data;

                    decode_data.is_creation = true;
                    decode_data.update_mask = &update_mask_read;
                    decode_data.state_data_size = decoded_creation_data->state_data_size;
                    decode_data.state_data = decoded_creation_data->state_data;
                    decode_data.bitstream = &bitstream;
                    decode_data.m_unknown_14 = false;
                    decode_data.entity_type = decoded_creation_data->entity_type;

                    entity_definition->build_baseline_state_data(
                        decoded_creation_data->creation_data_size,
                        decoded_creation_data->creation_data,
                        decoded_creation_data->state_data_size,
                        decoded_creation_data->state_data);
                    success = entity_definition->entity_update_decode(&decode_data);
                    assert_tag_debug_untracked_jul_11_2011(869, success);
                }
                if (!success)
                {
                    generate_event(_event_error, "networking:simulation:queue:entities: failed to decode entity update as part of a creation");
                }
                else
                {
                    success = !bitstream.error_occurred();
                    bitstream.finish_reading();
                }
            }
        }
    }

    if (success && decoded_creation_data->simulation_object_glue_index == NONE)
    {
        generate_event(
            _event_error,
            "networking:simulation:queue:entities: failed to decode creation (bad object glue index) (type %d)",
            decoded_creation_data->entity_type);
        success = false;
    }

    return success;
}

bool encode_simulation_queue_update_to_buffer(
    unsigned char * encoded_buffer,
    long encoded_buffer_size,
    s_simulation_queue_entity_data const * entity_data,
    long simulation_object_glue_index,
    t_simulation_entity_update_mask update_mask,
    bool out_of_order,
    long * out_encoded_size)
{
    bool success = false;
    c_bitstream bitstream(encoded_buffer, encoded_buffer_size);

    bitstream.begin_writing(1);
    simulation_queue_entity_encode_header(&bitstream, entity_data->entity_type, simulation_object_glue_index);
    bitstream.write_qword("update-mask", update_mask.get_unsafe(), 64);
    bitstream.write_bool("out-of-order", out_of_order);

    {
        c_simulation_type_collection * type_collection = simulation_get_type_collection();
        c_simulation_entity_definition * entity_definition = type_collection->get_entity_definition(entity_data->entity_type);
        t_simulation_entity_update_mask update_mask_written;
        s_entity_update_encode_data encode_data;
        bool successful_encode = false;

        encode_data.is_creation = false;
        encode_data.update_mask = update_mask;
        encode_data.out_update_mask = &update_mask_written;
        encode_data.m_unknown_1C = NULL;
        encode_data.set_entity_index(NONE);
        encode_data.entity_type = entity_data->entity_type;
        encode_data.state_data_size = entity_data->state_data_size;
        encode_data.state_data = entity_data->state_data;
        encode_data.bitstream = &bitstream;
        encode_data.m_unknown_28 = 0;
        encode_data.m_unknown_2C = false;

        successful_encode = entity_definition->entity_update_encode(&encode_data);
        assert_tag_debug_untracked_jul_11_2011(934, successful_encode);
        assert_tag_debug_untracked_jul_11_2011(938, update_mask_written==update_mask);
    }

    bitstream.finish_writing(NULL);
    *out_encoded_size = bitstream.get_space_used_in_bytes();
    success = !bitstream.error_occurred();
    return success;
}

bool decode_simulation_queue_update_from_buffer(
    unsigned char * encoded_buffer,
    long encoded_size,
    s_simulation_queue_decoded_update_data * decoded_update_data)
{
    bool success = false;
    c_bitstream bitstream(encoded_buffer, encoded_size);

    bitstream.begin_reading();
    if (!simulation_queue_entity_decode_header(
            &bitstream,
            &decoded_update_data->entity_type,
            &decoded_update_data->simulation_object_glue_index))
    {
        generate_event(_event_error, "networking:simulation:queue:entities: failed to decode header for update");
    }
    else
    {
        c_simulation_type_collection * type_collection = simulation_get_type_collection();
        c_simulation_entity_definition * entity_definition =
            type_collection->get_entity_definition(decoded_update_data->entity_type);
        unsigned char baseline_creation_data[k_simulation_entity_creation_size] = { 0 };

        decoded_update_data->update_data_size = entity_definition->state_data_size();
        decoded_update_data->update_mask.set_unsafe(bitstream.read_qword("update-mask", 64));
        decoded_update_data->out_of_order = bitstream.read_bool("out-of-order");

        if (entity_definition->creation_data_size() > sizeof(baseline_creation_data))
        {
            generate_event(_event_error, "networking:simulation:queue:entities: creation data size for update exceeds scratch size?");
        }
        else
        {
            t_simulation_entity_update_mask update_mask_read;
            s_entity_update_decode_data decode_data;

            decode_data.is_creation = false;
            decode_data.update_mask = &update_mask_read;
            decode_data.state_data_size = decoded_update_data->update_data_size;
            decode_data.state_data = decoded_update_data->update_data;
            decode_data.bitstream = &bitstream;
            decode_data.m_unknown_14 = false;
            decode_data.entity_type = entity_definition->entity_type();

            entity_definition->build_creation_data(
                decoded_update_data->simulation_object_glue_index,
                entity_definition->creation_data_size(),
                baseline_creation_data);
            entity_definition->build_baseline_state_data(
                entity_definition->creation_data_size(),
                baseline_creation_data,
                decoded_update_data->update_data_size,
                decoded_update_data->update_data);
            success = entity_definition->entity_update_decode(&decode_data);
            if (!success)
            {
                generate_event(_event_error, "networking:simulation:queue:entities: failed to decode entity update");
            }
            else
            {
                success = !bitstream.error_occurred();
                bitstream.finish_reading();
            }
        }
    }

    return success;
}
