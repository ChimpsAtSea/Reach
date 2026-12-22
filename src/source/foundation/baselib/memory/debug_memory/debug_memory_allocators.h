#pragma once
#ifndef __DEBUG_MEMORY_ALLOCATORS_H__
#define __DEBUG_MEMORY_ALLOCATORS_H__

/* ---------- headers */

/* ---------- constants */

enum e_debug_memory_flags
{
    _debug_memory_none = 0,
    _debug_memory_zero_bit = 0,
    _debug_memory_free_implicitly_on_exit_bit = 1,
    _debug_memory_pretracked_bit = 2,
};

#define k_unspecified_nonheap_resource reinterpret_cast<void const *>(-1)

/* ---------- definitions */

struct s_base_memory_information;

/* ---------- prototypes */

void * debug_malloc(unsigned int size, enum e_debug_memory_flags flags, char const * file, long line, long a6, char const * a7, char const * a8, char const * a9);
void debug_free(void * pointer, char const * file, long line);
void * debug_realloc(void * pointer, unsigned int size, enum e_debug_memory_flags flags, char const * file, long line, long a6, char const * a7, char const * a8, char const * a9);
void * debug_malloc_aligned(unsigned int size, long alignment_bits, enum e_debug_memory_flags flags, char const * file, long line, long a6, char const * a7, char const * a8, char const * a9);
void debug_free_aligned(void * pointer, char const * file, long line);
void * debug_realloc_aligned(void * pointer, unsigned int new_size, long alignment_bits, enum e_debug_memory_flags flags, char const * file, long line, long a6, char const * a7, char const * a8, char const * a9);
void debug_pretrack_nonheap_alloc_static(void const * pointer, unsigned int size);
void debug_track_nonheap_alloc(void const * nonheap_resource, unsigned int size, enum e_debug_memory_flags flags, char const * file, long line, long a6, char const * a7, char const * a8, char const * a9);
void debug_track_nonheap_free(void const * nonheap_resource, char const * file, long line);
void debug_begin_tracking_nonheap_allocation(struct s_base_memory_information * initial_memory);
void debug_end_tracking_nonheap_allocation(struct s_base_memory_information const * initial_memory, struct s_base_memory_information const * final_memory, void const * nonheap_resource, char const * file, long line, long a6, char const * a7, char const * a8, char const * a9);
void debug_initialize_memory(void * pointer, long value, unsigned int size);

/* ---------- globals */

/* ---------- public code */

#endif // __DEBUG_MEMORY_ALLOCATORS_H__

