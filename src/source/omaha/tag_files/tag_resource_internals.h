#ifndef __TAG_RESOURCE_INTERNALS_H__
#define __TAG_RESOURCE_INTERNALS_H__
#pragma once

/* ---------- headers */

#include "omaha\memory\wrapped_arrays.h"

/* ---------- constants */

/* ---------- definitions */

class c_allocation_interface;
class c_io_result;
class c_tag_resource_runtime_listener;
class c_tag_resource_cache_file_reader;
class c_tag_resource_cache_file_datum_handler;
class c_tag_resource_cache_file_location_handler;
class c_tag_resource_runtime_active_set;
class c_tag_resource_cache_file_prefetch_set;
class c_tag_resource_page_range_allocator;
class c_tag_resource_cache_thread_lock_lock_freeish;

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

