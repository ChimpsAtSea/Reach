#pragma once
#ifndef __CONSTANT_POOL_H__
#define __CONSTANT_POOL_H__

/* ---------- headers */

#include "foundation\baselib\datatypes\data_array.h"
#include "foundation\baselib\datatypes\hash_table.h"
#include "foundation\baselib\datatypes\memory_pool.h"
#include "foundation\baselib\datatypes\static_string.h"
#include "foundation\baselib\memory\allocation_interface.h"

/* ---------- constants */

/* ---------- definitions */

struct s_constant_pool_element
{
    short identifier;
    short pad;
    void * data;
};

struct s_constant_pool
{
    s_static_string<32> name;
    unsigned int (*size_function)(void const *);
    unsigned long (*hash_function)(void const *);
    void (*simplify_function)(void *);
    bool (*compare_function)(void const *, void const *);
    void (*copy_function)(void const *, unsigned int, void *);
    c_allocation_interface * allocation;
    c_hash_table<long, void> hash_table;
    s_data_array * elements;
    s_memory_pool * memory_pool;
};

/* ---------- prototypes */

extern s_constant_pool * constant_pool_new(
    char const * name,
    long maximum_count,
    long data_size_limit,
    unsigned int (* const size_function)(void const *),
    unsigned long (* const hash_function)(void const *),
    void (* const simplify_function)(void *),
    bool (* const compare_function)(void const *, void const *),
    void (* const copy_function)(void const *, unsigned int, void *),
    c_allocation_interface * allocation,
    char const * file,
    long line);
extern long constant_pool_item_count(s_constant_pool const * pool);
extern unsigned int constant_pool_used_size(s_constant_pool const * pool);
extern void constant_pool_dispose(s_constant_pool * pool, char const * file, long line);
extern void constant_pool_reset(s_constant_pool * pool);
extern void const * constant_pool_add(s_constant_pool * pool, void const * key);
extern void const * constant_pool_find(s_constant_pool const * pool, void const * key);
extern bool constant_pool_contains(s_constant_pool const * pool, void const * key);
extern unsigned int constant_pool_string_size_function(void const * key);
extern unsigned int constant_pool_size(s_constant_pool const * pool, void const * key);
extern void constant_pool_simplify(s_constant_pool const * pool, void * data);
extern void constant_pool_copy(s_constant_pool const * pool, void const * src, unsigned int dst_size, void * dst);

/* ---------- globals */

/* ---------- public code */

#endif // __CONSTANT_POOL_H__
