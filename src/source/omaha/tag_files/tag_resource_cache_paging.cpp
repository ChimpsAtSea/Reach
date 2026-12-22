/* ---------- headers */

#include "omaha\tag_files\tag_resource_cache_paging.h"

#include <algorithm>
#include "core\corelib\cseries\cseries_events.h"
#include "omaha\cache\cache_file_io_failure.h"
#include "omaha\cache\cache_file_tag_resource_checksum.h"
#include "omaha\cseries\cseries.h"
#include "omaha\cseries\formatted_output.h"
#include "omaha\cseries\progress.h"
#include "omaha\main\loading.h"
#include "omaha\memory\contiguous_allocation.h"
#include "omaha\memory\crc.h"
#include "omaha\memory\lruv_cache.h"
#include "omaha\tag_files\scatter_read_stream.h"
#include "omaha\tag_files\tag_resource_cache_external_access.h"
#include "omaha\tag_files\tag_resource_cache_interfaces.h"
#include "omaha\tag_files\tag_resource_internals.h"
#include "omaha\text\font_package_cache.h"

#pragma push_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\tag_files\\tag_resource_cache_paging.cpp"

/* ---------- constants */

const float k_min_prefetch_elapsed_seconds = 0.001f;
#define k_maximum_resource_page_state_bits 17
#define MAX_INDEX_WITH_BITS(bit_count) ((1 << (bit_count)) - 1)

/* ---------- definitions */

/* ---------- prototypes */

unsigned long extract_low_dword(unsigned __int64 value);

/* ---------- globals */

long g_debug_index_text = NONE;

/* ---------- public code */

void c_tag_resource_page_table::initialize(void)
{
    m_lruv_cache.initialize();
    m_lock_prefetch_pages = true;
    m_status_lines_initialized = false;
    status_lines_initialize_simple(m_status_lines.get_elements(), &m_status_lines_initialized, "resource_lruv_cache", m_status_lines.get_count());
}

void c_tag_resource_page_table::dispose(void)
{
    status_lines_dispose(m_status_lines.get_elements(), m_status_lines.get_count());
    m_lruv_cache.dispose();
}

void c_tag_resource_page_table::allocate_storage(unsigned long page_count, c_allocation_interface * allocator)
{
    m_allocator = allocator;
    m_lruv_cache.allocate_storage(page_count, 12, allocator);
    s_allocation_description_holder allocation_descriptions[4] =
    {
        make_allocation_description(m_resource_page_data, __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 326, "tag resource cache page state", page_count),
        make_allocation_description(m_pending_resource_requests, __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 327, "tag resource async requests", 1),
        make_allocation_description(m_ready_pages_flags, page_count),
        make_allocation_description(m_pinned_pages_flags, page_count),
    };
    if (allocate_list_contiguous(__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 332, allocator, allocation_descriptions, "tag resource cache page table", &m_allocation_base, NULL))
    {
    }
    else
    {
        debug_notify_out_of_memory(__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 338);
        assert_tag_debug_untracked_jul_11_2011(338, false);
    }
}

void c_tag_resource_page_table::initialize_for_new_map(
    unsigned long page_count,
    c_tag_resource_cache_file_reader * reader,
    c_tag_resource_cache_file_datum_handler * datum_handler,
    c_tag_resource_cache_file_location_handler * resource_location_handler,
    c_tag_resource_cache_published_location_interface * published_location_interface,
    c_allocation_interface * allocator,
    c_tag_resource_page_range_allocator * page_range_allocator)
{
    m_lruv_cache.initialize_for_new_map(page_count, 12, page_range_allocator, allocator);
    m_reader = reader;
    assert_tag_debug_untracked_jul_11_2011(362, resource_location_handler);
    m_location_handler = resource_location_handler;
    m_published_resource_interface = published_location_interface;
    m_ready_pages_flags.clear();
    m_pinned_pages_flags.clear();
    data_make_valid(m_resource_page_data);
    data_make_valid(m_pending_resource_requests);
    m_can_prefetch_more_pages = true;
    m_control_interface.initialize_for_new_map(this);
    m_lruv_handler.initialize_for_new_map(this);
}

void c_tag_resource_page_table::free_storage(void)
{
    m_lruv_cache.free_storage();
    m_ready_pages_flags.set_bits(NULL, 0);
    m_pinned_pages_flags.set_bits(NULL, 0);
    m_allocator->deallocate(m_allocation_base, __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 388);
}

void c_tag_resource_page_table::dispose_from_old_map(void)
{
    assert_tag_debug_untracked_jul_11_2011(396, m_lock_prefetch_pages);
    m_control_interface.dispose_from_old_map();
    m_lruv_handler.dispose_from_old_map();
    assert_tag_debug_untracked_jul_11_2011(400, m_pending_resource_requests.get_data()->actual_count==0);
    assert_tag_debug_untracked_jul_11_2011(401, m_resource_page_data->actual_count==0);
    m_can_prefetch_more_pages = true;
    data_make_invalid(m_pending_resource_requests);
    data_make_invalid(m_resource_page_data);
    m_lruv_cache.dispose_from_old_map();
}

void c_tag_resource_page_table::prepare_for_disposal_from_old_map(c_tag_resource_page_table_io_listener * io_listener)
{
    cancel_async_and_block_until_async_done(io_listener);
    assert_tag_debug_untracked_jul_11_2011(416, m_pending_resource_requests.get_data()->actual_count==0);
}

void c_tag_resource_page_table::begin_tracking_resource_page(s_tag_resource_location_handle_struct * internal_resource_handle)
{
    assert_tag_debug_untracked_jul_11_2011(424, page_handle_is_valid_handle(internal_resource_handle));
    long page_handle = datum_new_at_index(m_resource_page_data, location_handle_to_datum_index(internal_resource_handle));
    assert_tag_debug_untracked_jul_11_2011(427, page_handle==location_handle_to_datum_index(internal_resource_handle));
    c_tag_resource_page_datum resource_page = get_resource_page_from_handle(internal_resource_handle);
    resource_page.clear_lruv_page_handle();
    set_page_state(internal_resource_handle, _tag_resource_page_state_unready);
}

void c_tag_resource_page_table::end_tracking_resource_page(s_tag_resource_location_handle_struct * internal_resource_handle)
{
    assert_tag_debug_untracked_jul_11_2011(440, page_handle_is_valid_handle(internal_resource_handle));
    c_tag_resource_page_datum resource_page = get_resource_page_from_handle(internal_resource_handle);
    assert_tag_debug_untracked_jul_11_2011(444, !resource_page.any_control_references());
    flush_page_data_no_notification(internal_resource_handle);
    assert_tag_debug_untracked_jul_11_2011(447, resource_page.get_state()==_tag_resource_page_state_unready);
    datum_delete(m_resource_page_data, location_handle_to_datum_index(internal_resource_handle));
}

void c_tag_resource_page_table::add_resource_page_control_reference(s_tag_resource_location_handle_struct * internal_resource_handle)
{
    assert_tag_debug_untracked_jul_11_2011(456, page_handle_is_valid_handle(internal_resource_handle));
    c_tag_resource_page_datum resource_page = get_resource_page_from_handle(internal_resource_handle);
    resource_page.add_control_reference();
}

void c_tag_resource_page_table::remove_resource_page_control_reference(s_tag_resource_location_handle_struct * internal_resource_handle)
{
    assert_tag_debug_untracked_jul_11_2011(467, page_handle_is_valid_handle(internal_resource_handle));
    c_tag_resource_page_datum resource_page = get_resource_page_from_handle(internal_resource_handle);
    resource_page.remove_control_reference();
}

void c_tag_resource_page_table::report_memory_usage(c_formatted_output * output)
{
    output->printf("========== page table state ==========");
    if (m_resource_page_data && m_resource_page_data->valid)
    {
        c_data_iterator<void> iterator;
        iterator.begin(m_resource_page_data);
        output->printf("% 12s\t% 5s\t%s", "size", "state", "description");
        while (iterator.next())
        {
            c_tag_resource_page_datum resource_page = get_resource_page_from_page_iterator(iterator);
            if (resource_page.test_flag(_tag_resource_page_allocated_bit) ||
                resource_page.is_potentially_active() ||
                resource_page.is_pending() ||
                resource_page.should_actually_prefetch())
            {
                output->printf(
                    "% 12d\t% 5d\t%s",
                    resource_page.get_used_memory_size(),
                    resource_page.get_state(),
                    resource_page.describe_page().get_string());
            }
        }
        output->printf("");
        output->printf("");
        { {
        struct c_lruv_debug_dump_procs
        {
            static void lruv_header_proc(void * context, c_formatted_output * dump_output)
            {
                dump_output->printf("========== resource page table lruv cache ==========");
            }
            static char const * lruv_name_block_proc(void * context, void * lruv_context, char * buffer, long buffer_size, long block_index)
            {
                c_tag_resource_page_table * table = static_cast<c_tag_resource_page_table *>(lruv_context);
                c_tag_resource_page_table_lruv_handler * lruv_handler;
                long handle;
                if (table->m_lruv_cache.reverse_map_block_index(block_index, &lruv_handler, &handle))
                {
                    c_tag_resource_page_datum page = table->get_resource_page_from_handle(datum_index_to_location_handle(handle));
                    csstrnzcpy(buffer, page.describe_page(), buffer_size);
                }
                else
                {
                    csstrnzcpy(buffer, "unknown", buffer_size);
                }
                return buffer;
            }
        };
        lruv_debug_to_file(
            output,
            NULL,
            0,
            m_lruv_cache.get_lruv_cache_for_reporting(),
            this,
            c_lruv_debug_dump_procs::lruv_header_proc,
            c_lruv_debug_dump_procs::lruv_name_block_proc);
        } }
    }
    else
    {
        output->printf("         >>>UNINITIALIZED<<<");
    }
}

void c_tag_resource_page_table::report_memory_brief(c_wrapped_array<char> output)
{
}

unsigned long c_tag_resource_page_table::get_used_memory_size_from_handle(s_tag_resource_location_handle_struct * page_handle)
{
    c_tag_resource_page_datum resource_page = get_resource_page_from_handle(page_handle);
    unsigned long used_size = 0;
    if (resource_page.test_flag(_tag_resource_page_allocated_bit) ||
        resource_page.is_potentially_active() ||
        resource_page.is_pending() ||
        resource_page.should_actually_prefetch())
    {
        used_size = resource_page.get_used_memory_size();
    }
    return used_size;
}

void c_tag_resource_page_table::persist_pages(c_tag_resource_cache_file_page_persister * persister)
{
    c_data_iterator<void> iterator;
    iterator.begin(m_resource_page_data);
    while (iterator.next())
    {
        c_tag_resource_page_datum resource_page = get_resource_page_from_page_iterator(iterator);
        if (resource_page.is_usable())
        {
            persister->persist_page(
                resource_page.get_location_handle(),
                resource_page.get_buffer(),
                resource_page.test_flag(_tag_resource_page_prefetch_bit));
        }
    }
}

void c_tag_resource_page_table::restore_pages(c_tag_resource_cache_file_page_restorer * restorer, c_tag_resource_page_table_io_listener * io_listener)
{
    c_basic_buffer<void> restore_range = restorer->get_restored_page_range();
    if (m_lruv_cache.grab_restore_buffer(restore_range))
    {
        s_tag_resource_location_handle_struct * page_handle;
        unsigned long bytes_restored = 0;
        c_basic_buffer<void> block_buffer;
        bool valid;
        while (restorer->next_page(&page_handle, &block_buffer, &valid))
        {
            restore_page(page_handle, block_buffer, valid, io_listener);
            c_tag_resource_page_datum page = get_resource_page_from_handle(page_handle);
            bytes_restored += page.get_buffer().size();
        }
        {
            static volatile long x_event_category_index = -1;
            s_event_properties properties = { _event_message, 0, x_event_category_index };
            c_event_wrapper event_wrapper(&properties);
            if (event_query(&properties))
            {
                long event_id = event_wrapper.process("total restored size: %.2f kB!", static_cast<float>(bytes_restored) / 1024.0f);
                if (properties.category_index == -1)
                {
                    event_store_category(event_id, &x_event_category_index);
                }
            }
        }
    }
}

void c_tag_resource_page_table::restore_page(
    s_tag_resource_location_handle_struct * page_handle,
    c_basic_buffer<void> page_buffer,
    bool validate,
    c_tag_resource_page_table_io_listener * io_listener)
{
    c_tag_resource_page_datum resource_page = get_resource_page_from_handle(page_handle);
    assert_tag_debug_untracked_jul_11_2011(708, !resource_page.test_flag(_tag_resource_page_allocated_bit));
    {
        static volatile long x_event_category_index = -1;
        s_event_properties properties = { _event_verbose, 0, x_event_category_index };
        c_event_wrapper event_wrapper(&properties);
        if (event_query(&properties))
        {
            long event_id = event_wrapper.process("tags:resources:cache:lruv:restore:attempt: restoring %s", resource_page.describe_page().get_string());
            if (properties.category_index == -1)
            {
                event_store_category(event_id, &x_event_category_index);
            }
        }
    }
    long lruv_block_index = m_lruv_cache.restore_page(&m_lruv_handler, resource_page.get_page_handle_for_lruv_mapping(), page_buffer);
    vassert_tag_debug_untracked_jul_11_2011(713, lruv_block_index != NONE, resource_page.describe_page());
    if (lruv_block_index != NONE)
    {
        resource_page.set_lruv_page_handle(lruv_block_index);
        resource_page.set_page_buffer(c_basic_buffer<void>(page_buffer.begin(), m_lruv_cache.get_block_size(resource_page.get_lruv_block_index())));
        resource_page.set_flag(_tag_resource_page_allocated_bit, true);
        if (resource_page.is_always_locked())
        {
            m_lruv_cache.mark_page_always_locked(resource_page.get_lruv_block_index(), true);
        }
        set_page_state(page_handle, _tag_resource_page_state_read_in_progress);
        {
            static volatile long x_event_category_index = -1;
            s_event_properties properties = { _event_verbose, 0, x_event_category_index };
            c_event_wrapper event_wrapper(&properties);
            if (event_query(&properties))
            {
                long event_id = event_wrapper.process("tags:resources:cache:lruv:restore:success: restored %s", resource_page.describe_page().get_string());
                if (properties.category_index == -1)
                {
                    event_store_category(event_id, &x_event_category_index);
                }
            }
        }
        mark_valid_page_internal(page_handle, validate, io_listener);
    }
}

void io_result_update_from_page(c_io_result * result, c_tag_resource_page_table::c_tag_resource_page_datum page)
{
    if (page.failed() && page.is_necessary())
    {
        result->set_fail_boat();
        if (page.test_flag(_tag_resource_page_disk_failure_bit))
        {
            result->set_disk_failure();
        }
        if (page.test_flag(_tag_resource_page_checksum_failure_bit))
        {
            result->set_checksum_failure();
        }
    }
}

