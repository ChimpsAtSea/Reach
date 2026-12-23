#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\simulation\\simulation_watcher.cpp"

/* ---------- headers */

#include "omaha\simulation\simulation_watcher.h"

#include "core\corelib\cseries\cseries_asserts.h"
#include "core\corelib\cseries\cseries_events.h"
#include "core\corelib\cseries\cseries_macros.h"
#include "omaha\cseries\cseries.h"
#include "omaha\cseries\cseries_strings.h"
#include "omaha\game\game.h"
#include "omaha\game\game_options.h"
#include "omaha\game\player_configuration.h"
#include "omaha\game\player_control.h"
#include "omaha\game\player_rewards\player_grade_definitions.h"
#include "omaha\game\players.h"
#include "omaha\input\controllers.h"
#include "omaha\main\loading.h"
#include "omaha\main\main.h"
#include "omaha\math\real_math.h"
#include "omaha\memory\static_arrays.h"
#include "omaha\networking\delivery\network_channel.h"
#include "omaha\networking\delivery\network_channel_manager.h"
#include "omaha\networking\logic\network_banhammer.h"
#include "omaha\networking\logic\network_life_cycle.h"
#include "omaha\networking\session\network_session.h"
#include "omaha\networking\session\network_session_membership.h"
#include "omaha\networking\session\network_session_parameter_types.h"
#include "omaha\networking\session\network_session_parameters_matchmaking.h"
#include "omaha\networking\transport\transport_security.h"
#include "omaha\saved_games\game_state_procs.h"
#include "omaha\simulation\simulation.h"
#include "omaha\simulation\simulation_encoding.h"
#include "omaha\simulation\simulation_players.h"
#include "omaha\simulation\simulation_view.h"
#include "omaha\simulation\simulation_world.h"
#include "omaha\sound\game_sound.h"
#include "omaha\units\units.h"

#include <string.h>

/* ---------- public code */

unsigned __int64 player_identifier_extract_actual_player_identifier(s_player_identifier identifier)
{
    unsigned __int64 result = *reinterpret_cast<unsigned __int64 const *>(&identifier) & 0xFFFFFFFFULL;
    return result;
}

void c_simulation_watcher::initialize_watcher(c_simulation_world * world)
{
    assert_tag_debug_untracked_jul_11_2011(40, world);
    assert_tag_debug_untracked_jul_11_2011(41, m_world==NULL);
    m_world = world;
    m_session = NULL;
    m_channel_manager = NULL;
    m_game_reverted = false;
    m_illegal_view_establishment_identifier = NONE;
    reset_tracking_arrays();
}

void c_simulation_watcher::destroy_watcher(void)
{
    if (m_channel_manager != NULL)
    {
        m_channel_manager->deregister_owner(_network_channel_manager_owner_simulation, this);
        m_channel_manager = NULL;
    }
    m_session = NULL;
    m_world = NULL;
    m_game_reverted = false;
}

void c_simulation_watcher::reset_tracking_arrays(void)
{
    m_machine_last_local_update_number = NONE;
    m_machine_last_membership_update_number = NONE;
    m_player_last_membership_update_number = NONE;
    m_machine_valid_mask.clear();
    m_local_machine_index = NONE;
    memset(m_machine_identifiers, 0, sizeof(m_machine_identifiers));
    m_machine_update_valid = false;
    simulation_player_collection_clear(&m_player_collection);
    m_player_collection_machine_valid_mask.clear();
    memset(m_player_collection_machine_identifiers, 0, sizeof(m_player_collection_machine_identifiers));
    generate_event(_event_message, "networking:simulation:watcher: tracking arrays reset");
    m_player_acknowledgement_pending = true;
}

void c_simulation_watcher::setup_connection(void)
{
    assert_tag_debug_untracked_jul_11_2011(108, m_session==NULL);
    assert_tag_debug_untracked_jul_11_2011(109, m_world!=NULL);
    if (game_is_campaign_or_survival() || game_is_multiplayer())
    {
        c_network_session * session = NULL;
        if (network_initialized() && (network_life_cycle_in_group_session(&session) || network_life_cycle_in_squad_session(&session)))
        {
            if (session->get_session_membership_unsafe() != NULL)
            {
                m_session = session;
            }
        }
    }
    if (m_session != NULL)
    {
        c_network_channel_manager * channel_manager = NULL;
        {
            c_network_session_membership const * membership = m_session->get_session_membership_unsafe();
            assert_tag_debug_untracked_jul_11_2011(133, membership!=NULL);
            network_life_cycle_get_channel_manager(&channel_manager);
            assert_tag_debug_untracked_jul_11_2011(137, channel_manager!=NULL);
            m_channel_manager = channel_manager;
            m_channel_manager->register_owner(_network_channel_manager_owner_simulation, this);
            m_channel_manager->update_owner(_network_channel_manager_owner_simulation, m_session->managed_session_index());
            c_flags<long, unsigned long, 16> machine_valid_mask = membership->get_peer_valid_flags();
            s_machine_identifier peer_machine_identifiers[16];
            memset(peer_machine_identifiers, 0, sizeof(peer_machine_identifiers));
            for (long peer_index = 0; peer_index < k_maximum_machines; peer_index++)
            {
                if (membership->is_peer_valid(peer_index))
                {
                    transport_secure_address_extract_identifier(
                        membership->get_peer_address(peer_index),
                        reinterpret_cast<s_transport_unique_identifier *>(&peer_machine_identifiers[peer_index]));
                }
            }
            m_machine_last_local_update_number = m_session->get_local_session_membership_update_number();
            m_machine_last_membership_update_number = membership->update_number();
            m_machine_valid_mask = machine_valid_mask;
            m_local_machine_index = membership->local_peer_index();
            memcpy(m_machine_identifiers, peer_machine_identifiers, sizeof(m_machine_identifiers));
            m_world->set_machine_identifier(&m_machine_identifiers[m_local_machine_index]);
            m_world->set_machine_index(m_local_machine_index);
            generate_event(
                _event_message,
                "networking:simulation:watcher: setup_connection initial machines 0x%08X (local #%d)",
                m_machine_valid_mask.get_unsafe(),
                m_local_machine_index);
            m_machine_update_valid = true;
            m_player_acknowledgement_pending = true;
        }
    }
    else
    {
        s_game_options const * game_options = game_options_get();
        m_machine_valid_mask.set_unsafe(game_options->machines.machine_valid_mask);
        memcpy(m_machine_identifiers, game_options->machines.machine_identifiers, sizeof(m_machine_identifiers));
        m_machine_update_valid = false;
        m_local_machine_index = NONE;
        if (game_options->machines.local_machine_exists)
        {
            for (long machine_index = 0; machine_index < k_maximum_machines; machine_index++)
            {
                if (m_machine_valid_mask.test(machine_index) &&
                    memcmp(&m_machine_identifiers[machine_index], &game_options->machines.local_machine_identifier, sizeof(s_machine_identifier)) == 0)
                {
                    assert_tag_debug_untracked_jul_11_2011(207, m_local_machine_index==NONE);
                    m_local_machine_index = machine_index;
                }
            }
        }
        if (m_local_machine_index != NONE)
        {
            m_world->set_machine_identifier(&m_machine_identifiers[m_local_machine_index]);
            m_world->set_machine_index(m_local_machine_index);
        }
    }
}

bool c_simulation_watcher::maintain_connection(void)
{
    bool result = true;
    if (m_world != NULL)
    {
        if (m_world->is_local())
        {
        }
        else
        {
            if (network_life_cycle_game_is_in_progress())
            {
                if (m_session != NULL && !m_session->disconnected())
                {
                    bool session_ready = false;
                    if (m_session->is_host())
                    {
                        session_ready = m_session->host_established();
                    }
                    else
                    {
                        session_ready = m_session->established();
                    }
                    if (session_ready)
                    {
                        bool is_host = m_session->is_host();
                        if (!is_host && m_world->is_authority())
                        {
                            result = m_world->relinquish_authority();
                        }
                        else if (is_host && !m_world->is_authority())
                        {
                            result = m_world->claim_authority();
                        }
                        if (result && m_session->leaving_session())
                        {
                            if (is_host)
                            {
                                m_world->change_state_handoff();
                            }
                            else
                            {
                                m_world->change_state_leaving();
                            }
                        }
                        if (result)
                        {
                            s_network_session_peer const * authority_peer = NULL;
                            c_network_session_membership const * membership = m_session->get_session_membership();
                            authority_peer = membership->get_host_peer();
                            if (update_machines(
                                &authority_peer->secure_address,
                                m_session->get_local_session_membership_update_number(),
                                membership->update_number(),
                                membership->local_peer_index(),
                                membership->get_peer_valid_flags(),
                                membership->get_peers()))
                            {
                                if (m_world->is_authority())
                                {
                                    result = maintain_simulation_authority(
                                        m_session,
                                        membership->local_peer_index(),
                                        membership->get_peer_valid_flags(),
                                        membership->get_peers());
                                }
                                else
                                {
                                    result = maintain_simulation_client(membership->host_peer_index());
                                }
                                if (!result)
                                {
                                    generate_event(
                                        _event_warning,
                                        "networking:simulation:watcher:maintain_connection: '%s' simulation connection lost",
                                        m_world->is_authority() ? "authority" : "client");
                                }
                            }
                            else
                            {
                                generate_event(_event_error, "networking:simulation:watcher:maintain_connection: unable to update machines to match session peers");
                                result = false;
                            }
                        }
                        else
                        {
                            generate_event(
                                _event_error,
                                "networking:simulation:watcher:maintain_connection: unable to %s authority to match session host status",
                                is_host ? "claim" : "relinquish");
                            result = false;
                        }
                    }
                    else
                    {
                        m_world->disconnect();
                    }
                }
                else
                {
                    generate_event(_event_error, "networking:simulation:watcher:maintain_connection: no longer in game session");
                    result = false;
                }
            }
            else
            {
                generate_event(
                    _event_message,
                    "networking:simulation:watcher:maintain_connection: network game no longer in process, life cycle state %d",
                    network_life_cycle_get_state());
                result = false;
            }
        }
    }
    else
    {
        generate_event(_event_error, "networking:simulation:watcher:maintain_connection: simulation world does not exist");
        result = false;
    }
    return result;
}

