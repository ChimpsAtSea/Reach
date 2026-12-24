#ifndef __SIMULATION_WORLD_H__
#define __SIMULATION_WORLD_H__
#pragma once

/* ---------- headers */

#include "omaha\simulation\simulation_queue.h"
#include "omaha\simulation\simulation_view.h"

#pragma push_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\simulation\\simulation_world.h"

/* ---------- constants */

enum e_simulation_world_type
{
    _simulation_world_type_none = 0,
    _simulation_world_type_local = 1,
    _simulation_world_type_local_playback = 2,
    _simulation_world_type_synchronous_client = 3,
    _simulation_world_type_synchronous_authority = 4,
    _simulation_world_type_synchronous_playback_client = 5,
    _simulation_world_type_synchronous_playback_authority = 6,
    _simulation_world_type_distributed_client = 7,
    _simulation_world_type_distributed_authority = 8,
    k_simulation_world_type_count = 9
};

enum e_simulation_world_state
{
    _simulation_world_state_none = 0,
    _simulation_world_state_dead = 1,
    _simulation_world_state_joining = 2,
    _simulation_world_state_active = 3,
    _simulation_world_state_handoff = 4,
    _simulation_world_state_leaving = 5,
    _simulation_world_state_disconnected = 6,
    k_simulation_world_state_count = 7
};

/* ---------- definitions */

struct s_game_results_game_engine_snapshot;
struct s_game_statborg_game_results_snapshot;
struct s_machine_identifier;
struct s_player_identifier;
struct s_network_message_update_queue_element;

struct s_simulation_world_view_iterator
{
    unsigned long flags;
    long view_index;
};

class c_simulation_world
{
public:
    bool exists(void) const;
    bool runs_simulation(void) const;
    bool is_local(void) const;
    bool is_authority(void) const;
    bool is_synchronous(void) const;
    bool is_playback(void) const;
    bool attached_to_map(void) const;
    e_simulation_world_state get_state(void) const;
    e_simulation_world_type get_world_type(void) const;
    long get_machine_index(void) const;
    void get_machine_identifier(s_machine_identifier * out_identifier) const;
    void set_machine_index(long machine_index);
    void set_machine_identifier(s_machine_identifier const * identifier);
    bool player_is_in_game(long player_index, s_player_identifier const * player_identifier) const;
    bool player_exists(long player_index, s_player_identifier * out_identifier) const;
    bool player_is_active(long player_index) const;
    void mark_player_pending_deletion(long player_index);
    void deactivate_all_players(void);
    void get_player_machine(long player_index, s_machine_identifier * out_identifier) const;
    c_simulation_view * get_authority_view(void) const;
    c_simulation_view * get_client_view_by_machine_identifier(s_machine_identifier const * machine_identifier);
    c_simulation_view * get_client_view_by_machine_index(long machine_index);
    c_simulation_view * get_view_by_observer(long observer_index);
    static void iterator_begin(s_simulation_world_view_iterator * iterator, unsigned long flags);
    bool iterator_next(s_simulation_world_view_iterator * iterator, c_simulation_view ** out_view) const;
    bool claim_authority(void);
    bool relinquish_authority(void);
    void change_state_handoff(void);
    void change_state_leaving(void);
    void disconnect(void);
    bool simulation_queues_empty(void) const;
    void get_join_status(long * a1, long * a2, long * a3, long * a4, long * a5, long * a6, long * a7, long * a8, long * a9, long * a10) const;
    void get_disconnected_status(long * out_reason, long * out_time_ms) const;
    static char const * get_state_string(long state);
    void simulation_queue_allocate(e_simulation_queue_element_type type, long data_size, c_simulation_queue_element ** out_element);
    void simulation_queue_enqueue(c_simulation_queue_element * element);
    void simulation_queue_free(c_simulation_queue_element * element);
    void simulation_queue_dispatch_queue_element_message(e_simulation_queue_element_type type, unsigned char const * data, long size);
    void simulation_queue_handle_queue_element_message(s_network_message_update_queue_element const * element, unsigned char * data, long size);
    void claim_authority_gameworld(s_game_results_game_engine_snapshot * game_engine_snapshot, s_game_statborg_game_results_snapshot const * statborg_snapshot, bool game_won);

    bool is_dead(void) const
    {
        assert_tag_debug_untracked_jul_11_2011(762, exists());
        return m_state == _simulation_world_state_dead;
    }

    bool can_generate_updates(void) const
    {
        bool result = true;
        if (is_synchronous() && is_authority())
        {
            if (m_state != _simulation_world_state_handoff)
            {
                result = false;
            }
            if (result)
            {
                s_simulation_world_view_iterator iterator;
                c_simulation_view * view;
                iterator_begin(&iterator, 4);
                while (iterator_next(&iterator, &view))
                {
                    if (view->observer_channel_backlogged(static_cast<e_network_message_type>(39), false))
                    {
                        view->observer_channel_set_waiting_on_backlog(static_cast<e_network_message_type>(39), false);
                        result = false;
                        break;
                    }
                }
            }
        }
        return result;
    }

private:
    unsigned char m_pad_00[0x18];
    e_simulation_world_state m_state;
};

/* ---------- prototypes */

extern c_simulation_world * simulation_get_world_if_exists(void);

extern void simulation_add_view_to_world(e_simulation_view_type view_type, s_machine_identifier const * machine_identifier, long machine_index, char const * machine_name);
extern void simulation_remove_view_from_world(c_simulation_view * view);

/* ---------- globals */

/* ---------- public code */

#pragma pop_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")

#endif // __SIMULATION_WORLD_H__
