#ifndef __TAG_RESOURCE_INTERNALS_H__
#define __TAG_RESOURCE_INTERNALS_H__
#pragma once

/* ---------- headers */

#include "omaha\memory\wrapped_arrays.h"

/* ---------- constants */

/* ---------- definitions */

class c_allocation_interface;
class c_asynchronous_io_marker;
class c_indirect_cache_file_bulk_read_iterator;
class c_io_result;
class c_synchronized_int32;
class c_tag_resource_runtime_listener;
class c_tag_resource_cache_file_datum_handler;
class c_tag_resource_cache_file_location_handler;
class c_tag_resource_runtime_active_set;
class c_tag_resource_cache_thread_lock_lock_freeish;
struct s_indirect_cache_file_location;
struct s_indirect_cache_file_read_request;
struct s_tag_resource_location_handle_struct;

class c_tag_resource_cache_file_reader
{
public:
    c_tag_resource_cache_file_reader(void);
    virtual void update_io_state(void) = 0;
    virtual void spinning_for_blocking_io(void) = 0;
    virtual bool request_data(c_indirect_cache_file_bulk_read_iterator * iterator) = 0;
    virtual bool request_data_async(s_indirect_cache_file_read_request const * request, c_synchronized_int32 * finished, c_asynchronous_io_marker * marker) = 0;
    virtual bool get_location(unsigned __int64 file_location, s_indirect_cache_file_location * out_location) = 0;
};

class c_tag_resource_cache_file_prefetch_set
{
public:
    c_tag_resource_cache_file_prefetch_set(void);
    virtual bool should_prefetch_location(s_tag_resource_location_handle_struct * handle) const = 0;
};

class c_tag_resource_page_range_allocator
{
public:
    c_tag_resource_page_range_allocator(void);
    virtual bool try_to_grab_restore_range(c_basic_buffer<void> restore_range, c_basic_buffer<void> * out_grabbed_range) = 0;
    virtual bool try_to_resize_contiguous_range(c_basic_buffer<void> * range, unsigned long minimum_size, unsigned long maximum_size, unsigned long alignment) = 0;
    virtual unsigned long get_available_extra_memory_size(void) = 0;
    virtual void shrink_for_buyback(c_basic_buffer<void> * range, unsigned long target_size) = 0;
    virtual void reclaim_stolen_memory(c_basic_buffer<void> * range) = 0;
    virtual void release_allocation(c_basic_buffer<void> * range) = 0;
    virtual void make_range_writeable(c_basic_buffer<void> range) = 0;
    virtual void make_range_read_only(c_basic_buffer<void> range) = 0;
};

class c_tag_resource_cache_file_page_persister
{
public:
    c_tag_resource_cache_file_page_persister(void);
    virtual void persist_page(s_tag_resource_location_handle_struct * page_handle, c_basic_buffer<void> page_buffer, bool is_prefetch) = 0;
};

class c_tag_resource_cache_file_page_restorer
{
public:
    c_tag_resource_cache_file_page_restorer(void);
    virtual c_basic_buffer<void> get_restored_page_range(void) = 0;
    virtual bool next_page(s_tag_resource_location_handle_struct ** out_page_handle, c_basic_buffer<void> * out_page_buffer, bool * out_unknown) = 0;
};

class c_tag_resource_cache_new
{
public:
    void initialize(void);
    void dispose(void);
    void load_required_data_only_blocking(c_io_result * result);
    void load_pending_data_only_blocking(c_io_result * result);
    void update_required_data_assuming_incremental_changes(c_io_result * result);
    void unload_everything(void);
    void fall_on_sword(void);
    void allocate_storage(unsigned long external_resource_count, unsigned long internal_resource_count, bool a3, c_allocation_interface * allocator);
    bool initialize_for_new_map(
        unsigned long external_resource_count,
        unsigned long internal_resource_count,
        bool a3,
        c_tag_resource_runtime_listener * listener,
        c_tag_resource_cache_file_reader * reader,
        c_tag_resource_cache_file_datum_handler * datum_handler,
        c_tag_resource_cache_file_location_handler * location_handler,
        c_tag_resource_runtime_active_set * active_set,
        c_tag_resource_cache_file_prefetch_set * prefetch_set,
        c_allocation_interface * allocator,
        c_tag_resource_page_range_allocator * page_range_allocator);
    void prepare_for_disposal_from_old_map(void);
    void free_storage(void);
    void dispose_from_old_map(void);
    bool describe_resource(long resource_handle, c_wrapped_array<char> buffer);
    c_tag_resource_cache_thread_lock_lock_freeish * get_thread_access_lock(void);

private:
    unsigned char m_storage[8544];
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __TAG_RESOURCE_INTERNALS_H__
