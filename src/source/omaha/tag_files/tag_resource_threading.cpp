/* ---------- headers */

#include <algorithm>

#include "omaha\tag_files\tag_resource_threading.h"

#include "omaha\cseries\cseries.h"
#include "core\corelib\cseries\cseries_asserts.h"
#include "omaha\cseries\cseries_strings.h"
#include "omaha\cseries\cseries_wrapped.h"
#include "omaha\memory\wrapped_arrays.h"
#include "foundation\baselib\datatypes\static_array.h"
#include "foundation\baselib\multithreading\datatypes\read_write_lock.h"
#include "omaha\multithreading\synchronization_spasm.h"
#include "omaha\tag_files\tag_resource_cache_access_cache.h"
#include "omaha\tag_files\tag_resource_cache_thread_lock.h"
#include "omaha\tag_files\tag_resource_internals.h"

#pragma push_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\tag_files\\tag_resource_threading_inlines.h"

e_registered_threads c_tag_resource_thread_access::get_current_thread_index(void)
{
	e_registered_threads thread_index = get_current_thread_cache_context();
	vassert_tag_debug_untracked_jul_11_2011(19, thread_index == _registered_thread_main || thread_index == _registered_thread_render || thread_index == _registered_thread_async_io, "I don't want to synchronize access to resources except for the main and render threads!");
	return thread_index;
}
c_tag_resource_cache_file_access_cache * c_tag_resource_thread_access::get_current_thread_access_cache(void)
{
	long thread_index = get_current_thread_cache_context();
	assert_tag_debug_untracked_jul_11_2011(34, m_per_thread_acquired_access_cache[thread_index]);
	c_tag_resource_cache_file_access_cache * result = m_per_thread_access_cache[thread_index];
	return result;
}

bool c_tag_resource_thread_access::resource_available(long resource_handle)
{
	c_tag_resource_cache_file_access_cache * access_cache = get_current_thread_access_cache();
	bool available = access_cache != NULL && access_cache->cached_resource_available(resource_handle);
	return available;
}

bool c_tag_resource_thread_access::resource_test_access_state(long resource_handle, e_tag_resource_access_state_bit bit)
{
	c_tag_resource_cache_file_access_cache * access_cache = get_current_thread_access_cache();
	bool result = access_cache != NULL && access_cache->cached_resource_test_access_state(resource_handle, bit);
	return result;
}

void * c_tag_resource_thread_access::get_resource_data(long resource_handle)
{
	c_tag_resource_cache_file_access_cache * resource_access_cache = get_current_thread_access_cache();
	assert_tag_debug_untracked_jul_11_2011(64, resource_access_cache);
	void * cached_data = resource_access_cache->get_cached_resource_data(resource_handle);
	return cached_data;
}

void * c_tag_resource_thread_access::try_to_get_resource_data(long resource_handle)
{
	c_tag_resource_cache_file_access_cache * resource_access_cache = get_current_thread_access_cache();
	assert_tag_debug_untracked_jul_11_2011(75, resource_access_cache);
	void * cached_data = resource_access_cache->try_to_get_cached_resource_data(resource_handle);
	return cached_data;
}

unsigned __int64 c_tag_resource_thread_access::get_resource_snapshot(long resource_handle)
{
	c_tag_resource_cache_file_access_cache * resource_access_cache = get_current_thread_access_cache();
	assert_tag_debug_untracked_jul_11_2011(86, resource_access_cache);
	return resource_access_cache->get_cached_resource_snapshot(resource_handle);
}

bool c_tag_resource_thread_access::all_resource_snapshots_valid(c_wrapped_array<unsigned __int64 const> snapshots)
{
	c_tag_resource_cache_file_access_cache * resource_access_cache = get_current_thread_access_cache();
	assert_tag_debug_untracked_jul_11_2011(95, resource_access_cache);
	return resource_access_cache->all_resource_snapshots_valid(snapshots);
}

void * c_thread_safeish_tag_resource_cache::get_resource_data(long resource_handle)
{
	if (!m_thread_access.resource_available(resource_handle))
	{
		report_unavailable_resource(resource_handle);
	}
	return get_thread_access()->get_resource_data(resource_handle);
}

#pragma pop_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")