void c_simulation_watcher::handle_new_gamestate(unsigned long game_state_proc_flags)
{
    enum
    {
        _flush_networking_bit = 1
    };

    if (m_world->runs_simulation())
    {
        if (!TEST_BIT(game_state_proc_flags, _flush_networking_bit))
        {
            s_machine_identifier gamestate_machine_identifiers[16];
            unsigned long gamestate_machine_valid_mask;
            s_machine_identifier world_identifier;
            long local_machine_index = NONE;
            players_get_machines(&gamestate_machine_valid_mask, gamestate_machine_identifiers);
            m_world->get_machine_identifier(&world_identifier);
            for (long machine_index = 0; machine_index < k_maximum_machines; machine_index++)
            {
                if (TEST_BIT(gamestate_machine_valid_mask, machine_index) &&
                    memcmp(&gamestate_machine_identifiers[machine_index], &world_identifier, sizeof(s_machine_identifier)) == 0)
                {
                    assert_tag_debug_untracked_jul_11_2011(394, local_machine_index==NONE);
                    local_machine_index = machine_index;
                }
            }
            if (local_machine_index == NONE)
            {
                generate_event(_event_warning, "networking:simulation:watcher:handle_new_gamestate: simulation world machine not found in gamestate");
                players_set_local_machine(NULL);
            }
            else
            {
                assert_tag_debug_untracked_jul_11_2011(412, local_machine_index>=0 && local_machine_index<k_maximum_machines);
                assert_tag_debug_untracked_jul_11_2011(413, TEST_BIT(gamestate_machine_valid_mask, local_machine_index));
                players_set_local_machine(&gamestate_machine_identifiers[local_machine_index]);
            }
            m_machine_update_valid = true;
            if (m_session != NULL && m_session->established())
            {
                c_network_session_membership const * membership = m_session->get_session_membership();
                for (long player_index = membership->get_first_player(); player_index != NONE; player_index = membership->get_next_player(player_index))
                {
                    s_network_session_player const * player = membership->get_player(player_index);
                    unsigned __int64 session_player_identifier = player_identifier_extract_actual_player_identifier(player->player_identifier);
                    c_player_in_game_iterator iterator;
                    iterator.begin();
                    while (iterator.next())
                    {
                        unsigned __int64 game_player_identifier = player_identifier_extract_actual_player_identifier(iterator.get_datum()->player_identifier);
                        if (session_player_identifier == game_player_identifier)
                        {
                            iterator.get_datum()->player_identifier = player->player_identifier;
                        }
                    }
                }
            }
        }
        else
        {
            s_machine_identifier local_machine_identifier;
            bool has_local_machine = players_get_local_machine(&local_machine_identifier);
            m_machine_valid_mask.set_unsafe(1);
            m_local_machine_index = 0;
            memset(m_machine_identifiers, 0, sizeof(m_machine_identifiers));
            if (has_local_machine)
            {
                m_machine_identifiers[m_local_machine_index] = local_machine_identifier;
            }
            else
            {
                generate_event(_event_warning, "networking:simulation:watcher:handle_new_gamestate: no active machine, unable to determine local machine index");
            }
            m_world->set_machine_identifier(&m_machine_identifiers[m_local_machine_index]);
            m_world->set_machine_index(m_local_machine_index);
            players_set_machines(m_machine_valid_mask.get_unsafe(), m_machine_identifiers);
            players_set_local_machine(&m_machine_identifiers[m_local_machine_index]);
            m_machine_update_valid = false;
        }
        handle_player_creation();
    }
    else if (m_world->is_playback())
    {
        assert_tag_debug_untracked_jul_11_2011(501, !TEST_BIT(game_state_proc_flags, _flush_networking_bit));
    }
    else
    {
        s_machine_identifier gamestate_machine_identifiers[16];
        unsigned long gamestate_machine_valid_mask;
        s_machine_identifier world_identifier;
        long local_machine_index = NONE;
        players_get_machines(&gamestate_machine_valid_mask, gamestate_machine_identifiers);
        m_world->get_machine_identifier(&world_identifier);
        for (long machine_index = 0; machine_index < k_maximum_machines; machine_index++)
        {
            if (TEST_BIT(gamestate_machine_valid_mask, machine_index) &&
                memcmp(&gamestate_machine_identifiers[machine_index], &world_identifier, sizeof(s_machine_identifier)) == 0)
            {
                assert_tag_debug_untracked_jul_11_2011(528, local_machine_index==NONE);
                local_machine_index = machine_index;
            }
        }
        if (local_machine_index == NONE)
        {
            generate_event(_event_warning, "networking:simulation:watcher:handle_new_gamestate: simulation world machine not found in gamestate");
            players_set_local_machine(NULL);
        }
        else
        {
            assert_tag_debug_untracked_jul_11_2011(546, local_machine_index>=0 && local_machine_index<k_maximum_machines);
            assert_tag_debug_untracked_jul_11_2011(547, TEST_BIT(gamestate_machine_valid_mask, local_machine_index));
            players_set_local_machine(&gamestate_machine_identifiers[local_machine_index]);
        }
        m_machine_update_valid = true;
    }
}

void c_simulation_watcher::handle_player_creation(void)
{
    unsigned long machine_valid_mask = 0;
    simulation_player_collection_clear(&m_player_collection);
    simulation_player_collection_build(&m_player_collection);
    simulation_player_collection_verify(&m_player_collection);
    players_get_machines(&machine_valid_mask, m_player_collection_machine_identifiers);
    m_player_collection_machine_valid_mask.set_unsafe(machine_valid_mask);
    generate_event(
        _event_message,
        "networking:simulation:watcher: handle_player_creation (players 0x%04X/0x%04X machines 0x%04X)",
        m_player_collection.player_valid_mask,
        simulation_player_collection_get_in_game_mask(&m_player_collection),
        m_player_collection_machine_valid_mask);
    m_player_last_membership_update_number = NONE;
    m_player_acknowledgement_pending = true;
    if (m_world->is_authority())
    {
        m_world->deactivate_all_players();
    }
}

void c_simulation_watcher::handle_player_leave_game(long player_index)
{
    assert_tag_debug_untracked_jul_11_2011(602, m_world);
    if (m_world->is_authority() && m_world->player_exists(player_index, NULL))
    {
        m_world->mark_player_pending_deletion(player_index);
    }
}

bool c_simulation_watcher::need_to_generate_updates(void) const
{
    bool result = false;
    if (m_world != NULL && !m_world->is_dead() && m_world->runs_simulation() && m_world->can_generate_updates())
    {
        if (m_machine_update_valid)
        {
            result = true;
        }
        if (m_session != NULL && m_session->established() && network_life_cycle_in_game())
        {
            c_network_session_membership const * membership = m_session->get_session_membership();
            s_network_session_peer const * host_peer = membership->get_host_peer();
            if (m_player_last_membership_update_number != m_session->get_local_session_membership_update_number())
            {
                result = true;
            }
        }
        if (!m_world->simulation_queues_empty())
        {
            result = true;
        }
    }
    return result;
}

void c_simulation_watcher::generate_machine_update(bool * machine_update_valid, simulation_machine_update * machine_update)
{
    assert_tag_debug_untracked_jul_11_2011(671, machine_update_valid);
    assert_tag_debug_untracked_jul_11_2011(672, machine_update);
    assert_tag_debug_untracked_jul_11_2011(673, m_world);
    assert_tag_debug_untracked_jul_11_2011(674, m_world->runs_simulation());
    *machine_update_valid = false;
    if (m_machine_update_valid)
    {
        machine_update->machine_valid_mask = m_machine_valid_mask;
        memcpy(machine_update->machine_identifiers, m_machine_identifiers, sizeof(machine_update->machine_identifiers));
        apply_machines_to_players();
        *machine_update_valid = true;
        m_machine_update_valid = false;
    }
}

