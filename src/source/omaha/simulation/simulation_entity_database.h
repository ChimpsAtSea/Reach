#pragma once
#ifndef __SIMULATION_ENTITY_DATABASE_H__
#define __SIMULATION_ENTITY_DATABASE_H__

/* ---------- headers */

#include "omaha\simulation\game_interface\simulation_game_entities.h"

/* ---------- constants */

/* ---------- definitions */

struct s_simulation_entity
{
    long entity_index;
    e_simulation_entity_type entity_type;
    long m_unknown_08;
    long simulation_object_glue_index;
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __SIMULATION_ENTITY_DATABASE_H__
