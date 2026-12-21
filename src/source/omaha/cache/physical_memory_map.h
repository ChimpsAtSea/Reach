#pragma once
#ifndef __PHYSICAL_MEMORY_MAP_H__
#define __PHYSICAL_MEMORY_MAP_H__

/* ---------- headers */

#include "omaha\cseries\cseries.h"
#include "omaha\memory\wrapped_arrays.h"
#include "foundation\baselib\datatypes\static_array.h"
#include "foundation\baselib\datatypes\static_string.h"
#include "foundation\baselib\memory\allocation_interface.h"

/* ---------- constants */

enum
{
    k_maximum_physical_allocations = 64,
    k_physical_memory_page_size_bits = 16,
    k_physical_memory_page_size = 1 << k_physical_memory_page_size_bits,
    k_physical_memory_page_mask = k_physical_memory_page_size - 1,
    k_physical_memory_hardware_address_mask = 0x1FFFFFFF,
    k_physical_memory_valid_physical_base_address_mask = 0xE0000000,
    k_physical_memory_allocation_or = 0xA0000000,
    k_physical_memory_broken_memory_offset = 0x1000,
};

enum memory_stage
{
    _memory_stage_initial = 0,
    _memory_stage_game_initialize = 1,
    _memory_stage_resize_initialize = 2,
    _memory_stage_resize_available = 3,
    _memory_stage_map_type_configuration = 4,
    _memory_stage_level_initialize = 5,
    _memory_stage_resize_locked = 6,
    _memory_stage_in_level = 7,
    _memory_stage_temporary = 8,
    k_number_of_memory_stages = 9,
};

/* ---------- definitions */

class c_physical_memory_contiguous_region_listener;

class c_string_builder :
    public s_static_string<256>
{
public:
    c_string_builder(char const * format, ...);
    ~c_string_builder(void);
};

class c_physical_memory_index
{
public:
    enum
    {
        k_page_bits = 16,
        k_page_size = 1 << k_page_bits,
        k_maximum_page_count = 8192,
    };

    void * allocate_region(unsigned long minimum_region_size, unsigned long desired_region_size, unsigned long * out_actual_region_size);
    bool grow_region(void * region, unsigned long original_region_size, unsigned long minimum_new_region_size, unsigned long desired_new_region_size, unsigned long * out_actual_region_size);
    void shrink_region(void * region, unsigned long original_region_size, unsigned long new_region_size);
    void free_region(void * region, unsigned long region_size);

private:
    bool allocate_region_pages(unsigned long minimum_page_count, unsigned long desired_page_count, unsigned long * out_first_page_index, unsigned long * out_actual_page_count);
    bool grow_region_pages(unsigned long first_page_index, unsigned long original_page_count, unsigned long minimum_new_page_count, unsigned long desired_new_page_count, unsigned long * out_actual_page_count);
    void shrink_region_pages(unsigned long first_page_index, unsigned long original_page_count, unsigned long new_page_count);
    void free_region_pages(unsigned long first_page_index, unsigned long page_count);
    static void * page_index_to_address(unsigned long page_index);
    static unsigned long address_to_page_index(void * address);
    unsigned long allocate_page(void);
    static unsigned long get_page_count(unsigned long size_in_bytes);
    static unsigned long get_region_size(unsigned long page_count);
    bool allocate_specific_page(unsigned long page_index);
    void free_specific_page(unsigned long page_index);

    unsigned long m_reserved;
};

class c_physical_memory_allocation :
    public c_allocation_interface
{
public:
    virtual void * allocate(unsigned int size, char const * file, long line, char const * group, char const * type, char const * name);

private:
    memory_stage m_stage;
    char const * m_prefix;
};

struct s_physical_memory_stage
{
    unsigned long low_address;
    unsigned long high_address;
    unsigned long next_available_zero_allocation;
    long allocation_count;
    unsigned long high_allocation_count;
    unsigned long unused_14;
    unsigned long unused_18;
    bool resize_region_locked;
    long total_allocated_padding;
};

struct s_physical_memory_journal_entry
{
    memory_stage stage;
    c_static_string<64> name;
    long length;
    unsigned long flags;
    char const * file;
    long line;
    void * address;
    long unused_58;
};

struct s_physical_memory_globals
{
    c_physical_memory_contiguous_region_listener const * resize_region_listener;
    unsigned long base_address;
    unsigned long end_address;
    unsigned long no_mans_land;
    memory_stage current_stage;
    s_static_array<s_physical_memory_stage, k_number_of_memory_stages> memory_stages;
    bool temporary_memory_stage_active;
    memory_stage saved_stage;
    s_static_array<s_physical_memory_journal_entry, k_maximum_physical_allocations> journal_entries;
};

/* ---------- prototypes */