bool c_tag_resource_page_table::load_required_pages_synchronous_io(
    c_tag_resource_page_table_io_listener * io_listener,
    bool validate_checksums,
    bool load_pending,
    c_io_result * io_result)
{
    bool in_progress = false;
    bool no_errors = true;
    m_lruv_cache.make_entire_range_writeable();
    c_stop_watch_template<c_default_stop_watch_traits> stopwatch;
    c_data_iterator<void> iterator;
    bool wait_succeeded;
    do
    {
        c_synchronous_resource_io sync_io(this, m_reader, m_location_handler);
        iterator.begin(m_resource_page_data);
        {
            c_lruv_verify_lock verify_lock(m_lruv_cache.get_lruv_cache_for_lock());
            while (iterator.next())
            {
                c_tag_resource_page_datum resource_page = get_resource_page_from_page_iterator(iterator);
                if (resource_page.is_necessary())
                {
                    assert_tag_debug_untracked_jul_11_2011(983, !resource_page.is_optional());
                }
                if (resource_page.is_optional())
                {
                    assert_tag_debug_untracked_jul_11_2011(988, !resource_page.is_necessary());
                }
                if (resource_page.get_state() < _tag_resource_page_state_read_in_progress)
                {
                    if (resource_page.is_necessary() || (validate_checksums && resource_page.is_potentially_active()))
                    {
                        assert_tag_debug_untracked_jul_11_2011(996, !resource_page.is_pending());
                        request_page_internal(resource_page.get_location_handle(), &sync_io, io_listener);
                    }
                    else if (resource_page.is_pending())
                    {
                        if (load_pending)
                        {
                            request_page_internal(resource_page.get_location_handle(), &sync_io, io_listener);
                        }
                        else
                        {
                            reserve_page_data(resource_page.get_location_handle(), io_listener);
                        }
                    }
                }
            }
        }
        wait_succeeded = sync_io.block_until_done();
        {
            unsigned long request_index = 0;
            unsigned long request_count = sync_io.get_request_count();
            for (; request_index < request_count; request_index++)
            {
                s_tag_resource_location_handle_struct * page_handle = sync_io.get_page_handle(request_index);
                c_tag_resource_page_datum resource_page = get_resource_page_from_handle(page_handle);
                assert_tag_debug_untracked_jul_11_2011(1023, resource_page.get_state()==_tag_resource_page_state_read_in_progress);
                e_indirect_cache_file_read_result read_result = sync_io.get_request_result(request_index);
                if (read_result == _indirect_cache_file_read_result_ok)
                {
                    mark_valid_page(page_handle, io_listener);
                    static volatile long x_event_category_index = -1;
                    s_event_properties properties = { _event_status, 0, x_event_category_index };
                    c_event_wrapper event_wrapper(&properties);
                    if (event_query(&properties))
                    {
                        long event_id = event_wrapper.process("tags:resources:cache:blocking_io:success: %s", resource_page.describe_page().get_string());
                        if (properties.category_index == -1)
                        {
                            event_store_category(event_id, &x_event_category_index);
                        }
                    }
                }
                else
                {
                    set_page_state(page_handle, _tag_resource_page_state_allocated);
                    resource_page.set_flag(_tag_resource_page_disk_failure_bit, true);
                    {
                        static volatile long x_event_category_index = -1;
                        s_event_properties properties = { _event_error, 0, x_event_category_index };
                        c_event_wrapper event_wrapper(&properties);
                        if (event_query(&properties))
                        {
                            long event_id = event_wrapper.process(
                                "tags:resources:cache:blocking_io: FAILED READING %s (failure reason: %s)'",
                                resource_page.describe_page().get_string(),
                                indirect_cache_file_result_describe(read_result));
                            if (properties.category_index == -1)
                            {
                                event_store_category(event_id, &x_event_category_index);
                            }
                        }
                    }
                    no_errors = false;
                }
                if (resource_page.failed())
                {
                    no_errors = false;
                }
                io_result_update_from_page(io_result, resource_page);
            }
        }
        in_progress = !(wait_succeeded && sync_io.any_outstanding_requests());
    }
    while (no_errors && !in_progress);
    stopwatch.hold();
    {
        static volatile long x_event_category_index = -1;
        s_event_properties properties = { _event_message, 0, x_event_category_index };
        c_event_wrapper event_wrapper(&properties);
        if (event_query(&properties))
        {
            long event_id = event_wrapper.process(
                "tags:resources:cache:blocking_io:synchronous: %.2f seconds",
                stopwatch.total_elapsed_time_in_seconds());
            if (properties.category_index == -1)
            {
                event_store_category(event_id, &x_event_category_index);
            }
        }
    }
    m_lruv_cache.make_entire_range_read_only();
    return no_errors;
}

bool c_tag_resource_page_table::load_required_pages_nonblocking_io(
    c_tag_resource_page_table_io_listener * io_listener,
    bool validate_checksums,
    bool load_pending,
    c_io_result * io_result)
{
    bool succeeded = true;
    m_lruv_cache.make_entire_range_writeable();
    c_data_iterator<void> iterator;
    iterator.begin(m_resource_page_data);
    c_stop_watch_template<c_default_stop_watch_traits> io_timer;
    {
        c_lruv_verify_lock verify_lock(m_lruv_cache.get_lruv_cache_for_lock());
        c_tag_resource_page_table_io_wrapper<&c_tag_resource_page_table::request_page_async> io_wrapper(this);
        while (iterator.next())
        {
            assert_tag_debug_untracked_jul_11_2011(1095, can_demand_more_pages_for_io());
            c_tag_resource_page_datum resource_page = get_resource_page_from_page_iterator(iterator);
            if (resource_page.is_necessary())
            {
                assert_tag_debug_untracked_jul_11_2011(1101, !resource_page.is_optional());
            }
            if (resource_page.is_optional())
            {
                assert_tag_debug_untracked_jul_11_2011(1106, !resource_page.is_necessary());
            }
            if (resource_page.get_state() < _tag_resource_page_state_read_in_progress)
            {
                if (resource_page.is_necessary() || (validate_checksums && resource_page.is_potentially_active()))
                {
                    assert_tag_debug_untracked_jul_11_2011(1114, !resource_page.is_pending());
                    request_page_internal(resource_page.get_location_handle(), &io_wrapper, io_listener);
                }
                else if (resource_page.is_pending())
                {
                    if (load_pending)
                    {
                        request_page_internal(resource_page.get_location_handle(), &io_wrapper, io_listener);
                    }
                    else
                    {
                        reserve_page_data(resource_page.get_location_handle(), io_listener);
                    }
                }
            }
            while (resource_page.get_state() == _tag_resource_page_state_read_in_progress)
            {
                m_reader->spinning_for_blocking_io();
                update_async_requests(io_listener);
            }
            if (resource_page.is_necessary() && resource_page.failed())
            {
                succeeded = false;
            }
            io_result_update_from_page(io_result, resource_page);
        }
    }
    io_timer.hold();
    {
        static volatile long x_event_category_index = -1;
        s_event_properties properties = { _event_message, 0, x_event_category_index };
        c_event_wrapper event_wrapper(&properties);
        if (event_query(&properties))
        {
            long event_id = event_wrapper.process(
                "tags:resources:cache:blocking_io:async: %.2f seconds",
                io_timer.total_elapsed_time_in_seconds());
            if (properties.category_index == -1)
            {
                event_store_category(event_id, &x_event_category_index);
            }
        }
    }
    m_lruv_cache.make_entire_range_read_only();
    return succeeded;
}

bool c_tag_resource_page_table::load_required_pages(
    c_tag_resource_page_table_io_listener * io_listener,
    bool use_blocking_io,
    bool validate_checksums,
    c_io_result * io_result)
{
    bool succeeded = false;
    if (true)
    {
        succeeded = load_required_pages_nonblocking_io(io_listener, use_blocking_io, validate_checksums, io_result);
    }
    else
    {
        succeeded = load_required_pages_synchronous_io(io_listener, use_blocking_io, validate_checksums, io_result);
    }
    return succeeded;
}

bool c_tag_resource_page_table::resize(
    unsigned long required_size,
    unsigned long optional_storage_size,
    unsigned long alignment,
    bool allow_partial,
    bool * out_can_completely_load_optional_resources)
{
    bool succeeded = m_lruv_cache.resize(required_size, optional_storage_size, alignment, allow_partial, out_can_completely_load_optional_resources);
    return succeeded;
}

void c_tag_resource_page_table::ensure_required_space(void)
{
    unsigned long allocated_required;
    unsigned long allocated_optional;
    unsigned long required_size;
    unsigned long optional_bytes;
    get_necessary_and_allocated_resource_space(&required_size, &optional_bytes, &allocated_required, &allocated_optional);
    unsigned long total_size = m_lruv_cache.get_total_available_size();
    unsigned long free_size = total_size - allocated_optional;
    if (free_size < required_size)
    {
        try_to_buyback_memory_from_optional_pages(required_size - free_size);
        defragment_pages();
    }
}

unsigned long c_tag_resource_page_table::get_total_available_size(void)
{
    return m_lruv_cache.get_total_available_size();
}

c_tag_resource_page_table_control_interface * c_tag_resource_page_table::get_control_interface(void)
{
    return &m_control_interface;
}

void c_tag_resource_page_table::request_page_internal(
    s_tag_resource_location_handle_struct * page_handle,
    c_page_io_interface * page_io_interface,
    c_tag_resource_page_table_io_listener * io_listener)
{
    assert_tag_debug_untracked_jul_11_2011(1244, page_io_interface);
    if (page_handle_is_valid_handle(page_handle))
    {
        c_tag_resource_page_datum resource_page = get_resource_page_from_handle(page_handle);
        reserve_page_data(page_handle, io_listener);
        if (resource_page.get_state() == _tag_resource_page_state_allocated)
        {
            s_indirect_cache_file_read_request read_request;
            if (build_page_read_request(page_handle, &read_request))
            {
                if (page_io_interface->request_data(page_handle, &read_request))
                {
                    static volatile long x_event_category_index = -1;
                    s_event_properties properties = { _event_status, 0, x_event_category_index };
                    c_event_wrapper event_wrapper(&properties);
                    if (event_query(&properties))
                    {
                        long event_id = event_wrapper.process("tags:resources:cache:requesting: %s", resource_page.describe_page().get_string());
                        if (properties.category_index == -1)
                        {
                            event_store_category(event_id, &x_event_category_index);
                        }
                    }
                    set_page_state(page_handle, _tag_resource_page_state_read_in_progress);
                    resource_page.clear_failures();
                }
                else
                {
                    static volatile long x_event_category_index = -1;
                    s_event_properties properties = { _event_verbose, 0, x_event_category_index };
                    c_event_wrapper event_wrapper(&properties);
                    if (event_query(&properties))
                    {
                        long event_id = event_wrapper.process("tags:resources:cache:requesting:failed: REQUESTING %s'", resource_page.describe_page().get_string());
                        if (properties.category_index == -1)
                        {
                            event_store_category(event_id, &x_event_category_index);
                        }
                    }
                }
            }
            else
            {
                static volatile long x_event_category_index = -1;
                s_event_properties properties = { _event_verbose, 0, x_event_category_index };
                c_event_wrapper event_wrapper(&properties);
                if (event_query(&properties))
                {
                    long event_id = event_wrapper.process("tags:resources:cache:requesting:failed: BUILDING REQUEST %s", resource_page.describe_page().get_string());
                    if (properties.category_index == -1)
                    {
                        event_store_category(event_id, &x_event_category_index);
                    }
                }
            }
        }
        else if (resource_page.get_state() < _tag_resource_page_state_allocated)
        {
            if (!resource_page.is_optional() && !resource_page.is_pending() && !resource_page.should_actually_prefetch())
            {
                debug_notify_out_of_memory(__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 1278);
                vassert_tag_debug_untracked_jul_11_2011(
                    1278,
                    resource_page.is_optional() || resource_page.is_pending() || resource_page.should_actually_prefetch(),
                    c_string_builder("%s isn't optional or pending or prefetchable!", resource_page.describe_page().get_string()));
            }
            if (resource_page.should_actually_prefetch())
            {
                static volatile long x_event_category_index = -1;
                s_event_properties properties = { _event_warning, 0, x_event_category_index };
                c_event_wrapper event_wrapper(&properties);
                if (event_query(&properties))
                {
                    long event_id = event_wrapper.process("tags:resources:cache: failed to start prefetch %s", resource_page.describe_page().get_string());
                    if (properties.category_index == -1)
                    {
                        event_store_category(event_id, &x_event_category_index);
                    }
                }
            }
        }
    }
}

c_synchronous_resource_io::c_synchronous_resource_io(
    c_tag_resource_page_table * page_table,
    c_tag_resource_cache_file_reader * reader,
    c_tag_resource_cache_file_location_handler * location_handler)
{
    m_total_request_size = 0;
    m_next_request_index = 0;
    m_outstanding_overflow_count = 0;
    m_page_table = page_table;
    m_reader = reader;
    m_location_handler = location_handler;
}

bool c_synchronous_resource_io::request_data(
    s_tag_resource_location_handle_struct * page_handle,
    s_indirect_cache_file_read_request const * read_request)
{
    bool success = false;
    assert_tag_debug_untracked_jul_11_2011(757, read_request);
    assert_tag_debug_untracked_jul_11_2011(758, m_requested_page_handles.count()==m_resource_read_requests.count());
    assert_tag_debug_untracked_jul_11_2011(759, m_requested_page_handles.count()==m_resource_sort_keys.count());

    if (!m_resource_read_requests.full())
    {
        unsigned long request_index = m_requested_page_handles.count();
        m_resource_read_requests.add_element() = *read_request;
        m_requested_page_handles.add_element() = page_handle;
        m_resource_sort_keys.add_element() = make_uint64(request_index, m_location_handler->get_location_file_sort_key(page_handle));
        m_request_results.add_element() = _indirect_cache_file_read_result_pending;
        m_total_request_size += read_request->sub_location.size;
        success = true;
    }
    else
    {
        m_outstanding_overflow_count++;
    }

    return success;
}

bool c_synchronous_resource_io::block_until_done(void)
{
    bool success = false;
    if (m_resource_read_requests.count() > 0)
    {
        loading_basic_progress_phase_begin(_basic_loading_phase_resources, m_total_request_size);
        progress_new("loading resources (blocking)");
        m_finished_io_request_size = 0;
        std::sort(m_resource_sort_keys.begin(), m_resource_sort_keys.end());
        success = m_reader->request_data(this);
        progress_done();
        loading_basic_progress_phase_end();
    }
    else
    {
        success = true;
    }
    return success;
}

bool c_synchronous_resource_io::any_outstanding_requests(void)
{
    return m_outstanding_overflow_count > 0;
}

unsigned long c_synchronous_resource_io::get_request_count(void) const
{
    return m_resource_read_requests.count();
}

s_tag_resource_location_handle_struct * c_synchronous_resource_io::get_page_handle(unsigned long request_index)
{
    return m_requested_page_handles[request_index];
}

enum e_indirect_cache_file_read_result c_synchronous_resource_io::get_request_result(unsigned long request_index) const
{
    return m_request_results[request_index];
}

void c_synchronous_resource_io::reset(void)
{
    m_next_request_index = 0;
    m_finished_io_request_size = 0;
}

bool c_synchronous_resource_io::next(s_indirect_cache_file_read_request * out_read_request, unsigned long * out_request_identifier)
{
    assert_tag_debug_untracked_jul_11_2011(847, out_read_request);
    assert_tag_debug_untracked_jul_11_2011(848, out_request_identifier);

    bool has_next = false;
    if (m_next_request_index < static_cast<unsigned long>(m_resource_sort_keys.count()))
    {
        unsigned long request_index = get_actual_request_index(m_next_request_index);
        *out_read_request = m_resource_read_requests[request_index];
        *out_request_identifier = request_index;
        m_next_request_index++;
        has_next = true;
    }
    return has_next;
}

void c_synchronous_resource_io::read_progress(unsigned long bytes_read, bool unknown)
{
    m_finished_io_request_size += bytes_read;
    assert_tag_debug_untracked_jul_11_2011(870, m_finished_io_request_size<=m_total_request_size);
    progress_update(m_finished_io_request_size, m_total_request_size);
}

void c_synchronous_resource_io::finished(unsigned long request_identifier, enum e_indirect_cache_file_read_result result)
{
    unsigned long request_index = request_identifier;
    m_request_results[request_index] = result;
    vassert_tag_debug_untracked_jul_11_2011(
        889,
        result == _indirect_cache_file_read_result_ok ||
        m_page_table->get_resource_page_from_handle(m_requested_page_handles[request_index]).is_optional(),
        c_string_builder(
            "%s (%d): %s",
            indirect_cache_file_result_describe(result),
            result,
            m_page_table->get_resource_page_from_handle(m_requested_page_handles[request_index]).describe_page().get_string()));
}

unsigned long c_synchronous_resource_io::get_actual_request_index(unsigned long request_index) const
{
    unsigned __int64 sort_key = m_resource_sort_keys[request_index];
    unsigned long actual_index = extract_low_dword(sort_key);
    return actual_index;
}

unsigned long extract_low_dword(unsigned __int64 value)
{
    return static_cast<unsigned long>(value & 0xFFFFFFFF);
}

/* ---------- control interface */

void c_tag_resource_page_table_control_interface::initialize_for_new_map(c_tag_resource_page_table * page_table)
{
    m_page_table = page_table;
}

void c_tag_resource_page_table_control_interface::dispose_from_old_map(void)
{
    m_page_table = NULL;
}

unsigned long c_tag_resource_page_table_control_interface::align_page_size(unsigned long size)
{
    return m_page_table->align_to_page_size(size);
}

