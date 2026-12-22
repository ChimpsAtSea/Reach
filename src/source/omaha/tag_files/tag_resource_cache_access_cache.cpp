/* ---------- headers */

#include <algorithm>

#include "omaha/cseries/cseries.h"
#include "core/corelib/cseries/cseries_asserts.h"
#include "omaha/memory/contiguous_allocation.h"
#include "omaha/tag_files/tag_resource_cache_access_cache.h"
#include "omaha/tag_files/tag_resource_cache_access_cache_inlines.h"
#include "foundation/baselib/memory/allocation_interface.h"

#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\tag_files\\tag_resource_cache_access_cache.cpp"

/* ---------- constants */

/* ---------- definitions */

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

void c_tag_resource_cache_file_access_cache::allocate_storage(unsigned long count, c_allocation_interface * allocator)
{
	m_allocator = allocator;
	s_allocation_description_holder allocation_descriptions[4] =
	{
		make_allocation_description(m_cached_resources, count),
		make_allocation_description(m_cached_resource_handles, count),
		make_allocation_description(m_cached_resource_snapshots, count),
		make_allocation_description(m_cached_resource_access_state, count)
	};
	if (allocate_list_contiguous(__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 39, m_allocator, allocation_descriptions, "tag resource access cache", &m_allocation_base, NULL))
	{
	}
	else
	{
		debug_notify_out_of_memory(__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 45);
		assert_tag_debug_untracked_jul_11_2011(45, false);
	}
}

void c_tag_resource_cache_file_access_cache::initialize(unsigned long count, c_allocation_interface * allocator)
{
}

void c_tag_resource_cache_file_access_cache::free_storage(void)
{
	m_cached_resource_access_state.clear();
	m_cached_resource_handles.clear();
	m_cached_resources.clear();
	m_allocator->deallocate(m_allocation_base, __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 65);
}

void c_tag_resource_cache_file_access_cache::dispose(void)
{
}

void c_tag_resource_cache_file_access_cache::clear(void)
{
	s_tag_resource_access_datum default_datum = { NULL };
	m_cached_resources.set_all(default_datum);
	m_cached_resource_handles.set_all(NONE);
	m_cached_resource_snapshots.set_all(static_cast<unsigned __int64>(-1));
	c_flags<e_tag_resource_access_state_bit, unsigned long, k_number_of_tag_resource_access_state_bits> default_flags;
	m_cached_resource_access_state.set_all(default_flags);
}

void c_tag_resource_cache_file_access_cache::set_resource(long external_resource_handle, unsigned __int64 snapshot, void * resource_data)
{
	assert_tag_debug_untracked_jul_11_2011(95, resource_data);
	assert_tag_debug_untracked_jul_11_2011(96, external_resource_handle!=NONE);
	long cached_resource_index = external_resource_handle & 0xFFFF;
	assert_tag_debug_untracked_jul_11_2011(100, m_cached_resource_handles[cached_resource_index]==NONE || m_cached_resource_handles[cached_resource_index]==external_resource_handle);
	s_tag_resource_access_datum * cached_resource = &m_cached_resources[cached_resource_index];
	cached_resource->resource_data = resource_data;
	m_cached_resource_handles[cached_resource_index] = external_resource_handle;
	m_cached_resource_snapshots[cached_resource_index] = snapshot;
}

void c_tag_resource_cache_file_access_cache::clear_resource(long external_resource_handle)
{
	assert_tag_debug_untracked_jul_11_2011(113, external_resource_handle!=NONE);
	long cached_resource_index = external_resource_handle & 0xFFFF;
	assert_tag_debug_untracked_jul_11_2011(117, m_cached_resource_handles[cached_resource_index]==NONE || m_cached_resource_handles[cached_resource_index]==external_resource_handle);
	m_cached_resource_handles[cached_resource_index] = NONE;
	m_cached_resource_snapshots[cached_resource_index] = static_cast<unsigned __int64>(-1);
}

void c_tag_resource_cache_file_access_cache::set_resource_flag(long external_resource_handle, e_tag_resource_access_state_bit flag)
{
	assert_tag_debug_untracked_jul_11_2011(128, external_resource_handle!=NONE);
	long cached_resource_index = external_resource_handle & 0xFFFF;
	m_cached_resource_access_state[cached_resource_index].set(flag, true);
}
