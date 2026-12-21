#pragma once
#ifndef __MEMORY_POOL_H__
#define __MEMORY_POOL_H__

/* ---------- headers */

#include "foundation\baselib\memory\allocation_interface.h"
#include "foundation\baselib\datatypes\flags.h"
#include "foundation\baselib\datatypes\static_string.h"

/* ---------- constants */

enum
{
    k_memory_pool_null_handle = 0,
};

enum e_memory_pool_flags
{
    _memory_pool_track_headers_bit = 0,
    _memory_pool_doesnt_track_references_bit,
    _memory_pool_doesnt_allow_block_pointers_bit,
    _memory_pool_allocate_from_anywhere_in_pool_bit,
    _memory_pool_allocate_from_anywhere_in_pool_on_failure_bit,
    _memory_pool_allow_compact_on_allocate_bit,
    _memory_pool_disable_verification_bit,
    _memory_pool_currently_compacting_bit,
    k_number_of_memory_pool_flags,
};

/* ---------- definitions */

typedef void (* t_memory_pool_relocation_function)(long user_data, unsigned long new_handle);

struct s_memory_pool
{
    unsigned long signature;
    s_flags<e_memory_pool_flags, unsigned long, k_number_of_memory_pool_flags> flags;
    s_static_string<32> name;
    c_allocation_interface * allocation_interface;
    t_memory_pool_relocation_function relocation_function;
    unsigned int size;
    unsigned int free_size;
    unsigned long base_handle;
    unsigned long first_block_handle;
    unsigned long last_block_handle;
    unsigned long incremental_compact_block_handle;
};

struct s_memory_pool_block_info
{
    unsigned int total_size;
    long user_data;
    unsigned long next_block_handle;
    unsigned long previous_block_handle;
};

struct s_memory_pool_block_header
{
    unsigned long signature;
    unsigned long allocation_time;
    char const * file;
    long line;
};

/* ---------- prototypes */

class c_simple_file;