void c_tag_resource_page_table_control_interface::set_page_reservation(
    s_tag_resource_location_handle_struct * page_handle,
    e_tag_resource_page_reservation reservation)
{
    m_page_table->set_page_reservation(page_handle, reservation);
}

bool c_tag_resource_page_table_control_interface::page_reservation_is_at_least(
    s_tag_resource_location_handle_struct * page_handle,
    e_tag_resource_page_reservation reservation)
{
    return m_page_table->page_reservation_is_at_least(page_handle, reservation);
}

bool c_tag_resource_page_table_control_interface::page_reservation_is_at_most(
    s_tag_resource_location_handle_struct * page_handle,
    e_tag_resource_page_reservation reservation)
{
    return m_page_table->page_reservation_is_at_most(page_handle, reservation);
}

void c_tag_resource_page_table_control_interface::pin_page(s_tag_resource_location_handle_struct * page_handle)
{
    m_page_table->pin_page(page_handle);
}

void c_tag_resource_page_table_control_interface::unpin_page(s_tag_resource_location_handle_struct * page_handle)
{
    m_page_table->unpin_page(page_handle);
}

bool c_tag_resource_page_table_control_interface::verify_page_is_pinned(s_tag_resource_location_handle_struct * page_handle)
{
    return m_page_table->page_is_pinned(page_handle);
}

void c_tag_resource_page_table_control_interface::demand_page(
    s_tag_resource_location_handle_struct * page_handle,
    unsigned long priority,
    c_tag_resource_page_table_io_listener * io_listener)
{
    m_page_table->demand_page(page_handle, priority, io_listener);
}

void c_tag_resource_page_table_control_interface::touch_page(s_tag_resource_location_handle_struct * page_handle)
{
    m_page_table->touch_page(page_handle);
}

bool c_tag_resource_page_table_control_interface::page_failed_to_load(s_tag_resource_location_handle_struct * page_handle)
{
    return m_page_table->page_failed_to_load(page_handle);
}

bool c_tag_resource_page_table_control_interface::can_demand_more_pages(void)
{
    bool result = m_page_table->can_demand_more_pages();
    return result;
}

bool c_tag_resource_page_table_control_interface::valid_page_not_loaded(s_tag_resource_location_handle_struct * page_handle)
{
    bool result = m_page_table->page_is_valid_but_not_loaded(page_handle);
    return result;
}

bool c_tag_resource_page_table_control_interface::page_is_loading(s_tag_resource_location_handle_struct * page_handle)
{
    bool result = m_page_table->page_is_loading(page_handle);
    return result;
}

bool c_tag_resource_page_table_control_interface::page_loaded(s_tag_resource_location_handle_struct * page_handle)
{
    bool result = m_page_table->page_is_usable(page_handle);
    return result;
}

c_basic_buffer<void> c_tag_resource_page_table_control_interface::get_page_buffer_slow(s_tag_resource_location_handle_struct * page_handle)
{
    return m_page_table->get_page_data_slow(page_handle);
}

long c_tag_resource_page_table_control_interface::get_page_snapshot(s_tag_resource_location_handle_struct * page_handle)
{
    return m_page_table->get_page_snapshot(page_handle);
}

unsigned long c_tag_resource_page_table_control_interface::get_page_size(s_tag_resource_location_handle_struct * page_handle)
{
    return m_page_table->get_page_size(page_handle);
}

bool c_tag_resource_page_table_control_interface::page_needs_byteswapping(s_tag_resource_location_handle_struct * page_handle)
{
    return m_page_table->page_needs_byteswapping(page_handle);
}

void c_tag_resource_page_table_control_interface::set_page_needs_byteswapping(
    s_tag_resource_location_handle_struct * page_handle,
    bool needs_byteswapping)
{
    m_page_table->set_page_currently_needs_byteswapping(page_handle, needs_byteswapping);
}

c_wrapped_flags const & c_tag_resource_page_table_control_interface::get_ready_pages(void)
{
    return m_page_table->get_ready_pages();
}

void c_tag_resource_page_table_control_interface::advance_cache_frame(void)
{
    m_page_table->advance_cache_frame();
}

/* ---------- lruv handler */

void c_tag_resource_page_table::c_tag_resource_page_table_lruv_handler::initialize_for_new_map(c_tag_resource_page_table * page_table)
{
    m_page_table = page_table;
}

void c_tag_resource_page_table::c_tag_resource_page_table_lruv_handler::dispose_from_old_map(void)
{
    m_page_table = NULL;
}

void c_tag_resource_page_table::c_tag_resource_page_table_lruv_handler::on_delete_tag_resource_page(long block_index, bool force_delete)
{
    m_page_table->lruv_delete_tag_resource_page(datum_index_to_location_handle(block_index), force_delete);
}

bool c_tag_resource_page_table::c_tag_resource_page_table_lruv_handler::on_is_tag_resource_page_locked(long block_index)
{
    return m_page_table->lruv_is_tag_resource_page_locked(datum_index_to_location_handle(block_index));
}

void c_tag_resource_page_table::c_tag_resource_page_table_lruv_handler::on_move_tag_resource_page(
    long block_index,
    unsigned long source_page,
    unsigned long dest_page)
{
    m_page_table->lruv_move_tag_resource_page(datum_index_to_location_handle(block_index), source_page, dest_page);
}

bool c_tag_resource_page_table::c_tag_resource_page_table_lruv_handler::on_clone_tag_resource_page(
    long source_block_index,
    long dest_block_index,
    unsigned long source_page,
    unsigned long dest_page)
{
    return m_page_table->lruv_clone_tag_resource_page(
        datum_index_to_location_handle(source_block_index),
        dest_block_index,
        source_page,
        dest_page);
}

/* ---------- lruv cache */

void c_tag_resource_page_table::c_tag_resource_lruv_cache::initialize(void)
{
    m_status_lines_initialized = false;
    status_lines_initialize_simple(m_status_lines, &m_status_lines_initialized, "tag_resource_lruv", 2);
}

void c_tag_resource_page_table::c_tag_resource_lruv_cache::dispose(void)
{
    status_lines_dispose(m_status_lines, 2);
}

void c_tag_resource_page_table::c_tag_resource_lruv_cache::allocate_storage(
    long page_count,
    unsigned long alignment_bits,
    c_allocation_interface * allocator)
{
    m_allocation_alignment = alignment_bits;
    m_lruv_cache = lruv_new(
        "tag resource cache",
        0,
        alignment_bits,
        page_count + 1,
        this,
        NULL,
        NULL,
        NULL,
        __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__,
        3194,
        allocator,
        NONE);
    // wait: lruv_new params check! Will refine if args swapped
    assert_tag_debug_untracked_jul_11_2011(3195, m_lruv_cache);
    m_lruv_reverse_mapping.initialize(data_new(
        "tag resource lruv reverse mapping",
        page_count + 1,
        sizeof(s_lruv_block_reverse_mapping),
        0,
        __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__,
        3197,
        allocator));
}

void c_tag_resource_page_table::c_tag_resource_lruv_cache::initialize_for_new_map(
    long page_count,
    unsigned long alignment_bits,
    c_tag_resource_page_range_allocator * allocator,
    c_allocation_interface * allocation_interface)
{
    m_storage_allocator = allocator;
    lruv_set_function_pointers_new(
        m_lruv_cache,
        lruv_delete_block_thunk,
        lruv_is_block_locked_thunk,
        lruv_move_block_thunk,
        lruv_clone_block_thunk);
    m_defrag_state = 1;
    m_defrag_source_block = NONE;
    m_defrag_dest_block = NONE;
    m_defrag_hole_page = 0;
    data_make_valid(m_lruv_reverse_mapping);
    m_memory_stolen = false;
}

void c_tag_resource_page_table::c_tag_resource_lruv_cache::free_storage(void)
{
    m_lruv_reverse_mapping.dispose();
    lruv_delete(m_lruv_cache, __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 3226);
}

void c_tag_resource_page_table::c_tag_resource_lruv_cache::dispose_from_old_map(void)
{
    assert_tag_debug_untracked_jul_11_2011(3234, !m_memory_stolen);
    resize(0, 0, 0, false, NULL);
    m_lruv_data.clear();
    data_make_invalid(m_lruv_reverse_mapping);
}

unsigned long c_tag_resource_page_table::c_tag_resource_lruv_cache::get_total_available_size(void) const
{
    return lruv_get_page_count(m_lruv_cache) << m_allocation_alignment;
}

unsigned long c_tag_resource_page_table::c_tag_resource_lruv_cache::align_allocation_size(unsigned long size)
{
    return align_up(size, m_allocation_alignment);
}

long c_tag_resource_page_table::c_tag_resource_lruv_cache::restore_page(
    c_tag_resource_page_table_lruv_handler * lruv_handler,
    long page_handle,
    c_basic_buffer<void> page_buffer)
{
    unsigned long restore_page_offset = pointer_distance32(m_lruv_data.begin(), page_buffer.begin());
    assert_tag_debug_untracked_jul_11_2011(3272, align_allocation_size(restore_page_offset)==restore_page_offset);
    long page_index = restore_page_offset >> m_allocation_alignment;
    long lruv_block_index = restore_page_at_index(page_handle, page_index, page_buffer.size());
    if (lruv_block_index != NONE)
    {
        connect_page_to_handler(lruv_block_index, lruv_handler, page_handle);
    }
    return lruv_block_index;
}

long c_tag_resource_page_table::c_tag_resource_lruv_cache::allocate_page(
    c_tag_resource_page_table_lruv_handler * lruv_handler,
    long page_handle,
    unsigned long size,
    bool optional)
{
    assert_tag_debug_untracked_jul_11_2011(3292, lruv_handler);
    long lruv_block_index = allocate_block_at_index(page_handle, size, 0);
    if (lruv_block_index != NONE)
    {
        long reverse_mapping_index = datum_new_at_index(m_lruv_reverse_mapping, lruv_block_index);
        assert_tag_debug_untracked_jul_11_2011(3298, reverse_mapping_index==lruv_block_index);
        s_lruv_block_reverse_mapping * mapping = m_lruv_reverse_mapping.get_mutable(reverse_mapping_index);
        mapping->handler = lruv_handler;
        mapping->page_handle = page_handle;
    }
    return lruv_block_index;
}

long c_tag_resource_page_table::c_tag_resource_lruv_cache::allocate_block_at_index(long block_index, long page_index, long size)
{
    long result = lruv_block_new(m_lruv_cache, page_index, size);
    return result;
}

long c_tag_resource_page_table::c_tag_resource_lruv_cache::restore_page_at_index(long page_handle, long page_index, long size)
{
    return lruv_block_new_at_index_and_page(m_lruv_cache, page_handle, page_index, size);
}

void c_tag_resource_page_table::c_tag_resource_lruv_cache::deallocate(long lruv_block_index)
{
    lruv_block_delete(m_lruv_cache, lruv_block_index);
}

void c_tag_resource_page_table::c_tag_resource_lruv_cache::connect_page_to_handler(
    long lruv_block_index,
    c_tag_resource_page_table_lruv_handler * handler,
    long page_handle)
{
    long reverse_mapping_index = datum_new_at_index(m_lruv_reverse_mapping, lruv_block_index);
    assert_tag_debug_untracked_jul_11_2011(3342, reverse_mapping_index==lruv_block_index);
    s_lruv_block_reverse_mapping * mapping = m_lruv_reverse_mapping.get_mutable(reverse_mapping_index);
    mapping->handler = handler;
    mapping->page_handle = page_handle;
}

void c_tag_resource_page_table::c_tag_resource_lruv_cache::disconnect_page_from_handler(long lruv_block_index)
{
    datum_delete(m_lruv_reverse_mapping, lruv_block_index);
}

void c_tag_resource_page_table::c_tag_resource_lruv_cache::lruv_delete_block_thunk(
    void * context,
    long block_index,
    bool force_delete,
    bool from_resize)
{
    static_cast<c_tag_resource_lruv_cache *>(context)->lruv_delete_block(block_index, force_delete, from_resize);
}

void c_tag_resource_page_table::c_tag_resource_lruv_cache::lruv_delete_block(
    long block_index,
    bool force_delete,
    bool from_resize)
{
    if (!from_resize)
    {
        s_lruv_block_reverse_mapping const * mapping = m_lruv_reverse_mapping.get(block_index);
        mapping->handler->on_delete_tag_resource_page(mapping->page_handle, force_delete);
    }
    disconnect_page_from_handler(block_index);
    assert_tag_debug_untracked_jul_11_2011(3382, m_lruv_reverse_mapping.try_to_get(block_index)==NULL);
}

bool c_tag_resource_page_table::c_tag_resource_lruv_cache::lruv_is_block_locked_thunk(void * context, long block_index)
{
    return static_cast<c_tag_resource_lruv_cache *>(context)->lruv_is_block_locked(block_index);
}

bool c_tag_resource_page_table::c_tag_resource_lruv_cache::lruv_is_block_locked(long block_index)
{
    s_lruv_block_reverse_mapping const * mapping = m_lruv_reverse_mapping.get(block_index);
    return mapping->handler->on_is_tag_resource_page_locked(mapping->page_handle);
}

void c_tag_resource_page_table::c_tag_resource_lruv_cache::lruv_move_block_thunk(
    void * context,
    long block_index,
    unsigned long source_page,
    unsigned long dest_page)
{
    static_cast<c_tag_resource_lruv_cache *>(context)->lruv_move_block(block_index, source_page, dest_page);
}

void c_tag_resource_page_table::c_tag_resource_lruv_cache::lruv_move_block(
    long block_index,
    unsigned long source_page,
    unsigned long dest_page)
{
    s_lruv_block_reverse_mapping const * mapping = m_lruv_reverse_mapping.get(block_index);
    mapping->handler->on_move_tag_resource_page(mapping->page_handle, source_page, dest_page);
}

bool c_tag_resource_page_table::c_tag_resource_lruv_cache::lruv_clone_block_thunk(
    void * context,
    long source_block_index,
    long dest_block_index,
    unsigned long source_page,
    unsigned long dest_page)
{
    return static_cast<c_tag_resource_lruv_cache *>(context)->lruv_clone_block(
        source_block_index,
        dest_block_index,
        source_page,
        dest_page);
}

bool c_tag_resource_page_table::c_tag_resource_lruv_cache::lruv_clone_block(
    long source_block_index,
    long dest_block_index,
    unsigned long source_page,
    unsigned long dest_page)
{
    s_lruv_block_reverse_mapping const * mapping = m_lruv_reverse_mapping.get(source_block_index);
    connect_page_to_handler(dest_block_index, mapping->handler, mapping->page_handle);
    bool result = mapping->handler->on_clone_tag_resource_page(mapping->page_handle, dest_block_index, source_page, dest_page);
    return result;
}

void c_tag_resource_page_table::c_tag_resource_lruv_cache::compact(void)
{
    lruv_compact(m_lruv_cache);
}

void c_tag_resource_page_table::c_tag_resource_lruv_cache::compact_keep_optional_up(long target_size)
{
    lruv_compact_up(m_lruv_cache, target_size);
    lruv_compact_down(m_lruv_cache, target_size);
}

void c_tag_resource_page_table::c_tag_resource_lruv_cache::idle(void)
{
    lruv_idle(m_lruv_cache);
}

bool c_tag_resource_page_table::c_tag_resource_lruv_cache::defrag(
    c_tag_resource_cache_published_location_interface * published_location_interface)
{
    bool done = false;
    switch (m_defrag_state)
    {
    case 1:
        if (lruv_find_page_hole(m_lruv_cache, &m_defrag_source_block, &m_defrag_hole_page))
        {
            m_defrag_state = 2;
        }
        break;
    case 2:
        if (m_defrag_dest_block == NONE)
        {
            unsigned long block_size = lruv_block_get_size(m_lruv_cache, m_defrag_source_block);
            m_defrag_dest_block = lruv_block_new(m_lruv_cache, block_size, 0);
        }
        if (m_defrag_dest_block != NONE)
        {
            done = lruv_block_clone(m_lruv_cache, m_defrag_source_block, m_defrag_dest_block);
            if (done)
            {
                m_defrag_state = 3;
            }
        }
        break;
    case 3:
        if (!published_location_interface->block_index_is_locked_externally(m_defrag_source_block))
        {
            lruv_block_prepare_for_delete(m_lruv_cache, m_defrag_source_block);
            lruv_block_set_page_index(m_lruv_cache, m_defrag_source_block, m_defrag_hole_page);
            m_defrag_state = 4;
        }
        break;
    case 4:
        done = lruv_block_clone(m_lruv_cache, m_defrag_dest_block, m_defrag_source_block);
        if (done)
        {
            m_defrag_state = 5;
        }
        break;
    case 5:
        if (!published_location_interface->block_index_is_locked_externally(m_defrag_dest_block))
        {
            lruv_block_prepare_for_delete(m_lruv_cache, m_defrag_dest_block);
            lruv_block_detach_and_delete(m_lruv_cache, m_defrag_dest_block);
            m_defrag_dest_block = NONE;
            m_defrag_state = 1;
        }
        break;
    }
    return done;
}

