#ifndef __DEBUG_MEMORY_GLOBALS_H__
#define __DEBUG_MEMORY_GLOBALS_H__
#pragma once

/* ---------- headers */

#include "foundation\baselib\memory\debug_memory\debug_memory_allocators.h"
#include "foundation\baselib\datatypes\hash_table.h"

/* ---------- constants */

enum
{
    k_maximum_pointer_size = 0x30000000,
    k_maximum_alignment_bits = 20,
};

enum e_alloc_failed_type
{
    _alloc_failed_heap = 0,
    _alloc_failed_nonheap = 1,
};

/* ---------- definitions */

struct s_header_tracking_info
{
    char const * file;
    long line;
    char const * a7;
    char const * a8;
    char const * a9;
};

struct s_pointer_header
{
    unsigned long magic;
    unsigned long allocation_index;
    struct s_pointer_header * previous;
    struct s_pointer_header * next;
    unsigned int size;
    long alignment_offset;
    unsigned long timestamp;
    struct s_header_tracking_info * tracking_info;
    void const * nonheap_resource;
    long free_implicitly_on_exit : 1;
    long zero_memory : 1;
    long alignment_bits : 6;
    long base_size_delta : 24;
    long call_id;
    unsigned long header_checksum;
};

struct s_pointer_trailer
{
    unsigned long signature;
};

struct s_base_memory_information
{
    unsigned int free_bytes;
    unsigned int unknown_04;
    unsigned int unknown_08;
    unsigned int unknown_0c;
};

struct s_debug_memory_information
{
    unsigned int current_heap_size;
    unsigned int current_nonheap_size;
    unsigned int largest_heap_size;
    unsigned int largest_nonheap_size;
    unsigned int pretracked_nonheap_size;
};

/* ---------- prototypes */

void debug_memory_initialize_static(void);
void debug_memory_free_emergency_reserve(void);
void debug_verify_memory(char const * file, long line);
bool thread_can_use_debug_memory(void);
char const * strip_source_directory(char const * file);
char const * make_constant_string(char const * string);
char const * safe_printable_string(char const * string);
void check_debug_memory_manager(char const * file, long line);
void * base_malloc(unsigned int size);
void base_free(void * pointer);
void * base_realloc(void * pointer, unsigned int size);
unsigned int base_memory_get_used_memory_size(void const * pointer);
void base_memory_information_get(struct s_base_memory_information * info);
void debug_memory_get_memory_information(struct s_debug_memory_information * information);
unsigned int header_get_actual_size(struct s_pointer_header const * header);
long pointer_distance(void const * p1, void const * p2);
template<typename T> inline T int_min(T const & a, T const & b);
template<typename T> inline T int_max(T const & a, T const & b);
struct s_pointer_header * get_header_from_user_pointer(void * pointer);
struct s_pointer_header const * get_heap_queue(void);
struct s_pointer_header const * get_free_queue(void);
void * get_user_pointer_from_header(struct s_pointer_header * header);
void const * get_user_pointer_from_header_const(struct s_pointer_header const * header);
void * get_base_pointer_from_header(struct s_pointer_header * header);
void const * get_base_pointer_from_header_const(struct s_pointer_header const * header);
void check_header(struct s_pointer_header const * header, char const * file, long line);
void check_pointer(void const * pointer, char const * file, long line);
void check_nonheap_resource(struct s_pointer_header const * header, char const * file, long line);
void build_header_and_trailer(
    void * user_pointer,
    unsigned int size,
    long alignment_bits,
    long alignment_offset,
    enum e_debug_memory_flags flags,
    char const * file,
    long line,
    long a6,
    unsigned int actual_size,
    char const * a7,
    char const * a8,
    char const * a9,
    void const * nonheap_resource,
    bool free_implicitly_on_exit);
void track_heap_allocation_size(unsigned int old_size, unsigned int new_size);
void track_nonheap_allocation_size(unsigned int old_size, unsigned int new_size);
void pretrack_nonheap_allocation_size(unsigned int old_size, unsigned int new_size);
void dequeue_header(struct s_pointer_header * header, char const * file, long line);
bool query_possible_header(struct s_pointer_header const * header);
void force_release_header(struct s_pointer_header * header, char const * file, long line);
struct s_pointer_header * query_nonheap_header(void const * nonheap_resource);
void debug_alloc_failed(
    unsigned int size,
    unsigned int alignment,
    enum e_alloc_failed_type type,
    char const * file,
    long line,
    long a6,
    char const * a7,
    char const * a8,
    char const * a9);

/* ---------- globals */

extern class c_hash_table<struct s_pointer_header *, void> g_nonheap_hash_table;

/* ---------- public code */

#endif // __DEBUG_MEMORY_GLOBALS_H__