void c_simulation_watcher::generate_player_updates(
    long * player_update_count,
    long maximum_player_update_count,
    simulation_player_update * player_updates)
{
    assert_tag_debug_untracked_jul_11_2011(711, player_update_count);
    assert_tag_debug_untracked_jul_11_2011(712, maximum_player_update_count>0);
    assert_tag_debug_untracked_jul_11_2011(713, player_updates);
    assert_tag_debug_untracked_jul_11_2011(715, m_world);
    assert_tag_debug_untracked_jul_11_2011(716, m_world->runs_simulation());
    assert_tag_debug_untracked_jul_11_2011(718, *player_update_count>=0 && *player_update_count<=maximum_player_update_count);
    assert_tag_debug_untracked_jul_11_2011(722, m_player_collection_machine_valid_mask==m_machine_valid_mask);
    assert_tag_debug_untracked_jul_11_2011(723, memcmp(m_player_collection_machine_identifiers, m_machine_identifiers, sizeof(m_player_collection_machine_identifiers))==0);
    simulation_player_collection_verify(&m_player_collection);
    if (m_session != NULL && m_session->established() && network_life_cycle_in_game())
    {
        if (m_player_last_membership_update_number != m_session->get_local_session_membership_update_number())
        {
            generate_player_updates_from_changed_session_membership(player_update_count, maximum_player_update_count, player_updates);
        }
    }
    assert_tag_debug_untracked_jul_11_2011(742, *player_update_count<=maximum_player_update_count);
}

void c_simulation_watcher::generate_player_updates_from_changed_session_membership(
    long * player_update_count,
    long maximum_player_update_count,
    simulation_player_update * player_updates)
{
    long initial_player_update_count = *player_update_count;
    s_player_collection initial_player_collection = m_player_collection;
    c_network_session_membership const * membership = m_session->get_session_membership();
    c_flags_no_init<long, unsigned long, 16> unable_to_create_player_mask;
    unable_to_create_player_mask.clear();
    s_machine_identifier peer_machine_identifiers[16];
    for (long peer_index = 0; peer_index < k_maximum_machines; peer_index++)
    {
        if (membership->is_peer_valid(peer_index))
        {
            transport_secure_address_extract_identifier(
                membership->get_peer_address(peer_index),
                reinterpret_cast<s_transport_unique_identifier *>(&peer_machine_identifiers[peer_index]));
        }
    }
    for (long player_index = 0; player_index < k_maximum_players; player_index++)
    {
        s_player_collection_player const * collection_player = &m_player_collection.players[player_index];
        if (m_player_collection.player_valid_mask.test(player_index) && !collection_player->left_game)
        {
            if (player_update_must_leave_game(
                player_index,
                collection_player,
                membership->get_peer_valid_flags(),
                peer_machine_identifiers,
                membership->get_player_valid_flags(),
                membership->get_players()))
            {
                simulation_player_update * update = player_update_allocate(player_update_count, maximum_player_update_count, player_updates);
                generate_event(_event_status, "networking:simulation:watcher: player_update_must_leave_game() returned true, removing player.");
                simulation_player_update_generate_left_game(update, &m_player_collection, player_index, &collection_player->identifier);
                handle_player_leave_game(player_index);
            }
        }
    }
    for (long network_player_index = 0; network_player_index < k_maximum_players; network_player_index++)
    {
        if (membership->is_player_valid(network_player_index))
        {
            s_network_session_player const * network_player = membership->get_player(network_player_index);
            s_player_collection_player const * collection_player = &m_player_collection.players[network_player_index];
            if (!m_player_collection.player_valid_mask.test(network_player_index) || collection_player->left_game)
            {
                bool create_player = true;
                generate_event(_event_status, "networking:simulation:watcher: network player %d is not in our player collection, and hasn't left the game, so considering re-adding him.", network_player_index);
                assert_tag_debug_untracked_jul_11_2011(830, membership->is_peer_valid(network_player->peer_index));
                s_machine_identifier const * machine_identifier = &peer_machine_identifiers[network_player->peer_index];
                if (network_player->controller_index == k_no_controller)
                {
                    generate_event(_event_status, "networking:simulation:watcher: can't create network player %d because controller_index==k_no_controller.", network_player_index);
                    create_player = false;
                }
                else
                {
                    for (long other_player_index = 0; other_player_index < k_maximum_players; other_player_index++)
                    {
                        if (m_player_collection.player_valid_mask.test(other_player_index))
                        {
                            s_player_collection_player const * other_player = &m_player_collection.players[other_player_index];
                            if (!other_player->left_game &&
                                memcmp(&other_player->machine_identifier, machine_identifier, sizeof(s_machine_identifier)) == 0 &&
                                other_player->controller_index == network_player->controller_index)
                            {
                                generate_event(_event_status, "networking:simulation:watcher: can't create network player %d because we already have a player on the same machine with the same controller index (network player %d).", network_player_index, other_player_index);
                                create_player = false;
                                break;
                            }
                        }
                    }
                }
                if (create_player)
                {
                    generate_event(_event_status, "networking:simulation:watcher: create_player==true! (%d)", network_player_index);
                    long swap_player_index;
                    bool remove_existing_player;
                    player_update_find_swap_location(&m_player_collection, network_player_index, &network_player->player_identifier, &swap_player_index, &remove_existing_player);
                    if (swap_player_index != NONE && swap_player_index != network_player_index)
                    {
                        simulation_player_update * update = player_update_allocate(player_update_count, maximum_player_update_count, player_updates);
                        generate_event(_event_status, "networking:simulation:watcher: found a swap location, swapping new player %d with swap player %d", network_player_index, swap_player_index);
                        simulation_player_update_generate_swap(update, &m_player_collection, network_player_index, swap_player_index);
                    }
                    if (remove_existing_player)
                    {
                        simulation_player_update * update = player_update_allocate(player_update_count, maximum_player_update_count, player_updates);
                        generate_event(_event_status, "networking:simulation:watcher: removing existing network player %d because we need to add the new network player at the same index", network_player_index);
                        simulation_player_update_generate_remove(update, &m_player_collection, network_player_index);
                    }
                    {
                        simulation_player_update * update = player_update_allocate(player_update_count, maximum_player_update_count, player_updates);
                        bool join_in_progress = !m_game_reverted;
                        generate_event(
                            _event_status,
                            "networking:simulation:watcher: generate_add. network player index: %d, player identifier: %s, controller index: %d (also used as user index), join in progress: %s",
                            network_player_index,
                            player_identifier_get_string(&network_player->player_identifier),
                            network_player->controller_index,
                            join_in_progress ? "yes" : "no");
                        simulation_player_update_generate_add(
                            update,
                            &m_player_collection,
                            network_player_index,
                            &network_player->player_identifier,
                            machine_identifier,
                            network_player->peer_user_index,
                            network_player->controller_index,
                            &network_player->configuration,
                            join_in_progress);
                    }
                }
                else
                {
                    generate_event(_event_status, "networking:simulation:watcher: unable to create network player %d", network_player_index);
                    unable_to_create_player_mask.set(network_player_index, true);
                }
            }
            else
            {
                assert_tag_debug_untracked_jul_11_2011(954, m_player_collection.player_valid_mask.test(network_player_index));
                assert_tag_debug_untracked_jul_11_2011(955, !collection_player->left_game);
                assert_tag_debug_untracked_jul_11_2011(960, memcmp( &collection_player->identifier, &network_player->player_identifier, sizeof(collection_player->identifier))==0);
                assert_tag_debug_untracked_jul_11_2011(965, memcmp( &collection_player->machine_identifier, &peer_machine_identifiers[network_player->peer_index], sizeof(collection_player->machine_identifier))==0);
                if (memcmp(&network_player->configuration, &collection_player->configuration, sizeof(collection_player->configuration)) != 0)
                {
                    simulation_player_update * update = player_update_allocate(player_update_count, maximum_player_update_count, player_updates);
                    generate_event(_event_status, "networking:simulation:watcher: update_generate_configuration() for %d", network_player_index);
                    simulation_player_update_generate_configuration(
                        update,
                        &m_player_collection,
                        network_player_index,
                        &network_player->player_identifier,
                        &network_player->configuration);
                }
            }
        }
    }
    simulation_player_collection_verify(&m_player_collection);
    {
        e_event_level event_level = (*player_update_count > initial_player_update_count) ? _event_message : _event_status;
        generate_event(
            event_level,
            "networking:simulation:watcher: generate_player_updates (local membership #%d -> #%d (players 0x%04X), %d updates, players 0x%04X/0x%04X -> 0x%04X/0x%04X [unable-to-create 0x%04X])",
            m_player_last_membership_update_number,
            m_session->get_local_session_membership_update_number(),
            membership->get_player_valid_flags(),
            *player_update_count - initial_player_update_count,
            initial_player_collection.player_valid_mask,
            simulation_player_collection_get_in_game_mask(&initial_player_collection),
            m_player_collection.player_valid_mask,
            simulation_player_collection_get_in_game_mask(&m_player_collection),
            unable_to_create_player_mask);
    }
    m_player_last_membership_update_number = m_session->get_local_session_membership_update_number();
    m_player_acknowledgement_pending = (*player_update_count > initial_player_update_count);
    m_game_reverted = false;
}

