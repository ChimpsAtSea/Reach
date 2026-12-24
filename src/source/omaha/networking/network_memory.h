#pragma once
#ifndef __NETWORK_MEMORY_H__
#define __NETWORK_MEMORY_H__

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

/* ---------- prototypes */

extern void * network_heap_allocate_block(char const * file, long line, long heap_index, long size);
extern void network_heap_free_block(char const * file, long line, long a3, void * block);
extern void network_heap_verify_block(char const * file, long line, long heap_index, void const * block);
extern char * network_heap_describe(char * buffer, long size);

/* ---------- globals */

/* ---------- public code */

#endif // __NETWORK_MEMORY_H__