bool c_tag_resource_page_table::c_tag_resource_lruv_cache::is_defrag_busy(void)
{
    return m_defrag_state != 1;
}

void c_tag_resource_page_table::c_tag_resource_lruv_cache::update_status_lines(void)
{
    if (m_status_lines_initialized)
    {
        long page_count = lruv_get_page_count(m_lruv_cache);
        unsigned long page_size = 1 << m_allocation_alignment;
        long locked_pages = lruv_get_locked_pages(m_lruv_cache, 0);
        float locked_fraction = static_cast<float>(locked_pages) / static_cast<float>(page_count);
        status_line_printf(
            &m_status_lines[0],
            "size= %d (%.2f MB)",
            page_count,
            static_cast<float>(page_size * page_count) / 1048576.0f);
        status_line_set_flag(&m_status_lines[0], _status_line_visible_bit, true);
        status_line_printf(
            &m_status_lines[1],
            "locked= %d (%.*f%%) (%.2f MB)",
            locked_pages,
            3,
            locked_fraction * 100.0f,
            (static_cast<float>(page_size * page_count) / 1048576.0f) * locked_fraction);
        status_line_set_flag(&m_status_lines[1], _status_line_visible_bit, true);
    }
}

void c_tag_resource_page_table::c_tag_resource_lruv_cache::touch_page(long lruv_block_index)
{
    lruv_block_touch(m_lruv_cache, lruv_block_index);
}

void c_tag_resource_page_table::c_tag_resource_lruv_cache::mark_page_always_locked(long lruv_block_index, bool always_locked)
{
    lruv_block_set_always_locked(m_lruv_cache, lruv_block_index, always_locked);
}

void c_tag_resource_page_table::c_tag_resource_lruv_cache::release_physical_allocation(void)
{
    assert_tag_debug_untracked_jul_11_2011(3578, lruv_get_used_size(m_lruv_cache)==0);
    assert_tag_debug_untracked_jul_11_2011(3579, m_lruv_reverse_mapping.get_data()->actual_count==0);
    get_storage_allocator()->release_allocation(&m_lruv_data);
}

void c_tag_resource_page_table::c_tag_resource_lruv_cache::make_entire_range_writeable(void)
{
}

void c_tag_resource_page_table::c_tag_resource_lruv_cache::make_entire_range_read_only(void)
{
}

void c_tag_resource_page_table::c_tag_resource_lruv_cache::make_page_writeable(long lruv_block_index)
{
}

void c_tag_resource_page_table::c_tag_resource_lruv_cache::make_page_read_only(long lruv_block_index)
{
}

unsigned long c_tag_resource_page_table::c_tag_resource_lruv_cache::get_used_size(void)
{
    return lruv_get_used_size(m_lruv_cache);
}

unsigned long c_tag_resource_page_table::c_tag_resource_lruv_cache::get_potentially_available_extra_memory_size(void)
{
    return get_storage_allocator()->get_available_extra_memory_size();
}

void c_tag_resource_page_table::c_tag_resource_lruv_cache::try_to_buyback_unused_pages(unsigned long target_size)
{
    unsigned long requested_pages = align_allocation_size(target_size) >> m_allocation_alignment;
    if (requested_pages <= static_cast<unsigned long>(lruv_get_page_count(m_lruv_cache)))
    {
        unsigned long used_page_end = lruv_get_used_page_end(m_lruv_cache);
        unsigned long target_page_count = lruv_get_page_count(m_lruv_cache) - requested_pages;
        unsigned long new_page_count = (target_page_count > used_page_end) ? target_page_count : used_page_end;
        shrink(new_page_count << m_allocation_alignment);
    }
}

void c_tag_resource_page_table::c_tag_resource_lruv_cache::try_to_reclaim_pages(void)
{
    get_storage_allocator()->reclaim_stolen_memory(&m_lruv_data);
    lruv_resize_non_destructive(m_lruv_cache, m_lruv_data.size() >> m_allocation_alignment);
}

void c_tag_resource_page_table::c_tag_resource_lruv_cache::shrink(unsigned long new_size)
{
    unsigned long new_storage_size = align_up(new_size, m_allocation_alignment);
    assert_tag_debug_untracked_jul_11_2011(3658, new_storage_size>=get_used_size());
    get_storage_allocator()->shrink_for_buyback(&m_lruv_data, new_storage_size);
    lruv_resize_non_destructive(m_lruv_cache, m_lruv_data.size() >> m_allocation_alignment);
}

bool c_tag_resource_page_table::c_tag_resource_lruv_cache::resize(
    unsigned long required_size,
    unsigned long optional_storage_size,
    unsigned long alignment,
    bool allow_partial,
    bool * out_can_completely_load_optional_resources)
{
    assert_tag_debug_untracked_jul_11_2011(3674, out_can_completely_load_optional_resources || optional_storage_size==0);
    bool did_resize = false;
    unsigned long requested_total_size = required_size + optional_storage_size;
    unsigned long new_storage_size = align_up(requested_total_size, m_allocation_alignment);
    assert_tag_debug_untracked_jul_11_2011(3688, align_up(new_storage_size, m_allocation_alignment)==new_storage_size);
    if (new_storage_size < get_used_size())
    {
        did_resize = true;
    }
    else
    {
        unsigned long min_size = (required_size > get_used_size()) ? required_size : get_used_size();
        if (get_storage_allocator()->try_to_resize_contiguous_range(&m_lruv_data, min_size, new_storage_size, alignment))
        {
            if (allow_partial || m_lruv_data.size() >= new_storage_size)
            {
                lruv_resize_non_destructive(m_lruv_cache, m_lruv_data.size() >> m_allocation_alignment);
                did_resize = true;
            }
        }
    }
    if (!did_resize)
    {
        static volatile long x_event_category_index = -1;
        s_event_properties properties = { _event_error, 0, x_event_category_index };
        c_event_wrapper event_wrapper(&properties);
        if (event_query(&properties))
        {
            long event_id = event_wrapper.process(
                "tags:resources:cache: failed to allocate enough memory for resource cache! (tried to allocate %d bytes but only got %d)",
                required_size + optional_storage_size,
                m_lruv_data.size());
            if (properties.category_index == -1)
            {
                event_store_category(event_id, &x_event_category_index);
            }
        }
    }
    if (out_can_completely_load_optional_resources)
    {
        *out_can_completely_load_optional_resources = did_resize && (m_lruv_data.size() >= required_size + optional_storage_size);
    }
    return did_resize;
}

bool c_tag_resource_page_table::c_tag_resource_lruv_cache::grab_restore_buffer(c_basic_buffer<void> restore_buffer)
{
    assert_tag_debug_untracked_jul_11_2011(3725, m_lruv_data.empty());
    bool grabbed = get_storage_allocator()->try_to_grab_restore_range(restore_buffer, &m_lruv_data);
    if (grabbed)
    {
        assert_tag_debug_untracked_jul_11_2011(3730, m_lruv_data.size()>=get_used_size());
        lruv_resize_non_destructive(m_lruv_cache, m_lruv_data.size() >> m_allocation_alignment);
    }
    return grabbed;
}

unsigned long c_tag_resource_page_table::c_tag_resource_lruv_cache::get_page_index(long lruv_block_index) const
{
    return lruv_block_get_page_index(m_lruv_cache, lruv_block_index);
}

unsigned long c_tag_resource_page_table::c_tag_resource_lruv_cache::get_block_size(long lruv_block_index) const
{
    return lruv_block_get_size(m_lruv_cache, lruv_block_index);
}

c_basic_buffer<void> c_tag_resource_page_table::c_tag_resource_lruv_cache::get_page_buffer(
    unsigned long page_index,
    unsigned long size) const
{
    unsigned long page_address = lruv_get_address_from_page_index(m_lruv_cache, page_index);
    c_basic_buffer<void> page_buffer(m_lruv_data, page_address, size);
    return page_buffer;
}

c_basic_buffer<void> c_tag_resource_page_table::c_tag_resource_lruv_cache::get_block_page_buffer(long lruv_block_index) const
{
    unsigned long block_page = get_page_index(lruv_block_index);
    unsigned long block_length = get_block_size(lruv_block_index);
    return get_page_buffer(block_page, block_length);
}

s_lruv_cache * c_tag_resource_page_table::c_tag_resource_lruv_cache::get_lruv_cache_for_lock(void)
{
    return m_lruv_cache;
}

c_basic_buffer<void> c_tag_resource_page_table::c_tag_resource_lruv_cache::try_to_steal_memory(unsigned long size)
{
    assert_tag_debug_untracked_jul_11_2011(3777, !m_memory_stolen);
    c_basic_buffer<void> stolen_memory;
    unsigned long aligned_size = align_allocation_size(size);
    if (aligned_size > m_lruv_data.size())
    {
        bool can_completely_load_optional;
        resize(size, 0, 0, false, &can_completely_load_optional);
    }
    if (aligned_size <= m_lruv_data.size())
    {
        lruv_resize(m_lruv_cache, (m_lruv_data.size() - aligned_size) >> m_allocation_alignment);
        stolen_memory = c_basic_buffer<void>(m_lruv_data.end(), m_lruv_data.end());
        stolen_memory.grow_buffer_locked_end(aligned_size, m_lruv_data);
        assert_tag_debug_untracked_jul_11_2011(3796, stolen_memory.end()==m_lruv_data.end());
        assert_tag_debug_untracked_jul_11_2011(3797, stolen_memory.size() + (lruv_get_page_count(m_lruv_cache) << m_allocation_alignment)==m_lruv_data.size());
        m_memory_stolen = true;
    }
    return stolen_memory;
}

void c_tag_resource_page_table::c_tag_resource_lruv_cache::return_memory(c_basic_buffer<void> memory)
{
    assert_tag_debug_untracked_jul_11_2011(3808, m_memory_stolen);
    assert_tag_debug_untracked_jul_11_2011(3809, memory.size() + (lruv_get_page_count(m_lruv_cache) << m_allocation_alignment)==m_lruv_data.size());
    assert_tag_debug_untracked_jul_11_2011(3810, memory.empty() || memory.end()==m_lruv_data.end());
    lruv_resize(m_lruv_cache, m_lruv_data.size() >> m_allocation_alignment);
    m_memory_stolen = false;
}

bool c_tag_resource_page_table::c_tag_resource_lruv_cache::reverse_map_block_index(
    long block_index,
    c_tag_resource_page_table_lruv_handler ** out_handler,
    long * out_page_handle) const
{
    bool success = false;
    s_lruv_block_reverse_mapping const * reverse_mapping = m_lruv_reverse_mapping.try_to_get(block_index);
    if (reverse_mapping)
    {
        *out_handler = reverse_mapping->handler;
        *out_page_handle = reverse_mapping->page_handle;
        success = true;
    }
    return success;
}

c_tag_resource_page_range_allocator * c_tag_resource_page_table::c_tag_resource_lruv_cache::get_storage_allocator(void)
{
    vassert_tag_debug_untracked_jul_11_2011(3842, !m_memory_stolen, "either someone has stolen memory and not returned it or I suck");
    return m_storage_allocator;
}

s_lruv_cache * c_tag_resource_page_table::c_tag_resource_lruv_cache::get_lruv_cache_for_reporting(void)
{
    return m_lruv_cache;
}

/* ---------- page datum */

c_tag_resource_page_table::c_tag_resource_page_datum::c_tag_resource_page_datum(
    s_tag_resource_location_handle_struct * page_handle,
    s_tag_resource_page_datum * resource_datum,
    c_tag_resource_cache_file_location_handler * location_handler,
    c_tag_resource_cache_published_location_interface * published_location_interface,
    c_tag_resource_lruv_cache const * lruv_cache) :
    m_page_handle(page_handle),
    m_resource_datum(resource_datum),
    m_location_handler(location_handler),
    m_published_location_interface(published_location_interface),
    m_lruv_cache(lruv_cache)
{
}

bool c_tag_resource_page_table::c_tag_resource_page_datum::test_flag(e_tag_resource_page_datum_bit bit) const
{
    return m_resource_datum->test_flag(bit);
}

bool s_tag_resource_page_datum::test_flag(e_tag_resource_page_datum_bit bit) const
{
    return m_flags.test(bit);
}

void c_tag_resource_page_table::c_tag_resource_page_datum::set_flag(e_tag_resource_page_datum_bit bit, bool value)
{
    m_resource_datum->set_flag(bit, value);
}

void s_tag_resource_page_datum::set_flag(e_tag_resource_page_datum_bit bit, bool value)
{
    m_flags.set(bit, value);
}

e_tag_resource_page_datum_state c_tag_resource_page_table::c_tag_resource_page_datum::get_state(void) const
{
    return m_resource_datum->get_state();
}

e_tag_resource_page_datum_state s_tag_resource_page_datum::get_state(void) const
{
    return m_state;
}

void c_tag_resource_page_table::c_tag_resource_page_datum::set_state(e_tag_resource_page_datum_state state)
{
    m_resource_datum->set_state(state);
}

void s_tag_resource_page_datum::set_state(e_tag_resource_page_datum_state state)
{
    c_enum<e_tag_resource_page_datum_state, unsigned char, 0, 5> new_state(state);
    m_state = new_state;
}

void c_tag_resource_page_table::c_tag_resource_page_datum::set_priority(unsigned long priority)
{
    m_resource_datum->m_priority = priority;
}

unsigned long c_tag_resource_page_table::c_tag_resource_page_datum::get_priority(void)
{
    return m_resource_datum->m_priority;
}

c_basic_buffer<void> const c_tag_resource_page_table::c_tag_resource_page_datum::get_buffer(void) const
{
    return get_allocated_buffer();
}

c_basic_buffer<void> const c_tag_resource_page_table::c_tag_resource_page_datum::get_allocated_buffer(void) const
{
    assert_tag_debug_untracked_jul_11_2011(3961, m_resource_datum->allocated_data.is_equal(get_lruv_page_buffer()));
    return get_lruv_page_buffer();
}

c_basic_buffer<void> const c_tag_resource_page_table::c_tag_resource_page_datum::get_lruv_page_buffer(void) const
{
    return (m_resource_datum->m_lruv_page_handle != NONE)
        ? m_lruv_cache->get_block_page_buffer(m_resource_datum->m_lruv_page_handle)
        : c_basic_buffer<void>();
}

void c_tag_resource_page_table::c_tag_resource_page_datum::set_page_buffer(c_basic_buffer<void> new_buffer)
{
    assert_tag_debug_untracked_jul_11_2011(3976, new_buffer.is_equal(get_lruv_page_buffer()));
    m_resource_datum->allocated_data = new_buffer;
}

void c_tag_resource_page_table::c_tag_resource_page_datum::update_page_buffer_on_move(c_basic_buffer<void> new_buffer)
{
    m_resource_datum->allocated_data = new_buffer;
}

void c_tag_resource_page_table::c_tag_resource_page_datum::update_page_buffer_on_clone(
    c_basic_buffer<void> new_buffer,
    long new_lruv_handle)
{
    m_resource_datum->allocated_data = new_buffer;
    m_resource_datum->m_lruv_page_handle = new_lruv_handle;
}

void c_tag_resource_page_table::c_tag_resource_page_datum::clear_page_buffer(void)
{
    assert_tag_debug_untracked_jul_11_2011(4003, get_lruv_page_buffer().empty());
    m_resource_datum->allocated_data.clear();
}

void c_tag_resource_page_table::c_tag_resource_page_datum::set_lruv_page_handle(long lruv_page_handle)
{
    assert_tag_debug_untracked_jul_11_2011(4013, lruv_page_handle!=NONE);
    m_resource_datum->m_lruv_page_handle = lruv_page_handle;
}

