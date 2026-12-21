/* ---------- headers */

#include <algorithm>

#include "omaha\tag_files\tag_resource_cache_address_cache.h"

#include "omaha\cseries\cseries.h"
#include "core\corelib\cseries\cseries_asserts.h"
#include "omaha\cseries\cseries_strings.h"
#include "omaha\memory\contiguous_allocation.h"
#include "omaha\memory\wrapped_arrays.h"
#include "omaha\tag_files\tag_field_locator.h"
#include "omaha\tag_files\tag_resource_cache_access_cache.h"
#include "omaha\tag_files\tag_resource_cache_external_access.h"
#include "foundation\baselib\memory\allocation_interface.h"

#pragma push_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\tag_files\\tag_resource_cache_address_cache.cpp"

void c_tag_resource_address_cache::allocate_storage(
	unsigned long external_resource_count,
	unsigned long internal_resource_count,
	unsigned long published_cache_count,
	c_allocation_interface * allocator)
{
	unsigned long external_flag_count = external_resource_count * 2;
	unsigned long req_count = internal_resource_count + 1;
	m_allocator = allocator;
	c_basic_buffer<void> optional_bits_buffer;
	c_basic_buffer<void> required_flags_buffer;
	s_allocation_description_holder descriptions[8] =
	{
		make_allocation_description(m_cached_access_datums, external_resource_count),
		make_allocation_description(m_cached_published_snapshots, external_flag_count),
		make_allocation_description(m_published_resources, published_cache_count),
		make_allocation_description(optional_bits_buffer, external_flag_count * (published_cache_count * 2), 2),
		make_allocation_description(required_flags_buffer, internal_resource_count * published_cache_count, 2),
		make_allocation_description(m_ready_flags, external_flag_count),
		make_allocation_description(m_required_flags, external_flag_count),
		make_allocation_description(m_demanded_flags, external_resource_count),
	};
	bool allocation_success = allocate_list_contiguous(
		__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__,
		59,
		allocator,
		descriptions,
		"tag resource address cache",
		&m_allocation_base,
		NULL);
	assert_tag_debug_untracked_jul_11_2011(60, allocation_success);
	unsigned long optional_dword_stride = ((external_flag_count + 31) >> 5) * 4;
	unsigned long internal_stride = ((req_count + 31) >> 5) * 4;
	for (long cache_index = 0; static_cast<unsigned long>(cache_index) < published_cache_count; cache_index++)
	{
		m_published_resources[cache_index].access_cache = NULL;
		m_published_resources[cache_index].active = false;
		m_published_resources[cache_index].published_flags.set_bits(c_basic_buffer<void>(optional_bits_buffer, (cache_index * 2) * optional_dword_stride, optional_dword_stride), external_flag_count);
		m_published_resources[cache_index].ready_flags.set_bits(c_basic_buffer<void>(optional_bits_buffer, (cache_index * 2 + 1) * optional_dword_stride, optional_dword_stride), external_flag_count);
		m_published_resources[cache_index].required_flags.set_bits(c_basic_buffer<void>(required_flags_buffer, internal_stride * cache_index, internal_stride), req_count);
	}
}

void c_tag_resource_address_cache::initialize_for_new_map(
	unsigned long external_resource_count,
	unsigned long internal_resource_count,
	unsigned long published_cache_count,
	c_allocation_interface * allocator)
{
	m_ready_flags.clear();
	m_required_flags.clear();
	m_demanded_flags.clear();
	s_cached_resource_state default_state = { NONE, NULL, NULL };
	m_cached_access_datums.set_all(default_state);
	unsigned __int64 empty_snapshot = static_cast<unsigned __int64>(-1);
	m_cached_published_snapshots.set_all(empty_snapshot);
	m_control_interface.initialize_for_new_map(this);
}

