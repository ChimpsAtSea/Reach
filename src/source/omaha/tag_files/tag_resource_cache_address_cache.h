#pragma once
#ifndef __TAG_RESOURCE_CACHE_ADDRESS_CACHE_H__
#define __TAG_RESOURCE_CACHE_ADDRESS_CACHE_H__

/* ---------- headers */

#include "omaha\memory\wrapped_arrays.h"

/* ---------- constants */

/* ---------- definitions */

class c_allocation_interface;
class c_tag_resource_cache_file_access_cache;
class c_tag_resource_address_cache;

class c_tag_resource_address_cache_control_interface
{
public:
	void publish_resource_address(long resource_handle, unsigned __int64 resource_snapshot, void * address);
	void staleify_resource_address(long resource_handle);
	bool resource_address_published(long resource_handle);
	void clear_demanded_flags(void);
	void mark_demanded_resource(long resource_handle);
	bool is_resource_demanded(long resource_handle);
	void mark_required_resource(long resource_handle);
	void mark_unrequired_resource(long resource_handle);
	c_wrapped_flags const & get_published_resource_flags(void);

private:
	friend class c_tag_resource_address_cache;
	void initialize_for_new_map(c_tag_resource_address_cache * address_cache);
	void dispose_from_old_map(void);

	c_tag_resource_address_cache * m_address_cache;
};

class c_tag_resource_address_cache
{
public:
	struct s_cached_resource_state
	{
		long external_handle;
		void const * required_address;
		void const * optional_address;
		long unknown0c[2];
	};

	struct s_published_resources_state
	{
		c_tag_resource_cache_file_access_cache const * access_cache;
		c_wrapped_flags published_flags;
		c_wrapped_flags required_flags;
		c_wrapped_flags ready_flags;
		bool active;
	};

	void allocate_storage(unsigned long external_resource_count, unsigned long internal_resource_count, unsigned long published_cache_count, c_allocation_interface * allocator);
	void initialize_for_new_map(unsigned long external_resource_count, unsigned long internal_resource_count, unsigned long published_cache_count, c_allocation_interface * allocator);
	void free_storage(void);
	void dispose_from_old_map(void);
	void initialize_resource_address(long resource_handle, void * resource_address);
	void dispose_resource_address(long resource_handle, void const * resource_address);
	void activate_resource_address(long resource_handle, unsigned __int64 resource_snapshot, void const * address);
	void staleify_resource_address(long resource_handle);
	bool any_unlocked_resources_possibly_published(void) const;
	bool is_block_published(long resource_handle) const;
	bool is_resource_published(long resource_handle) const;
	c_wrapped_flags const & get_available_resource_flags(void) const;
	bool is_resource_address_ready(long resource_handle) const;
	void mark_required_resource(long internal_resource_handle);
	void mark_unrequired_resource(long internal_resource_handle);
	void clear_demanded_flags(void);
	void mark_demanded_resource(long resource_handle);
	bool is_external_resource_demanded(long resource_handle) const;
	void populate_access_cache(c_tag_resource_cache_file_access_cache * access_cache, bool optional_resources);
	void verify_all_required_resources_are_available(c_tag_resource_cache_file_access_cache const * access_cache);
	void purge_access_cache(c_tag_resource_cache_file_access_cache const * access_cache);
	c_tag_resource_address_cache_control_interface * get_controller_interface(void);

private:
	bool is_block_index_locked(long resource_handle) const;
	bool is_resource_address_locked(long resource_handle) const;
	s_published_resources_state * find_or_add_cached_published_state(c_tag_resource_cache_file_access_cache const * access_cache);
	s_published_resources_state * find_cached_published_state(c_tag_resource_cache_file_access_cache const * access_cache);
	s_published_resources_state * find_cached_published_state_internal(c_tag_resource_cache_file_access_cache const * access_cache);

	c_tag_resource_address_cache_control_interface m_control_interface;
	c_wrapped_array<s_cached_resource_state> m_cached_access_datums;
	c_wrapped_array<unsigned __int64> m_cached_published_snapshots;
	c_wrapped_flags m_ready_flags;
	c_wrapped_flags m_required_flags;
	c_wrapped_flags m_demanded_flags;
	unsigned char m_reserved2c[8];
	c_wrapped_array<s_published_resources_state> m_published_resources;
	void * m_allocation_base;
	c_allocation_interface * m_allocator;
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __TAG_RESOURCE_CACHE_ADDRESS_CACHE_H__

