#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\simulation\\simulation_players.cpp"

/* ---------- headers */

#include "omaha\simulation\simulation_players.h"

#include "baselib\system_time_xenon.h"
#include "core\corelib\cseries\cseries_asserts.h"
#include "core\corelib\cseries\cseries_events.h"
#include "core\corelib\cseries\cseries_macros.h"
#include "omaha\cseries\cseries.h"
#include "omaha\game\game_engine_variant.h"
#include "omaha\game\game_options.h"
#include "omaha\game\game_time.h"
#include "omaha\game\player_configuration.h"
#include "omaha\game\player_control.h"
#include "omaha\game\player_rewards\player_grade_definitions.h"
#include "omaha\game\players.h"
#include "omaha\input\controllers.h"
#include "omaha\memory\bitstream.h"
#include "omaha\networking\network_configuration.h"
#include "omaha\networking\network_time.h"
#include "omaha\networking\replication\replication_control_view.h"
#include "omaha\networking\session\network_session_parameter_types.h"
#include "omaha\networking\session\network_session_parameters_matchmaking.h"
#include "omaha\simulation\game_interface\simulation_game_interface.h"
#include "omaha\simulation\simulation_encoding.h"
#include "omaha\simulation\simulation_view.h"
#include "omaha\simulation\simulation_world.h"
#include "omaha\sound\game_sound.h"
#include "omaha\units\units.h"

#include <string.h>

/* ---------- constants */

/* ---------- definitions */

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

void c_simulation_player::initialize(
    c_simulation_world * world,
    long absolute_player_index,
    long player_datum_index,
    long player_type,
    s_player_identifier const * player_identifier,
    s_machine_identifier const * player_machine_identifier)
{
    assert_tag_debug_untracked_jul_11_2011(57, world);
    assert_tag_debug_untracked_jul_11_2011(58, VALID_INDEX(absolute_player_index, k_maximum_players));
    assert_tag_debug_untracked_jul_11_2011(59, DATUM_INDEX_TO_ABSOLUTE_INDEX(player_datum_index)==absolute_player_index);
    assert_tag_debug_untracked_jul_11_2011(60, VALID_INDEX(player_type, k_simulation_player_type_count));
    assert_tag_debug_untracked_jul_11_2011(61, player_identifier);
    assert_tag_debug_untracked_jul_11_2011(62, player_machine_identifier);
    assert_tag_debug_untracked_jul_11_2011(63, !exists());

    m_absolute_player_index = absolute_player_index;
    m_player_datum_index = player_datum_index;
    m_player_type = (e_simulation_player_type)player_type;
    m_player_identifier = *player_identifier;
    m_machine_identifier = *player_machine_identifier;
    m_pending_deletion = false;
    m_world = world;
    m_active = !m_world->is_authority();
    m_action_timestamp = -1;
    m_action_reuse_count = 0;
    player_action_clear(&m_action);
}

void c_simulation_player::set_active(bool active)
{
    assert_tag_debug_untracked_jul_11_2011(90, exists());
    assert_tag_debug_untracked_jul_11_2011(91, m_world && m_world->is_authority());
    assert_tag_debug_untracked_jul_11_2011(92, active!=m_active);
    assert_tag_debug_untracked_jul_11_2011(93, !m_pending_deletion);

    if (active)
    {
        c_simulation_view * view;
        s_simulation_world_view_iterator iterator;

        m_world->iterator_begin(&iterator, 20);
        while (m_world->iterator_next(&iterator, &view))
        {
            assert_tag_debug_untracked_jul_11_2011(106, view);
            if (view->client_in_game())
            {
                c_flags_no_init<long, unsigned long, 16> player_mask = view->get_acknowledged_player_mask();
                assert_tag_debug_untracked_jul_11_2011(111, player_mask.test(m_absolute_player_index));
            }
        }
        assert_tag_debug_untracked_jul_11_2011(115, m_world->player_is_in_game(m_player_datum_index, &m_player_identifier));
    }
    m_active = active;
}

void c_simulation_player::set_pending_deletion(bool pending_deletion)
{
    assert_tag_debug_untracked_jul_11_2011(128, exists());
    assert_tag_debug_untracked_jul_11_2011(129, m_world && m_world->is_authority());
    assert_tag_debug_untracked_jul_11_2011(130, !m_active);
    assert_tag_debug_untracked_jul_11_2011(133, !(m_pending_deletion && !pending_deletion));

    m_pending_deletion = pending_deletion;
}

void c_simulation_player::destroy(void)
{
    assert_tag_debug_untracked_jul_11_2011(143, exists());

    m_absolute_player_index = -1;
    m_player_datum_index = -1;
    m_player_type = (e_simulation_player_type)-1;
    m_world = NULL;
}

void c_simulation_player::handle_local_input(s_player_action const * action)
{
    assert_tag_debug_untracked_jul_11_2011(157, action);
    assert_tag_debug_untracked_jul_11_2011(158, exists());
    assert_tag_debug_untracked_jul_11_2011(159, is_local());

    if (m_action_reuse_count > 0 || m_action_timestamp == NONE)
    {
        m_action = *action;
    }
    else
    {
        player_action_merge(&m_action, action);
    }

    m_action_timestamp = game_time_get();
    m_action_reuse_count = 0;

    unsigned char action_buffer[184];
    c_bitstream temporary_stream(action_buffer, sizeof(action_buffer));
    temporary_stream.begin_writing(1);
    player_action_encode(&temporary_stream, &m_action);
    temporary_stream.finish_writing(NULL);
    temporary_stream.begin_reading();
    bool decode_success = player_action_decode(&temporary_stream, &m_action);
    assert_tag_debug_untracked_jul_11_2011(192, !temporary_stream.error_occurred());
    temporary_stream.finish_reading();
    assert_tag_debug_untracked_jul_11_2011(196, decode_success);
}