#pragma push_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\tag_files\\tag_resource_threading.cpp"

void c_tag_resource_thread_access::initialize(void)
{
	m_read_write_lock.initialize_manual(
		g_omaha_critical_sections[_critical_section_tag_resource_thread_access],
		g_omaha_semaphores[_synchronization_semaphore_tag_resource_thread_access]);
	m_per_thread_acquired_access_cache = m_per_thread_lock_counts_storage;
	m_per_thread_access_cache = m_per_thread_access_cache_storage;
	m_per_thread_acquired_access_cache.set_all(0);
	m_per_thread_access_cache.set_all(NULL);
	m_resource_thread_access_lock = NULL;
}

void c_tag_resource_thread_access::dispose(void)
{
}

void c_tag_resource_thread_access::initialize_for_new_map(
	c_tag_resource_cache_thread_lock_lock_freeish volatile * resource_thread_access_lock)
{
	assert_tag_debug_untracked_jul_11_2011(43, resource_thread_access_lock);
	m_read_write_lock.write_lock();
	for (long thread_index = 0; thread_index < k_registered_thread_count; thread_index++)
	{
		assert_tag_debug_untracked_jul_11_2011(49, !m_per_thread_acquired_access_cache[thread_index]);
		assert_tag_debug_untracked_jul_11_2011(50, m_per_thread_access_cache[thread_index]==NULL);
	}
	assert_tag_debug_untracked_jul_11_2011(53, m_resource_thread_access_lock==NULL);
	m_resource_thread_access_lock = resource_thread_access_lock;
	m_read_write_lock.write_unlock();
}

void c_tag_resource_thread_access::dispose_from_old_map(void)
{
	m_read_write_lock.write_lock();
	for (long thread_index = 0; thread_index < k_registered_thread_count; thread_index++)
	{
		assert_tag_debug_untracked_jul_11_2011(68, !m_per_thread_acquired_access_cache[thread_index]);
		assert_tag_debug_untracked_jul_11_2011(69, m_per_thread_access_cache[thread_index]==NULL);
	}
	m_resource_thread_access_lock = NULL;
	m_read_write_lock.write_unlock();
}

bool c_tag_resource_thread_access::current_thread_has_access(void) const
{
	e_registered_threads thread_index = get_current_thread_index();
	return m_per_thread_acquired_access_cache[thread_index] != 0;
}

void c_tag_resource_thread_access::lock_for_current_thread(void)
{
	m_read_write_lock.read_lock();
	assert_tag_debug_untracked_jul_11_2011(90, m_resource_thread_access_lock);
	e_registered_threads thread_index = get_current_thread_index();
	assert_tag_debug_untracked_jul_11_2011(93, !m_per_thread_acquired_access_cache[thread_index]);
	m_per_thread_access_cache[thread_index] = m_resource_thread_access_lock->acquire_access_cache();
	m_per_thread_acquired_access_cache[thread_index] = 1;
}

void c_tag_resource_thread_access::unlock_for_current_thread(void)
{
	s_resource_access_cookie * cookie = unlock_access_for_current_thread_internal(false);
	unlock_usage_for_current_thread(cookie);
}

s_resource_access_cookie * c_tag_resource_thread_access::unlock_access_for_current_thread_dpc(void)
{
	return unlock_access_for_current_thread_internal(true);
}

bool c_tag_resource_thread_access::locked_for_current_thread_UGLY(void)
{
	return current_thread_has_access();
}

s_resource_access_cookie * c_tag_resource_thread_access::unlock_access_for_current_thread_internal(bool allocate_dpc)
{
	assert_tag_debug_untracked_jul_11_2011(136, m_resource_thread_access_lock);
	e_registered_threads thread_index = get_current_thread_index();
	assert_tag_debug_untracked_jul_11_2011(139, m_per_thread_acquired_access_cache[thread_index]);
	c_tag_resource_cache_file_access_cache * access_cache = m_per_thread_access_cache[thread_index];
	s_resource_access_cookie * cookie = reinterpret_cast<s_resource_access_cookie *>(access_cache);
	m_per_thread_acquired_access_cache[thread_index] = 0;
	m_per_thread_access_cache[thread_index] = NULL;
	m_resource_thread_access_lock->release_access_cache_access(access_cache, allocate_dpc);
	m_read_write_lock.read_unlock();
	return cookie;
}

