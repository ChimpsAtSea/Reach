#pragma once
#ifndef __LRUV_CACHE_H__
#define __LRUV_CACHE_H__

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

struct s_lruv_cache;
class c_allocation_interface;
class c_formatted_output;

class c_lruv_verify_lock
{
public:
    c_lruv_verify_lock(struct s_lruv_cache * cache);
    ~c_lruv_verify_lock(void);

private:
    struct s_lruv_cache * m_cache;
};

/* ---------- prototypes */

extern struct s_lruv_cache * lruv_new(
    char const * name,
    long page_size_alignment_bits,
    long maximum_block_count,
    long unused,
    void * user_data,
    void (* delete_proc)(void *, long, bool, bool),
    bool (* locked_proc)(void *, long),
    unsigned char (* usage_proc)(void *, long),
    char const * file,
    long line,
    class c_allocation_interface * allocation,
    long page_count);
extern void lruv_set_function_pointers_new(
    struct s_lruv_cache * cache,
    void (* delete_proc)(void *, long, bool, bool),
    bool (* locked_proc)(void *, long),
    void (* move_proc)(void *, long, unsigned long, unsigned long),
    bool (* clone_proc)(void *, long, long, unsigned long, unsigned long));
extern void lruv_delete(struct s_lruv_cache * cache, char const * file, long line);
extern void lruv_idle(struct s_lruv_cache * cache);
extern long lruv_block_new(struct s_lruv_cache * cache, long block_index, long page_count);
extern long lruv_block_new_at_index_and_page(struct s_lruv_cache * cache, long block_index, long page_index, long page_count);
extern bool lruv_block_clone(struct s_lruv_cache * cache, long block_index, long target_page_index);
extern void lruv_block_detach_and_delete(struct s_lruv_cache * cache, long block_index);
extern void lruv_block_delete(struct s_lruv_cache * cache, long block_index);
extern void lruv_block_prepare_for_delete(struct s_lruv_cache * cache, long block_index);
extern void lruv_block_touch(struct s_lruv_cache * cache, long block_index);
extern void lruv_block_set_page_index(struct s_lruv_cache * cache, long block_index, unsigned long page_index);
extern unsigned long lruv_block_get_page_index(struct s_lruv_cache * cache, long block_index);
extern unsigned long lruv_block_get_size(struct s_lruv_cache * cache, long block_index);
extern void lruv_block_set_always_locked(struct s_lruv_cache * cache, long block_index, bool always_locked);
extern unsigned long lruv_get_address_from_page_index(struct s_lruv_cache const * cache, unsigned long page_index);
extern void lruv_resize(struct s_lruv_cache * cache, long page_count);
extern void lruv_resize_non_destructive(struct s_lruv_cache * cache, long page_count);
extern bool lruv_find_page_hole(struct s_lruv_cache const * cache, long * out_block_index, unsigned long * out_page_index);
extern unsigned long lruv_compact(struct s_lruv_cache * cache);
extern unsigned long lruv_compact_up(struct s_lruv_cache * cache, long target_size);
extern unsigned long lruv_compact_down(struct s_lruv_cache * cache, long target_size);
extern long lruv_get_page_count(struct s_lruv_cache const * cache);
extern void lruv_debug_to_file(
    class c_formatted_output * output,
    char const * header,
    long flags,
    struct s_lruv_cache * cache,
    void * context,
    void (* header_proc)(void *, class c_formatted_output *),
    char const * (* name_block_proc)(void *, void *, char *, long, long));
extern long lruv_get_locked_pages(struct s_lruv_cache * cache, long block_index);
extern unsigned long lruv_get_used_page_end(struct s_lruv_cache * cache);
extern unsigned long lruv_get_used_size(struct s_lruv_cache * cache);

/* ---------- globals */

/* ---------- public code */

#endif // __LRUV_CACHE_H__
