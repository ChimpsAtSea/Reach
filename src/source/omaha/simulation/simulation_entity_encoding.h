#pragma once
#ifndef __SIMULATION_ENTITY_ENCODING_H__
#define __SIMULATION_ENTITY_ENCODING_H__

/* ---------- headers */

#include "omaha\memory\static_arrays.h"
#include "omaha\simulation\game_interface\simulation_game_entities.h"

/* ---------- constants */

/* ---------- definitions */

class c_bitstream;

typedef c_flags_no_init<long, unsigned __int64, 64, s_default_enum_string_resolver> t_simulation_entity_update_mask_no_init;
typedef c_flags<long, unsigned __int64, 64, s_default_enum_string_resolver> t_simulation_entity_update_mask;

struct s_entity_update_encode_data
{
    s_entity_update_encode_data(void);
    void set_entity_index(long index);

    bool is_creation;
    t_simulation_entity_update_mask update_mask;
    t_simulation_entity_update_mask * out_update_mask;
    long state_data_size;
    void const * state_data;
    void * m_unknown_1C;
    e_simulation_entity_type entity_type;
    c_bitstream * bitstream;
    long m_unknown_28;
    bool m_unknown_2C;
    long entity_index;
    long m_unknown_34;
};

struct s_entity_update_decode_data
{
    s_entity_update_decode_data(void);

    bool is_creation;
    t_simulation_entity_update_mask * update_mask;
    long state_data_size;
    void * state_data;
    c_bitstream * bitstream;
    bool m_unknown_14;
    e_simulation_entity_type entity_type;
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __SIMULATION_ENTITY_ENCODING_H__
