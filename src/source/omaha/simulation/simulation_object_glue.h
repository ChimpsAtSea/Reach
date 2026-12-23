#ifndef __SIMULATION_OBJECT_GLUE_H__
#define __SIMULATION_OBJECT_GLUE_H__
#pragma once

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

class c_bitstream;

/* ---------- prototypes */

extern long simulation_object_glue_create(void);
extern long simulation_object_glue_create_at_index(long simulation_object_glue_index);
extern void simulation_object_glue_delete(long simulation_object_glue_index);
extern long simulation_object_glue_get_object_index(long simulation_object_glue_index);
extern void simulation_object_glue_index_decode(c_bitstream * bitstream, long * simulation_object_glue_index);
extern void simulation_object_glue_index_encode(c_bitstream * bitstream, long simulation_object_glue_index);
extern bool simulation_object_glue_index_valid(long simulation_object_glue_index);

/* ---------- globals */

/* ---------- public code */

#endif // __SIMULATION_OBJECT_GLUE_H__
