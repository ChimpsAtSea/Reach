#pragma once
#ifndef __MEMORY_POOL_H__
#define __MEMORY_POOL_H__

/* ---------- headers */

#include "foundation\baselib\memory\allocation_interface.h"

/* ---------- constants */

/* ---------- definitions */

struct s_memory_pool;

/* ---------- prototypes */

extern s_memory_pool * memory_pool_new(char const * name, unsigned int size, void (* const relocation_function)(long, unsigned long), c_allocation_interface * allocation, char const * file, long line);
extern void memory_pool_dispose(s_memory_pool * pool, char const * file, long line);
extern void memory_pool_clear(s_memory_pool * pool);
extern void memory_pool_set_reference_tracking(s_memory_pool * pool, bool enabled);
extern void memory_pool_set_verification(s_memory_pool * pool, bool enabled);
extern unsigned int memory_pool_get_used_size(s_memory_pool const * pool);
extern void memory_pool_get_bounds(s_memory_pool const * pool, void ** base_address, void ** end_address);
extern bool memory_pool_block_allocate_tracked(s_memory_pool * pool, void ** payload_handle, unsigned int size, char const * file, long line);
extern void memory_pool_block_free(s_memory_pool * pool, void ** payload_handle);

/* ---------- globals */

/* ---------- public code */

#endif // __MEMORY_POOL_H__