void c_simulation_player::update_motion_and_prediction(void)
{
    if (m_player_type == 1 || m_player_type == 2)
    {
        c_replication_control_view * replication_control_view = NULL;
        c_simulation_view * current_view = m_world->get_authority_view();
        if (current_view != NULL)
        {
            replication_control_view = current_view->get_control_view();
        }

        s_player_motion local_motion;
        s_player_prediction player_prediction;
        bool motion_built = build_motion_data(&m_action, true, &local_motion);
        bool has_prediction = simulation_game_build_player_prediction(m_player_datum_index, &m_action, &player_prediction);

        if (replication_control_view != NULL)
        {
            long view_control_index = get_control_index();
            if (motion_built)
            {
                replication_control_view->send_motion(view_control_index, &local_motion);
            }
            if (m_player_type == 1 && has_prediction)
            {
                replication_control_view->send_prediction(view_control_index, &player_prediction);
            }
        }
    }
}

void c_simulation_player::handle_remote_synchronous_input(s_player_action const * action, unsigned long input_time)
{
    assert_tag_debug_untracked_jul_11_2011(259, action);
    assert_tag_debug_untracked_jul_11_2011(260, exists());

    if (m_player_type == 3)
    {
        if (m_action_reuse_count > 0 || m_action_timestamp == NONE)
        {
            m_action = *action;
        }
        else
        {
            player_action_merge(&m_action, action);
        }
        m_action_timestamp = game_time_get();
        m_action_reuse_count = 0;
        m_action.creation_time = input_time;
    }
    else
    {
        generate_event(_event_warning, "networking:simulation:players:handle-synchronous-input: player %d is not remote synchronous", m_absolute_player_index);
    }
}

bool c_simulation_player::generate_action(s_player_action * action)
{
    bool generated = false;
    assert_tag_debug_untracked_jul_11_2011(296, action);
    assert_tag_debug_untracked_jul_11_2011(297, exists());

    switch (m_player_type)
    {
    case 0:
    case 1:
    case 2:
        break;
    case 3:
        break;
    case 4:
    case 5:
    {
        c_simulation_view * view;
        if (m_world->is_authority())
        {
            view = m_world->get_client_view_by_machine_identifier(&m_machine_identifier);
        }
        else
        {
            view = m_world->get_authority_view();
        }
        if (view != NULL)
        {
            c_replication_control_view * control_view = view->get_control_view();
            if (control_view != NULL)
            {
                s_player_motion simulated_motion;
                long control_index = get_control_index();
                if (control_view->retrieve_motion(control_index, &simulated_motion))
                {
                    s_player_action simulated_action;
                    simulation_game_reconstruct_simulated_action(&simulated_motion, &simulated_action);
                    assert_tag_debug_untracked_jul_11_2011(342, player_action_valid(&simulated_action, _player_action_validity_test_everything));
                    m_action = simulated_action;
                    m_action_timestamp = game_time_get();
                }
            }
        }
        break;
    }
    default:
        halt_tag_debug_untracked_jul_11_2011(354, "unreachable");
        break;
    }

    if (m_player_type == 2)
    {
    }
    else
    {
        float timeout = 0.0f;
        timeout = get_network_configuration().simulation.sub_0718.simulation_player_action_timeout_seconds;
        if (m_action_timestamp != NONE &&
            game_ticks_to_seconds((float)(game_time_get() - m_action_timestamp)) < timeout &&
            player_action_valid(&m_action, _player_action_validity_test_everything))
        {
            *action = m_action;
            m_action_reuse_count++;
            player_action_consume(&m_action);
            action->age_msec = network_time_since(action->creation_time);
            generated = true;
        }
        else
        {
            bool action_valid = player_action_valid(&m_action, _player_action_validity_test_everything);
            switch (m_player_type)
            {
            case 0:
            case 1:
            case 2:
                generate_event(_event_error, "networking:simulation:players: Local player failed to generate an action! player_action_valid: %s", action_valid ? "yes" : "no");
                break;
            }
        }
    }

    return generated;
}

long network_time_since(unsigned long timestamp)
{
    return network_time_difference_msec(timestamp, network_time_get());
}

unsigned long network_time_get(void)
{
    unsigned long result;
    if (network_time_globals.clock_paused)
    {
        result = network_time_globals.time;
    }
    else
    {
        result = network_time_get_exact();
    }
    return result;
}

unsigned long network_time_get_exact(void)
{
    return system_milliseconds();
}

long network_time_difference_msec(unsigned long start_time, unsigned long end_time)
{
    return (long)(end_time - start_time);
}

bool c_simulation_player::generate_prediction(s_player_prediction * prediction)
{
    bool result = false;
    assert_tag_debug_untracked_jul_11_2011(419, prediction);
    assert_tag_debug_untracked_jul_11_2011(420, exists());

    if (m_player_type == 4)
    {
        assert_tag_debug_untracked_jul_11_2011(426, m_world->is_authority());
        c_simulation_view * view = m_world->get_client_view_by_machine_identifier(&m_machine_identifier);
        if (view != NULL)
        {
            c_replication_control_view * control_view = view->get_control_view();
            if (control_view != NULL)
            {
                long control_index = get_control_index();
                if (control_view->retrieve_prediction(control_index, prediction))
                {
                    result = player_prediction_valid(prediction);
                }
            }
        }
    }

    return result;
}

