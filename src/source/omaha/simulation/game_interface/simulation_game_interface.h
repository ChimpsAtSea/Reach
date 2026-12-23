#pragma once
#ifndef __SIMULATION_GAME_INTERFACE_H__
#define __SIMULATION_GAME_INTERFACE_H__

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

struct s_player_action;
struct s_player_motion;
struct s_player_prediction;

/* ---------- prototypes */

extern void simulation_game_build_motion_data_from_action(s_player_action const * action, long unit_index, s_player_motion * motion);
extern void simulation_game_reconstruct_simulated_action(s_player_motion const * motion, s_player_action * action);
extern bool simulation_game_build_player_prediction(long player_index, s_player_action const * action, s_player_prediction * prediction);

/* ---------- globals */

/* ---------- public code */

#endif // __SIMULATION_GAME_INTERFACE_H__