bool c_simulation_watcher::get_pending_acknowledgement(
    bool force_acknowledgement,
    c_flags<long, unsigned long, 16> * machine_valid_mask,
    s_machine_identifier * machine_identifiers,
    c_flags_no_init<long, unsigned long, 16> * player_valid_mask,
    c_flags_no_init<long, unsigned long, 16> * player_in_game_mask,
    s_player_identifier * player_identifiers)
{
    bool result = false;
    assert_tag_debug_untracked_jul_11_2011(1035, m_world);
    assert_tag_debug_untracked_jul_11_2011(1036, !m_world->is_authority());
    assert_tag_debug_untracked_jul_11_2011(1038, machine_valid_mask);
    assert_tag_debug_untracked_jul_11_2011(1039, machine_identifiers);
    assert_tag_debug_untracked_jul_11_2011(1040, player_valid_mask);
    assert_tag_debug_untracked_jul_11_2011(1041, player_in_game_mask);
    assert_tag_debug_untracked_jul_11_2011(1042, player_identifiers);
    if (force_acknowledgement || m_player_acknowledgement_pending)
    {
        *machine_valid_mask = m_machine_valid_mask;
        memcpy(machine_identifiers, m_machine_identifiers, sizeof(s_machine_identifier) * k_maximum_machines);
        *player_valid_mask = m_player_collection.player_valid_mask;
        player_in_game_mask->set_unsafe(simulation_player_collection_get_in_game_mask(&m_player_collection));
        memset(player_identifiers, 0, sizeof(s_player_identifier) * k_maximum_players);
        for (long player_index = 0; player_index < k_maximum_players; player_index++)
        {
            if (m_player_collection.player_valid_mask.test(player_index))
            {
                player_identifiers[player_index] = m_player_collection.players[player_index].identifier;
            }
        }
        m_player_acknowledgement_pending = false;
        result = true;
    }
    return result;
}

void c_simulation_watcher::log_acknowledgement_status(
    bool forced,
    c_flags<long, unsigned long, 16> machine_valid_mask,
    c_flags_no_init<long, unsigned long, 16> player_valid_mask,
    c_flags_no_init<long, unsigned long, 16> player_in_game_mask) const
{
    bool has_session = false;
    long membership_update_number = NONE;
    c_flags<long, unsigned long, 16> session_peer_mask;
    c_flags_no_init<long, unsigned long, 16> session_player_flags;
    session_player_flags.clear();
    if (m_session != NULL && m_session->established() && network_life_cycle_in_game())
    {
        c_network_session_membership const * membership = m_session->get_session_membership();
        membership_update_number = membership->update_number();
        session_player_flags.set_unsafe(membership->get_player_valid_mask());
        session_peer_mask.set_unsafe(membership->get_peer_valid_mask());
        has_session = true;
    }
    // remove .get_unsafe() on m_player_collection.player_valid_mask
    generate_event(
        _event_message,
        "networking:simulation:players: sent acknowledgement (%s: machines 0x%04X players 0x%04X/0x%04X) (watcher: players #%d/0x%04X/0x%04X(m0x%04X) machines #%d/0x%04X session #%d/p0x%04X/m0x%04X",
        forced ? "FORCED" : "PENDING",
        machine_valid_mask.get_unsafe(),
        player_valid_mask.get_unsafe(),
        player_in_game_mask.get_unsafe(),
        m_player_last_membership_update_number,
        m_player_collection.player_valid_mask,
        simulation_player_collection_get_in_game_mask(&m_player_collection),
        m_player_collection_machine_valid_mask.get_unsafe(),
        m_machine_last_local_update_number,
        m_machine_valid_mask.get_unsafe(),
        membership_update_number,
        session_player_flags.get_unsafe(),
        session_peer_mask.get_unsafe());
}

long c_simulation_watcher::get_machine_index_by_identifier(s_machine_identifier const * remote_machine_identifier) const
{
    long machine_index = NONE;
    assert_tag_debug_untracked_jul_11_2011(1129, remote_machine_identifier);
    for (long index = 0; index < k_maximum_machines; index++)
    {
        if (m_machine_valid_mask.test(index) &&
            memcmp(&m_machine_identifiers[index], remote_machine_identifier, sizeof(s_machine_identifier)) == 0)
        {
            assert_tag_debug_untracked_jul_11_2011(1136, machine_index==NONE);
            machine_index = index;
        }
    }
    return machine_index;
}

c_flags_no_init<long, unsigned long, 16> c_simulation_watcher::get_player_in_game_mask(void) const
{
    c_flags_no_init<long, unsigned long, 16> result;
    result.set_unsafe(simulation_player_collection_get_in_game_mask(&m_player_collection));
    return result;
}

c_flags<long, unsigned long, 16> c_simulation_watcher::get_machine_valid_mask(void) const
{
    return m_machine_valid_mask;
}

bool c_simulation_watcher::boot_machine(s_machine_identifier const * identifier, e_network_session_boot_reason reason) const
{
    bool booted = false;
    long peer_index = m_session->find_peer_index_by_machine_identifier(identifier);
    if (peer_index != NONE)
    {
        booted = m_session->host_boot_machine(peer_index, reason);
    }
    return booted;
}

void c_simulation_watcher::boot_machines(c_flags<long, unsigned long, 16> machine_mask, e_network_session_boot_reason reason) const
{
    for (long machine_index = 0; machine_index < k_maximum_machines; machine_index++)
    {
        if (m_machine_valid_mask.test(machine_index) && machine_mask.test(machine_index))
        {
            long peer_index = m_session->find_peer_index_by_machine_identifier(&m_machine_identifiers[machine_index]);
            if (peer_index != NONE)
            {
                m_session->host_boot_machine(peer_index, reason);
            }
        }
    }
}

bool c_simulation_watcher::in_online_networked_session(long * out_peer_count) const
{
    bool result = false;
    if (m_session != NULL && m_session->session_class() == _network_session_class_xbox_live)
    {
        c_network_session_membership const * membership = m_session->get_session_membership_unsafe();
        if (membership != NULL)
        {
            *out_peer_count = membership->get_peer_count();
            result = true;
        }
    }
    return result;
}

void c_simulation_watcher::notify_game_revert(void)
{
    m_game_reverted = true;
}

c_flags<e_network_banhammer_ban_flags, unsigned short, 16> c_simulation_watcher::get_machine_ban_flags(long machine_index) const
{
    c_flags<e_network_banhammer_ban_flags, unsigned short, 16> result;
    result.clear();
    if (m_machine_valid_mask.test(machine_index))
    {
        long peer_index = m_session->find_peer_index_by_machine_identifier(&m_machine_identifiers[machine_index]);
        if (peer_index != NONE)
        {
            c_network_session_membership const * membership = m_session->get_session_membership();
            for (long player_index = membership->get_first_player(); player_index != NONE; player_index = membership->get_next_player(player_index))
            {
                s_network_session_player const * player = membership->get_player(player_index);
                if (player->peer_index == peer_index)
                {
                    result |= player->configuration.ban_flags;
                }
            }
        }
    }
    return result;
}

long c_simulation_watcher::get_machine_RTT_latency_ms(long machine_index) const
{
    long result = NONE;
    if (m_machine_valid_mask.test(machine_index))
    {
        long peer_index = m_session->find_peer_index_by_machine_identifier(&m_machine_identifiers[machine_index]);
        if (peer_index != NONE)
        {
            long channel_index = m_session->get_peer_channel_index(peer_index);
            if (channel_index != NONE)
            {
                s_network_managed_channel_status status;
                if (m_channel_manager->get_channel_status(channel_index, &status))
                {
                    result = static_cast<long>(status.average_rtt_ms);
                }
            }
        }
    }
    return result;
}

bool c_simulation_watcher::get_player_is_in_game(long player_index, s_player_identifier const * player_identifier) const
{
    bool result = false;
    assert_tag_debug_untracked_jul_11_2011(1307, player_index>=0 && player_index<k_maximum_players);
    assert_tag_debug_untracked_jul_11_2011(1308, player_identifier);
    if (m_player_collection.player_valid_mask.test(player_index))
    {
        s_player_collection_player const * player = &m_player_collection.players[player_index];
        if (memcmp(player_identifier, &player->identifier, sizeof(s_player_identifier)) == 0 && !player->left_game)
        {
            result = true;
        }
    }
    return result;
}

bool c_simulation_watcher::get_machine_is_host(s_machine_identifier const * machine_identifier) const
{
    bool result = false;
    assert_tag_debug_untracked_jul_11_2011(1330, machine_identifier);
    if (m_session != NULL && get_machine_index_by_identifier(machine_identifier) != NONE)
    {
        c_network_session_membership const * membership = m_session->get_session_membership();
        assert_tag_debug_untracked_jul_11_2011(1341, membership);
        s_machine_identifier host_machine_identifier;
        transport_secure_address_extract_identifier(&membership->get_host_peer()->secure_address, reinterpret_cast<s_transport_unique_identifier *>(&host_machine_identifier));
        if (memcmp(machine_identifier, &host_machine_identifier, sizeof(s_machine_identifier)) == 0)
        {
            result = true;
        }
    }
    return result;
}

bool c_simulation_watcher::get_machine_connectivity(s_machine_identifier const * machine_identifier) const
{
    bool result = false;
    assert_tag_debug_untracked_jul_11_2011(1362, machine_identifier);
    if (m_channel_manager != NULL && get_machine_index_by_identifier(machine_identifier) != NONE)
    {
        long channel_index = m_channel_manager->channel_find_by_machine_identifier(
            _network_channel_manager_owner_simulation,
            reinterpret_cast<s_transport_unique_identifier const *>(machine_identifier));
        if (channel_index != NONE && m_channel_manager->channel_connected(_network_channel_manager_owner_simulation, channel_index))
        {
            result = true;
        }
    }
    return result;
}

