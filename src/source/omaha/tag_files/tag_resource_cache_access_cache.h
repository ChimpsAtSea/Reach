#pragma once
#ifndef __TAG_RESOURCE_CACHE_ACCESS_CACHE_H__
#define __TAG_RESOURCE_CACHE_ACCESS_CACHE_H__

/* ---------- headers */

#include "omaha/memory/static_arrays.h"
#include "omaha/memory/wrapped_arrays.h"

/* ---------- constants */

enum e_tag_resource_access_state_bit
{
	_tag_resource_access_state_unknown0 = 0,
	_tag_resource_access_state_unknown1 = 1,

	k_number_of_tag_resource_access_state_bits
};

/* ---------- definitions */

class c_allocation_interface;

struct s_tag_resource_access_datum
{
	void * resource_data;
};

class c_tag_resource_cache_file_access_cache
{
public:
	void allocate_storage(unsigned long count, c_allocation_interface * allocator);
	void initialize(unsigned long count, c_allocation_interface * allocator);
	void free_storage(void);
	void dispose(void);
	void clear(void);
	void set_resource(long external_resource_handle, unsigned __int64 snapshot, void * resource_data);
	void clear_resource(long external_resource_handle);
	void set_resource_flag(long external_resource_handle, e_tag_resource_access_state_bit flag);
	bool cached_resource_available(long resource_handle) const;
	bool cached_resource_test_access_state(long resource_handle, e_tag_resource_access_state_bit bit) const;
	void * get_cached_resource_data(long resource_handle) const;
	void * try_to_get_cached_resource_data(long resource_handle) const;
	unsigned __int64 get_cached_resource_snapshot(long resource_handle) const;
	bool all_resource_snapshots_valid(c_wrapped_array<unsigned __int64 const> const snapshots) const;

private:
	c_wrapped_array<unsigned __int64> m_cached_resource_snapshots;
	c_wrapped_array<s_tag_resource_access_datum> m_cached_resources;
	c_wrapped_array<long> m_cached_resource_handles;
	c_wrapped_array<c_flags<e_tag_resource_access_state_bit, unsigned long, k_number_of_tag_resource_access_state_bits> > m_cached_resource_access_state;
	c_allocation_interface * m_allocator;
	void * m_allocation_base;
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __TAG_RESOURCE_CACHE_ACCESS_CACHE_H__