void c_tag_resource_address_cache::free_storage(void)
{
	m_cached_access_datums.set_elements(NULL, 0);
	m_published_resources.set_elements(NULL, 0);
	m_ready_flags.set_bits(NULL, 0);
	m_demanded_flags.set_bits(NULL, 0);
	m_allocator->deallocate(m_allocation_base, __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 107);
	m_allocation_base = NULL;
}

void c_tag_resource_address_cache::dispose_from_old_map(void)
{
	m_control_interface.dispose_from_old_map();
}

void c_tag_resource_address_cache::initialize_resource_address(long resource_handle, void * resource_address)
{
	long external_resource_handle = tag_resource_cache_handle_get_external_handle(resource_handle);
	long external_absolute_index = external_resource_handle & 0xFFFF;
	if (tag_resource_cache_handle_is_optional(resource_handle))
	{
		assert_tag_debug_untracked_jul_11_2011(132, m_cached_access_datums[external_absolute_index].optional_address==NULL);
		m_cached_access_datums[external_absolute_index].optional_address = resource_address;
	}
	else
	{
		assert_tag_debug_untracked_jul_11_2011(137, m_cached_access_datums[external_absolute_index].required_address==NULL);
		m_cached_access_datums[external_absolute_index].required_address = resource_address;
	}
	m_cached_access_datums[external_absolute_index].external_handle = external_resource_handle;
}

void c_tag_resource_address_cache::dispose_resource_address(long resource_handle, void const * resource_address)
{
	long external_resource_handle = tag_resource_cache_handle_get_external_handle(resource_handle);
	long external_absolute_index = external_resource_handle & 0xFFFF;
	assert_tag_debug_untracked_jul_11_2011(153, external_resource_handle==m_cached_access_datums[external_absolute_index].external_handle);
	assert_tag_debug_untracked_jul_11_2011(154, !is_resource_address_ready(resource_handle));
	assert_tag_debug_untracked_jul_11_2011(155, !is_resource_address_locked(resource_handle));
	if (tag_resource_cache_handle_is_optional(resource_handle))
	{
		assert_tag_debug_untracked_jul_11_2011(159, m_cached_access_datums[external_absolute_index].optional_address==resource_address);
		m_cached_access_datums[external_absolute_index].optional_address = NULL;
	}
	else
	{
		assert_tag_debug_untracked_jul_11_2011(164, m_cached_access_datums[external_absolute_index].required_address==resource_address);
		m_cached_access_datums[external_absolute_index].required_address = NULL;
	}
	mark_unrequired_resource(resource_handle);
}

union u_resource_snapshot
{
	unsigned __int64 raw;
	struct
	{
		unsigned __int64 high_bits : 34;
		unsigned __int64 resource_index : 15;
		unsigned __int64 truncated_resource_salt : 15;
	} exploded_state;
};

void c_tag_resource_address_cache::activate_resource_address(long resource_handle, unsigned __int64 resource_snapshot, void const * address)
{
	long external_resource_handle = tag_resource_cache_handle_get_external_handle(resource_handle);
	long external_absolute_index = external_resource_handle & 0xFFFF;
	long internal_absolute_index = resource_handle & 0xFFFF;
	if (tag_resource_cache_handle_is_optional(resource_handle))
	{
		assert_tag_debug_untracked_jul_11_2011(184, m_cached_access_datums[external_absolute_index].optional_address==address);
	}
	else
	{
		assert_tag_debug_untracked_jul_11_2011(188, m_cached_access_datums[external_absolute_index].required_address==address);
	}
	{
		u_resource_snapshot verify_snapshot;
		verify_snapshot.raw = resource_snapshot;
		assert_tag_debug_untracked_jul_11_2011(194, verify_snapshot.exploded_state.resource_index==external_absolute_index);
		unsigned short external_resource_identifier = static_cast<unsigned short>(external_resource_handle >> 16);
		assert_tag_debug_untracked_jul_11_2011(196, (verify_snapshot.exploded_state.truncated_resource_salt&external_resource_identifier)==verify_snapshot.exploded_state.truncated_resource_salt);
	}
	assert_tag_debug_untracked_jul_11_2011(200, m_cached_access_datums[external_absolute_index].external_handle==external_resource_handle);
	m_ready_flags.set(internal_absolute_index, true);
	m_cached_published_snapshots[internal_absolute_index] = resource_snapshot;
	assert_tag_debug_untracked_jul_11_2011(203, is_resource_address_ready(resource_handle));
}