bool c_simulation_player::build_motion_data(s_player_action const * action, bool forced, s_player_motion * motion) const
{
    player_datum * player = (player_datum *)datum_get(player_data, m_player_datum_index);
    bool motion_valid = false;
    simulation_game_build_motion_data_from_action(action, player->unit_index, motion);
    assert_tag_debug_untracked_jul_11_2011(460, player_motion_valid(motion));
    if (forced)
    {
        motion_valid = true;
    }
    else
    {
        motion_valid = player->unit_index != NONE;
    }
    return motion_valid;
}

void simulation_player_collection_clear(s_player_collection * collection)
{
    assert_tag_debug_untracked_jul_11_2011(485, collection);
    memset(collection, 0, sizeof(*collection));
    for (long player_index = 0; player_index < k_maximum_players; player_index++)
    {
        s_player_collection_player * player = &collection->players[player_index];
        player->left_game = false;
        player->left_game_time = -1;
        player->controller_index = k_no_controller;
        player->input_user_index = _input_user_none;
    }
}

void simulation_player_collection_build(s_player_collection * collection)
{
    assert_tag_debug_untracked_jul_11_2011(508, collection);
    assert_tag_debug_untracked_jul_11_2011(509, collection->player_valid_mask.is_clear());

    c_data_iterator<player_datum> iterator;
    iterator.begin(player_data);
    while (iterator.next())
    {
        long player_absolute_index = DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.get_index());
        player_datum * player = iterator.get_datum();
        s_player_collection_player * collection_player = &collection->players[player_absolute_index];
        assert_tag_debug_untracked_jul_11_2011(518, player_absolute_index>=0 && player_absolute_index<k_maximum_players);
        assert_tag_debug_untracked_jul_11_2011(519, !collection->player_valid_mask.test(player_absolute_index));
        collection->player_valid_mask.set(player_absolute_index, true);
        collection_player->identifier = player->player_identifier;
        if (player->flags.test(_player_left_game_bit))
        {
            generate_event(_event_verbose, "networking:simulation:players: player absolute index %d left game (player identifier %s)", player_absolute_index, player_identifier_get_string(&collection_player->identifier));
            collection_player->left_game = true;
            collection_player->left_game_time = player->left_game_time;
            memset(&collection_player->machine_identifier, 0, sizeof(collection_player->machine_identifier));
            collection_player->controller_index = k_no_controller;
            collection_player->input_user_index = _input_user_none;
        }
        else
        {
            collection_player->left_game = false;
            collection_player->left_game_time = -1;
            collection_player->machine_identifier = player->machine_identifier;
            collection_player->controller_index = player->machine_controller_index;
            collection_player->input_user_index = player->machine_input_user_index;
            collection_player->configuration = player->configuration;
            generate_event(_event_verbose, "networking:simulation:players: initializing player absolute index %d with controller %d, input user %d, player identifier %s", player_absolute_index, collection_player->controller_index, collection_player->input_user_index, player_identifier_get_string(&collection_player->identifier));
        }
    }
}

void simulation_player_collection_verify(s_player_collection const * collection)
{
    assert_tag_debug_untracked_jul_11_2011(570, collection);
    for (long player_index = 0; player_index < k_maximum_players; player_index++)
    {
        s_player_collection_player const * collection_player = &collection->players[player_index];
        if (collection->player_valid_mask.test(player_index))
        {
            assert_tag_debug_untracked_jul_11_2011(582, memcmp(&collection_player->identifier, g_zero_buffer, sizeof(collection_player->identifier))!=0);
            if (collection_player->left_game)
            {
                assert_tag_debug_untracked_jul_11_2011(587, collection_player->left_game_time>=0);
                assert_tag_debug_untracked_jul_11_2011(590, memcmp(&collection_player->machine_identifier, g_zero_buffer, sizeof(collection_player->machine_identifier))==0);
                assert_tag_debug_untracked_jul_11_2011(591, collection_player->input_user_index==k_input_user_none);
                assert_tag_debug_untracked_jul_11_2011(592, collection_player->controller_index==k_no_controller);
            }
            else
            {
                assert_tag_debug_untracked_jul_11_2011(597, collection_player->left_game_time==NONE);
                assert_tag_debug_untracked_jul_11_2011(600, VALID_INDEX(collection_player->input_user_index, k_number_of_input_users));
                assert_tag_debug_untracked_jul_11_2011(601, VALID_CONTROLLER(collection_player->controller_index));
            }
            for (long test_index = player_index + 1; test_index < k_maximum_players; test_index++)
            {
                if (collection->player_valid_mask.test(test_index))
                {
                    s_player_collection_player const * test_player = &collection->players[test_index];
                    assert_tag_debug_untracked_jul_11_2011(611, memcmp(&collection_player->identifier, &test_player->identifier, sizeof(collection_player->identifier))!=0);
                    if (!collection_player->left_game && !test_player->left_game &&
                        memcmp(&collection_player->machine_identifier, &test_player->machine_identifier, sizeof(collection_player->machine_identifier)) == 0)
                    {
                        assert_tag_debug_untracked_jul_11_2011(618, collection_player->input_user_index!=test_player->input_user_index);
                        assert_tag_debug_untracked_jul_11_2011(619, collection_player->controller_index!=test_player->controller_index);
                    }
                }
            }
        }
        else
        {
            assert_tag_debug_untracked_jul_11_2011(627, memcmp(&collection_player->identifier, g_zero_buffer, sizeof(collection_player->identifier))==0);
            assert_tag_debug_untracked_jul_11_2011(629, !collection_player->left_game);
            assert_tag_debug_untracked_jul_11_2011(630, collection_player->left_game_time==NONE);
            assert_tag_debug_untracked_jul_11_2011(632, memcmp(&collection_player->machine_identifier, g_zero_buffer, sizeof(collection_player->machine_identifier))==0);
            assert_tag_debug_untracked_jul_11_2011(633, collection_player->input_user_index==k_input_user_none);
            assert_tag_debug_untracked_jul_11_2011(634, collection_player->controller_index==k_no_controller);
        }
    }
}