simulation_player_update * c_simulation_watcher::player_update_allocate(long * player_update_count, long maximum_player_update_count, simulation_player_update * player_updates)
{
    assert_tag_debug_untracked_jul_11_2011(1390, player_update_count);
    assert_tag_debug_untracked_jul_11_2011(1391, *player_update_count>=0 && *player_update_count<maximum_player_update_count);
    assert_tag_debug_untracked_jul_11_2011(1392, player_updates);
    (*player_update_count)++;
    return &player_updates[*player_update_count - 1];
}

bool c_simulation_watcher::player_update_must_leave_game(
    long player_index,
    s_player_collection_player const * player,
    c_flags<long, unsigned long, 16> peer_valid_flags,
    s_machine_identifier const * network_machine_identifiers,
    c_flags_no_init<long, unsigned long, 16> network_player_valid_flags,
    s_network_session_player const * network_players)
{
    bool result = true;
    assert_tag_debug_untracked_jul_11_2011(1410, player_index>=0 && player_index<k_network_maximum_players_per_session);
    assert_tag_debug_untracked_jul_11_2011(1411, player);
    assert_tag_debug_untracked_jul_11_2011(1412, !player->left_game);
    assert_tag_debug_untracked_jul_11_2011(1413, network_machine_identifiers);
    assert_tag_debug_untracked_jul_11_2011(1414, network_players);
    if (network_player_valid_flags.test(player_index))
    {
        s_network_session_player const * network_player = &network_players[player_index];
        assert_tag_debug_untracked_jul_11_2011(1421, VALID_INDEX(network_player->peer_index, k_network_maximum_machines_per_session));
        assert_tag_debug_untracked_jul_11_2011(1422, peer_valid_flags.test(network_player->peer_index));
        if (memcmp(player, &network_player->player_identifier, sizeof(s_player_identifier)) != 0)
        {
        }
        else if (memcmp(&player->machine_identifier, &network_machine_identifiers[network_player->peer_index], sizeof(s_machine_identifier)) != 0)
        {
        }
        else if (player->controller_index != network_player->controller_index)
        {
        }
        else
        {
            result = false;
        }
    }
    return result;
}

void c_simulation_watcher::player_update_find_swap_location(
    s_player_collection const * players,
    long add_player_index,
    s_player_identifier const * add_player_identifier,
    long * swap_player_index,
    bool * remove_existing_player)
{
    long matching_player_absolute_index = NONE;
    assert_tag_debug_untracked_jul_11_2011(1457, players);
    assert_tag_debug_untracked_jul_11_2011(1458, add_player_index>=0 && add_player_index<k_network_maximum_players_per_session);
    assert_tag_debug_untracked_jul_11_2011(1459, add_player_identifier);
    assert_tag_debug_untracked_jul_11_2011(1460, swap_player_index);
    assert_tag_debug_untracked_jul_11_2011(1461, remove_existing_player);
    *remove_existing_player = players->player_valid_mask.test(add_player_index);
    *swap_player_index = NONE;
    for (long player_index = 0; player_index < k_maximum_players; player_index++)
    {
        if (players->player_valid_mask.test(player_index))
        {
            s_player_collection_player const * player = &players->players[player_index];
            if (player->left_game && memcmp(player, add_player_identifier, sizeof(s_player_identifier)) == 0)
            {
                assert_tag_debug_untracked_jul_11_2011(1484, matching_player_absolute_index==NONE);
                matching_player_absolute_index = player_index;
            }
        }
    }
    if (matching_player_absolute_index == add_player_index)
    {
        s_player_collection_player const * add_player = &players->players[add_player_index];
        assert_tag_debug_untracked_jul_11_2011(1496, players->player_valid_mask.test(add_player_index));
        assert_tag_debug_untracked_jul_11_2011(1497, add_player->left_game);
        assert_tag_debug_untracked_jul_11_2011(1498, memcmp(&add_player->identifier, add_player_identifier, sizeof(add_player->identifier))==0);
        *remove_existing_player = false;
    }
    else if (matching_player_absolute_index != NONE)
    {
        assert_tag_debug_untracked_jul_11_2011(1507, !players->player_valid_mask.test(add_player_index) || players->players[add_player_index].left_game);
        assert_tag_debug_untracked_jul_11_2011(1508, players->player_valid_mask.test(matching_player_absolute_index));
        assert_tag_debug_untracked_jul_11_2011(1509, players->players[matching_player_absolute_index].left_game);
        *swap_player_index = matching_player_absolute_index;
        *remove_existing_player = false;
    }
    else if (players->player_valid_mask.test(add_player_index) && players->players[add_player_index].left_game)
    {
        long free_player_index;
        long swap_player_left_game_time = 0x7FFFFFFF;
        for (free_player_index = 0; free_player_index < k_maximum_players; free_player_index++)
        {
            if (!players->player_valid_mask.test(free_player_index))
            {
                *swap_player_index = free_player_index;
                *remove_existing_player = false;
                break;
            }
            else
            {
                s_player_collection_player const * player = &players->players[free_player_index];
                if (player->left_game && player->left_game_time < swap_player_left_game_time)
                {
                    *swap_player_index = free_player_index;
                    swap_player_left_game_time = player->left_game_time;
                    assert_tag_debug_untracked_jul_11_2011(1547, swap_player_left_game_time>=0);
                }
            }
        }
        assert_tag_debug_untracked_jul_11_2011(1554, *swap_player_index!=NONE);
    }
}

void c_simulation_watcher::describe_status(char * buffer, long buffer_length) const
{
    if (m_world != NULL)
    {
        if (m_world->is_local())
        {
            csstrnzcpy(buffer, "Local connection", buffer_length);
        }
        else
        {
            float blocking_load_progress;
            if (main_blocking_load_in_progress(&blocking_load_progress))
            {
                csnzprintf(buffer, buffer_length, "Loading map... %3.0f%%", blocking_load_progress * 100.0f);
            }
            else
            {
                if (network_life_cycle_game_is_in_progress())
                {
                    if (m_session != NULL)
                    {
                        if (m_session->established())
                        {
                            e_simulation_world_state world_state = m_world->get_state();
                            c_network_session_membership const * membership = m_session->get_session_membership();
                            assert_tag_debug_untracked_jul_11_2011(1589, membership);
                            char host_name[256];
                            wchar_string_to_ascii_string(membership->get_host_peer()->name, host_name, sizeof(host_name), NULL);
                            long host_channel_index = m_session->get_peer_channel_index(membership->host_peer_index());
                            if (m_world->is_authority())
                            {
                                switch (world_state)
                                {
                                case 3:
                                    {
                                        long join_count, give_up_time, total, peers_total, established_count, clients_joining, join_total, join_complete, count, peers_waiting;
                                        m_world->get_join_status(&join_count, &give_up_time, &total, &peers_total, &established_count, &clients_joining, &join_total, &join_complete, &count, &peers_waiting);
                                        csnzprintf(
                                            buffer,
                                            buffer_length,
                                            "Waiting for clients to join...|n(est/wait/join/comp/total %d/%d/%d/%d/%d, give-up %4.1fsec)",
                                            established_count,
                                            clients_joining,
                                            join_total,
                                            join_complete,
                                            count,
                                            give_up_time / 1000.0f);
                                    }
                                    break;
                                case 4:
                                    csstrnzcpy(buffer, "Active gameworld authority", buffer_length);
                                    break;
                                case 5:
                                    csnzprintf(buffer, buffer_length, "Handing off authority to new host '%s'", host_name);
                                    break;
                                case 6:
                                    csstrnzcpy(buffer, "Gameworld authority leaving", buffer_length);
                                    break;
                                default:
                                    csnzprintf(buffer, buffer_length, "Gameworld authority: state %s", c_simulation_world::get_state_string(world_state));
                                    break;
                                }
                            }
                            else
                            {
                                switch (m_world->get_state())
                                {
                                case 1:
                                    csstrnzcpy(buffer, "Gameworld client connection is dead", buffer_length);
                                    break;
                                case 2:
                                    {
                                        char channel_status_buffer[256];
                                        s_network_managed_channel_status channel_status;
                                        if (host_channel_index != NONE && m_channel_manager->get_channel_status(host_channel_index, &channel_status))
                                        {
                                            csnzprintf(channel_status_buffer, sizeof(channel_status_buffer), "%s:", channel_status.state_description);
                                        }
                                        else
                                        {
                                            csstrnzcpy(channel_status_buffer, "unavailable", sizeof(channel_status_buffer));
                                        }
                                        long reason;
                                        long timeout_ms;
                                        m_world->get_disconnected_status(&reason, &timeout_ms);
                                        char session_status[1024];
                                        m_session->describe_status(session_status, sizeof(session_status));
                                        csnzprintf(
                                            buffer,
                                            buffer_length,
                                            "Gameworld client connecting to '%s'...|n(channel %s, fail in %4.1fsec)|n%s",
                                            host_name,
                                            channel_status_buffer,
                                            timeout_ms / 1000.0f,
                                            session_status);
                                    }
                                    break;
                                case 3:
                                    {
                                        long join_count, abort_time_ms, attempt_count, total, waiting, complete, elapsed_ms, timeout_ms, count, fail_time;
                                        m_world->get_join_status(&join_count, &abort_time_ms, &attempt_count, &total, &waiting, &complete, &elapsed_ms, &timeout_ms, &count, &fail_time);
                                        csnzprintf(
                                            buffer,
                                            buffer_length,
                                            "Gameworld client joining '%s'...|n(attempt %d of %d, abort %4.1fsec, fail %4.1fsec)",
                                            host_name,
                                            attempt_count,
                                            total,
                                            abort_time_ms / 1000.0f,
                                            fail_time / 1000.0f);
                                    }
                                    break;
                                case 4:
                                    csstrnzcpy(buffer, "Active gameworld client", buffer_length);
                                    break;
                                case 6:
                                    csstrnzcpy(buffer, "Gameworld client leaving", buffer_length);
                                    break;
                                default:
                                    csnzprintf(buffer, buffer_length, "Gameworld client: state %s", c_simulation_world::get_state_string(world_state));
                                    break;
                                }
                            }
                        }
                        else
                        {
                            m_session->describe_status(buffer, buffer_length);
                        }
                    }
                    else
                    {
                        csstrnzcpy(buffer, "No network session exists", buffer_length);
                    }
                }
                else
                {
                    csstrnzcpy(buffer, "Life-cycle not In-Game", buffer_length);
                }
            }
        }
    }
    else
    {
        csstrnzcpy(buffer, "No gameworld exists", buffer_length);
    }
}