void c_tag_resource_page_table::c_tag_resource_page_datum::clear_lruv_page_handle(void)
{
    m_resource_datum->m_lruv_page_handle = NONE;
}

bool c_tag_resource_page_table::c_tag_resource_page_datum::is_usable(void) const
{
    return get_state() >= _tag_resource_page_state_valid;
}

bool c_tag_resource_page_table::c_tag_resource_page_datum::is_pending(void) const
{
    return m_resource_datum->get_reservation() == _tag_resource_page_reservation_pending;
}

e_tag_resource_page_reservation s_tag_resource_page_datum::get_reservation(void) const
{
    return m_reservation;
}

bool c_tag_resource_page_table::c_tag_resource_page_datum::is_optional(void) const
{
    return m_resource_datum->get_reservation() == _tag_resource_page_reservation_deferred;
}

bool c_tag_resource_page_table::c_tag_resource_page_datum::get_sub_location(
    s_indirect_cache_file_sub_location * out_sub_location) const
{
    return m_location_handler->get_location_sub_location(m_page_handle, out_sub_location);
}

unsigned long c_tag_resource_page_table::c_tag_resource_page_datum::get_file_size(void) const
{
    unsigned long size = 0;
    s_indirect_cache_file_sub_location sub_location;
    if (get_sub_location(&sub_location))
    {
        size = sub_location.size;
    }
    return size;
}

unsigned long c_tag_resource_page_table::c_tag_resource_page_datum::get_used_memory_size(void) const
{
    return m_location_handler->get_location_memory_size(m_page_handle);
}

bool c_tag_resource_page_table::c_tag_resource_page_datum::try_to_get_checksum(
    s_cache_file_resource_checksum * out_checksum) const
{
    return m_location_handler->try_to_get_location_checksum(m_page_handle, out_checksum);
}

unsigned __int64 c_tag_resource_page_table::c_tag_resource_page_datum::get_cache_location_identifier(void)
{
    return m_location_handler->get_location_indirect_identifier(m_page_handle);
}

bool c_tag_resource_page_table::c_tag_resource_page_datum::is_always_locked(void) const
{
    return (is_necessary() || is_pending()) && !is_optional();
}

bool c_tag_resource_page_table::c_tag_resource_page_datum::can_free_for_required_memory(void) const
{
    return !is_necessary() && !is_pending();
}

bool c_tag_resource_page_table::c_tag_resource_page_datum::is_necessary(void) const
{
    return m_resource_datum->m_reservation >= _tag_resource_page_reservation_required;
}

bool c_tag_resource_page_table::c_tag_resource_page_datum::is_potentially_active(void) const
{
    return m_resource_datum->m_reservation == _tag_resource_page_reservation_deferred
        || m_resource_datum->m_reservation == _tag_resource_page_reservation_required;
}

bool c_tag_resource_page_table::c_tag_resource_page_datum::should_actually_prefetch(void) const
{
    return m_resource_datum->m_reservation == _tag_resource_page_reservation_none
        && m_resource_datum->test_flag(_tag_resource_page_prefetch_bit);
}

bool c_tag_resource_page_table::c_tag_resource_page_datum::address_is_pinned(void) const
{
    return m_resource_datum->m_pin_count.locked();
}

bool c_tag_resource_page_table::c_tag_resource_page_datum::address_is_locked(void) const
{
    return address_is_pinned() && m_published_location_interface->address_is_locked_externally(m_page_handle);
}

bool c_tag_resource_page_table::c_tag_resource_page_datum::address_is_published(void) const
{
    return m_published_location_interface->address_is_locked_externally(m_page_handle);
}

e_tag_resource_page_reservation c_tag_resource_page_table::c_tag_resource_page_datum::get_reservation(void) const
{
    return m_resource_datum->get_reservation();
}

void c_tag_resource_page_table::c_tag_resource_page_datum::set_reservation(e_tag_resource_page_reservation reservation)
{
    m_resource_datum->set_reservation(reservation);
}

void s_tag_resource_page_datum::set_reservation(e_tag_resource_page_reservation reservation)
{
    c_enum<e_tag_resource_page_reservation, short, 0, 4> new_reservation(reservation);
    m_reservation = new_reservation;
}

void c_tag_resource_page_table::c_tag_resource_page_datum::pin(void)
{
    m_resource_datum->m_pin_count.acquire();
}

void c_tag_resource_page_table::c_tag_resource_page_datum::unpin(void)
{
    m_resource_datum->m_pin_count.release();
}

void c_tag_resource_page_table::c_tag_resource_page_datum::add_control_reference(void)
{
    m_resource_datum->m_control_references.acquire();
}

void c_tag_resource_page_table::c_tag_resource_page_datum::remove_control_reference(void)
{
    m_resource_datum->m_control_references.release();
}

bool c_tag_resource_page_table::c_tag_resource_page_datum::any_control_references(void) const
{
    return m_resource_datum->m_control_references.locked();
}

s_tag_resource_location_handle_struct * c_tag_resource_page_table::c_tag_resource_page_datum::get_location_handle(void) const
{
    return m_page_handle;
}

long c_tag_resource_page_table::c_tag_resource_page_datum::get_page_handle_for_lruv_mapping(void) const
{
    return location_handle_to_datum_index(m_page_handle);
}

long c_tag_resource_page_table::c_tag_resource_page_datum::get_lruv_block_index(void) const
{
    return m_resource_datum->m_lruv_page_handle;
}

long c_tag_resource_page_table::c_tag_resource_page_datum::get_absolute_internal_index(void) const
{
    long datum_index = location_handle_to_datum_index(m_page_handle);
    return DATUM_INDEX_TO_ABSOLUTE_INDEX(datum_index);
}

bool c_tag_resource_page_table::c_tag_resource_page_datum::validate_buffer(void)
{
    s_cache_file_resource_checksum checksum;
    bool has_checksum = try_to_get_checksum(&checksum);
    c_basic_buffer<void> page_buffer = get_buffer();
    unsigned long used_size = get_used_memory_size();
    bool result = false;
    if (has_checksum)
    {
        bool full_valid = cache_file_resource_checksum_validate(page_buffer.begin(), used_size, &checksum);
        bool fast_valid = cache_file_resource_checksum_validate_fast(page_buffer.begin(), used_size, &checksum);
        vassert_tag_debug_untracked_jul_11_2011(
            4228,
            full_valid && fast_valid,
            c_string_builder("bad page checksum after read! %s", describe_page().get_string()));
    }
    if (has_checksum)
    {
        result = cache_file_resource_checksum_validate_fast(page_buffer.begin(), used_size, &checksum);
        if (!result)
        {
            static volatile long x_event_category_index = -1;
            s_event_properties properties = { _event_error, 0, x_event_category_index };
            c_event_wrapper event_wrapper(&properties);
            if (event_query(&properties))
            {
                long event_id = event_wrapper.process(
                    "page %s checksum validation failed",
                    describe_page().get_string());
                if (properties.category_index == -1)
                {
                    event_store_category(event_id, &x_event_category_index);
                }
            }
        }
    }
    if (result)
    {
    }
    else
    {
        if (!has_checksum && get_reservation() == _tag_resource_page_reservation_none && !any_control_references())
        {
            result = true;
        }
        else if (!has_checksum)
        {
            result = true;
        }
    }
    return result;
}

bool c_tag_resource_page_table::c_tag_resource_page_datum::failed(void) const
{
    return test_flag(_tag_resource_page_checksum_failure_bit) || test_flag(_tag_resource_page_disk_failure_bit);
}

void c_tag_resource_page_table::c_tag_resource_page_datum::clear_failures(void)
{
    set_flag(_tag_resource_page_checksum_failure_bit, false);
    set_flag(_tag_resource_page_disk_failure_bit, false);
}

c_static_string<512> c_tag_resource_page_table::c_tag_resource_page_datum::describe_page(void)
{
    c_static_string<512> page_description;
    bool location_described = m_location_handler->describe_location(m_page_handle, page_description.get_buffer());
    if (!location_described)
    {
        m_published_location_interface->describe_page_last_resort(m_page_handle, page_description.get_buffer());
    }
    page_description.null_terminate();
    page_description.append(
        is_pending() ? " pending" :
        (is_optional() ? " optional" :
        (should_actually_prefetch() ? " prefetch" : " required")));
    page_description.append_print("[%04x]", get_absolute_internal_index());
    return page_description;
}

void c_tag_resource_page_table::update_status_lines(void)
{
    m_lruv_cache.update_status_lines();
    if (m_status_lines_initialized)
    {
        unsigned long total_necessary = 0;
        unsigned long page_deferred = 0;
        unsigned long page_locked_bytes = 0;
        unsigned long reading_bytes = 0;
        unsigned long prefetch_only = 0;
        unsigned long pref_requested = 0;
        unsigned long all_prefetch = 0;
        c_data_iterator<void> iterator;
        iterator.begin(m_resource_page_data);
        while (iterator.next())
        {
            c_tag_resource_page_datum page = get_resource_page_from_page_iterator(iterator);
            if (page.is_necessary())
            {
                total_necessary += page.get_buffer().size();
            }
            else if (page.is_potentially_active() && m_published_resource_interface->page_is_desired(page.get_location_handle()))
            {
                page_deferred += page.get_buffer().size();
            }
            if (page.address_is_locked())
            {
                page_locked_bytes += page.get_buffer().size();
            }
            if (page.get_state() == _tag_resource_page_state_read_in_progress)
            {
                reading_bytes += page.get_buffer().size();
            }
            if (page.test_flag(_tag_resource_page_prefetch_bit))
            {
                pref_requested += m_lruv_cache.align_allocation_size(page.get_used_memory_size());
                if (page.test_flag(_tag_resource_page_allocated_bit))
                {
                    all_prefetch += m_lruv_cache.align_allocation_size(page.get_used_memory_size());
                    if (page.should_actually_prefetch())
                    {
                        prefetch_only += page.get_buffer().size();
                    }
                }
            }
        }
        status_line_printf(&m_status_lines[0], "necessary size= (%.2f MB)", static_cast<float>(total_necessary) / 1048576.0f);
        status_line_set_flag(&m_status_lines[0], _status_line_visible_bit, true);
        status_line_printf(&m_status_lines[1], "deferred size= (%.2f MB)", static_cast<float>(page_deferred) / 1048576.0f);
        status_line_set_flag(&m_status_lines[1], _status_line_visible_bit, true);
        status_line_printf(&m_status_lines[2], "address_locked size= (%.2f MB)", static_cast<float>(page_locked_bytes) / 1048576.0f);
        status_line_set_flag(&m_status_lines[2], _status_line_visible_bit, true);
        status_line_printf(&m_status_lines[3], "read_in_progress size= (%.2f MB)", static_cast<float>(reading_bytes) / 1048576.0f);
        status_line_set_flag(&m_status_lines[3], _status_line_visible_bit, true);
        status_line_printf(&m_status_lines[4], "only prefetch size= (%.2f MB)", static_cast<float>(prefetch_only) / 1048576.0f);
        status_line_set_flag(&m_status_lines[4], _status_line_visible_bit, true);
        status_line_printf(&m_status_lines[5], "requested prefetch size= (%.2f MB)", static_cast<float>(pref_requested) / 1048576.0f);
        status_line_set_flag(&m_status_lines[5], _status_line_visible_bit, true);
        status_line_printf(&m_status_lines[6], "total prefetch size= (%.2f MB)", static_cast<float>(all_prefetch) / 1048576.0f);
        status_line_set_flag(&m_status_lines[6], _status_line_visible_bit, true);
    }
}

void c_tag_resource_page_table::idle(void)
{
    m_lruv_cache.idle();
}

bool c_tag_resource_page_table::run_defrag_loop(void)
{
    return m_lruv_cache.defrag(m_published_resource_interface);
}

void c_tag_resource_page_table::verify_internal_state(void)
{
    c_data_iterator<void> iterator;
    iterator.begin(m_resource_page_data);
    while (iterator.next())
    {
        c_tag_resource_page_datum resource_page = get_resource_page_from_page_iterator(iterator);
        bool valid_state = resource_page.get_state() >= _tag_resource_page_state_valid;
        bool flag_is_valid = m_ready_pages_flags.test(resource_page.get_absolute_internal_index());
        c_basic_buffer<void> page_buffer = resource_page.get_buffer();
        vassert_tag_debug_untracked_jul_11_2011(1397, valid_state == flag_is_valid, resource_page.describe_page());
    }
}

void c_tag_resource_page_table::validate_all_pages(void)
{
    c_data_iterator<void> iterator;
    iterator.begin(m_resource_page_data);
    while (iterator.next())
    {
        c_tag_resource_page_datum resource_page = get_resource_page_from_page_iterator(iterator);
        s_cache_file_resource_checksum checksum;
        if (resource_page.is_usable() && resource_page.try_to_get_checksum(&checksum))
        {
            c_basic_buffer<void const> view(resource_page.get_buffer(), 0, resource_page.get_used_memory_size());
            unsigned long verify_crc = crc_checksum_buffer(crc_new(), view.begin(), view.size());
            if (verify_crc != checksum.crc)
            {
                vassert_tag_debug_untracked_jul_11_2011(
                    1423,
                    false,
                    c_string_builder("%s failed crc checksum, someone probably stomped on this!", resource_page.describe_page().get_string()));
                {
                    static volatile long x_event_category_index = -1;
                    s_event_properties properties = { _event_critical, 0, x_event_category_index };
                    c_event_wrapper event_wrapper(&properties);
                    if (event_query(&properties))
                    {
                        long event_id = event_wrapper.process(
                            "tags:resources: %s failed crc checksum, someone stomped on this!",
                            resource_page.describe_page().get_string());
                        if (properties.category_index == -1)
                        {
                            event_store_category(event_id, &x_event_category_index);
                        }
                    }
                }
            }
        }
    }
}

bool c_tag_resource_page_table::request_page_async(s_tag_resource_location_handle_struct * page_handle, s_indirect_cache_file_read_request const * read_request)
{
    bool ok = false;
    long datum_index = datum_new(m_pending_resource_requests);
    if (datum_index != NONE)
    {
        c_tag_resource_page_datum resource_page = get_resource_page_from_handle(page_handle);
        m_lruv_cache.make_page_writeable(resource_page.get_lruv_block_index());
        s_tag_resource_cache_file_async_read_datum * async_datum = m_pending_resource_requests.get_mutable(datum_index);
        async_datum->m_location_handle = page_handle;
        ok = m_reader->request_data_async(read_request, &async_datum->m_finished, &async_datum->m_io_marker);
        if (!ok)
        {
            m_lruv_cache.make_page_read_only(resource_page.get_lruv_block_index());
            datum_delete(m_pending_resource_requests, datum_index);
        }
    }
    return ok;
}

void c_tag_resource_page_table::demand_page(s_tag_resource_location_handle_struct * page_handle, unsigned long priority, c_tag_resource_page_table_io_listener * io_listener)
{
    if (page_handle_is_valid_handle(page_handle))
    {
        c_tag_resource_page_datum resource_page = get_resource_page_from_handle(page_handle);
        resource_page.set_priority(priority);
        if ((resource_page.is_potentially_active() || resource_page.is_pending() || resource_page.should_actually_prefetch()) &&
            can_demand_more_pages())
        {
            c_tag_resource_page_table_io_wrapper<&c_tag_resource_page_table::request_page_async> io_wrapper(this);
            request_page_internal(page_handle, &io_wrapper, io_listener);
        }
    }
}

void c_tag_resource_page_table::touch_page(s_tag_resource_location_handle_struct * page_handle)
{
    if (page_handle_is_valid_handle(page_handle))
    {
        c_tag_resource_page_datum resource_page = get_resource_page_from_handle(page_handle);
        if (resource_page.is_potentially_active() && resource_page.get_buffer().size() != 0 && resource_page.get_state() >= _tag_resource_page_state_valid)
        {
            m_lruv_cache.touch_page(resource_page.get_lruv_block_index());
        }
    }
}

bool c_tag_resource_page_table::page_failed_to_load(s_tag_resource_location_handle_struct * page_handle)
{
    bool failed = false;
    if (page_handle_is_valid_handle(page_handle))
    {
        c_tag_resource_page_datum resource_page = get_resource_page_from_handle(page_handle);
        if (resource_page.failed())
        {
            failed = true;
        }
    }
    return failed;
}