unsigned long simulation_player_collection_get_in_game_mask(s_player_collection const * collection)
{
    unsigned long result = 0;
    assert_tag_debug_untracked_jul_11_2011(648, collection);
    for (long player_index = 0; player_index < k_maximum_players; player_index++)
    {
        if (collection->player_valid_mask.test(player_index))
        {
            SET_FLAG(result, player_index, !collection->players[player_index].left_game);
        }
    }
    return result;
}

void simulation_player_collection_apply_update(s_player_collection * collection, simulation_player_update const * player_update)
{
    s_player_collection_player * collection_player = &collection->players[player_update->player_index];
    assert_tag_debug_untracked_jul_11_2011(666, collection);
    assert_tag_debug_untracked_jul_11_2011(667, player_update);
    assert_tag_debug_untracked_jul_11_2011(668, player_update->player_index>=0 && player_update->player_index<k_maximum_players);

    generate_event(_event_verbose, "networking:simulation:players: player-collection test-applying type %d to player %d at time %d", player_update->update_type, player_update->player_index, game_time_get());
    simulation_player_collection_verify(collection);

    switch (player_update->update_type)
    {
    case _simulation_player_update_type_left_game:
        assert_tag_debug_untracked_jul_11_2011(680, collection->player_valid_mask.test(player_update->player_index));
        assert_tag_debug_untracked_jul_11_2011(681, !collection_player->left_game);
        assert_tag_debug_untracked_jul_11_2011(682, collection_player->left_game_time==NONE);
        assert_tag_debug_untracked_jul_11_2011(683, memcmp(&player_update->player_identifier, &collection_player->identifier, sizeof(player_update->player_identifier))==0);
        collection_player->left_game = true;
        collection_player->left_game_time = game_time_get();
        memset(&collection_player->machine_identifier, 0, sizeof(collection_player->machine_identifier));
        collection_player->input_user_index = _input_user_none;
        collection_player->controller_index = k_no_controller;
        break;

    case _simulation_player_update_type_swap:
    {
        s_player_collection_player * swap_player = &collection->players[player_update->swap_player_index];
        assert_tag_debug_untracked_jul_11_2011(706, player_update->swap_player_index>=0 && player_update->swap_player_index<k_maximum_players);
        bool player1_valid = collection->player_valid_mask.test(player_update->player_index);
        bool player2_valid = collection->player_valid_mask.test(player_update->swap_player_index);
        bool player1_left_game = collection_player->left_game;
        bool player2_left_game = swap_player->left_game;
        long player1_left_game_time = collection_player->left_game_time;
        long player2_left_game_time = swap_player->left_game_time;
        assert_tag_debug_untracked_jul_11_2011(715, player1_valid || player2_valid);
        assert_tag_debug_untracked_jul_11_2011(716, player2_valid==player2_left_game);
        assert_tag_debug_untracked_jul_11_2011(719, memcmp(&player_update->player_identifier, &collection_player->identifier, sizeof(player_update->player_identifier))==0);
        if (player1_valid)
        {
            assert_tag_debug_untracked_jul_11_2011(722, player1_left_game);
        }
        else
        {
            assert_tag_debug_untracked_jul_11_2011(726, memcmp(&player_update->player_identifier, g_zero_buffer, sizeof(player_update->player_identifier))==0);
        }
        assert_tag_debug_untracked_jul_11_2011(730, memcmp(&player_update->swap_player_identifier, &swap_player->identifier, sizeof(player_update->swap_player_identifier))==0);
        if (player2_valid)
        {
            assert_tag_debug_untracked_jul_11_2011(733, player2_left_game);
        }
        else
        {
            assert_tag_debug_untracked_jul_11_2011(737, memcmp(&player_update->swap_player_identifier, g_zero_buffer, sizeof(player_update->swap_player_identifier))==0);
        }
        collection->player_valid_mask.set(player_update->player_index, player2_valid);
        collection_player->identifier = player_update->swap_player_identifier;
        collection_player->left_game = player2_left_game;
        collection_player->left_game_time = player2_left_game_time;
        collection->player_valid_mask.set(player_update->swap_player_index, player1_valid);
        swap_player->identifier = player_update->player_identifier;
        swap_player->left_game = player1_left_game;
        swap_player->left_game_time = player1_left_game_time;
        break;
    }

    case _simulation_player_update_type_remove:
        assert_tag_debug_untracked_jul_11_2011(755, collection->player_valid_mask.test(player_update->player_index));
        assert_tag_debug_untracked_jul_11_2011(756, collection_player->left_game);
        assert_tag_debug_untracked_jul_11_2011(757, collection_player->left_game_time>=0);
        assert_tag_debug_untracked_jul_11_2011(758, memcmp(&player_update->player_identifier, &collection_player->identifier, sizeof(player_update->player_identifier))==0);
        collection->player_valid_mask.set(player_update->player_index, false);
        memset(&collection_player->identifier, 0, sizeof(collection_player->identifier));
        collection_player->left_game = false;
        collection_player->left_game_time = -1;
        break;

    case _simulation_player_update_type_added:
        if (collection->player_valid_mask.test(player_update->player_index))
        {
            assert_tag_debug_untracked_jul_11_2011(771, collection_player->left_game);
            assert_tag_debug_untracked_jul_11_2011(772, collection_player->left_game_time>=0);
            assert_tag_debug_untracked_jul_11_2011(773, memcmp(&player_update->player_identifier, &collection_player->identifier, sizeof(player_update->player_identifier))==0);
            assert_tag_debug_untracked_jul_11_2011(776, !player_update->player_left_game);
            collection_player->left_game = false;
            collection_player->left_game_time = -1;
        }
        else
        {
            assert_tag_debug_untracked_jul_11_2011(785, !collection_player->left_game);
            assert_tag_debug_untracked_jul_11_2011(786, collection_player->left_game_time==NONE);
            assert_tag_debug_untracked_jul_11_2011(787, memcmp(&collection_player->identifier, g_zero_buffer, sizeof(collection_player->identifier))==0);
            assert_tag_debug_untracked_jul_11_2011(788, memcmp(&player_update->player_identifier, g_zero_buffer, sizeof(player_update->player_identifier))!=0);
            collection->player_valid_mask.set(player_update->player_index, true);
            collection_player->identifier = player_update->player_identifier;
            if (player_update->player_left_game)
            {
                collection_player->left_game = true;
                collection_player->left_game_time = game_time_get();
            }
        }
        collection_player->machine_identifier = player_update->machine_identifier;
        collection_player->input_user_index = player_update->machine_input_user_index;
        collection_player->controller_index = player_update->machine_controller_index;
        collection_player->configuration = player_update->configuration;
        break;

    case _simulation_player_update_type_configuration:
        assert_tag_debug_untracked_jul_11_2011(811, collection->player_valid_mask.test(player_update->player_index));
        assert_tag_debug_untracked_jul_11_2011(812, !collection_player->left_game);
        assert_tag_debug_untracked_jul_11_2011(813, collection_player->left_game_time==NONE);
        assert_tag_debug_untracked_jul_11_2011(814, memcmp(&player_update->player_identifier, &collection_player->identifier, sizeof(player_update->player_identifier))==0);
        collection_player->configuration = player_update->configuration;
        break;

    default:
        halt_tag_debug_untracked_jul_11_2011(821, "unreachable");
        break;
    }

    simulation_player_collection_verify(collection);
}

