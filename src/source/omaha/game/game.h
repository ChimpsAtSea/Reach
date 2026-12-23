#pragma once
#ifndef __GAME_H__
#define __GAME_H__

/* ---------- headers */

/* ---------- constants */

enum e_game_simulation_type
{
    _game_simulation_none = 0,
    _game_simulation_local = 1,
    _game_simulation_synchronous_client = 2,
    _game_simulation_synchronous_server = 3,
    _game_simulation_distributed_client = 4,
    _game_simulation_distributed_server = 5,
    k_game_simulation_count = 6
};

/* ---------- definitions */

/* ---------- prototypes */

extern void game_finish(void);
extern void game_simulation_set(e_game_simulation_type simulation_type);
extern bool game_is_campaign_or_survival(void);
extern bool game_is_multiplayer(void);

/* ---------- globals */

/* ---------- public code */

#endif // __GAME_H__
