#ifndef __TAG_RESOURCE_CACHE_ACCESS_CACHE_INLINES_H__
#define __TAG_RESOURCE_CACHE_ACCESS_CACHE_INLINES_H__
#pragma once

/* ---------- headers */

#pragma push_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\tag_files\\tag_resource_cache_access_cache_inlines.h"

/* ---------- constants */

/* ---------- definitions */

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

bool c_tag_resource_cache_file_access_cache::cached_resource_available(long resource_handle) const
{
	bool available = false;
	if (resource_handle != NONE)
	{
		long cached_resource_index = resource_handle & 0xFFFF;
		assert_tag_debug_untracked_jul_11_2011(24, m_cached_resource_handles[cached_resource_index]==resource_handle || m_cached_resource_handles[cached_resource_index]==NONE);
		available = m_cached_resource_handles[cached_resource_index] != NONE;
	}
	return available;
}

bool c_tag_resource_cache_file_access_cache::cached_resource_test_access_state(long resource_handle, e_tag_resource_access_state_bit bit) const
{
	bool result = false;
	if (resource_handle != NONE)
	{
		long cached_resource_index = resource_handle & 0xFFFF;
		assert_tag_debug_untracked_jul_11_2011(42, m_cached_resource_handles[cached_resource_index]==resource_handle || m_cached_resource_handles[cached_resource_index]==NONE);
		result = m_cached_resource_access_state[cached_resource_index].test(bit);
	}
	return result;
}

void * c_tag_resource_cache_file_access_cache::get_cached_resource_data(long resource_handle) const
{
	assert_tag_debug_untracked_jul_11_2011(53, resource_handle!=NONE);
	long cached_resource_index = resource_handle & 0xFFFF;
	s_tag_resource_access_datum const * cached_resource = &m_cached_resources[cached_resource_index];
	assert_tag_debug_untracked_jul_11_2011(57, m_cached_resource_handles[cached_resource_index]==resource_handle);
	assert_tag_debug_untracked_jul_11_2011(58, cached_resource->resource_data);
	void * resource_data = cached_resource->resource_data;
	return resource_data;
}

void * c_tag_resource_cache_file_access_cache::try_to_get_cached_resource_data(long resource_handle) const
{
	void * result = NULL;
	if (resource_handle != NONE)
	{
		long cached_resource_index = resource_handle & 0xFFFF;
		if (m_cached_resource_handles[cached_resource_index] != NONE)
		{
			assert_tag_debug_untracked_jul_11_2011(75, m_cached_resource_handles[cached_resource_index]==resource_handle);
			s_tag_resource_access_datum const * cached_resource = &m_cached_resources[cached_resource_index];
			assert_tag_debug_untracked_jul_11_2011(78, cached_resource->resource_data);
			result = cached_resource->resource_data;
		}
	}
	return result;
}

unsigned __int64 c_tag_resource_cache_file_access_cache::get_cached_resource_snapshot(long resource_handle) const
{
	assert_tag_debug_untracked_jul_11_2011(89, resource_handle!=NONE);
	long cached_resource_index = resource_handle & 0xFFFF;
	assert_tag_debug_untracked_jul_11_2011(91, resource_handle==m_cached_resource_handles[cached_resource_index]);
	return m_cached_resource_snapshots[cached_resource_index];
}

bool c_tag_resource_cache_file_access_cache::all_resource_snapshots_valid(c_wrapped_array<unsigned __int64 const> const snapshots) const
{
	bool result = true;
	for (long snapshot_index = 0, snapshot_count = snapshots.count(); snapshot_index < snapshot_count; snapshot_index++)
	{
		union
		{
			unsigned __int64 raw;
			struct
			{
				unsigned __int64 high_bits : 34;
				unsigned __int64 resource_index : 15;
				unsigned __int64 truncated_resource_salt : 15;
			} exploded_state;
		} snapshot;
		snapshot.raw = snapshots[snapshot_index];
		result = m_cached_resource_snapshots[static_cast<long>(snapshot.exploded_state.resource_index)] == snapshots[snapshot_index];
		if (!result)
		{
			break;
		}
	}
	return result;
}

#pragma pop_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")

#endif // __TAG_RESOURCE_CACHE_ACCESS_CACHE_INLINES_H__