void simulation_player_update_generate_left_game(
    simulation_player_update * player_update,
    s_player_collection * players,
    long player_index,
    s_player_identifier const * player_identifier)
{
    assert_tag_debug_untracked_jul_11_2011(839, player_update);
    assert_tag_debug_untracked_jul_11_2011(840, players);
    assert_tag_debug_untracked_jul_11_2011(841, player_index>=0 && player_index<k_maximum_players);
    assert_tag_debug_untracked_jul_11_2011(842, player_identifier);

    player_update->update_type = _simulation_player_update_type_left_game;
    player_update->player_index = player_index;
    player_update->player_identifier = *player_identifier;
    simulation_player_collection_apply_update(players, player_update);
}

void simulation_player_update_generate_swap(
    simulation_player_update * player_update,
    s_player_collection * players,
    long player_index,
    long swap_player_index)
{
    assert_tag_debug_untracked_jul_11_2011(862, player_update);
    assert_tag_debug_untracked_jul_11_2011(863, players);
    assert_tag_debug_untracked_jul_11_2011(864, player_index>=0 && player_index<k_maximum_players);
    assert_tag_debug_untracked_jul_11_2011(865, swap_player_index>=0 && swap_player_index<k_maximum_players);

    player_update->update_type = _simulation_player_update_type_swap;
    player_update->player_index = player_index;
    if (players->player_valid_mask.test(player_index))
    {
        s_player_collection_player * collection_player = &players->players[player_index];
        assert_tag_debug_untracked_jul_11_2011(878, collection_player->left_game);
        player_update->player_identifier = collection_player->identifier;
    }
    else
    {
        memset(&player_update->player_identifier, 0, sizeof(player_update->player_identifier));
    }

    player_update->swap_player_index = swap_player_index;
    if (players->player_valid_mask.test(swap_player_index))
    {
        s_player_collection_player * swap_player = &players->players[swap_player_index];
        assert_tag_debug_untracked_jul_11_2011(893, swap_player->left_game);
        player_update->swap_player_identifier = swap_player->identifier;
    }
    else
    {
        memset(&player_update->swap_player_identifier, 0, sizeof(player_update->swap_player_identifier));
    }
    simulation_player_collection_apply_update(players, player_update);
}

void simulation_player_update_generate_remove(
    simulation_player_update * player_update,
    s_player_collection * players,
    long player_index)
{
    s_player_collection_player * collection_player = &players->players[player_index];
    assert_tag_debug_untracked_jul_11_2011(915, player_update);
    assert_tag_debug_untracked_jul_11_2011(916, players);
    assert_tag_debug_untracked_jul_11_2011(917, player_index>=0 && player_index<k_maximum_players);

    player_update->update_type = _simulation_player_update_type_remove;
    assert_tag_debug_untracked_jul_11_2011(922, players->player_valid_mask.test(player_index));
    assert_tag_debug_untracked_jul_11_2011(923, collection_player->left_game);
    player_update->player_index = player_index;
    player_update->player_identifier = collection_player->identifier;
    simulation_player_collection_apply_update(players, player_update);
}