e_simulation_status c_simulation_watcher::describe_status_simple(void) const
{
    e_simulation_status status = _simulation_status_0;
    if (m_world != NULL)
    {
        if (m_world->is_local())
        {
            status = _simulation_status_1;
        }
        else if (main_blocking_load_in_progress(NULL))
        {
            status = _simulation_status_2;
        }
        else if (network_life_cycle_game_is_in_progress())
        {
            if (m_world->is_authority())
            {
                switch (m_world->get_state())
                {
                case _simulation_world_state_active:
                    status = _simulation_status_4;
                    break;
                case _simulation_world_state_handoff:
                    status = _simulation_status_3;
                    break;
                case _simulation_world_state_leaving:
                    status = _simulation_status_5;
                    break;
                case _simulation_world_state_disconnected:
                    status = _simulation_status_6;
                    break;
                }
            }
            else
            {
                switch (m_world->get_state())
                {
                case _simulation_world_state_active:
                    status = _simulation_status_10;
                    break;
                case _simulation_world_state_handoff:
                    status = _simulation_status_3;
                    break;
                case _simulation_world_state_disconnected:
                    status = _simulation_status_13;
                    break;
                }
            }

            if (status == _simulation_status_0 && m_session != NULL)
            {
                switch (m_session->current_local_state())
                {
                case _network_session_state_peer_joining:
                    status = _simulation_status_11;
                    break;
                case _network_session_state_peer_join_abort:
                    status = _simulation_status_12;
                    break;
                case _network_session_state_peer_established:
                    status = _simulation_status_9;
                    break;
                case _network_session_state_peer_leaving:
                    status = _simulation_status_13;
                    break;
                case _network_session_state_host_established:
                    status = _simulation_status_4;
                    break;
                case _network_session_state_host_disband:
                    status = _simulation_status_6;
                    break;
                case _network_session_state_host_handoff:
                    status = _simulation_status_5;
                    break;
                case _network_session_state_host_reestablish:
                    status = _simulation_status_7;
                    break;
                case _network_session_state_election:
                    status = _simulation_status_8;
                    break;
                }
            }
        }
    }
    return status;
}

void c_simulation_watcher::apply_machines_to_players(void)
{
    for (long player_index = 0; player_index < k_maximum_players; player_index++)
    {
        s_player_collection_player * player = &m_player_collection.players[player_index];
        if (m_player_collection.player_valid_mask.test(player_index) && !player->left_game)
        {
            bool machine_exists = false;
            long player_machine_index = NONE;
            for (long machine_index = 0; machine_index < k_maximum_machines; machine_index++)
            {
                if (m_player_collection_machine_valid_mask.test(machine_index) &&
                    memcmp(&m_player_collection_machine_identifiers[machine_index], &player->machine_identifier, sizeof(s_machine_identifier)) == 0)
                {
                    player_machine_index = machine_index;
                    break;
                }
            }
            assert_tag_debug_untracked_jul_11_2011(2223, player_machine_index!=NONE);
            for (long machine_index = 0; machine_index < k_maximum_machines; machine_index++)
            {
                if (m_machine_valid_mask.test(machine_index) &&
                    memcmp(&m_machine_identifiers[machine_index], &player->machine_identifier, sizeof(s_machine_identifier)) == 0)
                {
                    machine_exists = true;
                    break;
                }
            }
            if (machine_exists)
            {
            }
            else
            {
                simulation_player_update player_update;
                simulation_player_update_generate_left_game(&player_update, &m_player_collection, player_index, &player->identifier);
                handle_player_leave_game(player_index);
            }
        }
    }
    m_player_collection_machine_valid_mask = m_machine_valid_mask;
    memcpy(m_player_collection_machine_identifiers, m_machine_identifiers, sizeof(m_player_collection_machine_identifiers));
    simulation_player_collection_verify(&m_player_collection);
    m_player_last_membership_update_number = NONE;
}

bool c_simulation_watcher::desire_channel_heartbeat(long channel_index) const
{
    return true;
}

e_network_channel_owner_state c_simulation_watcher::channel_get_state(long channel_index) const
{
    e_network_channel_owner_state result = _network_channel_owner_state_1;
    if (m_world != NULL)
    {
        c_simulation_view * view = m_world->get_view_by_observer(channel_index);
        if (view != NULL && !view->is_distributed())
        {
            result = _network_channel_owner_state_2;
        }
    }
    return result;
}

bool c_simulation_watcher::attempt_channel_reconnection(long channel_index, bool allow_reconnection) const
{
    return false;
}

void c_simulation_watcher::notify_channel_connection(long channel_index, unsigned long connection_identifier, bool connected)
{
    if (m_world != NULL && !connected)
    {
        c_simulation_view * view = m_world->get_view_by_observer(channel_index);
        if (view != NULL)
        {
            assert_tag_debug_untracked_jul_11_2011(2340, view->get_channel_index()==channel_index);
            assert_tag_debug_untracked_jul_11_2011(2341, view->get_connection_identifier()!=connection_identifier);
        }
    }
}

void c_simulation_watcher::notify_channel_died(long channel_index)
{
    if (m_world != NULL)
    {
        c_simulation_view * view = m_world->get_view_by_observer(channel_index);
        assert_tag_debug_untracked_jul_11_2011(2364, view==NULL);
    }
}

bool c_simulation_watcher::maintain_simulation_authority(
    c_network_session const * session,
    long local_peer_index,
    c_flags<long, unsigned long, 16> peer_valid_flags,
    s_network_session_peer const * peers)
{
    c_flags<long, unsigned long, 16> valid_view_mask;
    bool result = true;
    assert_tag_debug_untracked_jul_11_2011(2383, session);
    assert_tag_debug_untracked_jul_11_2011(2384, session->established());
    assert_tag_debug_untracked_jul_11_2011(2385, session->is_host());
    assert_tag_debug_untracked_jul_11_2011(2386, peers);
    assert_tag_debug_untracked_jul_11_2011(2388, m_world!=NULL);
    assert_tag_debug_untracked_jul_11_2011(2389, m_world->get_machine_index()==local_peer_index);
    assert_tag_debug_untracked_jul_11_2011(2391, m_session);
    assert_tag_debug_untracked_jul_11_2011(2392, m_session->established());
    valid_view_mask.clear();
    {
        s_simulation_world_view_iterator iterator;
        c_simulation_view * view;
        c_simulation_world::iterator_begin(&iterator, NONE);
        while (m_world->iterator_next(&iterator, &view))
        {
            long view_machine_index = view->get_machine_index();
            s_machine_identifier view_machine_identifier;
            view->get_machine_identifier(&view_machine_identifier);
            assert_tag_debug_untracked_jul_11_2011(2410, VALID_INDEX(view_machine_index, k_network_maximum_machines_per_session));
            assert_tag_debug_untracked_jul_11_2011(2411, peer_valid_flags.test(view_machine_index));
            assert_tag_debug_untracked_jul_11_2011(2412, view_machine_index!=m_local_machine_index);
            assert_tag_debug_untracked_jul_11_2011(2414, m_machine_valid_mask.test(view_machine_index));
            assert_tag_debug_untracked_jul_11_2011(2415, memcmp(&m_machine_identifiers[view_machine_index], &view_machine_identifier, sizeof(view_machine_identifier))==0);
            long death_reason;
            if (view->is_dead(&death_reason))
            {
                generate_event(
                    _event_message,
                    "networking:simulation:watcher:update-machines: machine #%d view %s has died (%s)",
                    view->get_machine_index(),
                    view->get_view_description(),
                    c_simulation_view::get_death_reason_string(death_reason));
                simulation_remove_view_from_world(view);
            }
            else
            {
                valid_view_mask.set(view->get_machine_index(), true);
            }
        }
    }
    if (m_world->get_state() != 1)
    {
        c_network_session_membership const * membership = m_session->get_session_membership();
        local_peer_index = membership->local_peer_index();
        assert_tag_debug_untracked_jul_11_2011(2440, membership);
        for (long peer_index = membership->get_first_peer(); peer_index != NONE; peer_index = membership->get_next_peer(peer_index))
        {
            if (peer_index != local_peer_index && membership->is_peer_established(peer_index))
            {
                assert_tag_debug_untracked_jul_11_2011(2452, k_maximum_machines==k_network_maximum_machines_per_session);
                s_machine_identifier peer_identifier;
                transport_secure_address_extract_identifier(membership->get_peer_address(peer_index), reinterpret_cast<s_transport_unique_identifier *>(&peer_identifier));
                assert_tag_debug_untracked_jul_11_2011(2454, m_machine_valid_mask.test(peer_index));
                assert_tag_debug_untracked_jul_11_2011(2455, memcmp(&peer_identifier, &m_machine_identifiers[peer_index], sizeof(peer_identifier))==0);
                long observer_channel;
                if (!valid_view_mask.test(peer_index))
                {
                    observer_channel = m_session->get_peer_channel_index(peer_index);
                    setup_view(peer_index, membership->get_peer(peer_index), observer_channel);
                }
                long peer_observer = m_session->get_peer_channel_index(peer_index);
                c_simulation_view * existing_view = m_world->get_view_by_observer(peer_observer);
                if (existing_view != NULL)
                {
                    char machine_name[16];
                    wchar_string_to_ascii_string(membership->get_peer(peer_index)->name, machine_name, sizeof(machine_name), NULL);
                    existing_view->set_machine_name(machine_name);
                }
            }
        }
    }
    else
    {
        result = false;
    }
    return result;
}

