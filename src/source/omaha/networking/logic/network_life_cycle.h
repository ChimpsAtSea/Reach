#pragma once
#ifndef __NETWORK_LIFE_CYCLE_H__
#define __NETWORK_LIFE_CYCLE_H__

/* ---------- headers */

/* ---------- constants */

enum e_life_cycle_state
{
    _life_cycle_state_none = 0,
    _life_cycle_state_in_game = 5,
    k_life_cycle_state_count
};

/* ---------- definitions */

class c_network_session;
class c_network_channel_manager;

/* ---------- prototypes */

extern bool network_initialized(void);
extern bool network_life_cycle_game_is_in_progress(void);
extern bool network_life_cycle_in_game(void);
extern bool network_life_cycle_in_group_session(c_network_session ** out_session);
extern bool network_life_cycle_in_squad_session(c_network_session ** out_session);
extern bool network_life_cycle_get_channel_manager(c_network_channel_manager ** out_channel_manager);
extern e_life_cycle_state network_life_cycle_get_state(void);

/* ---------- globals */

/* ---------- public code */

#endif // __NETWORK_LIFE_CYCLE_H__