void c_tag_resource_address_cache::staleify_resource_address(long resource_handle)
{
	long external_resource_handle = tag_resource_cache_handle_get_external_handle(resource_handle);
	long external_absolute_index = external_resource_handle & 0xFFFF;
	long internal_absolute_index = resource_handle & 0xFFFF;
	assert_tag_debug_untracked_jul_11_2011(215, m_cached_access_datums[external_absolute_index].external_handle==external_resource_handle);
	m_ready_flags.set(internal_absolute_index, false);
	m_cached_published_snapshots[internal_absolute_index] = static_cast<unsigned __int64>(-1);
	assert_tag_debug_untracked_jul_11_2011(218, !is_resource_address_ready(resource_handle));
}

bool c_tag_resource_address_cache::any_unlocked_resources_possibly_published(void) const
{
	long active_count = 0;
	for (long index = 0; index < m_published_resources.count(); index++)
	{
		if (m_published_resources[index].active)
		{
			active_count++;
		}
	}
	return active_count > 1;
}

bool c_tag_resource_address_cache::is_block_published(long resource_handle) const
{
	return is_block_index_locked(resource_handle);
}

bool c_tag_resource_address_cache::is_resource_published(long resource_handle) const
{
	return is_resource_address_locked(resource_handle);
}

c_wrapped_flags const & c_tag_resource_address_cache::get_available_resource_flags(void) const
{
	return m_ready_flags;
}

bool c_tag_resource_address_cache::is_resource_address_ready(long resource_handle) const
{
	long internal_absolute_index = resource_handle & 0xFFFF;
	return m_ready_flags.test(internal_absolute_index);
}

bool c_tag_resource_address_cache::is_block_index_locked(long resource_handle) const
{
	bool locked = false;
	long external_absolute_index = resource_handle & 0xFFFF;
	for (long index = 0; !locked && index < m_published_resources.count(); index++)
	{
		locked = m_published_resources[index].active && m_published_resources[index].required_flags.test(external_absolute_index);
	}
	return locked;
}

bool c_tag_resource_address_cache::is_resource_address_locked(long resource_handle) const
{
	bool locked = false;
	long internal_absolute_index = resource_handle & 0xFFFF;
	for (long index = 0; !locked && index < m_published_resources.count(); index++)
	{
		locked = m_published_resources[index].active && m_published_resources[index].published_flags.test(internal_absolute_index);
	}
	return locked;
}

void c_tag_resource_address_cache::mark_required_resource(long internal_resource_handle)
{
	assert_tag_debug_untracked_jul_11_2011(300, !tag_resource_cache_handle_is_optional(internal_resource_handle));
	m_required_flags.set(internal_resource_handle & 0xFFFF, true);
}

void c_tag_resource_address_cache::mark_unrequired_resource(long internal_resource_handle)
{
	m_required_flags.set(internal_resource_handle & 0xFFFF, false);
}

void c_tag_resource_address_cache::clear_demanded_flags(void)
{
	m_demanded_flags.clear();
}

void c_tag_resource_address_cache::mark_demanded_resource(long resource_handle)
{
	m_demanded_flags.set(resource_handle & 0xFFFF, true);
}

bool c_tag_resource_address_cache::is_external_resource_demanded(long resource_handle) const
{
	return m_demanded_flags.test(resource_handle & 0xFFFF);
}