void c_tag_resource_thread_access::unlock_usage_for_current_thread(s_resource_access_cookie * cookie)
{
	c_tag_resource_cache_file_access_cache * access_cache = reinterpret_cast<c_tag_resource_cache_file_access_cache *>(cookie);
	m_resource_thread_access_lock->release_access_cache(access_cache);
}

void c_thread_safeish_tag_resource_cache::initialize(void)
{
	get_resource_cache()->initialize();
	get_thread_access()->initialize();
}

void c_thread_safeish_tag_resource_cache::dispose(void)
{
	get_thread_access()->dispose();
	get_resource_cache()->dispose();
}

void c_thread_safeish_tag_resource_cache::load_required_data_only_blocking(c_io_result * result)
{
	vassert_tag_debug_untracked_jul_11_2011(183, !get_thread_access()->current_thread_has_access(), "do not try to load resources while you lock them!");
	get_resource_cache()->load_required_data_only_blocking(result);
}

void c_thread_safeish_tag_resource_cache::load_pending_data_only_blocking(c_io_result * result)
{
	vassert_tag_debug_untracked_jul_11_2011(190, !get_thread_access()->current_thread_has_access(), "do not try to load resources while you lock them!");
	get_resource_cache()->load_pending_data_only_blocking(result);
}

void c_thread_safeish_tag_resource_cache::update_required_data_assuming_incremental_changes(c_io_result * result)
{
	vassert_tag_debug_untracked_jul_11_2011(197, !get_thread_access()->current_thread_has_access(), "do not try to load resources while you lock them!");
	get_resource_cache()->update_required_data_assuming_incremental_changes(result);
}

void c_thread_safeish_tag_resource_cache::unload_everything(void)
{
	vassert_tag_debug_untracked_jul_11_2011(204, !get_thread_access()->current_thread_has_access(), "do not try to unload resources while you lock them!");
	get_resource_cache()->unload_everything();
}

void c_thread_safeish_tag_resource_cache::fall_on_sword(void)
{
	vassert_tag_debug_untracked_jul_11_2011(211, !get_thread_access()->current_thread_has_access(), "do not try to unload resources while you lock them!");
	get_resource_cache()->fall_on_sword();
}

void c_thread_safeish_tag_resource_cache::allocate_storage(
	unsigned long external_resource_count,
	unsigned long internal_resource_count,
	bool a3,
	c_allocation_interface * allocator)
{
	get_resource_cache()->allocate_storage(external_resource_count, internal_resource_count, a3, allocator);
}

bool c_thread_safeish_tag_resource_cache::initialize_for_new_map(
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
	c_tag_resource_page_range_allocator * page_range_allocator)
{
	c_status_value<bool, false> success(true);
	success = get_resource_cache()->initialize_for_new_map(
		external_resource_count,
		internal_resource_count,
		a3,
		listener,
		reader,
		datum_handler,
		location_handler,
		active_set,
		prefetch_set,
		allocator,
		page_range_allocator);
	get_thread_access()->initialize_for_new_map(get_resource_cache()->get_thread_access_lock());
	return success;
}

void c_thread_safeish_tag_resource_cache::prepare_for_disposal_from_old_map(void)
{
	get_thread_access()->dispose_from_old_map();
	get_resource_cache()->prepare_for_disposal_from_old_map();
}

void c_thread_safeish_tag_resource_cache::free_storage(void)
{
	get_resource_cache()->free_storage();
}

void c_thread_safeish_tag_resource_cache::dispose_from_old_map(void)
{
	get_resource_cache()->dispose_from_old_map();
}

void c_thread_safeish_tag_resource_cache::report_unavailable_resource(long resource_handle)
{
	c_static_string<256> description;
	if (get_resource_cache()->describe_resource(resource_handle, description.get_buffer()))
	{
		vassert_tag_debug_untracked_jul_11_2011(295, false, c_string_builder("resource %s is not available!", description.get_string()));
	}
	else
	{
		vassert_tag_debug_untracked_jul_11_2011(299, false, c_string_builder("resource 0x%08x is not available!", resource_handle));
	}
}

#pragma pop_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
