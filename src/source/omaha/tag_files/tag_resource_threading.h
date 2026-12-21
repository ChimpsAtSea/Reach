#pragma once
#ifndef __TAG_RESOURCE_THREADING_H__
#define __TAG_RESOURCE_THREADING_H__

/* ---------- headers */

#include "omaha\memory\wrapped_arrays.h"
#include "foundation\baselib\multithreading\datatypes\read_write_lock.h"
#include "omaha\tag_files\tag_resource_cache_access_cache.h"
#include "omaha\tag_files\tag_resource_cache_thread_lock.h"
#include "omaha\tag_files\tag_resource_internals.h"

/* ---------- constants */

enum e_registered_threads
{
	k_registered_thread_none = -1,
	_registered_thread_main = 1,
	_registered_thread_render = 2,
	_registered_thread_async_io = 3,
	k_registered_thread_count = 17,
};

/* ---------- definitions */

struct s_resource_access_cookie;

class c_tag_resource_thread_access
{
public:
	bool resource_available(long resource_handle);
	bool resource_test_access_state(long resource_handle, e_tag_resource_access_state_bit bit);
	void * get_resource_data(long resource_handle);
	void * try_to_get_resource_data(long resource_handle);
	unsigned __int64 get_resource_snapshot(long resource_handle);
	bool all_resource_snapshots_valid(c_wrapped_array<unsigned __int64 const> snapshots);

	void initialize(void);
	static void dispose(void);
	void initialize_for_new_map(c_tag_resource_cache_thread_lock_lock_freeish volatile * resource_thread_access_lock);
	void dispose_from_old_map(void);
	bool current_thread_has_access(void) const;
	void lock_for_current_thread(void);
	void unlock_for_current_thread(void);
	s_resource_access_cookie * unlock_access_for_current_thread_dpc(void);
	bool locked_for_current_thread_UGLY(void);
	void unlock_usage_for_current_thread(s_resource_access_cookie * cookie);

private:
	static e_registered_threads get_current_thread_index(void);
	c_tag_resource_cache_file_access_cache * get_current_thread_access_cache(void);
	s_resource_access_cookie * unlock_access_for_current_thread_internal(bool allocate_dpc);

	long m_per_thread_lock_counts_storage[k_registered_thread_count];
	c_tag_resource_cache_file_access_cache * m_per_thread_access_cache_storage[k_registered_thread_count];
	c_wrapped_array<long> m_per_thread_acquired_access_cache;
	c_wrapped_array<c_tag_resource_cache_file_access_cache *> m_per_thread_access_cache;
	c_read_write_lock m_read_write_lock;
	c_tag_resource_cache_thread_lock_lock_freeish volatile * m_resource_thread_access_lock;
};

class c_thread_safeish_tag_resource_cache
{
public:
	void * get_resource_data(long resource_handle);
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

private:
	c_tag_resource_cache_new * get_resource_cache(void)
	{
		return &m_resource_cache;
	}

	c_tag_resource_thread_access * get_thread_access(void)
	{
		return this != NULL ? &m_thread_access : NULL;
	}

	void report_unavailable_resource(long resource_handle);

	c_tag_resource_cache_new m_resource_cache;
	c_tag_resource_thread_access m_thread_access;
};

/* ---------- prototypes */

extern e_registered_threads get_current_thread_cache_context(void);

/* ---------- globals */

/* ---------- public code */

#endif // __TAG_RESOURCE_THREADING_H__