extern unsigned long physical_memory_round_up_allocation_size(unsigned long size);
extern s_physical_memory_stage * physical_memory_get_current_stage(void);
extern bool is_physical_memory_address(void const volatile * address);
extern unsigned long physical_memory_get_page_size(void const volatile * address);
extern unsigned long physical_address_get_page_size(unsigned long address);
extern unsigned long physical_memory_align_up_to_next_page_address(unsigned long address);
extern unsigned long physical_memory_align_down_to_previous_page_address(unsigned long address);
extern unsigned long physical_memory_get_broken_memory_offset(void);
extern unsigned long physical_memory_get_hardware_address(unsigned long physical_address);
extern void * physical_memory_from_hardware_address(unsigned long hardware_address, unsigned long base_cpu_address);
extern void physical_memory_query_bounds(unsigned long minimum_address, unsigned long maximum_address, unsigned long * out_base_address, unsigned long * out_end_address);
extern unsigned long physical_address_get_page_address(unsigned long base_address, unsigned long page_index);
extern void physical_memory_compute_allocation_bounds(void ** out_base_address, unsigned long * out_allocation_size);
extern void physical_memory_initialize(void);
extern void physical_memory_register_allocation(void);
extern void physical_memory_dispose(void);
extern void physical_memory_resize_region_initialize(void);
extern void physical_memory_resize_region_dispose(void);
extern c_basic_buffer<void> physical_memory_resize_region_lock(void);
extern c_basic_buffer<void> physical_memory_get_free_memory_region(void);
extern void physical_memory_resize_region_unlock(c_basic_buffer<void> resize_region);
extern void physical_memory_stage_push_internal(memory_stage new_stage);
extern void physical_memory_stage_pop_internal(memory_stage stage, memory_stage new_stage);
extern void physical_memory_mark_free_memory(c_basic_buffer<void> previous_free_region, c_basic_buffer<void> new_free_region);
extern void physical_memory_adjust_resize_region(c_basic_buffer<void> previous_free_region, c_basic_buffer<void> new_free_region);
extern memory_stage get_overall_current_memory_stage_for_resize_notification_purposes(void);
extern void physical_memory_stage_push(memory_stage stage);
extern void physical_memory_stage_pop(memory_stage stage);
extern void physical_memory_stage_push_temporary(void);
extern void physical_memory_stage_pop_temporary(void);
extern void * _physical_memory_malloc(memory_stage stage, char const * name, long size, unsigned long flags, char const * file, long line);
extern void * _physical_memory_malloc_internal(memory_stage stage, char const * name, long size, long alignment_bits, unsigned long flags, char const * file, long line);
extern void memory_set_4byte(void * destination, long value, long length);
extern void * _physical_memory_malloc_fixed(memory_stage stage, char const * name, void const * expected_address, long size, unsigned long flags, char const * file, long line);
extern bool physical_memory_can_allocate_fixed_allocations(void);
extern void physical_memory_free(void * address);
extern void * physical_memory_map_physical_address(unsigned long physical_address);
extern long physical_memory_get_remaining(void);
extern bool physical_memory_range_writable(void * base, long length);
extern void physical_memory_make_range_writeable(void * base, unsigned long length);
extern void physical_memory_make_range_write_combined(void * base, unsigned long length);
extern void physical_memory_make_range_readonly(void * base, unsigned long length);
extern void physical_memory_dump(void);
extern long physical_memory_get_minidump_count(void);
extern void * physical_memory_get_minidump_block(long index, unsigned long * out_size);
extern s_physical_memory_journal_entry * physical_memory_get_journal_entry(void const * address);
extern void physical_memory_free_journal_entry(s_physical_memory_journal_entry * entry);
extern s_physical_memory_journal_entry * physical_memory_get_next_journal_entry(memory_stage stage, s_physical_memory_journal_entry const * previous);
extern void physical_memory_record_journal_entry(void * address, memory_stage stage, char const * name, long size, unsigned long flags, char const * file, long line);
extern s_physical_memory_journal_entry * physical_memory_get_free_journal_entry(void);
extern void * physical_memory_system_malloc(unsigned long size, void * expected_address, unsigned long flags);
extern void physical_memory_system_free(void * address);
extern void physical_memory_create_resizeable_contiguous_region(c_physical_memory_contiguous_region_listener * region_listener);
extern void physical_memory_destroy_resizeable_contiguous_region(c_physical_memory_contiguous_region_listener const * region_listener);
extern bool physical_memory_try_to_resize_contiguous_region(c_physical_memory_contiguous_region_listener const * region_listener, void * base_address, unsigned long in_region_size, unsigned long minimum_new_size, unsigned long requested_size, unsigned long unused_step_or_alignment, void ** out_new_base_address, unsigned long * out_new_region_size);
extern void physical_memory_release_contiguous_region(c_physical_memory_contiguous_region_listener * region_listener, void * base_address, unsigned long region_size);
extern void const * physical_memory_xenon_convert_cached_memory_to_read_only_cached_address(void const * address);
extern bool physical_memory_try_to_resize_contiguous_buffer_simple(c_physical_memory_contiguous_region_listener const * region_listener, c_basic_buffer<void> in_buffer, unsigned long requested_size, c_basic_buffer<void> * out_buffer);

/* ---------- globals */

extern unsigned long const k_tag_cache_alignment_bits;
extern char const * k_physical_memory_dump_filename;
extern char const * k_physical_memory_stage_names[k_number_of_memory_stages];
extern void const * k_tag_cache_minimum_address;
extern void const * k_tag_cache_maximum_address;
extern s_physical_memory_globals physical_memory_globals;

/* ---------- public code */

#endif // __PHYSICAL_MEMORY_MAP_H__