void simulation_player_update_generate_add(
    simulation_player_update * player_update,
    s_player_collection * players,
    long player_index,
    s_player_identifier const * player_identifier,
    s_machine_identifier const * machine_identifier,
    e_input_user_index machine_input_user_index,
    e_controller_index machine_controller_index,
    s_player_configuration const * player_data,
    bool joined_in_progress)
{
    assert_tag_debug_untracked_jul_11_2011(945, player_update);
    assert_tag_debug_untracked_jul_11_2011(946, players);
    assert_tag_debug_untracked_jul_11_2011(947, player_index>=0 && player_index<k_maximum_players);
    assert_tag_debug_untracked_jul_11_2011(948, player_identifier);
    assert_tag_debug_untracked_jul_11_2011(949, machine_identifier);
    assert_tag_debug_untracked_jul_11_2011(950, VALID_INDEX(machine_input_user_index, k_number_of_input_users));
    assert_tag_debug_untracked_jul_11_2011(951, VALID_CONTROLLER(machine_controller_index));
    assert_tag_debug_untracked_jul_11_2011(952, player_data);

    if (players->player_valid_mask.test(player_index))
    {
        s_player_collection_player * collection_player = &players->players[player_index];
        assert_tag_debug_untracked_jul_11_2011(959, collection_player->left_game);
        assert_tag_debug_untracked_jul_11_2011(960, memcmp(&collection_player->identifier, player_identifier, sizeof(collection_player->identifier))==0);
    }

    player_update->update_type = _simulation_player_update_type_added;
    player_update->player_index = player_index;
    player_update->player_identifier = *player_identifier;
    player_update->player_left_game = false;
    player_update->joined_in_progress = joined_in_progress;
    player_update->machine_identifier = *machine_identifier;
    player_update->machine_input_user_index = machine_input_user_index;
    player_update->machine_controller_index = machine_controller_index;
    player_update->configuration = *player_data;
    simulation_player_collection_apply_update(players, player_update);
}

void simulation_player_update_generate_configuration(
    simulation_player_update * player_update,
    s_player_collection * players,
    long player_index,
    s_player_identifier const * player_identifier,
    s_player_configuration const * player_data)
{
    s_player_collection_player * collection_player = &players->players[player_index];
    assert_tag_debug_untracked_jul_11_2011(993, player_update);
    assert_tag_debug_untracked_jul_11_2011(994, players);
    assert_tag_debug_untracked_jul_11_2011(995, player_index>=0 && player_index<k_maximum_players);
    assert_tag_debug_untracked_jul_11_2011(996, player_identifier);
    assert_tag_debug_untracked_jul_11_2011(997, player_data);

    player_update->update_type = _simulation_player_update_type_configuration;
    assert_tag_debug_untracked_jul_11_2011(1002, players->player_valid_mask.test(player_index));
    assert_tag_debug_untracked_jul_11_2011(1003, !collection_player->left_game);
    assert_tag_debug_untracked_jul_11_2011(1004, memcmp(&collection_player->identifier, player_identifier, sizeof(collection_player->identifier))==0);

    player_update->player_index = player_index;
    player_update->player_identifier = *player_identifier;
    memcpy(&player_update->configuration, player_data, sizeof(player_update->configuration));
    simulation_player_collection_apply_update(players, player_update);
}

bool simulation_players_apply_update(simulation_player_update const * player_update)
{
    bool result = false;
    assert_tag_debug_untracked_jul_11_2011(1023, player_update);

    generate_event(_event_verbose, "networking:simulation:players: for-real applying type %d to player %d at time %d", player_update->update_type, player_update->player_index, game_time_get());

    switch (player_update->update_type)
    {
    case _simulation_player_update_type_left_game:
        result = simulation_player_update_apply_left_game(player_update);
        break;
    case _simulation_player_update_type_swap:
        result = simulation_player_update_apply_swap(player_update);
        break;
    case _simulation_player_update_type_remove:
        result = simulation_player_update_apply_remove(player_update);
        break;
    case _simulation_player_update_type_added:
        result = simulation_player_update_apply_added(player_update);
        break;
    case _simulation_player_update_type_configuration:
        result = simulation_player_update_apply_configuration(player_update);
        break;
    }

    return result;
}

bool simulation_player_update_apply_left_game(simulation_player_update const * player_update)
{
    player_datum * existing_player = (player_datum *)datum_try_and_get_absolute(player_data, player_update->player_index);
    bool success = false;
    assert_tag_debug_untracked_jul_11_2011(1061, player_update);
    assert_tag_debug_untracked_jul_11_2011(1062, player_update->update_type==_simulation_player_update_type_left_game);

    if (existing_player != NULL)
    {
        if (memcmp(&existing_player->player_identifier, &player_update->player_identifier, sizeof(existing_player->player_identifier)) == 0)
        {
            if (!existing_player->flags.test(_player_left_game_bit))
            {
                long existing_player_index = datum_absolute_index_to_index(player_data, player_update->player_index);
                player_left_game(existing_player_index);
                generate_event(_event_message, "networking:simulation:players:apply-left-game: player [#%d] left game", player_update->player_index);
                success = true;
            }
            else
            {
                generate_event(_event_error, "networking:simulation:players:apply-left-game: player [#%d] has already left game", player_update->player_index);
            }
        }
        else
        {
            generate_event(_event_error, "networking:simulation:players:apply-left-game: identifier mismatch on player [#%d]", player_update->player_index);
        }
    }
    else
    {
        generate_event(_event_error, "networking:simulation:players:apply-left-game: unknown player [#%d]", player_update->player_index);
    }

    return success;
}

