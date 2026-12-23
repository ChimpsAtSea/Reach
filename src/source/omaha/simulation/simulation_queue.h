#pragma once
#ifndef __SIMULATION_QUEUE_H__
#define __SIMULATION_QUEUE_H__

/* ---------- headers */

#include "foundation\baselib\datatypes\static_array.h"
#include "omaha\memory\static_arrays.h"

/* ---------- constants */

enum
{
    k_simulation_queue_element_size_bits = 13,
    k_simulation_queue_element_data_size_max = 8192,
    k_simulation_queue_count_max = 4096,
    k_simulation_queue_size_max = 131072
};

enum e_simulation_queue_element_type
{
    _simulation_queue_element_type_none = 0,
    _simulation_queue_element_type_1 = 1,
    _simulation_queue_element_type_entity_creation = 2,
    _simulation_queue_element_type_entity_update = 3,
    _simulation_queue_element_type_entity_deletion = 4,
    _simulation_queue_element_type_entity_promotion = 5,
    _simulation_queue_element_type_6 = 6,
    _simulation_queue_element_type_game_global_event = 6,
    _simulation_queue_element_type_7 = 7,
    _simulation_queue_element_type_game_global_bookkeeping_event = 7,
    _simulation_queue_element_type_8 = 8,
    _simulation_queue_element_type_player_event = 8,
    _simulation_queue_element_type_9 = 9,
    _simulation_queue_element_type_player_update = 9,
    _simulation_queue_element_type_10 = 10,
    _simulation_queue_element_type_object_glue_delete = 10,
    _simulation_queue_element_type_11 = 11,
    _simulation_queue_element_type_sandbox_event = 11,
    _simulation_queue_element_type_script = 12,
    _simulation_queue_element_type_coop_spawn_request = 13,
    _simulation_queue_element_type_player_loadout_request = 14,
    _simulation_queue_element_type_15 = 15,
    _simulation_queue_element_type_synchronous_migration = 15,
    k_simulation_queue_element_type_count = 16
};

enum e_simulation_queue_element_flags
{
    _simulation_queue_element_applied_bit = 0,
    k_simulation_queue_element_flag_count = 1
};

/* ---------- definitions */

class c_bitstream;

typedef c_flags_no_init<e_simulation_queue_element_type, unsigned short, k_simulation_queue_element_type_count> t_simulation_queue_element_mask_no_init;
typedef c_flags<e_simulation_queue_element_type, unsigned short, k_simulation_queue_element_type_count> t_simulation_queue_element_mask;

static t_simulation_queue_element_mask const k_simulation_queue_bookkeeping_element_mask =
    t_simulation_queue_element_mask_no_init::make_flag(_simulation_queue_element_type_8) |
    t_simulation_queue_element_mask_no_init::make_flag(_simulation_queue_element_type_9) |
    t_simulation_queue_element_mask_no_init::make_flag(_simulation_queue_element_type_10) |
    t_simulation_queue_element_mask_no_init::make_flag(_simulation_queue_element_type_7) |
    t_simulation_queue_element_mask_no_init::make_flag(_simulation_queue_element_type_15);

class c_simulation_queue_element
{
public:
    c_simulation_queue_element(void);

    long get_size_in_bytes(void) const;
    bool compare(c_simulation_queue_element const * element) const;
    void encode(c_bitstream * bitstream) const;
    void decode_type_and_size(c_bitstream * bitstream);
    void decode_data(c_bitstream * bitstream);
    void flag_as_applied(void) const;

    c_enum<e_simulation_queue_element_type, char, 0, k_simulation_queue_element_type_count, s_default_enum_string_resolver> m_type;
    unsigned char m_user_sort_key0;
    unsigned char m_user_sort_key1;
    mutable c_flags<e_simulation_queue_element_flags, unsigned char, k_simulation_queue_element_flag_count, s_default_enum_string_resolver> m_flags;
    unsigned short m_insertion_order;
    short m_data_size;
    void * m_data;
    c_simulation_queue_element * m_next;
};

struct c_sorted_simulation_queue_element
{
    c_simulation_queue_element const * m_element;