void c_tag_resource_address_cache::populate_access_cache(
	c_tag_resource_cache_file_access_cache * access_cache,
	bool optional_resources)
{
	access_cache->clear();
	s_published_resources_state * cached_state = find_or_add_cached_published_state(access_cache);
	cached_state->active = true;
	cached_state->published_flags.clear();
	cached_state->ready_flags.clear();
	cached_state->required_flags.clear();
	for (s_cached_resource_state * cursor = m_cached_access_datums.begin(), * last = m_cached_access_datums.end(); cursor < last; cursor++)
	{
		if (cursor->external_handle != NONE)
		{
			long external_resource_handle = cursor->external_handle;
			long optional_internal_handle = tag_resource_cache_make_internal_handle(cursor->external_handle, true);
			long required_resource_handle = tag_resource_cache_make_internal_handle(cursor->external_handle, false);
			bool optional_state_ready = is_resource_address_ready(optional_internal_handle);
			if (optional_resources || !optional_state_ready)
			{
				if (is_resource_address_ready(required_resource_handle))
				{
					long required_index = required_resource_handle & 0xFFFF;
					cached_state->ready_flags.set(required_index, true);
					cached_state->published_flags.set(required_index, true);
					access_cache->set_resource(cursor->external_handle, m_cached_published_snapshots[required_index], const_cast<void *>(cursor->required_address));
				}
			}
			else
			{
				long required_index = required_resource_handle & 0xFFFF;
				long opt_index = optional_internal_handle & 0xFFFF;
				cached_state->ready_flags.set(required_index, true);
				cached_state->published_flags.set(required_index, true);
				cached_state->published_flags.set(opt_index, true);
				access_cache->set_resource(cursor->external_handle, m_cached_published_snapshots[opt_index], const_cast<void *>(cursor->optional_address));
			}
			if (optional_state_ready)
			{
				access_cache->set_resource_flag(external_resource_handle, _tag_resource_access_state_unknown0);
			}
			if (is_external_resource_demanded(external_resource_handle))
			{
				access_cache->set_resource_flag(external_resource_handle, _tag_resource_access_state_unknown1);
			}
		}
	}
}

void c_tag_resource_address_cache::verify_all_required_resources_are_available(c_tag_resource_cache_file_access_cache const * access_cache)
{
	s_published_resources_state * resources_state = find_cached_published_state(access_cache);
	assert_tag_debug_untracked_jul_11_2011(403, resources_state->active);
	if (!bit_vector_is_subset_of(m_required_flags, m_ready_flags))
	{
		for (long absolute_resource_index = 0; absolute_resource_index < m_required_flags.bit_count(); absolute_resource_index++)
		{
			if (m_required_flags.test(absolute_resource_index) && !m_ready_flags.test(absolute_resource_index))
			{
				vassert_tag_debug_untracked_jul_11_2011(410, false, c_string_builder("absolute_resource_index is %d", absolute_resource_index));
			}
		}
	}
	if (!bit_vector_is_subset_of(m_required_flags, resources_state->ready_flags))
	{
		for (long absolute_resource_index = 0; absolute_resource_index < m_required_flags.bit_count(); absolute_resource_index++)
		{
			if (m_required_flags.test(absolute_resource_index) && !resources_state->ready_flags.test(absolute_resource_index))
			{
				long dummy = 0;
				dummy = dummy;
			}
		}
		halt_tag_debug_untracked_jul_11_2011(426, "asdf");
	}
}

void c_tag_resource_address_cache::purge_access_cache(c_tag_resource_cache_file_access_cache const * access_cache)
{
	s_published_resources_state * resources_state = find_cached_published_state(access_cache);
	resources_state->active = false;
}

