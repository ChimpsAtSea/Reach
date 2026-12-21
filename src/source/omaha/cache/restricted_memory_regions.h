#ifndef __RESTRICTED_MEMORY_REGIONS_H__
#define __RESTRICTED_MEMORY_REGIONS_H__
#pragma once

/* ---------- headers */

#include "omaha\cache\restricted_memory.h"

/* ---------- constants */

enum
{
    k_total_restricted_memory_regions = 9,
};

/* ---------- definitions */

/* ---------- prototypes */

extern char const * restricted_region_get_name(long index);
extern void restricted_memory_set_base_address(long index, void * address);
extern void * restricted_memory_get_address(long index, unsigned long offset);
extern bool restricted_region_valid(long index);
extern bool restricted_region_locked_for_current_thread(long index);
extern bool restricted_region_primary_locked_for_current_thread(long index);
extern bool restricted_region_mirror_locked_for_current_thread(long index);
extern bool restricted_region_aliased_for_current_thread(long index);
extern void restricted_region_create(long index, c_restricted_section * primary_section, e_critical_sections critical_section, c_restricted_memory_callbacks * callbacks);
extern void restricted_region_add_mirror(long index, c_restricted_section * mirror_section);
extern void restricted_region_destroy(long index);
extern unsigned int restricted_region_get_total_size(long index);
extern unsigned int restricted_region_get_sector_size(long index);
extern long restricted_region_get_mirror_count(long index);
extern bool restricted_region_publish_to_mirror(long index);
extern bool restricted_region_publish_to_mirror_blocking(long index);
extern void restricted_region_reset_mirrors(long index);
extern long restricted_region_add_member(long index, char const * name, char const * file, unsigned int size, long alignment_bits, void (* tls_update_callback)(void *), void (* primary_update_callback)(void *), void (* mirror_update_callback)(void *));
extern void restricted_region_free_member(long index, long member_index);
extern unsigned long restricted_region_get_member_offset(long index, long member_index);
extern void * restricted_region_get_member_address(long index, long member_index);
extern void restricted_region_clear_membership(long index);
extern void restricted_region_lock_primary(long index);
extern bool restricted_region_try_and_lock_primary(long index);
extern void restricted_region_lock_primary_read_only(long index);
extern bool restricted_region_try_and_lock_primary_read_only(long index);
extern void restricted_region_unlock_primary_read_only(long index);
extern bool restricted_region_lock_mirror(long index);
extern bool restricted_region_try_and_lock_mirror(long index);
extern void restricted_region_unlock_primary(long index);
extern void restricted_region_allow_mirror_aliasing(long index);
extern void restricted_region_block_mirror_aliasing(long index);
extern void restricted_region_unlock_mirror(long index);
extern bool restricted_region_lock_mirror_read_only(long index);
extern bool restricted_region_try_and_lock_mirror_read_only(long index);
extern void restricted_region_unlock_mirror_read_only(long index);
extern void restricted_region_handle_gamestate_load(long index);
extern bool restricted_region_validate_address(long index, void const * address);
extern long restricted_region_find_address(void const * address);
extern void restricted_region_handle_crash_of_current_thread(void);
extern bool restricted_region_wait_for_available_mirror(long index, unsigned long timeout_ms);
extern bool restricted_region_wait_for_new_write_mirror(long index, unsigned long timeout_ms);
extern void restricted_region_begin_primary_aliasing(long index);
extern void restricted_region_begin_aliasing_unprotected(long index);
extern void restricted_region_end_primary_aliasing(long index);
extern void restricted_region_add_primary_alias(long index);
extern void restricted_region_remove_primary_alias(long index);
extern void restricted_region_begin_mirror_aliasing(long index);
extern void restricted_region_begin_mirror_aliasing_unprotected(long index);
extern void restricted_region_end_mirror_aliasing(long index);
extern void restricted_region_add_mirror_alias(long index);
extern void restricted_region_remove_mirror_alias(long index);

/* ---------- globals */

extern c_restricted_memory g_restricted_regions[k_total_restricted_memory_regions];
extern char const * g_restricted_region_names[k_total_restricted_memory_regions];
extern __declspec(thread) bool g_restricted_alias[k_total_restricted_memory_regions];
extern __declspec(thread) void * g_restricted_address[k_total_restricted_memory_regions];

/* ---------- public code */

#endif // __RESTRICTED_MEMORY_REGIONS_H__
