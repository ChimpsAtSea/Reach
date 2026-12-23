#pragma once
#ifndef __SIMULATION_QUEUE_ENTITIES_H__
#define __SIMULATION_QUEUE_ENTITIES_H__

/* ---------- headers */

#include "omaha\memory\static_arrays.h"
#include "omaha\simulation\game_interface\simulation_game_entities.h"
#include "omaha\simulation\simulation_entity_encoding.h"

/* ---------- constants */

enum
{
    k_simulation_entity_creation_size = 4224,
    k_simulation_entity_update_size = 4096,
    k_simulation_entity_type_bits = 5,
};

/* ---------- definitions */

class c_bitstream;
class c_simulation_queue_element;
struct s_simulation_entity;

typedef c_enum_no_init<e_simulation_entity_type, char, -1, k_simulation_entity_type_count, s_default_enum_string_resolver> c_simulation_entity_type_enum_no_init;
typedef c_enum<e_simulation_entity_type, char, -1, k_simulation_entity_type_count, s_default_enum_string_resolver> c_simulation_entity_type_enum;

struct s_simulation_queue_entity_data
{
    long entity_index;
    e_simulation_entity_type entity_type;
    long creation_data_size;
    void * creation_data;
    long state_data_size;
    void * state_data;
};

struct s_simulation_queue_decoded_creation_data
{
    s_simulation_queue_decoded_creation_data(void);

    c_simulation_entity_type_enum entity_type;
    long simulation_object_glue_index;
    t_simulation_entity_update_mask initial_update_mask;
    unsigned char creation_data[k_simulation_entity_creation_size];
    long creation_data_size;
    unsigned char state_data[k_simulation_entity_update_size];
    long state_data_size;
};

struct s_simulation_queue_decoded_update_data
{
    s_simulation_queue_decoded_update_data(void);

    c_simulation_entity_type_enum entity_type;
    bool out_of_order;
    long simulation_object_glue_index;
    t_simulation_entity_update_mask update_mask;
    unsigned char update_data[k_simulation_entity_update_size];
    long update_data_size;
};

/* ---------- prototypes */

extern bool simulation_queue_entity_creation_allocate(s_simulation_queue_entity_data * entity_data, t_simulation_entity_update_mask initial_update_mask, c_simulation_queue_element ** out_element, long * out_simulation_object_glue_index);
extern void simulation_queue_entity_creation_insert(c_simulation_queue_element * simulation_queue_element);
extern void simulation_queue_entity_creation_apply(c_simulation_queue_element const * element);

extern bool simulation_queue_entity_update_allocate(s_simulation_queue_entity_data * entity_data, long simulation_object_glue_index, t_simulation_entity_update_mask update_mask, bool out_of_order, c_simulation_queue_element ** out_element);
extern void simulation_queue_entity_update_insert(c_simulation_queue_element * simulation_queue_element);
extern void simulation_queue_entity_update_apply(c_simulation_queue_element const * element);

extern void simulation_queue_entity_deletion_insert(s_simulation_entity const * entity, bool force_cleanup);
extern void simulation_queue_entity_deletion_apply(c_simulation_queue_element const * element);

extern void simulation_queue_entity_promotion_insert(s_simulation_entity const * entity);
extern void simulation_queue_entity_promotion_apply(c_simulation_queue_element const * element);

extern void simulation_queue_entity_encode_header(c_bitstream * bitstream, e_simulation_entity_type entity_type, long simulation_object_glue_index);
extern bool simulation_queue_entity_decode_header(c_bitstream * bitstream, c_simulation_entity_type_enum * entity_type, long * simulation_object_glue_index);

extern bool encode_simulation_queue_creation_to_buffer(unsigned char * encoded_buffer, long encoded_buffer_size, long simulation_object_glue_index, s_simulation_queue_entity_data const * entity_data, t_simulation_entity_update_mask initial_update_mask, long * out_encoded_size);
extern bool decode_simulation_queue_creation_from_buffer(unsigned char * encoded_buffer, long encoded_size, s_simulation_queue_decoded_creation_data * decoded_creation_data);

extern bool encode_simulation_queue_update_to_buffer(unsigned char * encoded_buffer, long encoded_buffer_size, s_simulation_queue_entity_data const * entity_data, long simulation_object_glue_index, t_simulation_entity_update_mask update_mask, bool out_of_order, long * out_encoded_size);
extern bool decode_simulation_queue_update_from_buffer(unsigned char * encoded_buffer, long encoded_size, s_simulation_queue_decoded_update_data * decoded_update_data);

/* ---------- globals */

/* ---------- public code */

#endif // __SIMULATION_QUEUE_ENTITIES_H__
