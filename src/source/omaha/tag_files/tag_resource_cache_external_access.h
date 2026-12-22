#pragma once
#ifndef __TAG_RESOURCE_CACHE_EXTERNAL_ACCESS_H__
#define __TAG_RESOURCE_CACHE_EXTERNAL_ACCESS_H__

/* ---------- headers */

#include "omaha\memory\wrapped_arrays.h"

/* ---------- constants */

/* ---------- definitions */

class c_tag_resource_cache_new;
struct s_tag_resource_location_handle_struct;

class c_tag_resource_cache_published_location_interface
{
public:
    void initialize_for_new_map(c_tag_resource_cache_new * cache);
    void dispose_from_old_map(void);
    bool page_is_desired(s_tag_resource_location_handle_struct * page_handle);
    bool block_index_is_locked_externally(long block_index);
    bool address_is_locked_externally(s_tag_resource_location_handle_struct * page_handle);
    void prepare_for_delete(s_tag_resource_location_handle_struct * page_handle);
    void prepare_for_move(s_tag_resource_location_handle_struct * page_handle);
    void prepare_for_clone(s_tag_resource_location_handle_struct * page_handle);
    bool describe_page_last_resort(s_tag_resource_location_handle_struct * page_handle, c_wrapped_array<char> out_description);

private:
    unsigned char m_storage[4];
};

class c_tag_resource_page_table_io_listener
{
public:
    void initialize_for_new_map(c_tag_resource_cache_new * cache);
    void dispose_from_old_map(void);
    void page_read_success(s_tag_resource_location_handle_struct * page_handle);

private:
    unsigned char m_storage[4];
};

/* ---------- prototypes */

extern long tag_resource_cache_make_internal_handle(long handle, bool optional);
extern long tag_resource_cache_handle_get_external_handle(long handle);
extern bool tag_resource_cache_handle_is_optional(long handle);
extern long tag_resource_cache_optional_handle_get_required_handle(long handle);
extern bool bit_vector_is_subset_of(c_wrapped_flags const & subset, c_wrapped_flags const & superset);

/* ---------- globals */

/* ---------- public code */

#endif // __TAG_RESOURCE_CACHE_EXTERNAL_ACCESS_H__