long c_tag_resource_page_table::get_resource_page_lruv_block_index(s_tag_resource_location_handle_struct * page_handle)
{
    c_tag_resource_page_datum page = get_resource_page_from_handle(page_handle);
    return page.get_lruv_block_index();
}

void c_tag_resource_page_table::get_necessary_and_allocated_resource_space(
    unsigned long * out_required_size,
    unsigned long * out_allocated_required_size,
    unsigned long * out_optional_size,
    unsigned long * out_allocated_optional_size)
{
    c_data_iterator<void> iterator;
    iterator.begin(m_resource_page_data);
    unsigned long bytes_required = 0;
    unsigned long opt_usage = 0;
    unsigned long allocated_req_size = 0;
    unsigned long allocated_opt_bytes = 0;
    while (iterator.next())
    {
        c_tag_resource_page_datum resource_page = get_resource_page_from_page_iterator(iterator);
        if (resource_page.should_actually_prefetch())
        {
            opt_usage += align_to_page_size(resource_page.get_used_memory_size());
            if (resource_page.test_flag(_tag_resource_page_allocated_bit))
            {
                allocated_opt_bytes += align_to_page_size(resource_page.get_used_memory_size());
            }
        }
        else if (resource_page.is_always_locked())
        {
            bytes_required += align_to_page_size(resource_page.get_used_memory_size());
            if (resource_page.test_flag(_tag_resource_page_allocated_bit))
            {
                allocated_req_size += align_to_page_size(resource_page.get_used_memory_size());
            }
        }
        else if (resource_page.is_potentially_active() && resource_page.is_optional())
        {
            opt_usage += align_to_page_size(resource_page.get_used_memory_size());
            if (resource_page.test_flag(_tag_resource_page_allocated_bit))
            {
                allocated_opt_bytes += align_to_page_size(resource_page.get_used_memory_size());
            }
        }
    }
    if (out_required_size)
    {
        *out_required_size = bytes_required;
    }
    if (out_optional_size)
    {
        *out_optional_size = opt_usage;
    }
    if (out_allocated_required_size)
    {
        *out_allocated_required_size = allocated_req_size;
    }
    if (out_allocated_optional_size)
    {
        *out_allocated_optional_size = allocated_opt_bytes;
    }
}

void c_tag_resource_page_table::get_necessary_resource_space(
    unsigned long * out_required_size,
    unsigned long * out_allocated_required_size,
    unsigned long * out_optional_size,
    unsigned long * out_allocated_optional_size)
{
    get_necessary_and_allocated_resource_space(out_required_size, out_optional_size, out_allocated_required_size, out_allocated_optional_size);
}

bool c_tag_resource_page_table::can_demand_more_pages_for_io(void)
{
    return m_pending_resource_requests.get_data()->actual_count < m_pending_resource_requests.get_data()->maximum_count;
}

bool c_tag_resource_page_table::can_demand_more_pages(void)
{
    bool can_demand = !font_package_cache_busy() && can_demand_more_pages_for_io();
    return can_demand;
}

bool c_tag_resource_page_table::lock_prefetch_pages(bool lock)
{
    bool previous_lock = m_lock_prefetch_pages;
    m_lock_prefetch_pages = lock;
    return previous_lock;
}

void c_tag_resource_page_table::reset_due_to_zone_state_changes(void)
{
    m_pending_page_iterator.begin(m_resource_page_data);
    m_can_prefetch_more_pages = false;
    m_prefetch_stopwatch.reset();
}

void c_tag_resource_page_table::try_to_load_more_pending_pages(c_tag_resource_page_table_io_listener * io_listener)
{
    if (!m_can_prefetch_more_pages && datum_try_and_get_const(m_pending_page_iterator.m_iterator.data, m_pending_page_iterator.m_iterator.index) == NULL)
    {
        advance_to_next_unread_allocated_pending_page();
    }
    if (!m_can_prefetch_more_pages && m_pending_page_iterator.get_index() == NONE)
    {
        advance_to_next_unread_allocated_pending_page();
        long current_page_datum_index = m_pending_page_iterator.get_index();
        if (current_page_datum_index != NONE)
        {
            c_tag_resource_page_datum pending_page = get_resource_page_from_page_iterator(m_pending_page_iterator);
            assert_tag_debug_untracked_jul_11_2011(1658, pending_page.get_state()<=_tag_resource_page_state_read_in_progress);
        }
    }
    if (!m_can_prefetch_more_pages)
    {
        long current_page_datum_index = m_pending_page_iterator.get_index();
        assert_tag_debug_untracked_jul_11_2011(1667, current_page_datum_index!=NONE);
        c_tag_resource_page_datum pending_page = get_resource_page_from_page_iterator(m_pending_page_iterator);
        assert_tag_debug_untracked_jul_11_2011(1671, pending_page.is_pending() || pending_page.should_actually_prefetch());
        bool read_started = false;
        if (pending_page.get_state() < _tag_resource_page_state_read_in_progress && can_demand_more_pages())
        {
            read_started = true;
            demand_page(pending_page.get_location_handle(), 0, io_listener);
        }
        bool move_to_next = false;
        if (read_started)
        {
            if (pending_page.get_state() < _tag_resource_page_state_read_in_progress)
            {
                m_loaded_prefetch_size += pending_page.get_file_size();
            }
            move_to_next = true;
        }
        else if (pending_page.get_state() >= _tag_resource_page_state_valid)
        {
            move_to_next = true;
        }
        if (move_to_next)
        {
            advance_to_next_unread_allocated_pending_page();
        }
    }
}

unsigned long c_tag_resource_page_table::get_prefetch_paging_size(void)
{
    return m_total_prefetch_size;
}

float c_tag_resource_page_table::prefetch_paging_progress(void)
{
    float progress = 1.0f;
    if (m_total_prefetch_size != 0 && !all_pending_pages_processed())
    {
        unsigned long loaded_size = m_loaded_prefetch_size;
        c_data_iterator<s_tag_resource_cache_file_async_read_datum> iterator;
        iterator.begin(m_pending_resource_requests);
        while (iterator.next())
        {
            s_tag_resource_cache_file_async_read_datum * async_datum = iterator.get_datum();
            c_tag_resource_page_datum page = get_resource_page_from_handle(async_datum->m_location_handle);
            if (page.should_actually_prefetch())
            {
                loaded_size += async_datum->m_finished.peek();
            }
        }
        if (m_requested_prefetch_size > 0)
        {
            progress = static_cast<float>(loaded_size) / static_cast<float>(m_requested_prefetch_size);
        }
        else
        {
            progress = static_cast<float>(loaded_size) / static_cast<float>(m_total_prefetch_size);
        }
    }
    return (progress > 0.0f ? progress : 0.0f) < 1.0f ? (progress > 0.0f ? progress : 0.0f) : 1.0f;
}

bool c_tag_resource_page_table::all_pending_pages_processed(void)
{
    bool all_processed = false;
    if (m_can_prefetch_more_pages)
    {
        if (m_loaded_prefetch_size >= m_total_prefetch_size)
        {
            all_processed = true;
        }
        else
        {
            bool has_pending = false;
            c_data_iterator<s_tag_resource_cache_file_async_read_datum> iterator;
            iterator.begin(m_pending_resource_requests);
            while (iterator.next())
            {
                s_tag_resource_cache_file_async_read_datum * async_datum = iterator.get_datum();
                c_tag_resource_page_datum page = get_resource_page_from_handle(async_datum->m_location_handle);
                if (page.should_actually_prefetch())
                {
                    has_pending = true;
                }
            }
            all_processed = !has_pending;
        }
    }
    return all_processed;
}

void c_tag_resource_page_table::advance_to_next_unread_allocated_pending_page(void)
{
    while (!m_can_prefetch_more_pages)
    {
        if (m_pending_page_iterator.next())
        {
            c_tag_resource_page_datum pending_page = get_resource_page_from_page_iterator(m_pending_page_iterator);
            if ((m_stop_prefetching_signaled || !pending_page.should_actually_prefetch()) &&
                pending_page.get_state() < _tag_resource_page_state_read_in_progress &&
                (pending_page.is_pending() || pending_page.should_actually_prefetch()))
            {
                return;
            }
        }
        else
        {
            m_prefetch_stopwatch.hold();
            {
                static volatile long x_event_category_index = -1;
                s_event_properties properties = { _event_message, 0, x_event_category_index };
                c_event_wrapper event_wrapper(&properties);
                if (event_query(&properties))
                {
                    long event_id = event_wrapper.process(
                        "prefetch actual bandwidth: %.2f kb/sec, (%.2f kb, %.2f sec)",
                        (static_cast<float>(m_total_prefetch_size) / 1024.0f) / ((k_min_prefetch_elapsed_seconds > m_prefetch_stopwatch.total_elapsed_time_in_seconds()) ? k_min_prefetch_elapsed_seconds : m_prefetch_stopwatch.total_elapsed_time_in_seconds()),
                        static_cast<float>(m_total_prefetch_size) / 1024.0f,
                        m_prefetch_stopwatch.total_elapsed_time_in_seconds());
                    if (properties.category_index == -1)
                    {
                        event_store_category(event_id, &x_event_category_index);
                    }
                }
            }
            m_can_prefetch_more_pages = true;
        }
    }
}

void c_tag_resource_page_table::signal_stop_prefetching(void)
{
    m_stop_prefetching_signaled = false;
}

void c_tag_resource_page_table::restart_prefetching(void)
{
    m_stop_prefetching_signaled = true;
}

bool c_tag_resource_page_table::prefetching_is_idle(void)
{
    bool idle = false;
    if (!m_stop_prefetching_signaled)
    {
        idle = true;
        c_data_iterator<s_tag_resource_cache_file_async_read_datum> iterator;
        iterator.begin(m_pending_resource_requests);
        while (iterator.next())
        {
            s_tag_resource_cache_file_async_read_datum * async_datum = iterator.get_datum();
            c_tag_resource_page_datum page = get_resource_page_from_handle(async_datum->m_location_handle);
            if (page.should_actually_prefetch())
            {
                idle = false;
            }
        }
    }
    return idle;
}

bool c_tag_resource_page_table::can_get_page_data(s_tag_resource_location_handle_struct * page_handle)
{
    c_tag_resource_page_datum resource_page = get_resource_page_from_handle(page_handle);
    return resource_page.get_state() == _tag_resource_page_state_pinned;
}

c_basic_buffer<void> c_tag_resource_page_table::get_page_data_slow(s_tag_resource_location_handle_struct * page_handle)
{
    c_tag_resource_page_datum resource_page = get_resource_page_from_handle(page_handle);
    assert_tag_debug_untracked_jul_11_2011(2474, resource_page.get_state()==_tag_resource_page_state_pinned);
    return resource_page.get_buffer();
}

long c_tag_resource_page_table::get_page_snapshot(s_tag_resource_location_handle_struct * page_handle)
{
    long page_snapshot = NONE;
    c_tag_resource_page_datum resource_page = get_resource_page_from_handle(page_handle);
    if (resource_page.get_state() >= _tag_resource_page_state_valid)
    {
        page_snapshot = m_lruv_cache.get_page_index(resource_page.get_lruv_block_index());
        assert_tag_debug_untracked_jul_11_2011(2488, page_snapshot<MAX_INDEX_WITH_BITS(k_maximum_resource_page_state_bits));
    }
    return page_snapshot;
}

unsigned long c_tag_resource_page_table::get_page_size(s_tag_resource_location_handle_struct * page_handle)
{
    c_tag_resource_page_datum resource_page = get_resource_page_from_handle(page_handle);
    return align_to_page_size(resource_page.get_used_memory_size());
}

bool c_tag_resource_page_table::page_needs_byteswapping(s_tag_resource_location_handle_struct * page_handle)
{
    c_tag_resource_page_datum resource_page = get_resource_page_from_handle(page_handle);
    return resource_page.test_flag(_tag_resource_page_unknown4_bit);
}

void c_tag_resource_page_table::set_page_always_needs_byteswapping(s_tag_resource_location_handle_struct * page_handle, bool needs_byteswapping)
{
    c_tag_resource_page_datum resource_page = get_resource_page_from_handle(page_handle);
    assert_tag_debug_untracked_jul_11_2011(2517, resource_page.get_state()==_tag_resource_page_state_unready);
    resource_page.set_flag(_tag_resource_page_needs_byteswap_bit, needs_byteswapping);
    resource_page.set_flag(_tag_resource_page_unknown4_bit, resource_page.test_flag(_tag_resource_page_needs_byteswap_bit));
}

void c_tag_resource_page_table::set_page_currently_needs_byteswapping(s_tag_resource_location_handle_struct * page_handle, bool needs_byteswapping)
{
    c_tag_resource_page_datum resource_page = get_resource_page_from_handle(page_handle);
    resource_page.set_flag(_tag_resource_page_unknown4_bit, needs_byteswapping);
}

c_wrapped_flags const & c_tag_resource_page_table::get_ready_pages(void) const
{
    return m_ready_pages_flags;
}

void c_tag_resource_page_table::advance_cache_frame(void)
{
    assert_tag_debug_untracked_jul_11_2011(2545, m_lock_prefetch_pages);
    m_lruv_cache.idle();
}

bool c_tag_resource_page_table::reserve_page_data(s_tag_resource_location_handle_struct * page_handle, c_tag_resource_page_table_io_listener * io_listener)
{
    bool reserved = false;
    c_tag_resource_page_datum resource_page = get_resource_page_from_handle(page_handle);
    if (resource_page.get_state() == _tag_resource_page_state_unready)
    {
        assert_tag_debug_untracked_jul_11_2011(2559, resource_page.get_buffer().empty());
        {
            static volatile long x_event_category_index = -1;
            s_event_properties properties = { _event_status, 0, x_event_category_index };
            c_event_wrapper event_wrapper(&properties);
            if (event_query(&properties))
            {
                long event_id = event_wrapper.process(
                    "tags:resources:cache:adopting: %s",
                    resource_page.describe_page().get_string());
                if (properties.category_index == -1)
                {
                    event_store_category(event_id, &x_event_category_index);
                }
            }
        }
        if (resource_page.get_used_memory_size() != 0)
        {
            if (allocate_page_data(page_handle))
            {
                set_page_state(page_handle, _tag_resource_page_state_allocated);
                reserved = true;
            }
            else if (resource_page.get_used_memory_size() == 0)
            {
                resource_page.clear_lruv_page_handle();
                set_page_state(page_handle, _tag_resource_page_state_allocated);
                reserved = true;
            }
            else
            {
                static volatile long x_event_category_index = -1;
                s_event_properties properties = { _event_status, 0, x_event_category_index };
                c_event_wrapper event_wrapper(&properties);
                if (event_query(&properties))
                {
                    long event_id = event_wrapper.process(
                        "tags:resources:cache:adopting:failed: ADOPTING! %s",
                        resource_page.describe_page().get_string());
                    if (properties.category_index == -1)
                    {
                        event_store_category(event_id, &x_event_category_index);
                    }
                }
            }
        }
        else
        {
            mark_valid_page(page_handle, io_listener);
            reserved = true;
        }
    }
    return reserved;
}

bool c_tag_resource_page_table::allocate_page_data(s_tag_resource_location_handle_struct * page_handle)
{
    bool allocated = false;
    c_tag_resource_page_datum resource_page = get_resource_page_from_handle(page_handle);
    assert_tag_debug_untracked_jul_11_2011(2603, !resource_page.test_flag(_tag_resource_page_allocated_bit));
    {
        static volatile long x_event_category_index = -1;
        s_event_properties properties = { _event_verbose, 0, x_event_category_index };
        c_event_wrapper event_wrapper(&properties);
        if (event_query(&properties))
        {
            long event_id = event_wrapper.process(
                "tags:resources:cache:lruv:alloc:attempt: allocating %s",
                resource_page.describe_page().get_string());
            if (properties.category_index == -1)
            {
                event_store_category(event_id, &x_event_category_index);
            }
        }
    }
    long lruv_page_handle = m_lruv_cache.allocate_page(
        &m_lruv_handler,
        resource_page.get_page_handle_for_lruv_mapping(),
        resource_page.get_used_memory_size(),
        resource_page.is_optional());
    if (lruv_page_handle != NONE)
    {
        resource_page.set_lruv_page_handle(lruv_page_handle);
        resource_page.set_page_buffer(m_lruv_cache.get_block_page_buffer(lruv_page_handle));
        {
            static volatile long x_event_category_index = -1;
            s_event_properties properties = { _event_verbose, 0, x_event_category_index };
            c_event_wrapper event_wrapper(&properties);
            if (event_query(&properties))
            {
                long event_id = event_wrapper.process(
                    "tags:resources:cache:lruv:alloc:success: allocated %s",
                    resource_page.describe_page().get_string());
                if (properties.category_index == -1)
                {
                    event_store_category(event_id, &x_event_category_index);
                }
            }
        }
        resource_page.set_flag(_tag_resource_page_allocated_bit, true);
        if (resource_page.is_always_locked())
        {
            m_lruv_cache.mark_page_always_locked(resource_page.get_lruv_block_index(), true);
        }
        allocated = true;
    }
    return allocated;
}

