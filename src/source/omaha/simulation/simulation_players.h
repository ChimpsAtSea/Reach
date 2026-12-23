#ifndef __SIMULATION_PLAYERS_H__
#define __SIMULATION_PLAYERS_H__
#pragma once

/* ---------- headers */

#include "omaha\game\player_configuration.h"
#include "omaha\game\player_control.h"
#include "omaha\game\players.h"
#include "omaha\input\controllers.h"
#include "omaha\memory\static_arrays.h"

/* ---------- constants */

enum e_simulation_player_type
{
    _simulation_player_type_0 = 0,
    _simulation_player_type_1 = 1,
    _simulation_player_type_2 = 2,
    _simulation_player_type_3 = 3,
    _simulation_player_type_4 = 4,
    _simulation_player_type_5 = 5,
    k_simulation_player_type_count = 6
};

/* ---------- definitions */

class c_simulation_world;
struct simulation_player_update;

class c_simulation_player
{
public:
    bool exists(void) const;
    bool is_local(void) const;
    long get_control_index(void) const;

    void initialize(
        c_simulation_world * world,
        long absolute_player_index,
        long player_datum_index,
        long player_type,
        s_player_identifier const * player_identifier,
        s_machine_identifier const * player_machine_identifier);
    void set_active(bool active);
    void set_pending_deletion(bool pending_deletion);
    void destroy(void);
    void handle_local_input(s_player_action const * action);
    void update_motion_and_prediction(void);
    void handle_remote_synchronous_input(s_player_action const * action, unsigned long input_time);
    bool generate_action(s_player_action * action);
    bool generate_prediction(s_player_prediction * prediction);
    bool build_motion_data(s_player_action const * action, bool forced, s_player_motion * motion) const;

private:
    long m_absolute_player_index;
    long m_player_datum_index;
    e_simulation_player_type m_player_type;
    s_player_identifier m_player_identifier;
    s_machine_identifier m_machine_identifier;
    unsigned char m_pad_1A[2];
    c_simulation_world * m_world;
    bool m_pending_deletion;
    bool m_active;
    unsigned char m_pad_22[6];
    s_player_action m_action;
    long m_action_timestamp;
    long m_action_reuse_count;
};

struct s_player_collection_player
{
    s_player_identifier identifier;
    bool left_game;
    unsigned char m_pad_09[3];
    long left_game_time;
    s_machine_identifier machine_identifier;
    unsigned char m_pad_16[2];
    e_input_user_index input_user_index;
    e_controller_index controller_index;
    s_player_configuration configuration;
};

struct s_player_collection
{
    c_flags_no_init<long, unsigned long, 16> player_valid_mask;
    unsigned char m_pad_04[4];
    s_player_collection_player players[16];
};

/* ---------- prototypes */

extern void simulation_player_collection_clear(s_player_collection * collection);
extern void simulation_player_collection_build(s_player_collection * collection);
extern void simulation_player_collection_verify(s_player_collection const * collection);
extern unsigned long simulation_player_collection_get_in_game_mask(s_player_collection const * collection);
extern void simulation_player_collection_apply_update(s_player_collection * collection, simulation_player_update const * player_update);
extern void simulation_player_update_generate_left_game(
    simulation_player_update * player_update,
    s_player_collection * players,
    long player_index,
    s_player_identifier const * player_identifier);
extern void simulation_player_update_generate_swap(
    simulation_player_update * player_update,
    s_player_collection * players,
    long player_index,
    long swap_player_index);
extern void simulation_player_update_generate_remove(
    simulation_player_update * player_update,
    s_player_collection * players,
    long player_index);
extern void simulation_player_update_generate_add(
    simulation_player_update * player_update,
    s_player_collection * players,
    long player_index,
    s_player_identifier const * player_identifier,
    s_machine_identifier const * machine_identifier,
    e_input_user_index machine_input_user_index,
    e_controller_index machine_controller_index,
    s_player_configuration const * player_data,
    bool joined_in_progress);
extern void simulation_player_update_generate_configuration(
    simulation_player_update * player_update,
    s_player_collection * players,
    long player_index,
    s_player_identifier const * player_identifier,
    s_player_configuration const * player_data);
extern bool simulation_players_apply_update(simulation_player_update const * player_update);
extern bool simulation_player_update_apply_left_game(simulation_player_update const * player_update);
extern bool simulation_player_update_apply_swap(simulation_player_update const * player_update);
extern bool simulation_player_update_apply_remove(simulation_player_update const * player_update);
extern bool simulation_player_update_apply_added(simulation_player_update const * player_update);
extern bool simulation_player_update_apply_configuration(simulation_player_update const * player_update);

/* ---------- globals */

/* ---------- public code */

#endif // __SIMULATION_PLAYERS_H__