c_tag_resource_address_cache::s_published_resources_state * c_tag_resource_address_cache::find_or_add_cached_published_state(c_tag_resource_cache_file_access_cache const * access_cache)
{
	s_published_resources_state * resources_state = find_cached_published_state_internal(access_cache);
	if (resources_state == NULL)
	{
		resources_state = find_cached_published_state_internal(NULL);
		assert_tag_debug_untracked_jul_11_2011(449, resources_state);
		resources_state->access_cache = access_cache;
		assert_tag_debug_untracked_jul_11_2011(452, resources_state==find_cached_published_state_internal(access_cache));
	}
	return resources_state;
}

c_tag_resource_address_cache::s_published_resources_state * c_tag_resource_address_cache::find_cached_published_state(c_tag_resource_cache_file_access_cache const * access_cache)
{
	s_published_resources_state * resources_state = find_cached_published_state_internal(access_cache);
	assert_tag_debug_untracked_jul_11_2011(462, resources_state);
	return resources_state;
}

c_tag_resource_address_cache::s_published_resources_state * c_tag_resource_address_cache::find_cached_published_state_internal(c_tag_resource_cache_file_access_cache const * access_cache)
{
	s_published_resources_state * result = NULL;
	for (long index = 0; index < m_published_resources.count(); index++)
	{
		s_published_resources_state * candidate = m_published_resources.get_element(index);
		if (candidate->access_cache == access_cache)
		{
			result = candidate;
			break;
		}
	}
	return result;
}

c_tag_resource_address_cache_control_interface * c_tag_resource_address_cache::get_controller_interface(void)
{
	return &m_control_interface;
}

void c_tag_resource_address_cache_control_interface::initialize_for_new_map(c_tag_resource_address_cache * address_cache)
{
	m_address_cache = address_cache;
}

void c_tag_resource_address_cache_control_interface::dispose_from_old_map(void)
{
	m_address_cache = NULL;
}

void c_tag_resource_address_cache_control_interface::publish_resource_address(long resource_handle, unsigned __int64 resource_snapshot, void * address)
{
	assert_tag_debug_untracked_jul_11_2011(509, m_address_cache);
	m_address_cache->activate_resource_address(resource_handle, resource_snapshot, address);
}

void c_tag_resource_address_cache_control_interface::staleify_resource_address(long resource_handle)
{
	assert_tag_debug_untracked_jul_11_2011(518, m_address_cache);
	m_address_cache->staleify_resource_address(resource_handle);
}

bool c_tag_resource_address_cache_control_interface::resource_address_published(long resource_handle)
{
	assert_tag_debug_untracked_jul_11_2011(527, m_address_cache);
	return m_address_cache->is_resource_address_ready(resource_handle);
}

void c_tag_resource_address_cache_control_interface::clear_demanded_flags(void)
{
	assert_tag_debug_untracked_jul_11_2011(534, m_address_cache);
	m_address_cache->clear_demanded_flags();
}

void c_tag_resource_address_cache_control_interface::mark_demanded_resource(long resource_handle)
{
	assert_tag_debug_untracked_jul_11_2011(542, m_address_cache);
	m_address_cache->mark_demanded_resource(resource_handle);
}

bool c_tag_resource_address_cache_control_interface::is_resource_demanded(long resource_handle)
{
	assert_tag_debug_untracked_jul_11_2011(550, m_address_cache);
	return m_address_cache->is_external_resource_demanded(resource_handle);
}

void c_tag_resource_address_cache_control_interface::mark_required_resource(long resource_handle)
{
	assert_tag_debug_untracked_jul_11_2011(557, m_address_cache);
	m_address_cache->mark_required_resource(resource_handle);
}

void c_tag_resource_address_cache_control_interface::mark_unrequired_resource(long resource_handle)
{
	assert_tag_debug_untracked_jul_11_2011(565, m_address_cache);
	m_address_cache->mark_unrequired_resource(resource_handle);
}

c_wrapped_flags const & c_tag_resource_address_cache_control_interface::get_published_resource_flags(void)
{
	assert_tag_debug_untracked_jul_11_2011(573, m_address_cache);
	return m_address_cache->get_available_resource_flags();
}

#pragma pop_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