    static bool compare(c_sorted_simulation_queue_element * __restrict lhs, c_sorted_simulation_queue_element * __restrict rhs);
    static void swap(c_sorted_simulation_queue_element * __restrict lhs, c_sorted_simulation_queue_element * __restrict rhs, void * userdata);
};

class c_simulation_queue
{
    friend class c_simulation_queue_array;
public:
    void initialize(long maximum_encoded_size_bytes);
    void transfer_elements(c_simulation_queue * simulation_queue);
    void encode(c_bitstream * bitstream) const;
    bool decode(c_bitstream * bitstream, long maximum_encoded_size_bytes);
    bool compare(c_simulation_queue * queue) const;
    void dispose(void);
    void clear(void);
    void allocate(long size, c_simulation_queue_element ** element_out);
    void deallocate(c_simulation_queue_element * element);
    void enqueue(c_simulation_queue_element * element);
    void deque(c_simulation_queue_element ** element_out);
    void clear_for_claim_authority(void);
    long queued_count(void) const;
    long queued_size_in_bytes(void) const;
    long queued_encoded_size_in_bytes(void) const;
    long queued_new_encoded_size_bytes(long size) const;
    long allocated_count(void) const;
    long allocated_size_in_bytes(void) const;
    long allocated_encoded_size_in_bytes(void) const;
    long allocated_new_encoded_size_bytes(long size) const;
    bool contains_element_type(e_simulation_queue_element_type type) const;
    c_simulation_queue_element * get_first_element(void) const;
    c_simulation_queue_element * get_next_element(c_simulation_queue_element * element) const;
    void get_allocation_status(float * size_percentage, float * count_percentage) const;

private:
    bool m_initialized;
    unsigned char pad1[3];
    long m_allocated_count;
    long m_allocated_size;
    long m_queued_count;
    long m_size;
    long m_maximum_encoded_size_bytes;
    c_simulation_queue_element * m_head;
    c_simulation_queue_element * m_tail;
};

class c_simulation_queue_array
{
public:
    void initialize(void);
    void transfer_elements(c_simulation_queue * simulation_queue);
    void encode(c_bitstream * bitstream) const;
    bool decode(c_bitstream * bitstream);
    bool compare(c_simulation_queue_array * array) const;
    void dispose(void);
    long queued_count(void) const;
    long queued_size_in_bytes(void) const;
    c_simulation_queue_element const * const * get_first_element(void) const;
    c_simulation_queue_element const * const * get_next_element(c_simulation_queue_element const * const * element) const;
    c_simulation_queue_element const * const * get_first_element_of_type(e_simulation_queue_element_type type) const;
    c_simulation_queue_element const * const * get_next_element_of_type(c_simulation_queue_element const * const * element, e_simulation_queue_element_type type) const;
    c_simulation_queue_element const * const * get_first_element_of_type_and_sort_key0(e_simulation_queue_element_type type, unsigned char user_sort_key0) const;
    c_simulation_queue_element const * const * get_next_element_of_type_and_sort_key0(c_simulation_queue_element const * const * element, e_simulation_queue_element_type type, unsigned char user_sort_key0) const;
    c_simulation_queue_element const * get_element(c_simulation_queue_element const * const * element) const;
    bool must_be_applied_in_order(void) const;

private:
    void sort(void);
    void build_offset_table(void);
    bool is_completely_sorted(void) const;
    short get_element_offset(c_enum<e_simulation_queue_element_type, char, 0, k_simulation_queue_element_type_count, s_default_enum_string_resolver> type, unsigned char user_sort_key0) const;

    bool m_initialized;
    unsigned char pad1[3];
    long m_valid_element_count;
    long m_valid_total_element_memory;
    bool m_contains_un_reorderable_elements;
    bool m_completely_sorted;
    unsigned char padE[2];
    c_simulation_queue_element const * m_elements[k_simulation_queue_count_max];
    s_static_array<s_static_array<short, 256>, k_simulation_queue_element_type_count> m_element_offsets;
};

#endif // __SIMULATION_QUEUE_H__
