#pragma once
#ifndef __SIMULATION_H__
#define __SIMULATION_H__

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

class c_simulation_world;
class c_simulation_type_collection;

/* ---------- prototypes */

extern c_simulation_world * simulation_get_world(void);
extern c_simulation_type_collection * simulation_get_type_collection(void);
extern bool game_is_distributed(void);

/* ---------- globals */

/* ---------- public code */

#endif // __SIMULATION_H__
