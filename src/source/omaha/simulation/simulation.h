#pragma once
#ifndef __SIMULATION_H__
#define __SIMULATION_H__

/* ---------- headers */

#include "omaha\memory\static_arrays.h"

/* ---------- constants */

/* ---------- definitions */

class c_simulation_world;
class c_simulation_type_collection;

/* ---------- prototypes */

extern c_simulation_world * simulation_get_world(void);
extern c_simulation_type_collection * simulation_get_type_collection(void);
extern bool game_is_distributed(void);
extern void simulation_notify_going_active(void);
extern void simulation_notify_reset_initiate(void);
extern void simulation_notify_reset_complete(void);
extern bool simulation_performed_main_save_and_exit_campaign_immediately_this_map(void);
extern void simulation_set_performed_main_save_and_exit_campaign_immediately_this_map(bool value);
extern void simulation_action_game_engine_player_update(short player_index, c_flags<long, unsigned __int64, 64> update_flags);

/* ---------- globals */

/* ---------- public code */


extern void simulation_notify_synchronous_actions_message_send_delay(long delay_msec);

#endif // __SIMULATION_H__