void c_tag_resource_page_table::flush_page_data(s_tag_resource_location_handle_struct * page_handle)
{
    c_tag_resource_page_datum resource_page = get_resource_page_from_handle(page_handle);
    if (resource_page.get_state() > _tag_resource_page_state_unready)
    {
        static volatile long x_event_category_index = -1;
        s_event_properties properties = { _event_status, 0, x_event_category_index };
        c_event_wrapper event_wrapper(&properties);
        if (event_query(&properties))
        {
            long event_id = event_wrapper.process(
                "tags:resources:cache:unloading: %s: state: %d",
                resource_page.describe_page().get_string(),
                resource_page.get_state());
            if (properties.category_index == -1)
            {
                event_store_category(event_id, &x_event_category_index);
            }
        }
    }
    assert_tag_debug_untracked_jul_11_2011(2641, !resource_page.is_always_locked());
    vassert_tag_debug_untracked_jul_11_2011(2642, !resource_page.address_is_published(), resource_page.describe_page());
    if (resource_page.get_state() >= _tag_resource_page_state_valid)
    {
        m_published_resource_interface->prepare_for_delete(page_handle);
    }
    flush_page_data_no_notification(page_handle);
}

void c_tag_resource_page_table::flush_page_data_no_notification(s_tag_resource_location_handle_struct * page_handle)
{
    c_tag_resource_page_datum resource_page = get_resource_page_from_handle(page_handle);
    if (resource_page.get_state() > _tag_resource_page_state_unready)
    {
        static volatile long x_event_category_index = -1;
        s_event_properties properties = { _event_status, 0, x_event_category_index };
        c_event_wrapper event_wrapper(&properties);
        if (event_query(&properties))
        {
            long event_id = event_wrapper.process(
                "tags:resources:cache:unloading: %s: state: %d",
                resource_page.describe_page().get_string(),
                resource_page.get_state());
            if (properties.category_index == -1)
            {
                event_store_category(event_id, &x_event_category_index);
            }
        }
    }
    if (resource_page.test_flag(_tag_resource_page_prefetch_bit))
    {
        resource_page.set_flag(_tag_resource_page_unknown6_bit, true);
    }
    assert_tag_debug_untracked_jul_11_2011(2671, !resource_page.is_always_locked());
    vassert_tag_debug_untracked_jul_11_2011(2672, !resource_page.address_is_published(), resource_page.describe_page());
    if (resource_page.test_flag(_tag_resource_page_allocated_bit))
    {
        m_lruv_cache.deallocate(resource_page.get_lruv_block_index());
        resource_page.set_flag(_tag_resource_page_allocated_bit, false);
    }
    if (resource_page.test_flag(_tag_resource_page_unknown6_bit))
    {
        resource_page.set_flag(_tag_resource_page_unknown6_bit, false);
    }
    set_page_state(page_handle, _tag_resource_page_state_unready);
}

void c_tag_resource_page_table::set_page_reservation(s_tag_resource_location_handle_struct * page_handle, e_tag_resource_page_reservation reservation)
{
    c_tag_resource_page_datum resource_page = get_resource_page_from_handle(page_handle);
    e_tag_resource_page_reservation old_reservation = resource_page.get_reservation();
    resource_page.set_reservation(reservation);
    if (resource_page.test_flag(_tag_resource_page_allocated_bit))
    {
        if (old_reservation < _tag_resource_page_reservation_pending && reservation >= _tag_resource_page_reservation_pending)
        {
            m_lruv_cache.mark_page_always_locked(resource_page.get_lruv_block_index(), true);
        }
        else if (reservation < _tag_resource_page_reservation_pending && old_reservation >= _tag_resource_page_reservation_pending)
        {
            m_lruv_cache.mark_page_always_locked(resource_page.get_lruv_block_index(), false);
        }
    }
}

bool c_tag_resource_page_table::page_reservation_is_at_least(s_tag_resource_location_handle_struct * page_handle, e_tag_resource_page_reservation reservation)
{
    c_tag_resource_page_datum resource_page = get_resource_page_from_handle(page_handle);
    e_tag_resource_page_reservation current_reservation = resource_page.get_reservation();
    return current_reservation >= reservation;
}

bool c_tag_resource_page_table::page_reservation_is_at_most(s_tag_resource_location_handle_struct * page_handle, e_tag_resource_page_reservation reservation)
{
    c_tag_resource_page_datum resource_page = get_resource_page_from_handle(page_handle);
    e_tag_resource_page_reservation current_reservation = resource_page.get_reservation();
    return current_reservation <= reservation;
}

void c_tag_resource_page_table::pin_page(s_tag_resource_location_handle_struct * page_handle)
{
    c_tag_resource_page_datum resource_page = get_resource_page_from_handle(page_handle);
    assert_tag_debug_untracked_jul_11_2011(2749, resource_page.address_is_pinned() ? resource_page.get_state()==_tag_resource_page_state_pinned : resource_page.get_state()==_tag_resource_page_state_valid);
    assert_tag_debug_untracked_jul_11_2011(2751, m_ready_pages_flags.test(resource_page.get_absolute_internal_index()));
    resource_page.pin();
    set_page_state(page_handle, _tag_resource_page_state_pinned);
}

void c_tag_resource_page_table::unpin_page(s_tag_resource_location_handle_struct * page_handle)
{
    c_tag_resource_page_datum resource_page = get_resource_page_from_handle(page_handle);
    assert_tag_debug_untracked_jul_11_2011(2763, resource_page.address_is_pinned());
    assert_tag_debug_untracked_jul_11_2011(2764, resource_page.get_state()==_tag_resource_page_state_pinned);
    resource_page.unpin();
    if (!resource_page.address_is_pinned())
    {
        set_page_state(page_handle, _tag_resource_page_state_valid);
    }
}

bool c_tag_resource_page_table::page_is_usable(s_tag_resource_location_handle_struct * page_handle)
{
    c_tag_resource_page_datum resource_page = get_resource_page_from_handle(page_handle);
    bool usable = resource_page.is_usable();
    return usable;
}

bool c_tag_resource_page_table::page_is_pinned(s_tag_resource_location_handle_struct * page_handle)
{
    c_tag_resource_page_datum resource_page = get_resource_page_from_handle(page_handle);
    return resource_page.address_is_pinned();
}

bool c_tag_resource_page_table::page_is_valid_but_not_loaded(s_tag_resource_location_handle_struct * page_handle)
{
    c_tag_resource_page_datum resource_page = get_resource_page_from_handle(page_handle);
    bool check = resource_page.get_state() <= _tag_resource_page_state_allocated && !resource_page.test_flag(_tag_resource_page_disk_failure_bit);
    return check;
}

bool c_tag_resource_page_table::page_is_loading(s_tag_resource_location_handle_struct * page_handle)
{
    c_tag_resource_page_datum resource_page = get_resource_page_from_handle(page_handle);
    bool check = resource_page.get_state() == _tag_resource_page_state_read_in_progress;
    return check;
}

void c_tag_resource_page_table::lruv_delete_tag_resource_page(s_tag_resource_location_handle_struct * page_handle, bool force_delete)
{
    assert_tag_debug_untracked_jul_11_2011(2816, !lruv_is_tag_resource_page_locked(page_handle));
    assert_tag_debug_untracked_jul_11_2011(2818, !m_published_resource_interface->address_is_locked_externally(page_handle));
    c_tag_resource_page_datum resource_page = get_resource_page_from_handle(page_handle);
    if (force_delete)
    {
        static volatile long x_event_category_index = -1;
        s_event_properties properties = { _event_verbose, 0, x_event_category_index };
        c_event_wrapper event_wrapper(&properties);
        if (event_query(&properties))
        {
            long event_id = event_wrapper.process(
                "tags:resources:cache:lruv:purge: purging %s during another allocation",
                resource_page.describe_page().get_string());
            if (properties.category_index == -1)
            {
                event_store_category(event_id, &x_event_category_index);
            }
        }
        m_published_resource_interface->prepare_for_delete(page_handle);
    }
    assert_tag_debug_untracked_jul_11_2011(2828, resource_page.test_flag(_tag_resource_page_allocated_bit));
    {
        static volatile long x_event_category_index = -1;
        s_event_properties properties = { _event_verbose, 0, x_event_category_index };
        c_event_wrapper event_wrapper(&properties);
        if (event_query(&properties))
        {
            long event_id = event_wrapper.process(
                "tags:resources:cache:lruv:purge: deleting %s",
                resource_page.describe_page().get_string());
            if (properties.category_index == -1)
            {
                event_store_category(event_id, &x_event_category_index);
            }
        }
    }
    resource_page.set_flag(_tag_resource_page_allocated_bit, false);
    set_page_state(page_handle, _tag_resource_page_state_unready);
    resource_page.clear_lruv_page_handle();
    resource_page.clear_page_buffer();
}

bool c_tag_resource_page_table::lruv_is_tag_resource_page_locked(s_tag_resource_location_handle_struct * page_handle)
{
    bool locked = false;
    c_tag_resource_page_datum resource_page = get_resource_page_from_handle(page_handle);
    if (m_lock_prefetch_pages &&
        resource_page.should_actually_prefetch() &&
        !resource_page.test_flag(_tag_resource_page_unknown6_bit) &&
        resource_page.test_flag(_tag_resource_page_allocated_bit))
    {
        locked = true;
    }
    else if (resource_page.is_always_locked())
    {
        locked = true;
    }
    else if (resource_page.address_is_locked())
    {
        locked = true;
    }
    else if (resource_page.get_state() == _tag_resource_page_state_read_in_progress)
    {
        locked = true;
    }
    return locked;
}

void c_tag_resource_page_table::lruv_move_tag_resource_page(s_tag_resource_location_handle_struct * page_handle, unsigned long source_page, unsigned long dest_page)
{
    c_tag_resource_page_datum resource_page = get_resource_page_from_handle(page_handle);
    unsigned long page_size = m_lruv_cache.get_block_size(resource_page.get_lruv_block_index());
    c_basic_buffer<void> source_buffer = m_lruv_cache.get_page_buffer(source_page, page_size);
    c_basic_buffer<void> dest_buffer = m_lruv_cache.get_page_buffer(dest_page, page_size);
    move_page_data(page_handle, source_buffer, dest_buffer);
}

bool c_tag_resource_page_table::lruv_clone_tag_resource_page(s_tag_resource_location_handle_struct * page_handle, long dest_block_index, unsigned long source_page, unsigned long dest_page)
{
    if (!page_is_usable(page_handle))
    {
        return false;
    }
    c_tag_resource_page_datum resource_page = get_resource_page_from_handle(page_handle);
    unsigned long page_size = m_lruv_cache.get_block_size(resource_page.get_lruv_block_index());
    c_basic_buffer<void> source_buffer = m_lruv_cache.get_page_buffer(source_page, page_size);
    c_basic_buffer<void> dest_buffer = m_lruv_cache.get_page_buffer(dest_page, page_size);
    clone_page_data(page_handle, source_buffer, dest_buffer);
    resource_page.set_lruv_page_handle(dest_block_index);
    return true;
}

bool c_tag_resource_page_table::page_handle_is_valid_handle(s_tag_resource_location_handle_struct * page_handle)
{
    return location_handle_to_datum_index(page_handle) != NONE;
}

void c_tag_resource_page_table::update_async_requests(c_tag_resource_page_table_io_listener * page_io_listener)
{
    bool any_completed = false;
    c_data_iterator<s_tag_resource_cache_file_async_read_datum> pending_iterator;
    pending_iterator.begin(m_pending_resource_requests);
    while (!any_completed && pending_iterator.next())
    {
        s_tag_resource_cache_file_async_read_datum * request = pending_iterator.get_datum();
        any_completed = request->m_io_marker.request_completed();
    }
    if (any_completed)
    {
        m_reader->update_io_state();
    }
    assert_tag_debug_untracked_jul_11_2011(1893, page_io_listener);
    c_data_iterator<s_tag_resource_cache_file_async_read_datum> iterator;
    iterator.begin(m_pending_resource_requests);
    while (iterator.next())
    {
        s_tag_resource_cache_file_async_read_datum * async_datum = iterator.get_datum();
        e_asynchronous_io_status io_status = async_datum->m_io_marker.get_io_status();
        c_tag_resource_page_datum resource_page = get_resource_page_from_handle(async_datum->m_location_handle);
        if (io_status == _asynchronous_io_status_success)
        {
            m_lruv_cache.make_page_read_only(resource_page.get_lruv_block_index());
            assert_tag_debug_untracked_jul_11_2011(1908, resource_page.get_state()==_tag_resource_page_state_read_in_progress);
            mark_valid_page(async_datum->m_location_handle, page_io_listener);
            if (resource_page.is_potentially_active() || true)
            {
                static volatile long x_event_category_index = -1;
                s_event_properties properties = { _event_status, 0, x_event_category_index };
                c_event_wrapper event_wrapper(&properties);
                if (event_query(&properties))
                {
                    long event_id = event_wrapper.process(
                        "tags:resources:cache:async_io:success: %s'",
                        resource_page.describe_page().get_string());
                    if (properties.category_index == -1)
                    {
                        event_store_category(event_id, &x_event_category_index);
                    }
                }
            }
            if (resource_page.should_actually_prefetch())
            {
                m_loaded_prefetch_size += resource_page.get_file_size();
            }
            datum_delete(m_pending_resource_requests, iterator.get_index());
        }
        else if (io_status == _asynchronous_io_status_failure)
        {
            m_lruv_cache.make_page_read_only(resource_page.get_lruv_block_index());
            assert_tag_debug_untracked_jul_11_2011(1930, resource_page.get_state()==_tag_resource_page_state_read_in_progress);
            set_page_state(async_datum->m_location_handle, _tag_resource_page_state_allocated);
            resource_page.set_flag(_tag_resource_page_disk_failure_bit, true);
            {
                static volatile long x_event_category_index = -1;
                s_event_properties properties = { _event_warning, 0, x_event_category_index };
                c_event_wrapper event_wrapper(&properties);
                if (event_query(&properties))
                {
                    long event_id = event_wrapper.process(
                        "tags:resources:cache:async_io:failure: FAILED READING %s'",
                        resource_page.describe_page().get_string());
                    if (properties.category_index == -1)
                    {
                        event_store_category(event_id, &x_event_category_index);
                    }
                }
            }
            if (resource_page.should_actually_prefetch())
            {
                m_loaded_prefetch_size += resource_page.get_file_size();
            }
            datum_delete(m_pending_resource_requests, iterator.get_index());
        }
    }
}