bool simulation_player_update_apply_swap(simulation_player_update const * player_update)
{
    player_datum * first_player = (player_datum *)datum_try_and_get_absolute(player_data, player_update->player_index);
    player_datum * second_player = (player_datum *)datum_try_and_get_absolute(player_data, player_update->swap_player_index);
    bool success = false;
    assert_tag_debug_untracked_jul_11_2011(1104, player_update);
    assert_tag_debug_untracked_jul_11_2011(1105, player_update->update_type==_simulation_player_update_type_swap);

    if (first_player != NULL || second_player != NULL)
    {
        if ((first_player == NULL || first_player->flags.test(_player_left_game_bit)) &&
            (second_player == NULL || second_player->flags.test(_player_left_game_bit)))
        {
            s_player_identifier identifier1;
            s_player_identifier identifier2;
            if (first_player != NULL)
            {
                identifier1 = first_player->player_identifier;
            }
            else
            {
                memset(&identifier1, 0, sizeof(identifier1));
            }
            if (second_player != NULL)
            {
                identifier2 = second_player->player_identifier;
            }
            else
            {
                memset(&identifier2, 0, sizeof(identifier2));
            }
            if (memcmp(&identifier1, &player_update->player_identifier, sizeof(identifier1)) == 0 &&
                memcmp(&identifier2, &player_update->swap_player_identifier, sizeof(identifier2)) == 0)
            {
                generate_event(_event_message, "networking:simulation:players:apply-swap: swapped players [#%d] and [#%d]", player_update->player_index, player_update->swap_player_index);
                player_swap(player_update->player_index, player_update->swap_player_index);
                success = true;
            }
            else
            {
                generate_event(_event_error, "networking:simulation:players:apply-swap: identifier mismatch swapping players [#%d] and [#%d]", player_update->player_index, player_update->swap_player_index);
            }
        }
        else
        {
            generate_event(_event_error, "networking:simulation:players:apply-swap: player still in game swapping players [#%d] and [#%d]", player_update->player_index, player_update->swap_player_index);
        }
    }
    else
    {
        generate_event(_event_error, "networking:simulation:players:apply-swap: neither player exists swapping players [#%d] and [#%d]", player_update->player_index, player_update->swap_player_index);
    }

    return success;
}

bool simulation_player_update_apply_remove(simulation_player_update const * player_update)
{
    player_datum * existing_player = (player_datum *)datum_try_and_get_absolute(player_data, player_update->player_index);
    bool success = false;
    assert_tag_debug_untracked_jul_11_2011(1171, player_update);
    assert_tag_debug_untracked_jul_11_2011(1172, player_update->update_type==_simulation_player_update_type_remove);

    if (existing_player != NULL)
    {
        if (memcmp(&existing_player->player_identifier, &player_update->player_identifier, sizeof(existing_player->player_identifier)) == 0)
        {
            if (existing_player->flags.test(_player_left_game_bit))
            {
                long existing_player_index = datum_absolute_index_to_index(player_data, player_update->player_index);
                player_delete(existing_player_index);
                generate_event(_event_message, "networking:simulation:players:apply-remove: player [#%d] removed", player_update->player_index);
                success = true;
            }
            else
            {
                generate_event(_event_error, "networking:simulation:players:apply-remove: removing player [#%d] who is still in game", player_update->player_index);
            }
        }
        else
        {
            generate_event(_event_error, "networking:simulation:players:apply-remove: identifier mismatch removing player [#%d]", player_update->player_index);
        }
    }
    else
    {
        generate_event(_event_error, "networking:simulation:players:apply-remove: simulation asked us to remove unknown player [#%d]", player_update->player_index);
    }

    return success;
}