struct s_memory_pool * memory_pool_new(char const * name, unsigned int size, t_memory_pool_relocation_function const relocation_function, c_allocation_interface * allocation, char const * file, long line);
void memory_pool_dispose(struct s_memory_pool * pool, char const * file, long line);
struct s_memory_pool * memory_pool_inplace_new(char const * name, void * buffer, unsigned int size, t_memory_pool_relocation_function const relocation_function);
void memory_pool_inplace_dispose(struct s_memory_pool * pool);
unsigned int memory_pool_allocation_size(unsigned int size);
void memory_pool_clear(struct s_memory_pool * pool);
void memory_pool_compact(struct s_memory_pool * pool);
struct s_memory_pool_block_info * memory_pool_get_block(struct s_memory_pool const * pool, unsigned long handle);
void * memory_pool_address_from_handle(struct s_memory_pool const * pool, unsigned long handle);
void memory_pool_compact_incrementally(struct s_memory_pool * pool, long count);
unsigned long memory_pool_handle_from_address(struct s_memory_pool const * pool, void const * pointer);
struct s_memory_pool_block_info * memory_pool_compact_block(struct s_memory_pool * pool, struct s_memory_pool_block_info * block);
void * memory_pool_get_base_address(struct s_memory_pool const * pool);
void memory_pool_verify(struct s_memory_pool const * pool);
struct s_memory_pool_block_info const * memory_pool_get_block_const(struct s_memory_pool const * pool, unsigned long handle);
void memory_pool_set_relocation_function(struct s_memory_pool * pool, t_memory_pool_relocation_function const relocation_function);
void memory_pool_set_reference_tracking(struct s_memory_pool * pool, bool track_references);
void memory_pool_set_allow_block_pointers(struct s_memory_pool * pool, bool allow_block_pointers);
void memory_pool_set_allocation_from_anywhere_in_pool(struct s_memory_pool * pool, bool allow);
void memory_pool_set_allocation_from_anywhere_in_pool_on_failure(struct s_memory_pool * pool, bool allow);
void memory_pool_set_allow_compact_on_allocate(struct s_memory_pool * pool, bool allow);
void memory_pool_set_verification(struct s_memory_pool * pool, bool verify);
long memory_pool_get_number_of_blocks(struct s_memory_pool const * pool);
unsigned int memory_pool_get_free_size(struct s_memory_pool const * pool);
unsigned int memory_pool_get_used_size(struct s_memory_pool const * pool);
void const * memory_pool_block_get_end_of_block_const(struct s_memory_pool const * pool, struct s_memory_pool_block_info const * block);
unsigned int memory_pool_get_contiguous_free_size(struct s_memory_pool const * pool);
void memory_pool_get_bounds(struct s_memory_pool const * pool, void ** out_low_bound, void ** out_high_bound);
void * memory_pool_get_end_address(struct s_memory_pool const * pool);
unsigned long memory_pool_block_allocate_handle_tracked(struct s_memory_pool * pool, long user_data, unsigned int size, char const * file, long line);
unsigned long memory_pool_payload_handle_from_block_handle(unsigned long block_handle);
unsigned long memory_pool_block_reallocate_handle_tracked(struct s_memory_pool * pool, unsigned long payload_handle, unsigned int new_size, char const * file, long line);
unsigned long memory_pool_block_handle_from_payload_handle(unsigned long payload_handle);
void memory_pool_block_free_handle(struct s_memory_pool * pool, unsigned long payload_handle);
bool memory_pool_block_verify_handle(struct s_memory_pool const * pool, unsigned long payload_handle);
void * memory_pool_handle_get_address(struct s_memory_pool const * pool, unsigned long payload_handle);
unsigned int memory_pool_get_block_handle_size(struct s_memory_pool const * pool, unsigned long payload_handle);
bool memory_pool_block_allocate_tracked(struct s_memory_pool * pool, void ** pointer, unsigned int size, char const * file, long line);
bool memory_pool_block_reallocate_tracked(struct s_memory_pool * pool, void ** pointer, unsigned int new_size, char const * file, long line);
void memory_pool_block_free(struct s_memory_pool * pool, void ** pointer);
bool memory_pool_block_verify(struct s_memory_pool * pool, void ** pointer);
unsigned int memory_pool_get_block_size(struct s_memory_pool const * pool, void ** pointer);
void memory_pool_dump_to_file(struct s_memory_pool const * pool, char const * dump_prefix);
void memory_pool_dump_to_debugger(struct s_memory_pool const * pool, char const * dump_prefix);
void memory_pool_dump(struct s_memory_pool const * pool, char const * dump_prefix, class c_simple_file * file);
void const * memory_pool_payload_from_block_const(struct s_memory_pool_block_info const * block);
void memory_pool_initialize(struct s_memory_pool * pool, char const * name, unsigned int size, t_memory_pool_relocation_function const relocation_function, c_allocation_interface * allocation);
unsigned int memory_pool_block_compute_actual_size(struct s_memory_pool const * pool, unsigned int size);
unsigned int memory_pool_overhead_size(struct s_memory_pool const * pool);
unsigned int memory_pool_compute_available_inplace_size(unsigned int buffer_size);
struct s_memory_pool_block_info * memory_pool_block_new(struct s_memory_pool * pool, unsigned int size, char const * file, long line);
struct s_memory_pool_block_info * memory_pool_block_new_from_end_of_pool(struct s_memory_pool * pool, unsigned int size, char const * file, long line);
void * memory_pool_block_get_end_of_block(struct s_memory_pool const * pool, struct s_memory_pool_block_info * block);
struct s_memory_pool_block_info * memory_pool_block_new_from_front_of_pool(struct s_memory_pool * pool, unsigned int size, char const * file, long line);
struct s_memory_pool_block_info * memory_pool_block_new_from_in_between_blocks(struct s_memory_pool * pool, unsigned int size, char const * file, long line);
struct s_memory_pool_block_info * memory_pool_block_initialize(struct s_memory_pool * pool, void * base_address, unsigned int total_size, char const * file, long line, struct s_memory_pool_block_info * next_block, struct s_memory_pool_block_info * previous_block);
void * memory_pool_payload_from_block(struct s_memory_pool_block_info * block);
bool memory_pool_block_valid(struct s_memory_pool const * pool, struct s_memory_pool_block_info const * block);
void memory_block_notify_reference(struct s_memory_pool const * pool, struct s_memory_pool_block_info * block);
struct s_memory_pool_block_info * memory_pool_block_base_get_block(struct s_memory_pool const * pool, void * base_address);
void * memory_pool_block_get_base(struct s_memory_pool const * pool, struct s_memory_pool_block_info * block);
void const * memory_pool_block_get_base_const(struct s_memory_pool const * pool, struct s_memory_pool_block_info const * block);
struct s_memory_pool_block_header * memory_pool_block_get_header(struct s_memory_pool const * pool, struct s_memory_pool_block_info * block);
struct s_memory_pool_block_header const * memory_pool_block_get_header_const(struct s_memory_pool const * pool, struct s_memory_pool_block_info const * block);
struct s_memory_pool_block_info * memory_pool_payload_get_block(struct s_memory_pool * pool, unsigned long payload_handle);
struct s_memory_pool_block_info const * memory_pool_payload_get_block_const(struct s_memory_pool const * pool, unsigned long payload_handle);

/* ---------- globals */

/* ---------- public code */

#endif // __MEMORY_POOL_H__