void c_tag_resource_page_table::set_page_state(s_tag_resource_location_handle_struct * page_handle, e_tag_resource_page_datum_state new_page_state)
{
    c_tag_resource_page_datum resource_page = get_resource_page_from_handle(page_handle);
    e_tag_resource_page_datum_state old_page_state = resource_page.get_state();
    resource_page.set_state(new_page_state);
    assert_tag_debug_untracked_jul_11_2011(1956, m_pinned_pages_flags.test(resource_page.get_absolute_internal_index())==(old_page_state>=_tag_resource_page_state_pinned));
    assert_tag_debug_untracked_jul_11_2011(1958, m_ready_pages_flags.test(resource_page.get_absolute_internal_index())==(old_page_state>=_tag_resource_page_state_valid));
    if (old_page_state < new_page_state && old_page_state < _tag_resource_page_state_pinned && new_page_state >= _tag_resource_page_state_pinned)
    {
        m_pinned_pages_flags.set(resource_page.get_absolute_internal_index(), true);
    }
    else if (old_page_state > new_page_state && old_page_state >= _tag_resource_page_state_pinned && new_page_state < _tag_resource_page_state_pinned)
    {
        m_pinned_pages_flags.set(resource_page.get_absolute_internal_index(), false);
    }
    if (old_page_state < new_page_state && old_page_state < _tag_resource_page_state_valid && new_page_state >= _tag_resource_page_state_valid)
    {
        m_ready_pages_flags.set(resource_page.get_absolute_internal_index(), true);
    }
    else if (old_page_state > new_page_state && old_page_state >= _tag_resource_page_state_valid && new_page_state < _tag_resource_page_state_valid)
    {
        m_ready_pages_flags.set(resource_page.get_absolute_internal_index(), false);
    }
    assert_tag_debug_untracked_jul_11_2011(1986, m_ready_pages_flags.test(resource_page.get_absolute_internal_index())==(new_page_state>=_tag_resource_page_state_valid));
    assert_tag_debug_untracked_jul_11_2011(1987, m_pinned_pages_flags.test(resource_page.get_absolute_internal_index())==(new_page_state>=_tag_resource_page_state_pinned));
    if (old_page_state >= _tag_resource_page_state_valid && new_page_state < _tag_resource_page_state_valid)
    {
        resource_page.set_flag(_tag_resource_page_unknown4_bit, resource_page.test_flag(_tag_resource_page_needs_byteswap_bit));
    }
}

void c_tag_resource_page_table::mark_valid_page(s_tag_resource_location_handle_struct * page_handle, c_tag_resource_page_table_io_listener * io_listener)
{
    mark_valid_page_internal(page_handle, true, io_listener);
}

void c_tag_resource_page_table::mark_valid_page_internal(s_tag_resource_location_handle_struct * page_handle, bool validate, c_tag_resource_page_table_io_listener * io_listener)
{
    c_tag_resource_page_datum resource_page = get_resource_page_from_handle(page_handle);
    assert_tag_debug_untracked_jul_11_2011(2015, resource_page.get_state()==_tag_resource_page_state_read_in_progress || resource_page.get_used_memory_size()==0);
    if (validate && !resource_page.validate_buffer())
    {
        {
            static volatile long x_event_category_index = -1;
            s_event_properties properties = { _event_critical, 0, x_event_category_index };
            c_event_wrapper event_wrapper(&properties);
            if (event_query(&properties))
            {
                long event_id = event_wrapper.process(
                    "page %s validation failed, fatal resource I/O error",
                    resource_page.describe_page().get_string());
                if (properties.category_index == -1)
                {
                    event_store_category(event_id, &x_event_category_index);
                }
            }
        }
        set_page_state(page_handle, _tag_resource_page_state_allocated);
        resource_page.set_flag(_tag_resource_page_checksum_failure_bit, true);
    }
    else
    {
        set_page_state(page_handle, _tag_resource_page_state_valid);
        io_listener->page_read_success(page_handle);
    }
}

void c_tag_resource_page_table::mark_prefetch_pages(c_tag_resource_cache_file_prefetch_set * prefetch_set)
{
    m_total_prefetch_size = 0;
    m_loaded_prefetch_size = 0;
    m_requested_prefetch_size = 0;
    unsigned long opt_used = 0;
    unsigned long available = m_lruv_cache.get_total_available_size() - m_lruv_cache.get_used_size() + m_lruv_cache.get_potentially_available_extra_memory_size();
    c_data_iterator<void> iterator;
    iterator.begin(m_resource_page_data);
    while (iterator.next())
    {
        c_tag_resource_page_datum resource_page = get_resource_page_from_page_iterator(iterator);
        if (prefetch_set->should_prefetch_location(resource_page.get_location_handle()))
        {
            resource_page.set_flag(_tag_resource_page_prefetch_bit, true);
            if (resource_page.should_actually_prefetch())
            {
                m_total_prefetch_size += resource_page.get_file_size();
                if (resource_page.is_usable())
                {
                    m_loaded_prefetch_size += resource_page.get_file_size();
                }
                unsigned long aligned_size = align_to_page_size(resource_page.get_used_memory_size());
                if (opt_used + aligned_size <= available)
                {
                    opt_used += aligned_size;
                    m_requested_prefetch_size += resource_page.get_file_size();
                }
            }
        }
        else
        {
            resource_page.set_flag(_tag_resource_page_prefetch_bit, false);
        }
    }
}

bool c_tag_resource_page_table::async_requests_are_done(void)
{
    return data_is_empty(m_pending_resource_requests.get_data());
}

void c_tag_resource_page_table::block_until_async_requests_done(c_tag_resource_page_table_io_listener * io_listener)
{
    while (!data_is_empty(m_pending_resource_requests.get_data()))
    {
        update_async_requests(io_listener);
    }
}

bool c_tag_resource_page_table::build_page_read_request(s_tag_resource_location_handle_struct * page_handle, s_indirect_cache_file_read_request * out_read_request)
{
    bool built = false;
    c_tag_resource_page_datum resource_page = get_resource_page_from_handle(page_handle);
    if (resource_page.get_state() == _tag_resource_page_state_allocated)
    {
        s_indirect_cache_file_sub_location sub_location;
        bool valid_sub_location = resource_page.get_sub_location(&sub_location);
        vassert_tag_debug_untracked_jul_11_2011(2121, valid_sub_location, resource_page.describe_page());
        out_read_request->destination_buffer = resource_page.get_buffer();
        out_read_request->file_location = resource_page.get_cache_location_identifier();
        out_read_request->sub_location = sub_location;
        assert_tag_debug_untracked_jul_11_2011(2127, out_read_request->sub_location.used_storage_size==resource_page.get_used_memory_size());
        built = true;
    }
    return built;
}

void c_tag_resource_page_table::flush_all_unnecessary_pages(void)
{
    assert_tag_debug_untracked_jul_11_2011(2138, m_pending_resource_requests.get_data()->actual_count==0);
    c_data_iterator<void> iterator;
    iterator.begin(m_resource_page_data);
    while (iterator.next())
    {
        c_tag_resource_page_datum resource_page = get_resource_page_from_page_iterator(iterator);
        vassert_tag_debug_untracked_jul_11_2011(2148, !resource_page.address_is_published(), resource_page.describe_page());
        if (!resource_page.is_potentially_active() && !resource_page.is_pending() && !resource_page.should_actually_prefetch())
        {
            flush_page_data(resource_page.get_location_handle());
        }
    }
}

unsigned long c_tag_resource_page_table::flush_optional_pages(unsigned long target_size, bool include_locked)
{
    assert_tag_debug_untracked_jul_11_2011(2165, m_pending_resource_requests.get_data()->actual_count==0);
    unsigned long total_flushed = 0;
    c_data_iterator<void> iterator;
    iterator.begin(m_resource_page_data);
    while (iterator.next())
    {
        c_tag_resource_page_datum resource_page = get_resource_page_from_page_iterator(iterator);
        vassert_tag_debug_untracked_jul_11_2011(2178, !resource_page.address_is_published(), resource_page.describe_page());
        if (resource_page.is_optional())
        {
            total_flushed += resource_page.get_buffer().size();
            flush_page_data(resource_page.get_location_handle());
        }
    }
    if (include_locked)
    {
        iterator.begin(m_resource_page_data);
        while (target_size > total_flushed && iterator.next())
        {
            c_tag_resource_page_datum resource_page = get_resource_page_from_page_iterator(iterator);
            vassert_tag_debug_untracked_jul_11_2011(2199, !resource_page.address_is_published(), resource_page.describe_page());
            if (resource_page.can_free_for_required_memory())
            {
                total_flushed += resource_page.get_buffer().size();
                flush_page_data(resource_page.get_location_handle());
            }
        }
    }
    return total_flushed;
}

void c_tag_resource_page_table::flush_unlocked_pages(void)
{
    assert_tag_debug_untracked_jul_11_2011(2219, m_pending_resource_requests.get_data()->actual_count==0);
    c_data_iterator<void> iterator;
    iterator.begin(m_resource_page_data);
    while (iterator.next())
    {
        c_tag_resource_page_datum resource_page = get_resource_page_from_page_iterator(iterator);
        vassert_tag_debug_untracked_jul_11_2011(2229, !resource_page.address_is_published(), resource_page.describe_page());
        if (!resource_page.is_potentially_active())
        {
            flush_page_data(resource_page.get_location_handle());
        }
    }
}

void c_tag_resource_page_table::try_to_buyback_memory_from_optional_pages(unsigned long target_size)
{
    assert_tag_debug_untracked_jul_11_2011(2243, m_pending_resource_requests.get_data()->actual_count==0);
    unsigned long freed_size = 0;
    c_data_iterator<void> iterator;
    iterator.begin(m_resource_page_data);
    while (freed_size < target_size && iterator.next())
    {
        c_tag_resource_page_datum resource_page = get_resource_page_from_page_iterator(iterator);
        if (!resource_page.is_always_locked() && resource_page.test_flag(_tag_resource_page_allocated_bit))
        {
            flush_page_data(resource_page.get_location_handle());
            freed_size += align_to_page_size(resource_page.get_used_memory_size());
        }
    }
    iterator.begin(m_resource_page_data);
    while (freed_size < target_size && iterator.next())
    {
        c_tag_resource_page_datum resource_page = get_resource_page_from_page_iterator(iterator);
        if (resource_page.can_free_for_required_memory() && resource_page.test_flag(_tag_resource_page_allocated_bit))
        {
            flush_page_data(resource_page.get_location_handle());
            freed_size += align_to_page_size(resource_page.get_used_memory_size());
        }
    }
    if (target_size > freed_size)
    {
        static volatile long x_event_category_index = -1;
        s_event_properties properties = { _event_error, 0, x_event_category_index };
        c_event_wrapper event_wrapper(&properties);
        if (event_query(&properties))
        {
            long event_id = event_wrapper.process(
                "tags:resources:cache: could not buyback %d bytes of space (only got %d!)",
                target_size,
                freed_size);
            if (properties.category_index == -1)
            {
                event_store_category(event_id, &x_event_category_index);
            }
        }
    }
}

void c_tag_resource_page_table::try_to_buyback_memory_from_unused_pages(unsigned long target_size)
{
    m_lruv_cache.try_to_buyback_unused_pages(target_size);
}

void c_tag_resource_page_table::try_to_reclaim_memory(void)
{
    m_lruv_cache.try_to_reclaim_pages();
}

c_basic_buffer<void> c_tag_resource_page_table::try_to_steal_memory(unsigned long size)
{
    return m_lruv_cache.try_to_steal_memory(size);
}

void c_tag_resource_page_table::return_memory(c_basic_buffer<void> stolen_memory)
{
    m_lruv_cache.return_memory(stolen_memory);
}

void c_tag_resource_page_table::defragment_pages(void)
{
    assert_tag_debug_untracked_jul_11_2011(2319, m_pending_resource_requests.get_data()->actual_count==0);
    c_stop_watch_template<c_default_stop_watch_traits> compaction_stopwatch;
    flush_all_unnecessary_pages();
    m_lruv_cache.compact();
    compaction_stopwatch.hold();
    {
        static volatile long x_event_category_index = -1;
        s_event_properties properties = { _event_warning, 0, x_event_category_index };
        c_event_wrapper event_wrapper(&properties);
        if (event_query(&properties))
        {
            long event_id = event_wrapper.process(
                "tags:resources:cache: resource compaction: %.2f seconds",
                compaction_stopwatch.total_elapsed_time_in_seconds());
            if (properties.category_index == -1)
            {
                event_store_category(event_id, &x_event_category_index);
            }
        }
    }
    verify_internal_state();
}

void c_tag_resource_page_table::defragment_pages_keep_optional_up(long target_size)
{
    assert_tag_debug_untracked_jul_11_2011(2341, m_pending_resource_requests.get_data()->actual_count==0);
    c_stop_watch_template<c_default_stop_watch_traits> compaction_stopwatch;
    flush_all_unnecessary_pages();
    m_lruv_cache.compact_keep_optional_up(target_size);
    compaction_stopwatch.hold();
    {
        static volatile long x_event_category_index = -1;
        s_event_properties properties = { _event_message, 0, x_event_category_index };
        c_event_wrapper event_wrapper(&properties);
        if (event_query(&properties))
        {
            long event_id = event_wrapper.process(
                "tags:resources:cache: resource compaction up: %.2f seconds",
                compaction_stopwatch.total_elapsed_time_in_seconds());
            if (properties.category_index == -1)
            {
                event_store_category(event_id, &x_event_category_index);
            }
        }
    }
    verify_internal_state();
}

void c_tag_resource_page_table::shrink_to_used_size(void)
{
    unsigned long used_size = m_lruv_cache.get_used_size();
    m_lruv_cache.shrink(used_size);
}

void c_tag_resource_page_table::release_physical_allocation(void)
{
    m_lruv_cache.release_physical_allocation();
}

void c_tag_resource_page_table::move_page_data(s_tag_resource_location_handle_struct * page_handle, c_basic_buffer<void> old_buffer, c_basic_buffer<void> new_buffer)
{
    c_tag_resource_page_datum resource_page = get_resource_page_from_handle(page_handle);
    vassert_tag_debug_untracked_jul_11_2011(2384, !resource_page.address_is_locked(), resource_page.describe_page());
    if (resource_page.get_state() >= _tag_resource_page_state_valid)
    {
        m_published_resource_interface->prepare_for_move(page_handle);
    }
    vassert_tag_debug_untracked_jul_11_2011(2391, resource_page.get_state()==_tag_resource_page_state_valid || resource_page.get_state()==_tag_resource_page_state_allocated, resource_page.describe_page());
    vassert_tag_debug_untracked_jul_11_2011(2392, resource_page.get_buffer().is_equal(old_buffer), resource_page.describe_page());
    if (resource_page.get_state() == _tag_resource_page_state_valid)
    {
        memmove(new_buffer.begin(), old_buffer.begin(), old_buffer.size());
    }
    resource_page.update_page_buffer_on_move(new_buffer);
}

void c_tag_resource_page_table::clone_page_data(s_tag_resource_location_handle_struct * page_handle, c_basic_buffer<void> old_buffer, c_basic_buffer<void> new_buffer)
{
    c_tag_resource_page_datum resource_page = get_resource_page_from_handle(page_handle);
    if (resource_page.get_state() >= _tag_resource_page_state_valid)
    {
        m_published_resource_interface->prepare_for_clone(page_handle);
    }
    vassert_tag_debug_untracked_jul_11_2011(2416, resource_page.get_state()==_tag_resource_page_state_valid || resource_page.get_state()==_tag_resource_page_state_allocated, resource_page.describe_page());
    vassert_tag_debug_untracked_jul_11_2011(2417, resource_page.get_buffer().is_equal(old_buffer), resource_page.describe_page());
    if (resource_page.get_state() == _tag_resource_page_state_valid)
    {
        memmove(new_buffer.begin(), old_buffer.begin(), old_buffer.size());
    }
    resource_page.update_page_buffer_on_move(new_buffer);
}

void c_tag_resource_page_table::cancel_async_and_block_until_async_done(c_tag_resource_page_table_io_listener * io_listener)
{
    block_until_async_requests_done(io_listener);
}

c_tag_resource_page_table::c_tag_resource_page_datum c_tag_resource_page_table::get_resource_page_from_handle(s_tag_resource_location_handle_struct * page_handle) const
{
    long datum_index = location_handle_to_datum_index(page_handle);
    s_tag_resource_page_datum * datum = (s_tag_resource_page_datum *)datum_get(m_resource_page_data, datum_index);
    return c_tag_resource_page_datum(page_handle, datum, m_location_handler, m_published_resource_interface, &m_lruv_cache);
}

c_tag_resource_page_table::c_tag_resource_page_datum c_tag_resource_page_table::get_resource_page_from_page_iterator(c_data_iterator<void> const & iterator) const
{
    long datum_index = iterator.get_index();
    s_tag_resource_location_handle_struct * page_handle = datum_index_to_location_handle(datum_index);
    return get_resource_page_from_handle(page_handle);
}

unsigned long c_tag_resource_page_table::align_to_page_size(unsigned long size)
{
    return m_lruv_cache.align_allocation_size(size);
}

#pragma pop_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