bool simulation_player_update_apply_added(simulation_player_update const * player_update)
{
    player_datum * player = (player_datum *)datum_try_and_get_absolute(player_data, player_update->player_index);
    bool success = false;
    bool update_valid = false;
    long player_update_machine_index = NONE;
    assert_tag_debug_untracked_jul_11_2011(1215, player_update);
    assert_tag_debug_untracked_jul_11_2011(1216, player_update->update_type==_simulation_player_update_type_added);

    if (player_update->player_left_game)
    {
        update_valid = true;
    }
    else if (player_update->machine_input_user_index >= 0 && player_update->machine_input_user_index < 4 &&
             player_update->machine_controller_index >= 0 && player_update->machine_controller_index < 4)
    {
        update_valid = true;
    }
    else
    {
        generate_event(_event_error, "networking:simulation:players:apply-added: invalid player [#%d] (in-game, user/controller [#%d]/[#%d])", player_update->player_index, player_update->machine_input_user_index, player_update->machine_controller_index);
    }

    if (update_valid && !player_update->player_left_game)
    {
        unsigned long valid_machines;
        s_machine_identifier machine_identifiers[16];
        players_get_machines(&valid_machines, machine_identifiers);
        for (long machine_index = 0; machine_index < k_maximum_players; machine_index++)
        {
            if (TEST_BIT(valid_machines, machine_index) &&
                memcmp(&player_update->machine_identifier, &machine_identifiers[machine_index], sizeof(player_update->machine_identifier)) == 0)
            {
                player_update_machine_index = machine_index;
                break;
            }
        }
        if (player_update_machine_index == NONE)
        {
            generate_event(_event_error, "networking:simulation:players:apply-added: player [#%d] has unknown machine identifier (valid_machines [0x%04X])", player_update->player_index, valid_machines);
            update_valid = false;
        }
    }

    if (update_valid)
    {
        c_data_iterator<player_datum> iterator;
        iterator.begin(player_data);
        while (iterator.next())
        {
            player_datum * test_player = iterator.get_datum();
            if (iterator.get_absolute_index() != player_update->player_index &&
                memcmp(&test_player->player_identifier, &player_update->player_identifier, sizeof(test_player->player_identifier)) == 0)
            {
                generate_event(_event_error, "networking:simulation:players:apply-added: player identifier collision [#%d] with [#%d] (machine/user/controller [#%d]/[#%d]/[#%d] [#%d]/[#%d]/[#%d])", player_update->player_index, iterator.get_absolute_index(), player_update_machine_index, player_update->machine_input_user_index, player_update->machine_controller_index, test_player->machine_index, test_player->machine_input_user_index, test_player->machine_controller_index);
                update_valid = false;
                break;
            }
        }
    }

    if (update_valid && !player_update->player_left_game)
    {
        assert_tag_debug_untracked_jul_11_2011(1294, player_update_machine_index!=NONE);
        c_data_iterator<player_datum> iterator;
        iterator.begin(player_data);
        while (iterator.next())
        {
            player_datum * test_player = iterator.get_datum();
            if (test_player->machine_index == player_update_machine_index &&
                iterator.get_absolute_index() != player_update->player_index)
            {
                assert_tag_debug_untracked_jul_11_2011(1306, !test_player->flags.test(_player_left_game_bit));
                assert_tag_debug_untracked_jul_11_2011(1307, memcmp(&test_player->machine_identifier, &player_update->machine_identifier, sizeof(test_player->machine_identifier))==0);
                if (test_player->machine_input_user_index == player_update->machine_input_user_index ||
                    test_player->machine_controller_index == player_update->machine_controller_index)
                {
                    generate_event(_event_error, "networking:simulation:players:apply-added: player control collision [#%d] with [#%d] (machine/user/controller [#%d]/[#%d]/[#%d] [#%d]/[#%d]/[#%d])", player_update->player_index, iterator.get_absolute_index(), player_update_machine_index, player_update->machine_input_user_index, player_update->machine_controller_index, test_player->machine_index, test_player->machine_input_user_index, test_player->machine_controller_index);
                    update_valid = false;
                    break;
                }
            }
        }
    }

    if (update_valid)
    {
        s_game_options const * game_options = game_options_get();
        game_player_options options;
        long player_index = NONE;
        memset(&options, 0, sizeof(options));
        options.valid = true;
        options.player_left_game_time = 0;
        options.player_left_game = player_update->player_left_game;
        if (!options.player_left_game)
        {
            options.machine_identifier = player_update->machine_identifier;
            options.input_user_index = (e_input_user_index)player_update->machine_input_user_index;
            options.controller_index = player_update->machine_controller_index;
        }
        else
        {
            options.input_user_index = _input_user_none;
            options.controller_index = k_no_controller;
        }
        memcpy(&options.identifier, &player_update->player_identifier, sizeof(options.identifier));
        memcpy(&options.configuration, &player_update->configuration, sizeof(options.configuration));
        if (game_engine_variant_has_teams(&game_options->game_variant))
        {
            options.configuration.host.team_index = PIN(options.configuration.host.team_index, _multiplayer_team_first, (e_multiplayer_team)7);
        }
        else
        {
            options.configuration.host.team_index = (e_multiplayer_team)player_update->player_index;
        }
        generate_event(_event_message, "networking:simulation:players:apply-added: player [#%d] added, remapped team_index %d -> %d", player_update->player_index, player_update->configuration.host.team_index, options.configuration.host.team_index);

        if (player == NULL)
        {
            player_index = player_new(player_update->player_index, &options, player_update->joined_in_progress);
            if (player_index != NONE)
            {
                generate_event(_event_message, "networking:simulation:players:apply-added: player [#%d] created", player_update->player_index);
                success = true;
            }
            else
            {
                generate_event(_event_error, "networking:simulation:players:apply-added: player_new failed to create player [#%d]", player_update->player_index);
            }
        }
        else
        {
            if (memcmp(&player->player_identifier, &options.identifier, sizeof(player->player_identifier)) == 0)
            {
                if (player->flags.test(_player_left_game_bit))
                {
                    player_index = datum_absolute_index_to_index(player_data, player_update->player_index);
                    player_rejoined_game(player_index, &options, player_update->joined_in_progress);
                    generate_event(_event_message, "networking:simulation:players:apply-added: player [#%d] rejoined game", player_update->player_index);
                    success = true;
                }
                else
                {
                    generate_event(_event_error, "networking:simulation:players:apply-added: tried to rejoin player [#%d] but they never left", player_update->player_index);
                }
            }
            else
            {
                generate_event(_event_error, "networking:simulation:players:apply-added: tried to add player [#%d] over a different identifier", player_update->player_index);
            }
        }
    }

    return success;
}

bool simulation_player_update_apply_configuration(simulation_player_update const * player_update)
{
    player_datum * existing_player = (player_datum *)datum_try_and_get_absolute(player_data, player_update->player_index);
    bool success = false;
    assert_tag_debug_untracked_jul_11_2011(1422, player_update);
    assert_tag_debug_untracked_jul_11_2011(1423, player_update->update_type==_simulation_player_update_type_configuration);

    if (existing_player != NULL)
    {
        if (memcmp(&existing_player->player_identifier, &player_update->player_identifier, sizeof(existing_player->player_identifier)) == 0)
        {
            long existing_player_index = datum_absolute_index_to_index(player_data, player_update->player_index);
            player_set_configuration(existing_player_index, &player_update->configuration);
            generate_event(_event_message, "networking:simulation:players:apply-configuration: player [#%d] configuration updated", player_update->player_index);
            success = true;
        }
        else
        {
            generate_event(_event_error, "networking:simulation:players:apply-configuration: identifier mismatch updating player [#%d]", player_update->player_index);
        }
    }
    else
    {
        generate_event(_event_error, "networking:simulation:players:apply-configuration: simulation asked us to update unknown player [#%d]", player_update->player_index);
    }

    return success;
}