bool c_simulation_watcher::maintain_simulation_client(long host_machine_index)
{
    bool result = true;
    assert_tag_debug_untracked_jul_11_2011(2501, m_session);
    assert_tag_debug_untracked_jul_11_2011(2502, m_session->established());
    {
        c_simulation_view * authority_view = m_world->get_authority_view();
        if (authority_view != NULL)
        {
            long death_reason;
            if (authority_view->is_dead(&death_reason))
            {
                generate_event(
                    _event_message,
                    "networking:simulation:watcher:maintain-client: view of remote authority has died (%s)",
                    c_simulation_view::get_death_reason_string(death_reason));
                m_illegal_view_establishment_identifier = authority_view->get_last_valid_view_establishment_identifier();
                m_world->disconnect();
                authority_view = NULL;
            }
            else if (authority_view->get_machine_index() != host_machine_index)
            {
                authority_view->no_longer_authority();
            }
        }
        else
        {
            m_world->disconnect();
        }
        if (m_world->get_state() != _simulation_world_state_dead)
        {
            if (m_world->get_authority_view() == NULL)
            {
                c_network_session_membership const * membership = m_session->get_session_membership();
                assert_tag_debug_untracked_jul_11_2011(2556, !membership->is_host());
                long observer_channel = m_session->get_peer_channel_index(membership->host_peer_index());
                setup_view(host_machine_index, membership->get_host_peer(), observer_channel);
            }
        }
        else
        {
            result = false;
        }
    }
    return result;
}

bool c_simulation_watcher::setup_view(
    long machine_index,
    s_network_session_peer const * session_peer,
    long observer_channel_index)
{
    bool result = false;
    assert_tag_debug_untracked_jul_11_2011(2580, machine_index>=0 && machine_index<k_network_maximum_machines_per_session);
    assert_tag_debug_untracked_jul_11_2011(2581, session_peer);
    assert_tag_debug_untracked_jul_11_2011(2582, m_world!=NULL);
    assert_tag_debug_untracked_jul_11_2011(2583, !m_world->is_local());
    if (m_world->is_authority())
    {
        assert_tag_debug_untracked_jul_11_2011(2588, m_world->get_client_view_by_machine_index(machine_index)==NULL);
    }
    else
    {
        assert_tag_debug_untracked_jul_11_2011(2592, m_world->get_authority_view()==NULL);
    }
    if (m_world->attached_to_map())
    {
        if (observer_channel_index != NONE &&
            m_session->observing_channel(observer_channel_index) &&
            m_channel_manager->channel_connected(m_session->channel_manager_owner(), observer_channel_index))
        {
            c_network_channel * channel = m_channel_manager->channel_get_network_channel(m_session->channel_manager_owner(), observer_channel_index);
            if (channel->connected())
            {
                c_simulation_view * view;
                e_simulation_view_type view_type;
                switch (m_world->get_world_type())
                {
                case _simulation_world_type_synchronous_client:
                case _simulation_world_type_synchronous_playback_client:
                    view_type = _simulation_view_type_synchronous_to_remote_authority;
                    break;
                case _simulation_world_type_distributed_client:
                    view_type = _simulation_view_type_distributed_to_remote_authority;
                    break;
                case _simulation_world_type_synchronous_authority:
                case _simulation_world_type_synchronous_playback_authority:
                    view_type = _simulation_view_type_synchronous_to_remote_client;
                    break;
                case _simulation_world_type_distributed_authority:
                    view_type = _simulation_view_type_distributed_to_remote_client;
                    break;
                default:
                    halt_tag_debug_untracked_jul_11_2011(2635, "unreachable");
                    break;
                }
                {
                    char const * peer_description = NULL;
                    char remote_name[16];
                    wchar_string_to_ascii_string(session_peer->name, remote_name, sizeof(remote_name), NULL);
                    peer_description = remote_name;
                    if (sizeof(remote_name) != NUMBEROF(session_peer->name))
                    {
                        if (assert_is_debugger_present()) { __debugbreak(); } else { assert_halt(); }
                    }
                    s_machine_identifier peer_machine_identifier;
                    transport_secure_address_extract_identifier(
                        &session_peer->secure_address,
                        reinterpret_cast<s_transport_unique_identifier *>(&peer_machine_identifier));
                    simulation_add_view_to_world(view_type, &peer_machine_identifier, machine_index, peer_description);
                    if (m_world->is_authority())
                    {
                        view = m_world->get_client_view_by_machine_identifier(&peer_machine_identifier);
                    }
                    else
                    {
                        view = m_world->get_authority_view();
                    }
                    if (view != NULL)
                    {
                        assert_tag_debug_untracked_jul_11_2011(2667, view!=NULL);
                        view->attach_channel(m_channel_manager, observer_channel_index, &session_peer->secure_address);
                        view->set_illegal_view_establishment_identifier(m_illegal_view_establishment_identifier);
                        result = true;
                    }
                    else
                    {
                        generate_event(_event_error, "networking:simulation:watcher:setup: could not create view for machine #%d", machine_index);
                    }
                }
            }
            else
            {
                generate_event(
                    _event_verbose,
                    "networking:simulation:watcher:setup: unable to get connected channel to client machine [#%d] observer [#%d]",
                    machine_index,
                    observer_channel_index);
            }
        }
        else
        {
            generate_event(
                _event_verbose,
                "networking:simulation:watcher:setup: unable to get connected observer to client machine #%d observer #%d",
                machine_index,
                observer_channel_index);
        }
    }
    else
    {
        generate_event(
            _event_verbose,
            "networking:simulation:watcher:setup: world is not attached unable to get connected observer to client machine #%d observer #%d",
            machine_index,
            observer_channel_index);
    }
    return result;
}

