#pragma once
#ifndef __SIMULATION_TYPE_COLLECTION_H__
#define __SIMULATION_TYPE_COLLECTION_H__

/* ---------- headers */

#include "omaha\simulation\game_interface\simulation_game_entities.h"
#include "omaha\simulation\simulation_entity_encoding.h"

/* ---------- constants */

/* ---------- definitions */

class c_bitstream;
struct s_simulation_entity;
struct s_simulation_view_telemetry_data;
struct s_entity_evaluate_update_inputs;
struct s_entity_evaluate_update_outputs;

class c_simulation_entity_definition
{
public:
    virtual e_simulation_entity_type entity_type(void) = 0;
    virtual char const * entity_type_name(void) = 0;
    virtual long state_data_size(void) = 0;
    virtual long creation_data_size(void) = 0;
    virtual long update_flag_count(void) = 0;
    virtual t_simulation_entity_update_mask initial_update_mask(void) = 0;
    virtual bool entity_replication_required_for_view_activation(s_simulation_entity const * entity) = 0;
    virtual bool entity_type_is_gameworld_object(void) = 0;
    virtual bool gameworld_attachment_valid(long object_index) = 0;
    virtual bool entity_can_be_created(s_simulation_entity const * entity, s_simulation_view_telemetry_data const * telemetry_data) = 0;
    virtual void write_creation_description_to_string(s_simulation_entity const * entity, s_simulation_view_telemetry_data const * telemetry_data, long buffer_size, char * buffer) = 0;
    virtual void evaluate_update_cost(s_simulation_entity const * entity, s_entity_evaluate_update_inputs const * inputs, s_entity_evaluate_update_outputs * outputs);
    virtual void write_update_description_to_string(s_simulation_entity const * entity, s_entity_evaluate_update_inputs const * inputs, long buffer_size, char * buffer) = 0;
    virtual void entity_creation_encode(long creation_data_size, void const * creation_data, s_simulation_view_telemetry_data const * telemetry_data, c_bitstream * bitstream, bool unknown_bool) = 0;
    virtual bool entity_creation_decode(long creation_data_size, void * creation_data, c_bitstream * bitstream, bool unknown_bool) = 0;
    virtual bool entity_update_encode(s_entity_update_encode_data * encode_data) = 0;
    virtual bool entity_update_decode(s_entity_update_decode_data * decode_data) = 0;
    virtual bool entity_state_lossy_compare(void * state_a, void * state_b, long size) = 0;
    virtual bool entity_creation_lossy_compare(void * creation_a, void * creation_b, long size) = 0;
    virtual void build_creation_data(long simulation_object_glue_index, long creation_data_size, void * creation_data) = 0;
    virtual bool build_baseline_state_data(long creation_data_size, void const * creation_data, long state_data_size, void * state_data) = 0;
    virtual bool build_updated_state_data(s_simulation_entity const * entity, t_simulation_entity_update_mask * update_mask, long state_data_size, void * state_data) = 0;
    virtual void rotate_entity_indices(s_simulation_entity const * entity) = 0;
    virtual void filter_update_flags(t_simulation_entity_update_mask * update_mask, bool unknown_bool);
    virtual void prepare_creation_data_for_gameworld(long creation_data_size, void * creation_data) = 0;
    virtual void prepare_state_data_for_gameworld(t_simulation_entity_update_mask update_mask, long state_data_size, void * state_data) = 0;
    virtual bool create_game_entity(long simulation_object_glue_index, long creation_data_size, void const * creation_data, t_simulation_entity_update_mask initial_update_mask, long state_data_size, void const * state_data) = 0;
    virtual bool update_game_entity(long simulation_object_glue_index, t_simulation_entity_update_mask update_mask, long state_data_size, void const * state_data) = 0;
    virtual bool update_game_entity_with_out_of_order_data(long simulation_object_glue_index, t_simulation_entity_update_mask update_mask, long state_data_size, void const * state_data);
    virtual bool delete_game_entity(long simulation_object_glue_index) = 0;
    virtual bool promote_game_entity_to_authority(long simulation_object_glue_index) = 0;
};

class c_simulation_type_collection
{
public:
    c_simulation_entity_definition * get_entity_definition(e_simulation_entity_type entity_type) const;
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __SIMULATION_TYPE_COLLECTION_H__
