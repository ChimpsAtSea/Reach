#include <algorithm>
#include <ppcintrinsics.h>

#include "omaha\cseries\cseries.h"
#include "core\corelib\cseries\cseries_asserts.h"
#include "core\corelib\cseries\cseries_events.h"
#include "foundation\baselib\errors\output\output_globals.h"
#include "omaha\memory\wrapped_arrays.h"
#include "omaha\scenario\scenario.h"
#include "omaha\tag_files\tag_file_index.h"
#include "omaha\tag_files\tag_files.h"
#include "omaha\tag_files\tag_groups.h"
#include "omaha\tag_files\tag_file_group_instance_cache.h"

#pragma push_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\tag_files\\tag_file_group_instance_cache.cpp"

c_tag_file_group_instance_cache::c_tag_file_group_instance_cache(
	c_allocation_interface * allocator,
	unsigned long entry_count,
	void const * tag_file_index,
	s_tag_file_index_accelerator const * accelerator) :
	m_allocator(allocator),
	m_tag_file_index(tag_file_index),
	m_accelerator(accelerator)
{
	c_wrapped_array<s_cache_entry> entries = allocate_wrapped_array<s_cache_entry>(m_allocator, entry_count);
	m_entries.initialize(entries, 0);
}

c_tag_file_group_instance_cache::~c_tag_file_group_instance_cache(void)
{
	c_section_thread_timer cleanup_timer;
	__int64 garbage_allocation_time = 0;
	__int64 total_open_time = 0;
	__int64 alloc_time_start = tag_groups_get_total_allocation_time();
	for (long index = 0; index < m_entries.count(); index++)
	{
		s_cache_entry * entry = m_entries.get_element(index);
		if (entry->cached_instance.instance_block.count != 0)
		{
			if (false)
			{
				s_tag_file_index_entry index_entry;
				if (tag_file_index_lookup_from_short_name_identifier(m_accelerator, entry->index, &index_entry))
				{
					output_debug("GARBAGE PREFETCH: %s.%s", index_entry.name, tag_group_get_name(index_entry.group_tag));
				}
			}
			garbage_allocation_time += entry->cached_instance.allocation_time;
			total_open_time += entry->cached_instance.open_time;
			tag_block_delete_all_elements_internal(&entry->cached_instance.instance_block, false, "instance_cache");
		}
	}
	__int64 cleanup_alloc_time = tag_groups_get_total_allocation_time();
	{
		static long event_category = -1;
		s_event_properties properties = { _event_message, 0, event_category };
		c_event_wrapper event_wrapper(&properties);
		if (event_query(&properties))
		{
			long category = event_wrapper.process(
				"tags:instance_cache: prefetch cleanup allocation time: %.2f ms",
				static_cast<double>(cleanup_alloc_time - alloc_time_start) / 49875.0);
			if (properties.category_index == -1)
			{
				event_store_category(category, &event_category);
			}
		}
	}
	{
		static long event_category = -1;
		s_event_properties properties = { _event_message, 0, event_category };
		c_event_wrapper event_wrapper(&properties);
		if (event_query(&properties))
		{
			long category = event_wrapper.process(
				"tags:instance_cache: prefetch garbage allocation time: %.2f ms",
				static_cast<double>(garbage_allocation_time) / 49875.0);
			if (properties.category_index == -1)
			{
				event_store_category(category, &event_category);
			}
		}
	}
	{
		static long event_category = -1;
		s_event_properties properties = { _event_message, 0, event_category };
		c_event_wrapper event_wrapper(&properties);
		if (event_query(&properties))
		{
			long category = event_wrapper.process(
				"tags:instance_cache: prefetch garbage open time: %.2f ms",
				static_cast<double>(total_open_time) / 49875.0);
			if (properties.category_index == -1)
			{
				event_store_category(category, &event_category);
			}
		}
	}
	c_wrapped_array<s_cache_entry> entries_array = make_wrapped_array(m_entries.begin(), m_entries.get_maximum_count());
	free_wrapped_array(m_allocator, &entries_array);
	cleanup_timer.mark("prefetch garbage cleanup");
}

void c_tag_file_group_instance_cache::add_group_instance_simple(
	s_tag_read_parameters * parameters,
	c_tag_file_read_backend * read_backend,
	c_tag_file_resource_backend * resource_backend,
	long entry_index,
	s_tag_group const * group,
	char const * path)
{
	if (!m_entries.full())
	{
		s_cache_entry entry;
		entry.index = entry_index;
		bool loaded = tag_load_new_from_backend(
			parameters,
			read_backend,
			resource_backend,
			false,
			&entry.cached_instance.open_result,
			&entry.cached_instance.unknown04,
			&entry.cached_instance.checksum,
			group,
			path,
			&entry.cached_instance.instance_block,
			NULL);
		if (loaded)
		{
			entry.valid = true;
			m_entries.new_element() = entry;
		}
	}
}

void c_tag_file_group_instance_cache::add_group_instance(
	s_tag_persist_parameters * persist_parameters,
	c_tag_file_read_interface * read_interface,
	long entry_index,
	e_tag_file_open_result open_result,
	bool unknown04,
	unsigned long checksum)
{
	if (!m_entries.full())
	{
		bool read_succeeded;
		s_cache_entry entry;
		entry.index = entry_index;
		entry.cached_instance.open_result = open_result;
		entry.cached_instance.unknown04 = unknown04;
		entry.cached_instance.checksum = checksum;
		unsigned __int64 initial_allocation_time = tag_groups_get_total_allocation_time();
		unsigned __int64 initial_open_time = __mftb();
		read_succeeded = tag_file_read_into_block(persist_parameters, read_interface, false, &entry.cached_instance.instance_block);
		if (read_succeeded)
		{
			entry.cached_instance.allocation_time = tag_groups_get_total_allocation_time() - initial_allocation_time;
			entry.cached_instance.open_time = __mftb() - initial_open_time;
			entry.valid = true;
			m_entries.new_element() = entry;
		}
	}
}

void c_tag_file_group_instance_cache::finished_prefetching(void)
{
	std::sort(m_entries.begin(), m_entries.end(), c_cache_entry_compare());
}

bool c_tag_file_group_instance_cache::get_group_instance(
	long entry_index,
	s_tag_file_group_cached_instance * out_cached_instance)
{
	bool found = false;
	s_cache_entry * entry = std::lower_bound(m_entries.begin(), m_entries.end(), entry_index, c_cache_entry_compare());
	if (entry != m_entries.end() && entry->index == entry_index && entry->valid)
	{
		assert_tag_debug_untracked_jul_11_2011(194, (entry->cached_instance.instance_block.definition!=NULL) == (entry->valid));
		*out_cached_instance = entry->cached_instance;
		entry->cached_instance = s_tag_file_group_cached_instance();
		entry->valid = false;
		found = true;
	}
	return found;
}

#pragma pop_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