bool c_simulation_watcher::update_machines(
    s_transport_secure_address const * session_host_address,
    long session_local_update_number,
    long session_update_number,
    long session_peer_index,
    c_flags<long, unsigned long, 16> peer_valid_flags,
    s_network_session_peer const * peers)
{
    bool result = true;
    bool updated = false;
    assert_tag_debug_untracked_jul_11_2011(1888, session_host_address);
    assert_tag_debug_untracked_jul_11_2011(1889, session_local_update_number!=NONE);
    if (m_machine_last_local_update_number != NONE && m_machine_last_local_update_number == session_local_update_number)
    {
        assert_tag_debug_untracked_jul_11_2011(1902, m_machine_last_membership_update_number==session_update_number);
        s_machine_identifier peer_identifiers[16];
        memset(peer_identifiers, 0, sizeof(peer_identifiers));
        for (long peer_index = 0; peer_index < k_maximum_machines; peer_index++)
        {
            if (peer_valid_flags.test(peer_index))
            {
                transport_secure_address_extract_identifier(
                    &peers[peer_index].secure_address,
                    reinterpret_cast<s_transport_unique_identifier *>(&peer_identifiers[peer_index]));
            }
        }
        assert_tag_debug_untracked_jul_11_2011(1917, peer_valid_flags==m_machine_valid_mask);
        assert_tag_debug_untracked_jul_11_2011(1918, session_peer_index==m_local_machine_index);
        assert_tag_debug_untracked_jul_11_2011(1919, memcmp(peer_identifiers, m_machine_identifiers, sizeof(peer_identifiers))==0);
    }
    if (m_machine_last_local_update_number != session_local_update_number)
    {
        c_flags<long, unsigned long, 16> previous_machine_valid_mask;
        c_flags<long, unsigned long, 16> session_machine_valid_mask;
        previous_machine_valid_mask = m_machine_valid_mask;
        s_machine_identifier previous_machine_identifiers[16];
        memcpy(previous_machine_identifiers, m_machine_identifiers, sizeof(previous_machine_identifiers));
        session_machine_valid_mask = peer_valid_flags;
        s_machine_identifier host_peer_identifiers[16];
        memset(host_peer_identifiers, 0, sizeof(host_peer_identifiers));
        for (long peer_index = 0; peer_index < k_maximum_machines; peer_index++)
        {
            if (peer_valid_flags.test(peer_index))
            {
                transport_secure_address_extract_identifier(
                    &peers[peer_index].secure_address,
                    reinterpret_cast<s_transport_unique_identifier *>(&host_peer_identifiers[peer_index]));
            }
        }
        if (result)
        {
            long updated_machine_index = NONE;
            assert_tag_debug_untracked_jul_11_2011(1956, m_world!=NULL);
            long current_machine_index = m_world->get_machine_index();
            s_machine_identifier world_machine_identifier;
            m_world->get_machine_identifier(&world_machine_identifier);
            assert_tag_debug_untracked_jul_11_2011(1961, current_machine_index>=0 && current_machine_index<k_maximum_machines);
            assert_tag_debug_untracked_jul_11_2011(1962, previous_machine_valid_mask.test(current_machine_index));
            assert_tag_debug_untracked_jul_11_2011(1963, memcmp(&previous_machine_identifiers[current_machine_index], &world_machine_identifier, sizeof(world_machine_identifier))==0);
            for (long peer_index = 0; peer_index < k_maximum_machines; peer_index++)
            {
                if (session_machine_valid_mask.test(peer_index) &&
                    memcmp(&host_peer_identifiers[peer_index], &world_machine_identifier, sizeof(world_machine_identifier)) == 0)
                {
                    updated_machine_index = peer_index;
                    break;
                }
            }
            if (updated_machine_index == NONE)
            {
                generate_event(_event_error, "networking:simulation:watcher:update-machines: local world machine has been removed from session");
                result = false;
            }
            else if (updated_machine_index != current_machine_index)
            {
                generate_event(_event_verbose, "networking:simulation:watcher:update-machines: local machine index #%d -> #%d", current_machine_index, updated_machine_index);
                m_world->set_machine_index(updated_machine_index);
            }
        }
        if (result)
        {
            s_simulation_world_view_iterator iterator;
            c_simulation_view * view;
            c_simulation_world::iterator_begin(&iterator, NONE);
            while (m_world->iterator_next(&iterator, &view))
            {
                long mapped_view_machine_index = NONE;
                assert_tag_debug_untracked_jul_11_2011(2007, view!=NULL);
                s_machine_identifier view_machine_identifier;
                view->get_machine_identifier(&view_machine_identifier);
                long current_machine_index = view->get_machine_index();
                assert_tag_debug_untracked_jul_11_2011(2012, current_machine_index>=0 && current_machine_index<k_maximum_machines);
                assert_tag_debug_untracked_jul_11_2011(2013, previous_machine_valid_mask.test(current_machine_index));
                assert_tag_debug_untracked_jul_11_2011(2014, memcmp(&previous_machine_identifiers[current_machine_index], &view_machine_identifier, sizeof(view_machine_identifier))==0);
                for (long peer_index = 0; peer_index < k_maximum_machines; peer_index++)
                {
                    if (session_machine_valid_mask.test(peer_index) &&
                        memcmp(&host_peer_identifiers[peer_index], &view_machine_identifier, sizeof(view_machine_identifier)) == 0)
                    {
                        mapped_view_machine_index = peer_index;
                        break;
                    }
                }
                if (mapped_view_machine_index == NONE)
                {
                    generate_event(_event_verbose, "networking:simulation:watcher:update-machines: remote view (type %d) machine removed #%d, deleting view", view->view_type(), current_machine_index);
                    simulation_remove_view_from_world(view);
                }
                else if (mapped_view_machine_index != current_machine_index)
                {
                    generate_event(_event_verbose, "networking:simulation:watcher:update-machines: remote view (type %d) machine update #%d -> #%d", view->view_type(), current_machine_index, mapped_view_machine_index);
                    view->set_machine_index(mapped_view_machine_index);
                }
            }
        }
        if (result && m_world->is_authority())
        {
            for (long player_index = 0; player_index < k_maximum_players; player_index++)
            {
                if (m_world->player_is_active(player_index))
                {
                    long player_machine_index = NONE;
                    s_machine_identifier player_machine_identifier;
                    m_world->get_player_machine(player_index, &player_machine_identifier);
                    for (long peer_index = 0; peer_index < k_maximum_machines; peer_index++)
                    {
                        if (session_machine_valid_mask.test(peer_index) &&
                            memcmp(&host_peer_identifiers[peer_index], &player_machine_identifier, sizeof(player_machine_identifier)) == 0)
                        {
                            player_machine_index = peer_index;
                            break;
                        }
                    }
                    generate_event(_event_verbose, "networking:simulation:watcher:update-machines: authority active player #%d machine index #%d", player_index, player_machine_index);
                    if (player_machine_index == NONE)
                    {
                        generate_event(_event_message, "networking:simulation:watcher:update-machines: authority active player #%d machine removed, marking for deletion", player_index);
                        m_world->mark_player_pending_deletion(player_index);
                    }
                }
            }
        }
        if (result)
        {
            generate_event(
                _event_message,
                "networking:simulation:watcher: update_machines (local membership #%d -> #%d (peers %d), machines/local 0x%04X/%d -> 0x%04X/%d)",
                m_machine_last_local_update_number,
                session_local_update_number,
                peer_valid_flags,
                m_machine_valid_mask,
                m_local_machine_index,
                session_machine_valid_mask,
                m_world->get_machine_index());
            m_machine_last_local_update_number = session_local_update_number;
            m_machine_last_membership_update_number = session_update_number;
            if (m_machine_valid_mask != session_machine_valid_mask ||
                m_local_machine_index != m_world->get_machine_index() ||
                memcmp(m_machine_identifiers, host_peer_identifiers, sizeof(m_machine_identifiers)) != 0)
            {
                m_machine_valid_mask = session_machine_valid_mask;
                m_local_machine_index = m_world->get_machine_index();
                memcpy(m_machine_identifiers, host_peer_identifiers, sizeof(m_machine_identifiers));
                m_machine_update_valid = true;
                m_player_acknowledgement_pending = true;
                updated = true;
            }
        }
    }
    if (result)
    {
        s_machine_identifier world_machine_identifier;
        {
            long world_machine_index = m_world->get_machine_index();
            m_world->get_machine_identifier(&world_machine_identifier);
            assert_tag_debug_untracked_jul_11_2011(2141, world_machine_index>=0 && world_machine_index<k_network_maximum_machines_per_session);
            assert_tag_debug_untracked_jul_11_2011(2142, m_machine_valid_mask.test(world_machine_index));
            assert_tag_debug_untracked_jul_11_2011(2143, world_machine_index==m_local_machine_index);
            assert_tag_debug_untracked_jul_11_2011(2144, memcmp(&m_machine_identifiers[world_machine_index], &world_machine_identifier, sizeof(world_machine_identifier))==0);
            s_simulation_world_view_iterator iterator;
            c_simulation_view * view;
            c_simulation_world::iterator_begin(&iterator, NONE);
            while (m_world->iterator_next(&iterator, &view))
            {
                assert_tag_debug_untracked_jul_11_2011(2153, view!=NULL);
                long view_machine_index = view->get_machine_index();
                s_machine_identifier view_machine_identifier;
                view->get_machine_identifier(&view_machine_identifier);
                assert_tag_debug_untracked_jul_11_2011(2158, view_machine_index>=0 && view_machine_index<k_network_maximum_machines_per_session);
                assert_tag_debug_untracked_jul_11_2011(2159, m_machine_valid_mask.test(view_machine_index));
                assert_tag_debug_untracked_jul_11_2011(2160, memcmp(&m_machine_identifiers[view_machine_index], &view_machine_identifier, sizeof(view_machine_identifier))==0);
                assert_tag_debug_untracked_jul_11_2011(2163, view_machine_index!=world_machine_index);
                assert_tag_debug_untracked_jul_11_2011(2164, memcmp(&world_machine_identifier, &view_machine_identifier, sizeof(view_machine_identifier))!=0);
            }
            for (long test_peer_index = 0; test_peer_index < k_maximum_machines; test_peer_index++)
            {
                if (peer_valid_flags.test(test_peer_index))
                {
                    s_machine_identifier peer_identifier;
                    transport_secure_address_extract_identifier(
                        &peers[test_peer_index].secure_address,
                        reinterpret_cast<s_transport_unique_identifier *>(&peer_identifier));
                    assert_tag_debug_untracked_jul_11_2011(2179, m_machine_valid_mask.test(test_peer_index));
                    assert_tag_debug_untracked_jul_11_2011(2180, memcmp(&m_machine_identifiers[test_peer_index], &peer_identifier, sizeof(peer_identifier))==0);
                }
            }
        }
    }
    return result;
}
