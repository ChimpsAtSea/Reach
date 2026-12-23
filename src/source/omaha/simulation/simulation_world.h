#ifndef __SIMULATION_WORLD_H__
#define __SIMULATION_WORLD_H__
#pragma once

/* ---------- headers */

#include "omaha\simulation\simulation_queue.h"

/* ---------- constants */

/* ---------- definitions */

class c_simulation_world
{
public:
    void simulation_queue_allocate(e_simulation_queue_element_type type, long data_size, c_simulation_queue_element ** out_element);
    void simulation_queue_enqueue(c_simulation_queue_element * element);
    void simulation_queue_free(c_simulation_queue_element * element);
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __SIMULATION_WORLD_H__
