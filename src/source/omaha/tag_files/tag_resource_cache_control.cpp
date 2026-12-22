/* ---------- headers */

#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\tag_files\\tag_resource_cache_control.cpp"

#include "omaha\tag_files\tag_resource_cache_control.h"

#include "core\corelib\cseries\cseries_asserts.h"
#include "core\corelib\cseries\cseries_events.h"
#include "core\corelib\cseries\cseries_macros.h"
#include "foundation\baselib\datatypes\data_array.h"
#include "omaha\cseries\cseries.h"
#include "omaha\cseries\cseries_strings.h"
#include "omaha\memory\contiguous_allocation.h"
#include "omaha\profiler\profiler_stopwatch.h"
#include "omaha\tag_files\tag_resource_cache_address_cache.h"
#include "omaha\tag_files\tag_resource_cache_external_access.h"
#include "omaha\tag_files\tag_resource_cache_interfaces.h"
#include "omaha\tag_files\tag_resource_runtime.h"

#include <stdlib.h>

/* ---------- constants */

/* ---------- definitions */

c_wrapped_array<unsigned long const> get_flag_bits(c_wrapped_flags flags);

class c_load_in_order_next_op
{
public:
    c_load_in_order_next_op(c_wrapped_flags requested, c_wrapped_flags usable) :
        m_requested_bits(get_flag_bits(requested)),
        m_usable_bits(get_flag_bits(usable))
    {
    }

    unsigned long get_dword(long dword_index) const
    {
        unsigned long requested = m_requested_bits[dword_index];
        unsigned long usable = m_usable_bits[dword_index];
        return requested & ~usable;
    }

private:
    c_wrapped_array<unsigned long const> m_requested_bits;
    c_wrapped_array<unsigned long const> m_usable_bits;
};

class c_bit_vector_nand_and
{
public:
    c_bit_vector_nand_and(c_wrapped_flags a, c_wrapped_flags b, c_wrapped_flags c) :
        m_a_bits(a.get_bits(), (a.bit_count() + 31) >> 5),
        m_b_bits(b.get_bits(), (b.bit_count() + 31) >> 5),
        m_c_bits(c.get_bits(), (c.bit_count() + 31) >> 5)
    {
    }

    unsigned long get_dword(long dword_index) const
    {
        return (m_a_bits[dword_index] & ~m_b_bits[dword_index]) & m_c_bits[dword_index];
    }

private:
    c_wrapped_array<unsigned long const> m_a_bits;
    c_wrapped_array<unsigned long const> m_b_bits;
    c_wrapped_array<unsigned long const> m_c_bits;
};

class c_stale_optional_resource_op
{
public:
    c_stale_optional_resource_op(
        bool can_load_all,
        c_wrapped_flags optional_bits,
        c_wrapped_flags usable_bits,
        c_wrapped_flags desired_bits,
        c_wrapped_flags published_bits) :
        m_mask(can_load_all ? -1L : 0L),
        m_optional_bits(get_flag_bits(optional_bits)),
        m_usable_bits(get_flag_bits(usable_bits)),
        m_desired_bits(get_flag_bits(desired_bits)),
        m_published_bits(get_flag_bits(published_bits))
    {
    }

    unsigned long get_dword(long dword_index) const
    {
        unsigned long optional_flags = m_optional_bits[dword_index];
        unsigned long was_published = m_usable_bits[dword_index];
        unsigned long demanded_resources = m_desired_bits[dword_index];
        unsigned long ready_flag = m_published_bits[dword_index];
        return (optional_flags & was_published) & ~((demanded_resources | m_mask) & ready_flag);
    }

private:
    long m_mask;
    c_wrapped_array<unsigned long const> m_optional_bits;
    c_wrapped_array<unsigned long const> m_usable_bits;
    c_wrapped_array<unsigned long const> m_desired_bits;
    c_wrapped_array<unsigned long const> m_published_bits;
};

class c_newly_published_optional_resource_op
{
public:
    c_newly_published_optional_resource_op(
        bool can_load_all,
        c_wrapped_flags optional_bits,
        c_wrapped_flags usable_bits,
        c_wrapped_flags desired_bits,
        c_wrapped_flags published_bits) :
        m_mask(can_load_all ? -1L : 0L),
        m_optional_bits(get_flag_bits(optional_bits)),
        m_usable_bits(get_flag_bits(usable_bits)),
        m_desired_bits(get_flag_bits(desired_bits)),
        m_published_bits(get_flag_bits(published_bits))
    {
    }

    unsigned long get_dword(long dword_index) const
    {
        unsigned long optional_flags = m_optional_bits[dword_index];
        unsigned long was_published = m_usable_bits[dword_index];
        unsigned long demanded_resources = m_desired_bits[dword_index];
        unsigned long ready_flag = m_published_bits[dword_index];
        return (optional_flags & ~was_published) & (demanded_resources | m_mask) & ready_flag;
    }

private:
    long m_mask;
    c_wrapped_array<unsigned long const> m_optional_bits;
    c_wrapped_array<unsigned long const> m_usable_bits;
    c_wrapped_array<unsigned long const> m_desired_bits;
    c_wrapped_array<unsigned long const> m_published_bits;
};

class c_newly_published_pending_resource_op
{
public:
    c_newly_published_pending_resource_op(
        c_wrapped_flags usable_bits,
        c_wrapped_flags pending_bits,
        c_wrapped_flags ready_bits) :
        m_usable_bits(get_flag_bits(usable_bits)),
        m_pending_bits(get_flag_bits(pending_bits)),
        m_ready_bits(get_flag_bits(ready_bits))
    {
    }

    unsigned long get_dword(long dword_index) const
    {
        unsigned long usable = m_usable_bits[dword_index];
        unsigned long pending = m_pending_bits[dword_index];
        unsigned long ready = m_ready_bits[dword_index];
        return (pending & ready) & ~usable;
    }

private:
    c_wrapped_array<unsigned long const> m_usable_bits;
    c_wrapped_array<unsigned long const> m_pending_bits;
    c_wrapped_array<unsigned long const> m_ready_bits;
};

class c_verify_published_optional_resource_op
{
public:
    c_verify_published_optional_resource_op(
        bool can_load_all,
        c_wrapped_flags optional_bits,
        c_wrapped_flags usable_bits,
        c_wrapped_flags desired_bits,
        c_wrapped_flags published_bits) :
        m_mask(can_load_all ? -1L : 0L),
        m_optional_bits(get_flag_bits(optional_bits)),
        m_usable_bits(get_flag_bits(usable_bits)),
        m_desired_bits(get_flag_bits(desired_bits)),
        m_published_bits(get_flag_bits(published_bits))
    {
    }

    unsigned long get_dword(long dword_index) const
    {
        unsigned long optional_flags = m_optional_bits[dword_index];
        unsigned long was_published = m_usable_bits[dword_index];
        unsigned long demanded_resources = m_desired_bits[dword_index];
        unsigned long ready_flag = m_published_bits[dword_index];
        return optional_flags & (was_published & ~((demanded_resources | m_mask) & ready_flag));
    }

private:
    long m_mask;
    c_wrapped_array<unsigned long const> m_optional_bits;
    c_wrapped_array<unsigned long const> m_usable_bits;
    c_wrapped_array<unsigned long const> m_desired_bits;
    c_wrapped_array<unsigned long const> m_published_bits;
};

class c_verify_published_state_op
{
public:
    c_verify_published_state_op(
        c_wrapped_flags a,
        c_wrapped_flags b,
        c_wrapped_flags c,
        c_wrapped_flags d,
        c_wrapped_flags e,
        c_wrapped_flags f) :
        m_a_bits(get_flag_bits(a)),
        m_b_bits(get_flag_bits(b)),
        m_c_bits(get_flag_bits(c)),
        m_d_bits(get_flag_bits(d)),
        m_e_bits(get_flag_bits(e)),
        m_f_bits(get_flag_bits(f))
    {
    }

    unsigned long get_dword(long dword_index) const;

private:
    c_wrapped_array<unsigned long const> m_a_bits;
    c_wrapped_array<unsigned long const> m_b_bits;
    c_wrapped_array<unsigned long const> m_c_bits;
    c_wrapped_array<unsigned long const> m_d_bits;
    c_wrapped_array<unsigned long const> m_e_bits;
    c_wrapped_array<unsigned long const> m_f_bits;
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

c_wrapped_array<unsigned long const> get_flag_bits(c_wrapped_flags flags)
{
    return c_wrapped_array<unsigned long const>(flags.get_bits(), (flags.bit_count() + 31) >> 5);
}

void c_tag_resource_cache_controller::initialize(void)
{
    m_optional_caching_enabled = true;
    m_demand_throttle_to_io = false;
}

void c_tag_resource_cache_controller::allocate_storage(unsigned long external_resource_count, c_allocation_interface * allocator)
{
    m_allocator = allocator;
    s_allocation_description_holder descriptions[8] =
    {
        make_allocation_description(m_resource_control_data, __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 187, "tag resource cache control state", external_resource_count * 2),
        make_allocation_description(m_last_published_deferred_resources, external_resource_count * 2),
        make_allocation_description(m_demanded_deferred_resources, external_resource_count * 2),
        make_allocation_description(m_optional_resources, external_resource_count * 2),
        make_allocation_description(m_usable_resources, external_resource_count * 2),
        make_allocation_description(m_potentially_active_resources, external_resource_count * 2),
        make_allocation_description(m_ready_resources, external_resource_count * 2),
        make_allocation_description(m_pending_resources, external_resource_count * 2),
    };
    if (allocate_list_contiguous(__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 197, allocator, descriptions, "tag resource cache controller", &m_allocation_base, NULL))
    {
        return;
    }
    debug_notify_out_of_memory(__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 203);
    assert_tag_debug_untracked_jul_11_2011(203, false);
}

s_allocation_description_holder make_allocation_description(c_wrapped_flags & flags, unsigned long bit_count)
{
    return make_into_description_holder(c_wrapped_flags_allocation_description(flags, bit_count));
}

c_wrapped_flags_allocation_description::c_wrapped_flags_allocation_description(c_wrapped_flags & flags, unsigned long bit_count) :
    m_flags(flags),
    m_bit_count(bit_count)
{
}

void c_tag_resource_cache_controller::initialize_for_new_map(
    unsigned long external_resource_count,
    c_tag_resource_page_table_control_interface * page_table,
    c_tag_resource_runtime_listener * runtime_listener,
    c_tag_resource_cache_file_datum_handler * datum_handler,
    c_allocation_interface * allocator)
{
    m_resource_page_table = page_table;
    m_runtime_listener = runtime_listener;
    m_datum_handler = datum_handler;
    data_make_valid(m_resource_control_data);
    m_last_published_deferred_resources.clear();
    m_demanded_deferred_resources.clear();
    m_optional_resources.clear();
    m_usable_resources.clear();
    m_potentially_active_resources.clear();
    m_ready_resources.clear();
    m_pending_resources.clear();
    m_datum_info.initialize_for_new_map(this);
    m_cache_frame = 0;
    m_prediction_can_occur = false;
    m_can_load_all_desired_resources = false;
}

void c_tag_resource_cache_controller::free_storage(void)
{
    m_usable_resources.set_bits(NULL, 0);
    m_optional_resources.set_bits(NULL, 0);
    m_demanded_deferred_resources.set_bits(NULL, 0);
    m_last_published_deferred_resources.set_bits(NULL, 0);
    m_pending_resources.set_bits(NULL, 0);
    data_make_invalid(m_resource_control_data);
    m_allocator->deallocate(m_allocation_base, __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 249);
}

void c_tag_resource_cache_controller::dispose_from_old_map(void)
{
    m_datum_info.dispose_from_old_map();
    assert_tag_debug_untracked_jul_11_2011(259, m_resource_control_data->actual_count==0);
    m_runtime_listener = NULL;
}

void c_tag_resource_cache_controller::prepare_for_disposal_from_old_map(c_tag_resource_address_cache_control_interface * address_cache)
{
    c_data_iterator<void> iterator;
    iterator.begin(m_resource_control_data);
    while (iterator.next())
    {
        long internal_index = iterator.get_index();
        c_tag_resource_control_datum datum = get_resource_control_from_handle(internal_index);
        datum.set_flag(_tag_resource_control_datum_active_bit, false);
        datum.set_flag(_tag_resource_control_datum_deferred_bit, false);
        datum.set_flag(_tag_resource_control_datum_pending_bit, false);
        release_page_reservation(internal_index);
        address_cache->mark_unrequired_resource(internal_index);
    }
    orphan_unnecessary_unlocked_resources(address_cache);
}

void c_tag_resource_cache_controller::set_can_load_all_desired_optional_resources(bool can_load_all)
{
    m_can_load_all_desired_resources = can_load_all;
}

void c_tag_resource_cache_controller::enable_optional_caching(bool enable)
{
    assert_tag_debug_untracked_jul_11_2011(301, !m_prediction_can_occur);
    m_optional_caching_enabled = enable;
}

void c_tag_resource_cache_controller::enable_demand_throttle_to_io(bool enable)
{
    m_demand_throttle_to_io = enable;
}

bool c_tag_resource_cache_controller::can_predict_optional_resources(void) const
{
    return m_optional_caching_enabled;
}

bool c_tag_resource_cache_controller::load_resources_in_order(c_wrapped_flags resources, c_tag_resource_page_table_io_listener * io_listener)
{
    bool throttle_to_io = bit_vector_is_subset_of(resources, m_usable_resources);
    if (!throttle_to_io)
    {
        c_load_in_order_next_op op(resources, m_usable_resources);
        c_bit_vector_operator_iterator iterator(data_get_watermark(m_resource_control_data));
        long handle;
        while (m_resource_page_table->can_demand_more_pages() && iterator.next_index(&op, &handle))
        {
            long datum_index = datum_absolute_index_to_index(m_resource_control_data, handle);
            c_tag_resource_control_datum datum = get_resource_control_from_handle(datum_index);
            if (m_resource_page_table->valid_page_not_loaded(datum.get_page_handle()))
            {
                vassert_tag_debug_untracked_jul_11_2011(
                    365,
                    datum.get_state() >= _tag_resource_control_state_reserved || !datum.should_have_page_data(),
                    datum.describe_resource());
                m_resource_page_table->demand_page(datum.get_page_handle(), 0, io_listener);
            }
        }
    }
    return throttle_to_io;
}

void c_tag_resource_cache_controller::stagnate_deferred_resources(c_tag_resource_address_cache_control_interface * address_cache)
{
    if (m_optional_caching_enabled)
    {
        m_cache_frame++;
        m_cache_frame %= 0x80000000UL;
        m_prediction_can_occur = true;
        m_demanded_deferred_resources.clear();
        address_cache->clear_demanded_flags();
        m_any_deferred_demands_pending = true;
        m_frame_index = 0;
        m_resource_page_table->advance_cache_frame();
    }
}

void c_tag_resource_cache_controller::demand_resource_list(
    c_wrapped_flags const & demanded_resources,
    unsigned long priority,
    c_tag_resource_address_cache_control_interface * address_cache,
    c_tag_resource_page_table_io_listener * io_listener,
    bool * out_waiting_for_io,
    bool * out_any_deferred_demands_pending,
    bool * out_all_resources_demanded,
    unsigned long * out_demanded_count,
    unsigned long * out_loaded_count,
    c_fixed_sized_dynamic_array<long> * out_failed_resources)
{
    assert_tag_debug_untracked_jul_11_2011(428, demanded_resources.bit_count()>=m_usable_resources.bit_count());
    long absolute_resource_index = 0;
    *out_all_resources_demanded = true;
    c_bit_vector_nand_and bit_op(m_potentially_active_resources, m_demanded_deferred_resources, demanded_resources);
    c_bit_vector_operator_iterator iterator(m_resource_control_data->active_count);
    while (iterator.next_index(&bit_op, &absolute_resource_index))
    {
        assert_tag_debug_untracked_jul_11_2011(440, m_potentially_active_resources.test(absolute_resource_index) && demanded_resources.test(absolute_resource_index));
        assert_tag_debug_untracked_jul_11_2011(442, !m_demanded_deferred_resources.test(absolute_resource_index));
        long internal_handle = datum_absolute_index_to_index(m_resource_control_data, absolute_resource_index);
        vassert_tag_debug_untracked_jul_11_2011(
            446,
            tag_resource_cache_make_internal_handle(
                tag_resource_cache_handle_get_external_handle(internal_handle),
                (tag_resource_cache_handle_is_optional(internal_handle) ? _tag_resource_lod_optional : _tag_resource_lod_pageable) == _tag_resource_lod_optional) == internal_handle,
            "tag_resource_cache_make_internal_handle(tag_resource_cache_handle_get_external_handle(internal_handle), (tag_resource_cache_handle_is_optional(internal_handle) ? _tag_resource_lod_optional : _tag_resource_lod_required)==_tag_resource_lod_optional)==internal_handle");
        bool demanded = demand_resource(
            internal_handle,
            priority,
            address_cache,
            io_listener,
            out_waiting_for_io,
            out_any_deferred_demands_pending,
            out_all_resources_demanded,
            out_demanded_count,
            out_loaded_count);
        if (!demanded && out_failed_resources && !out_failed_resources->full())
        {
            c_tag_resource_control_datum monolithic_resource = get_resource_control_from_handle(internal_handle);
            assert_tag_debug_untracked_jul_11_2011(464, monolithic_resource.get_state()<=_tag_resource_control_state_ready_to_fixup);
            out_failed_resources->add_element() = internal_handle;
        }
    }
}

void c_tag_resource_cache_controller::demand_cached_resource_list(
    c_wrapped_array<long> resource_handles,
    unsigned long priority,
    c_tag_resource_address_cache_control_interface * address_cache,
    c_tag_resource_page_table_io_listener * io_listener,
    bool * out_all_resources_demanded)
{
    for (long i = 0; *out_all_resources_demanded && i < resource_handles.count(); i++)
    {
        long internal_handle = resource_handles[i];
        long abs_index = DATUM_INDEX_TO_ABSOLUTE_INDEX(internal_handle);
        if (m_potentially_active_resources.test(abs_index) && datum_try_and_get(m_resource_control_data, internal_handle) != NULL)
        {
            c_tag_resource_control_datum monolithic_resource = get_resource_control_from_handle(internal_handle);
            if (monolithic_resource.should_have_page_data() &&
                (monolithic_resource.get_state() == _tag_resource_control_state_none ||
                    m_resource_page_table->valid_page_not_loaded(monolithic_resource.get_page_handle())) &&
                *out_all_resources_demanded &&
                m_resource_page_table->can_demand_more_pages())
            {
                adopt_resource_data(internal_handle);
                m_resource_page_table->demand_page(monolithic_resource.get_page_handle(), priority, io_listener);
                bool not_loaded = m_resource_page_table->valid_page_not_loaded(monolithic_resource.get_page_handle());
                *out_all_resources_demanded = !not_loaded;
                if (not_loaded && false)
                {
                    status_printf("%s failed on (cached) demand!", monolithic_resource.describe_resource().get_string());
                }
            }
        }
    }
}

bool c_tag_resource_cache_controller::demand_resource(
    long resource_handle,
    unsigned long priority,
    c_tag_resource_address_cache_control_interface * address_cache,
    c_tag_resource_page_table_io_listener * io_listener,
    bool * out_all_resources_demanded,
    bool * out_waiting_for_io,
    bool * out_deferred_demand_pending,
    unsigned long * out_demanded_bytes,
    unsigned long * out_loaded_bytes)
{
    bool result = false;
    if (m_optional_caching_enabled)
    {
        assert_tag_debug_untracked_jul_11_2011(535, m_prediction_can_occur);
        assert_tag_debug_untracked_jul_11_2011(536, m_any_deferred_demands_pending);
        if (datum_try_and_get(m_resource_control_data, resource_handle) != NULL)
        {
            c_tag_resource_control_datum monolithic_resource = get_resource_control_from_handle(resource_handle);
            if (monolithic_resource.should_have_page_data())
            {
                if (monolithic_resource.active())
                {
                    if (monolithic_resource.get_state() == _tag_resource_control_state_none ||
                        m_resource_page_table->valid_page_not_loaded(monolithic_resource.get_page_handle()))
                    {
                        if (*out_all_resources_demanded &&
                            (!m_demand_throttle_to_io || m_resource_page_table->can_demand_more_pages()))
                        {
                            adopt_resource_data(resource_handle);
                            m_resource_page_table->demand_page(monolithic_resource.get_page_handle(), priority, io_listener);
                            bool not_loaded = m_resource_page_table->valid_page_not_loaded(monolithic_resource.get_page_handle());
                            *out_all_resources_demanded = !not_loaded;
                            if (!not_loaded)
                            {
                                *out_loaded_bytes = m_resource_page_table->get_page_size(monolithic_resource.get_page_handle());
                            }
                            else if (false)
                            {
                                status_printf("%s failed on demand!", monolithic_resource.describe_resource().get_string());
                            }
                        }
                    }
                    if (monolithic_resource.get_state() == _tag_resource_control_state_reserved &&
                        m_resource_page_table->page_is_loading(monolithic_resource.get_page_handle()))
                    {
                        *out_waiting_for_io = true;
                        result = true;
                    }
                    if (monolithic_resource.get_state() < _tag_resource_control_state_fixupped)
                    {
                        if (!m_resource_page_table->page_loaded(monolithic_resource.get_page_handle()))
                        {
                            *out_deferred_demand_pending = false;
                        }
                    }
                    if (m_resource_page_table->page_loaded(monolithic_resource.get_page_handle()))
                    {
                        result = true;
                    }
                }
                if (monolithic_resource.deferred())
                {
                    m_demanded_deferred_resources.set(monolithic_resource.get_absolute_internal_index(), true);
                    address_cache->mark_demanded_resource(monolithic_resource.get_external_resource_handle());
                }
                m_resource_page_table->touch_page(monolithic_resource.get_page_handle());
            }
        }
    }
    return result;
}

void c_tag_resource_cache_controller::resource_control_datum_visit(c_tag_resource_control_datum_visitor * visitor)
{
    c_data_iterator<void> iterator;
    iterator.begin(m_resource_control_data);
    while (iterator.next())
    {
        long internal_index = iterator.get_index();
        c_tag_resource_control_datum datum = get_resource_control_from_handle(internal_index);
        if (datum.should_have_page_data())
        {
            s_tag_resource_location_handle_struct * location_handle = datum.get_page_handle();
            long owner = datum.get_resource_owner();
            s_tag_group const * group;
            char buffer[64];
            m_runtime_listener->describe_resource_owner(owner, &group, buffer);
            visitor->visit(location_handle, owner, datum.get_external_resource_handle(), group);
        }
    }
}

void c_tag_resource_cache_controller::refresh_deferred_resources(bool * out_any_state_change)
{
    if (m_optional_caching_enabled)
    {
        if (false)
        {
            assert_tag_debug_untracked_jul_11_2011(638, m_prediction_can_occur);
            c_data_iterator<void> iterator;
            iterator.begin(m_resource_control_data);
            while (iterator.next())
            {
                long resource_handle = iterator.get_index();
                c_tag_resource_control_datum monolithic_resource = get_resource_control_from_handle(resource_handle);
                if (monolithic_resource.deferred())
                {
                    assert_tag_debug_untracked_jul_11_2011(
                        653,
                        m_can_load_all_desired_resources || resource_is_desired_this_frame(resource_handle)==m_demanded_deferred_resources.test(monolithic_resource.get_absolute_internal_index()));
                }
            }
        }
        *out_any_state_change = true;
    }
    m_prediction_can_occur = false;
}

bool c_tag_resource_cache_controller::incremental_updates_pending(void) const
{
    return m_any_deferred_demands_pending;
}

void c_tag_resource_cache_controller::mark_necessary_resources(
    c_tag_resource_runtime_active_set const * active_set,
    c_tag_resource_address_cache_control_interface * address_cache,
    bool * out_memory_state_change)
{
    assert_tag_debug_untracked_jul_11_2011(683, out_memory_state_change);
    c_data_iterator<void> iterator;
    iterator.begin(m_resource_control_data);
    bool any_memory_state_change = false;
    while (iterator.next())
    {
        long res_handle = iterator.get_index();
        c_tag_resource_control_datum monolithic_resource = get_resource_control_from_handle(res_handle);
        bool was_required = monolithic_resource.test_flag(_tag_resource_control_datum_active_bit);
        bool prev_pending = monolithic_resource.test_flag(_tag_resource_control_datum_pending_bit);
        monolithic_resource.set_flag(_tag_resource_control_datum_active_bit, false);
        monolithic_resource.set_flag(_tag_resource_control_datum_deferred_bit, false);
        monolithic_resource.set_flag(_tag_resource_control_datum_pending_bit, false);

        long external_handle = monolithic_resource.get_external_resource_handle();
        long owner = monolithic_resource.get_resource_owner();
        bool required_state = active_set->is_resource_required(owner, external_handle);
        bool active_deferred = active_set->is_resource_deferred(owner, external_handle);
        bool pending_state = active_set->is_resource_pending(owner, external_handle);

        monolithic_resource.set_flag(_tag_resource_control_datum_active_bit, required_state);
        monolithic_resource.set_flag(_tag_resource_control_datum_deferred_bit, active_deferred);
        monolithic_resource.set_flag(_tag_resource_control_datum_pending_bit, monolithic_resource.should_have_page_data() && pending_state);
        vassert_tag_debug_untracked_jul_11_2011(713, !active_deferred || required_state, "!deferred || necessary");

        if (required_state)
        {
            static long category_index = -1;
            s_event_properties properties = { _event_status, 0, category_index };
            c_event_wrapper event_wrapper(&properties);
            if (event_query(&properties))
            {
                long category = event_wrapper.process("tags:resources:cache:required: %s", monolithic_resource.describe_resource().get_string());
                if (properties.category_index == -1)
                {
                    event_store_category(category, &category_index);
                }
            }
        }
        if (pending_state)
        {
            static long category_index = -1;
            s_event_properties properties = { _event_status, 0, category_index };
            c_event_wrapper event_wrapper(&properties);
            if (event_query(&properties))
            {
                long category = event_wrapper.process("tags:resources:cache:pending: %s", monolithic_resource.describe_resource().get_string());
                if (properties.category_index == -1)
                {
                    event_store_category(category, &category_index);
                }
            }
        }

        if (monolithic_resource.should_have_page_data() && !was_required && !prev_pending && (required_state || pending_state))
        {
            any_memory_state_change = true;
        }

        if (monolithic_resource.pending())
        {
            address_cache->staleify_resource_address(res_handle);
            acquire_page_reservation(res_handle);
        }
        else if (monolithic_resource.deferred())
        {
            acquire_page_reservation(res_handle);
        }
        else if (monolithic_resource.active())
        {
            acquire_page_reservation(res_handle);
        }
        else
        {
            {
                static long category_index = -1;
                s_event_properties properties = { _event_status, 0, category_index };
                c_event_wrapper event_wrapper(&properties);
                if (event_query(&properties))
                {
                    long category = event_wrapper.process("tags:resources:cache:required: stalifying: %s", monolithic_resource.describe_resource().get_string());
                    if (properties.category_index == -1)
                    {
                        event_store_category(category, &category_index);
                    }
                }
            }
            address_cache->staleify_resource_address(res_handle);
            if (m_last_published_deferred_resources.test(monolithic_resource.get_absolute_internal_index()))
            {
                m_last_published_deferred_resources.set(monolithic_resource.get_absolute_internal_index(), false);
            }
            release_page_reservation(res_handle);
        }

        if (monolithic_resource.always_required())
        {
            address_cache->mark_required_resource(res_handle);
        }
        else
        {
            address_cache->mark_unrequired_resource(res_handle);
        }
        events_enabled_main_loop_pregame();
    }
    *out_memory_state_change = any_memory_state_change;
}

void c_tag_resource_cache_controller::verify_reservation_state(void)
{
    c_data_iterator<void> iterator;
    iterator.begin(m_resource_control_data);
    bool failed = false;
    while (iterator.next())
    {
        long resource_handle = iterator.get_index();
        c_tag_resource_control_datum monolithic_resource = get_resource_control_from_handle(resource_handle);
        if (monolithic_resource.should_have_page_data())
        {
            e_tag_resource_page_reservation desired = monolithic_resource.get_desired_page_reservation();
            if (desired == _tag_resource_page_reservation_none)
            {
                if (!m_resource_page_table->page_reservation_is_at_most(monolithic_resource.get_page_handle(), desired))
                {
                    failed = true;
                }
            }
            else if (!m_resource_page_table->page_reservation_is_at_least(monolithic_resource.get_page_handle(), desired))
            {
                failed = true;
            }
        }
    }

    if (failed)
    {
        iterator.begin(m_resource_control_data);
        while (iterator.next())
        {
            long resource_handle = iterator.get_index();
            c_tag_resource_control_datum monolithic_resource = get_resource_control_from_handle(resource_handle);
            if (monolithic_resource.should_have_page_data())
            {
                e_tag_resource_page_reservation desired = monolithic_resource.get_desired_page_reservation();
                if (desired == _tag_resource_page_reservation_none)
                {
                    if (!m_resource_page_table->page_reservation_is_at_most(monolithic_resource.get_page_handle(), desired))
                    {
                        static long category_index = -1;
                        s_event_properties properties = { _event_critical, 0, category_index };
                        c_event_wrapper event_wrapper(&properties);
                        if (event_query(&properties))
                        {
                            long category = event_wrapper.process(
                                "tags:resources:cache:reserve_verify: %08x: should be unused page reservation: %d:%s",
                                monolithic_resource.get_page_handle(),
                                monolithic_resource.get_desired_page_reservation(),
                                monolithic_resource.describe_resource().get_string());
                            if (properties.category_index == -1)
                            {
                                event_store_category(category, &category_index);
                            }
                        }
                    }
                    else
                    {
                        static long category_index = -1;
                        s_event_properties properties = { _event_warning, 0, category_index };
                        c_event_wrapper event_wrapper(&properties);
                        if (event_query(&properties))
                        {
                            long category = event_wrapper.process(
                                "tags:resources:cache:reserve_verify: %08x: page reservation: %d: :%s",
                                monolithic_resource.get_page_handle(),
                                monolithic_resource.get_desired_page_reservation(),
                                monolithic_resource.describe_resource().get_string());
                            if (properties.category_index == -1)
                            {
                                event_store_category(category, &category_index);
                            }
                        }
                    }
                }
                else if (!m_resource_page_table->page_reservation_is_at_least(monolithic_resource.get_page_handle(), desired))
                {
                    static long category_index = -1;
                    s_event_properties properties = { _event_critical, 0, category_index };
                    c_event_wrapper event_wrapper(&properties);
                    if (event_query(&properties))
                    {
                        long category = event_wrapper.process(
                            "tags:resources:cache:reserve_verify: %08x: wrong page reservation: %d:%s",
                            monolithic_resource.get_page_handle(),
                            monolithic_resource.get_desired_page_reservation(),
                            monolithic_resource.describe_resource().get_string());
                        if (properties.category_index == -1)
                        {
                            event_store_category(category, &category_index);
                        }
                    }
                }
                else
                {
                    static long category_index = -1;
                    s_event_properties properties = { _event_warning, 0, category_index };
                    c_event_wrapper event_wrapper(&properties);
                    if (event_query(&properties))
                    {
                        long category = event_wrapper.process(
                            "tags:resources:cache:reserve_verify: %08x: page reservation: %d: :%s",
                            monolithic_resource.get_page_handle(),
                            monolithic_resource.get_desired_page_reservation(),
                            monolithic_resource.describe_resource().get_string());
                        if (properties.category_index == -1)
                        {
                            event_store_category(category, &category_index);
                        }
                    }
                }
            }
        }
        halt_tag_debug_untracked_jul_11_2011(850, "halt()");
    }
}

void c_tag_resource_cache_controller::orphan_unnecessary_unlocked_resources(c_tag_resource_address_cache_control_interface * address_cache)
{
    c_data_iterator<void> iterator;
    iterator.begin(m_resource_control_data);
    while (iterator.next())
    {
        long resource_handle = iterator.get_index();
        c_tag_resource_control_datum datum = get_resource_control_from_handle(resource_handle);
        if (!datum.test_flag(_tag_resource_control_datum_active_bit) && !datum.pending())
        {
            release_resource_page_references(resource_handle, address_cache);
            resource_decommit(resource_handle);
            assert_tag_debug_untracked_jul_11_2011(873, !address_cache->resource_address_published(resource_handle));
        }
        events_enabled_main_loop_pregame();
    }
}

void c_tag_resource_cache_controller::adopt_necessary_resources(void)
{
    c_data_iterator<void> iterator;
    iterator.begin(m_resource_control_data);
    while (iterator.next())
    {
        long internal_index = iterator.get_index();
        c_tag_resource_control_datum datum = get_resource_control_from_handle(internal_index);
        if (datum.test_flag(_tag_resource_control_datum_active_bit))
        {
            adopt_resource_data(internal_index);
        }
        else if (datum.pending())
        {
            adopt_resource_data(internal_index);
        }
    }
}

bool c_tag_resource_cache_controller::all_pages_loaded(long internal_index)
{
    bool result = true;
    c_tag_resource_control_datum datum = get_resource_control_from_handle(internal_index);
    if (datum.should_have_page_data())
    {
        if (datum.is_optional())
        {
            long required_resource_handle = tag_resource_cache_optional_handle_get_required_handle(internal_index);
            c_tag_resource_control_datum required_datum = get_resource_control_from_handle(required_resource_handle);
            result = (!required_datum.should_have_page_data() || m_resource_page_table->page_loaded(required_datum.get_page_handle())) &&
                m_resource_page_table->page_loaded(datum.get_page_handle());
        }
        else
        {
            result = m_resource_page_table->page_loaded(datum.get_page_handle());
        }
    }
    return result;
}

void c_tag_resource_cache_controller::pin_resource_pages(long internal_index)
{
    c_tag_resource_control_datum monolithic_resource = get_resource_control_from_handle(internal_index);
    assert_tag_debug_untracked_jul_11_2011(938, monolithic_resource.get_state()==_tag_resource_control_state_ready_to_fixup);
    if (monolithic_resource.should_have_page_data())
    {
        if (monolithic_resource.is_optional())
        {
            long required_resource_handle = tag_resource_cache_optional_handle_get_required_handle(internal_index);
            c_tag_resource_control_datum resource_datum = get_resource_control_from_handle(required_resource_handle);
            if (resource_datum.should_have_page_data())
            {
                m_resource_page_table->pin_page(resource_datum.get_page_handle());
            }
            m_resource_page_table->pin_page(monolithic_resource.get_page_handle());
        }
        else
        {
            m_resource_page_table->pin_page(monolithic_resource.get_page_handle());
        }
    }
}

void c_tag_resource_cache_controller::unpin_resource_pages(long internal_index)
{
    c_tag_resource_control_datum monolithic_resource = get_resource_control_from_handle(internal_index);
    assert_tag_debug_untracked_jul_11_2011(968, monolithic_resource.get_state()==_tag_resource_control_state_ready_to_fixup);
    if (monolithic_resource.should_have_page_data())
    {
        if (monolithic_resource.is_optional())
        {
            long required_resource_handle = tag_resource_cache_optional_handle_get_required_handle(internal_index);
            c_tag_resource_control_datum resource_datum = get_resource_control_from_handle(required_resource_handle);
            if (resource_datum.should_have_page_data())
            {
                m_resource_page_table->unpin_page(resource_datum.get_page_handle());
            }
            m_resource_page_table->unpin_page(monolithic_resource.get_page_handle());
        }
        else
        {
            m_resource_page_table->unpin_page(monolithic_resource.get_page_handle());
        }
    }
}

void c_tag_resource_cache_controller::verify_resource_external_state(long internal_index, c_tag_resource_address_cache_control_interface * address_cache)
{
    c_tag_resource_control_datum datum = get_resource_control_from_handle(internal_index);
    if (datum.deferred())
    {
        bool published = m_last_published_deferred_resources.test(datum.get_absolute_internal_index());
        bool is_published = address_cache->resource_address_published(internal_index);
        bool local_demanded = m_demanded_deferred_resources.test(datum.get_absolute_internal_index());
        bool external_demanded = address_cache->is_resource_demanded(datum.get_external_resource_handle());
        bool usable = datum.usable();
        bool is_usable = m_usable_resources.test(datum.get_absolute_internal_index());

        vassert_tag_debug_untracked_jul_11_2011(1008, !published || is_published, datum.describe_resource());
        vassert_tag_debug_untracked_jul_11_2011(1009, m_last_published_deferred_resources.test(datum.get_absolute_internal_index()) == address_cache->resource_address_published(internal_index), datum.describe_resource());
        vassert_tag_debug_untracked_jul_11_2011(1010, local_demanded == external_demanded, datum.describe_resource());
        if (!resource_is_desired_this_frame(internal_index))
        {
            vassert_tag_debug_untracked_jul_11_2011(1011, !local_demanded, datum.describe_resource());
        }
        vassert_tag_debug_untracked_jul_11_2011(1013, usable == is_usable, datum.describe_resource());
    }
}

void c_tag_resource_cache_controller::record_new_resource_state(
    long internal_index,
    e_tag_resource_control_datum_state old_state,
    e_tag_resource_control_datum_state new_state)
{
    assert_tag_debug_untracked_jul_11_2011(1024, abs(old_state-new_state)<=1);
    if (old_state < new_state)
    {
        switch (new_state)
        {
        case _tag_resource_control_state_valid:
            m_usable_resources.set(DATUM_INDEX_TO_ABSOLUTE_INDEX(internal_index), true);
            break;
        }
    }
    else if (new_state < old_state)
    {
        switch (old_state)
        {
        case _tag_resource_control_state_valid:
            m_usable_resources.set(DATUM_INDEX_TO_ABSOLUTE_INDEX(internal_index), false);
            break;
        }
    }
    c_tag_resource_control_datum monolithic_resource = get_resource_control_from_handle(internal_index);
    assert_tag_debug_untracked_jul_11_2011(1047, m_usable_resources.test(monolithic_resource.get_absolute_internal_index())==monolithic_resource.usable());
}

void c_tag_resource_cache_controller::fixup_resource(
    bool rebuild,
    long internal_index,
    bool * out_any_state_change,
    c_tag_resource_address_cache_control_interface * address_cache)
{
    c_tag_resource_control_datum monolithic_resource = get_resource_control_from_handle(internal_index);
    verify_resource_external_state(internal_index, address_cache);
    if (rebuild)
    {
        if (monolithic_resource.get_state() == _tag_resource_control_state_reserved)
        {
            assert_tag_debug_untracked_jul_11_2011(1067, monolithic_resource.active() || monolithic_resource.pending());
            if (all_pages_loaded(internal_index))
            {
                monolithic_resource.set_state(_tag_resource_control_state_ready_to_fixup);
            }
        }
        if (monolithic_resource.get_state() == _tag_resource_control_state_ready_to_fixup ||
            monolithic_resource.get_state() == _tag_resource_control_state_fixupped)
        {
            assert_tag_debug_untracked_jul_11_2011(1077, monolithic_resource.active() || monolithic_resource.pending());
            vassert_tag_debug_untracked_jul_11_2011(1080, all_pages_loaded(internal_index), monolithic_resource.describe_resource().get_string());
            resource_update_state_to_valid(internal_index);
        }
        if (monolithic_resource.usable() && !monolithic_resource.pending())
        {
            bool published = address_cache->resource_address_published(internal_index);
            if (monolithic_resource.deferred())
            {
                m_last_published_deferred_resources.set(monolithic_resource.get_absolute_internal_index(), true);
            }
            address_cache->publish_resource_address(internal_index, monolithic_resource.get_state_snapshot_slowish(), monolithic_resource.get_root_address());
            if (!published)
            {
                *out_any_state_change = true;
            }
        }
    }
    else if (monolithic_resource.deferred())
    {
        bool was_published = address_cache->resource_address_published(internal_index);
        m_last_published_deferred_resources.set(monolithic_resource.get_absolute_internal_index(), false);
        address_cache->staleify_resource_address(internal_index);
        if (was_published)
        {
            *out_any_state_change = true;
        }
    }
}

void c_tag_resource_cache_controller::fixup_available_and_necessary_resources(bool * out_any_state_change, c_tag_resource_address_cache_control_interface * address_cache)
{
    c_wrapped_flags const & published_flags = address_cache->get_published_resource_flags();
    c_wrapped_flags & ready_flags = m_ready_resources;
    c_wrapped_flags & demanded_flags = m_demanded_deferred_resources;
    c_wrapped_flags & optional_flags = m_optional_resources;
    c_wrapped_flags & usable_flags = m_usable_resources;
    c_wrapped_flags & pending_flags = m_pending_resources;

    assert_tag_debug_untracked_jul_11_2011(1278, m_resource_control_data->maximum_count==published_flags.bit_count());
    assert_tag_debug_untracked_jul_11_2011(1279, m_resource_control_data->maximum_count==ready_flags.bit_count());
    assert_tag_debug_untracked_jul_11_2011(1280, m_resource_control_data->maximum_count==demanded_flags.bit_count());
    assert_tag_debug_untracked_jul_11_2011(1281, m_resource_control_data->maximum_count==optional_flags.bit_count());

    {
        c_stale_optional_resource_op stale_resource_op(
            m_can_load_all_desired_resources,
            optional_flags,
            published_flags,
            demanded_flags,
            ready_flags);
        c_bit_vector_operator_iterator iterator(data_get_watermark(m_resource_control_data));
        long datum_index;
        while (iterator.next_index(&stale_resource_op, &datum_index))
        {
            bool any_state_change = false;
            long internal_index = datum_absolute_index_to_index(m_resource_control_data, datum_index);
            fixup_resource(false, internal_index, &any_state_change, address_cache);
            assert_tag_debug_untracked_jul_11_2011(1294, any_state_change || m_can_load_all_desired_resources);
            *out_any_state_change = *out_any_state_change || any_state_change;
        }
    }

    {
        c_newly_published_optional_resource_op publish_op(
            m_can_load_all_desired_resources,
            optional_flags,
            published_flags,
            demanded_flags,
            ready_flags);
        c_bit_vector_operator_iterator iterator(data_get_watermark(m_resource_control_data));
        long datum_index;
        while (iterator.next_index(&publish_op, &datum_index))
        {
            bool any_state_change = false;
            long internal_index = datum_absolute_index_to_index(m_resource_control_data, datum_index);
            fixup_resource(true, internal_index, &any_state_change, address_cache);
            if (!any_state_change)
            {
                c_tag_resource_control_datum monolithic_resource = get_resource_control_from_handle(internal_index);
                if (!m_can_load_all_desired_resources)
                {
                    vassert_tag_debug_untracked_jul_11_2011(
                        1317,
                        !monolithic_resource.should_try_to_fixup(),
                        monolithic_resource.describe_resource());
                }
            }
            *out_any_state_change = *out_any_state_change || any_state_change;
        }
    }

    {
        c_newly_published_pending_resource_op newly_pending_op(usable_flags, pending_flags, ready_flags);
        c_bit_vector_operator_iterator iterator(data_get_watermark(m_resource_control_data));
        long datum_index;
        while (iterator.next_index(&newly_pending_op, &datum_index))
        {
            bool any_state_change = false;
            long internal_index = datum_absolute_index_to_index(m_resource_control_data, datum_index);
            c_tag_resource_control_datum monolithic_resource = get_resource_control_from_handle(internal_index);
            vassert_tag_debug_untracked_jul_11_2011(
                1337,
                monolithic_resource.pending(),
                c_string_builder("%s isn't pending!", monolithic_resource.describe_resource().get_string()));
            vassert_tag_debug_untracked_jul_11_2011(1338, !monolithic_resource.usable(), monolithic_resource.describe_resource());
            fixup_resource(true, internal_index, &any_state_change, address_cache);
            vassert_tag_debug_untracked_jul_11_2011(1340, monolithic_resource.usable(), monolithic_resource.describe_resource());
        }
    }

    {
        c_verify_published_optional_resource_op verify_op(
            m_can_load_all_desired_resources,
            optional_flags,
            published_flags,
            demanded_flags,
            ready_flags);
        c_bit_vector_operator_iterator iterator(data_get_watermark(m_resource_control_data));
        long index;
        if (iterator.next_index(&verify_op, &index))
        {
            long watermark = data_get_watermark(m_resource_control_data);
            for (long i = 0; i < watermark; i++)
            {
                if (optional_flags.test(i))
                {
                    bool was_published = published_flags.test(i);
                    bool is_demanded = demanded_flags.test(i) || m_can_load_all_desired_resources;
                    bool is_ready = ready_flags.test(i);
                    assert_tag_debug_untracked_jul_11_2011(1362, !was_published || (is_demanded && is_ready));
                }
            }
            vassert_tag_debug_untracked_jul_11_2011(
                1366,
                false,
                c_string_builder("%s published/demanded/ready mismatch but didn't get reported correctly above here",
                    get_resource_control_from_handle(datum_absolute_index_to_index(m_resource_control_data, index)).describe_resource().get_string()));
        }
    }
}

void c_tag_resource_cache_controller::update_active_resources(bool * out_any_state_change, c_tag_resource_address_cache_control_interface * address_cache)
{
    bool state_changed = false;
    c_stop_watch_template<c_default_stop_watch_traits> stopwatch;
    fixup_available_and_necessary_resources(&state_changed, address_cache);
    if (m_any_deferred_demands_pending)
    {
        m_any_deferred_demands_pending = false;
    }
    m_frame_index++;
    if (state_changed)
    {
        verify_published_state(address_cache);
    }
    *out_any_state_change = state_changed;
    stopwatch.hold();
    if (state_changed)
    {
        static long category_index = -1;
        s_event_properties properties = { _event_message, 0, category_index };
        c_event_wrapper event_wrapper(&properties);
        if (event_query(&properties))
        {
            long category = event_wrapper.process("tags:resources:cache: resource registration: %.2f seconds", stopwatch.total_elapsed_time_in_seconds());
            if (properties.category_index == -1)
            {
                event_store_category(category, &category_index);
            }
        }
    }
}

void c_tag_resource_cache_controller::update_required_resources(c_tag_resource_address_cache_control_interface * address_cache)
{
    c_data_iterator<void> iterator;
    iterator.begin(m_resource_control_data);
    bool dummy = false;
    while (iterator.next())
    {
        long internal_index = iterator.get_index();
        c_tag_resource_control_datum datum = get_resource_control_from_handle(internal_index);
        if (datum.always_required())
        {
            fixup_resource(true, internal_index, &dummy, address_cache);
            if (!datum.usable())
            {
                static long category_index = -1;
                s_event_properties properties = { _event_error, 0, category_index };
                c_event_wrapper event_wrapper(&properties);
                if (event_query(&properties))
                {
                    long category = event_wrapper.process("tags:resources:cache: resource load failed %s", datum.describe_resource().get_string());
                    if (properties.category_index == -1)
                    {
                        event_store_category(category, &category_index);
                    }
                }
            }
        }
    }
}

void c_tag_resource_cache_controller::verify_published_state(c_tag_resource_address_cache_control_interface * address_cache)
{
    c_data_iterator<void> iterator;
    iterator.begin(m_resource_control_data);

    c_wrapped_flags & potentially_active_flags = m_potentially_active_resources;
    c_wrapped_flags & optional_flags = m_optional_resources;
    c_wrapped_flags const & cache_published_flags = address_cache->get_published_resource_flags();
    c_wrapped_flags & demanded_opt_deferred_bits = m_demanded_deferred_resources;
    c_wrapped_flags & usable_flags = m_usable_resources;
    c_wrapped_flags & cached_last_deferred = m_last_published_deferred_resources;

    c_verify_published_state_op op(
        potentially_active_flags,
        optional_flags,
        cache_published_flags,
        m_can_load_all_desired_resources ? optional_flags : demanded_opt_deferred_bits,
        usable_flags,
        cached_last_deferred);
    c_bit_vector_operator_iterator op_iter(data_get_watermark(m_resource_control_data));
    long bad_index;
    if (op_iter.next_index(&op, &bad_index))
    {
        while (iterator.next())
        {
            long internal_index = iterator.get_index();
            c_tag_resource_control_datum monolithic_resource = get_resource_control_from_handle(internal_index);
            bool desired = resource_is_desired_this_frame(internal_index) && monolithic_resource.usable();
            bool should_be_published = resource_is_desired_this_frame(internal_index) &&
                (!monolithic_resource.deferred() ||
                 m_last_published_deferred_resources.test(monolithic_resource.get_absolute_internal_index()));
            bool published = address_cache->resource_address_published(internal_index);
            vassert_tag_debug_untracked_jul_11_2011(1520, desired == should_be_published, monolithic_resource.describe_resource());
            vassert_tag_debug_untracked_jul_11_2011(1521, desired == published, monolithic_resource.describe_resource());
            if (!monolithic_resource.usable())
            {
                vassert_tag_debug_untracked_jul_11_2011(1522, !published, monolithic_resource.describe_resource());
            }
            if (monolithic_resource.always_required())
            {
                vassert_tag_debug_untracked_jul_11_2011(1523, monolithic_resource.usable(), monolithic_resource.describe_resource());
            }
        }
        long internal_index = datum_absolute_index_to_index(m_resource_control_data, bad_index);
        c_tag_resource_control_datum monolithic_resource = get_resource_control_from_handle(internal_index);
        unsigned long bad_dword = op.get_dword(bad_index / sizeof(unsigned long));
        bool active = potentially_active_flags.test(bad_index);
        bool optional_bit = optional_flags.test(bad_index);
        bool was_published = cache_published_flags.test(bad_index);
        bool is_demanded = demanded_opt_deferred_bits.test(bad_index);
        bool usable = usable_flags.test(bad_index);
        bool last_deferred = cached_last_deferred.test(bad_index);
        vassert_tag_debug_untracked_jul_11_2011(
            1546,
            false,
            c_string_builder("%s is invalid but didn't get reported correctly above here", monolithic_resource.describe_resource().get_string()));
    }
}

unsigned long c_verify_published_state_op::get_dword(long dword_index) const
{
    unsigned long deferred_flags = m_c_bits[dword_index];
    unsigned long last_published_deferred_bits = m_f_bits[dword_index];
    unsigned long published_flag = m_d_bits[dword_index];
    unsigned long ready = m_e_bits[dword_index];
    unsigned long active_resources = m_a_bits[dword_index];
    unsigned long cached_usable = m_b_bits[dword_index];
    unsigned long active_not_usable = active_resources & ~cached_usable;
    unsigned long wanted_flags = active_not_usable | (cached_usable & published_flag);
    unsigned long expected = ready & wanted_flags;
    return ((deferred_flags & cached_usable) ^ last_published_deferred_bits) |
        (deferred_flags ^ expected) |
        (last_published_deferred_bits ^ (expected & cached_usable)) |
        ~(ready | ~deferred_flags) |
        ~(~active_not_usable | ready);
}

void c_tag_resource_cache_controller::resource_update_state_to_valid(long internal_index)
{
    c_tag_resource_control_datum datum = get_resource_control_from_handle(internal_index);
    if (datum.should_try_to_fixup())
    {
        if (datum.get_state() == _tag_resource_control_state_ready_to_fixup)
        {
            resource_rebuild_references(internal_index);
        }
        if (datum.get_state() == _tag_resource_control_state_fixupped)
        {
            {
                static long category_index = -1;
                s_event_properties properties = { _event_status, 0, category_index };
                c_event_wrapper event_wrapper(&properties);
                if (event_query(&properties))
                {
                    long category = event_wrapper.process("tags:resources:cache:register: %s", datum.describe_resource().get_string());
                    if (properties.category_index == -1)
                    {
                        event_store_category(category, &category_index);
                    }
                }
            }

            void * root_address = datum.get_root_address();
            bool is_registered = !datum.can_modify() ||
                m_runtime_listener->register_resource(datum.get_resource_owner(), datum.get_external_resource_handle(), datum.get_resource_definition(), root_address);
            if (is_registered)
            {
                datum.set_state(_tag_resource_control_state_valid);
            }
            else
            {
                {
                    static long category_index = -1;
                    s_event_properties properties = { _event_error, 0, category_index };
                    c_event_wrapper event_wrapper(&properties);
                    if (event_query(&properties))
                    {
                        long category = event_wrapper.process("tags:resources:cache:loading:failed: FAILED REGISTERING %s", datum.describe_resource().get_string());
                        if (properties.category_index == -1)
                        {
                            event_store_category(category, &category_index);
                        }
                    }
                }
                resource_decommit(internal_index);
                datum.set_flag(_tag_resource_control_datum_valid_bit, true);
            }
        }
    }
}

void c_tag_resource_cache_controller::resource_prepare_for_unloading(long internal_index)
{
    c_tag_resource_control_datum monolithic_resource = get_resource_control_from_handle(internal_index);
    assert_tag_debug_untracked_jul_11_2011(1596, monolithic_resource.get_state()<=_tag_resource_control_state_valid);
    if (monolithic_resource.get_state() == _tag_resource_control_state_valid)
    {
        if (monolithic_resource.deferred())
        {
            assert_tag_debug_untracked_jul_11_2011(1602, !m_last_published_deferred_resources.test(monolithic_resource.get_absolute_internal_index()));
        }
        void * root_address = monolithic_resource.get_root_address();
        if (monolithic_resource.can_modify())
        {
            m_runtime_listener->unregister_resource(
                monolithic_resource.get_resource_owner(),
                monolithic_resource.get_external_resource_handle(),
                monolithic_resource.get_resource_definition(),
                root_address);
        }
        monolithic_resource.set_state(_tag_resource_control_state_fixupped);
    }
}

bool c_tag_resource_cache_controller::resource_available(long internal_index)
{
    bool result = false;
    if (internal_index != NONE)
    {
        c_tag_resource_control_datum monolithic_resource = get_resource_control_from_handle(internal_index);
        result = monolithic_resource.usable();
    }
    return result;
}

bool c_tag_resource_cache_controller::resource_rebuild_references(long internal_index)
{
    bool result = false;
    if (internal_index != NONE)
    {
        c_tag_resource_control_datum monolithic_resource = get_resource_control_from_handle(internal_index);
        if (monolithic_resource.get_state() == _tag_resource_control_state_ready_to_fixup)
        {
            pin_resource_pages(internal_index);
            if (monolithic_resource.can_modify())
            {
                s_tag_resource_fixup_setup fixup_setup =
                {
                    monolithic_resource.get_control_data(),
                    monolithic_resource.get_cache_data(),
                    monolithic_resource.get_control_fixups()
                };
                if (monolithic_resource.is_optional())
                {
                    c_basic_buffer<void> optional_data = monolithic_resource.get_optional_data();
                    tag_resource_fixup_cache_data_references(&fixup_setup, &optional_data);
                }
                else
                {
                    tag_resource_fixup_cache_data_references(&fixup_setup, NULL);
                }

                {
                    long unused_optional_flag;
                    if (monolithic_resource.is_optional())
                    {
                        unused_optional_flag = (unused_optional_flag = 0);
                    }
                    s_tag_resource_interop_rebuild_setup rebuild_setup =
                    {
                        monolithic_resource.get_control_data(),
                        monolithic_resource.get_cache_data(),
                        monolithic_resource.try_to_get_optional_data()
                    };
                    tag_resource_rebuild(
                        &rebuild_setup,
                        monolithic_resource.get_root_address(),
                        monolithic_resource.get_interop_buffer(),
                        !monolithic_resource.has_valid_interop_locations(),
                        monolithic_resource.get_resource_definition());
                }

                if (monolithic_resource.should_have_page_data())
                {
                    if (m_resource_page_table->page_needs_byteswapping(monolithic_resource.get_page_handle()))
                    {
                        tag_resource_byteswap(
                            monolithic_resource.get_root_address(),
                            monolithic_resource.get_resource_definition(),
                            monolithic_resource.get_cache_data(),
                            true);
                        m_resource_page_table->set_page_needs_byteswapping(monolithic_resource.get_page_handle(), false);
                    }
                }
                else if (monolithic_resource.test_flag(_tag_resource_control_datum_needs_byteswapping_bit))
                {
                    tag_resource_byteswap(
                        monolithic_resource.get_root_address(),
                        monolithic_resource.get_resource_definition(),
                        monolithic_resource.get_cache_data(),
                        true);
                    monolithic_resource.set_flag(_tag_resource_control_datum_needs_byteswapping_bit, false);
                }

                if (monolithic_resource.has_valid_interop_locations())
                {
                    s_tag_resource_interop_fixup_setup interop_setup =
                    {
                        monolithic_resource.get_control_data(),
                        monolithic_resource.get_cache_data(),
                        monolithic_resource.try_to_get_optional_data(),
                        monolithic_resource.get_interop_buffer(),
                        monolithic_resource.get_interop_locations()
                    };
                    tag_resource_fixup_interops(&interop_setup);
                }
            }
            monolithic_resource.set_state(_tag_resource_control_state_fixupped);
        }
    }
    return result;
}

void c_tag_resource_cache_controller::resource_tear_down_references(long internal_index)
{
    if (internal_index != NONE)
    {
        c_tag_resource_control_datum monolithic_resource = get_resource_control_from_handle(internal_index);
        assert_tag_debug_untracked_jul_11_2011(1726, monolithic_resource.get_state()<=_tag_resource_control_state_fixupped);
        if (monolithic_resource.get_state() == _tag_resource_control_state_fixupped)
        {
            if (monolithic_resource.can_modify())
            {
                if (monolithic_resource.has_valid_interop_locations())
                {
                    s_tag_resource_interop_fixup_setup interop_setup =
                    {
                        monolithic_resource.get_control_data(),
                        monolithic_resource.get_cache_data(),
                        monolithic_resource.try_to_get_optional_data(),
                        monolithic_resource.get_interop_buffer(),
                        monolithic_resource.get_interop_locations()
                    };
                    tag_resource_teardown_interops(&interop_setup);
                }

                tag_resource_teardown(
                    monolithic_resource.get_root_address(),
                    monolithic_resource.get_interop_buffer(),
                    !monolithic_resource.has_valid_interop_locations(),
                    monolithic_resource.get_resource_definition());

                s_tag_resource_fixup_setup fixup_setup =
                {
                    monolithic_resource.get_control_data(),
                    monolithic_resource.get_cache_data(),
                    monolithic_resource.get_control_fixups()
                };
                tag_resource_tear_down_cache_data_references(&fixup_setup);
            }
            monolithic_resource.set_state(_tag_resource_control_state_ready_to_fixup);
            unpin_resource_pages(internal_index);
        }
        if (monolithic_resource.get_state() == _tag_resource_control_state_ready_to_fixup)
        {
            monolithic_resource.set_state(_tag_resource_control_state_reserved);
        }
    }
}

void c_tag_resource_cache_controller::resource_decommit(long internal_index)
{
    c_tag_resource_control_datum datum = get_resource_control_from_handle(internal_index);
    if (datum.get_state() != _tag_resource_control_state_none)
    {
        static long category_index = -1;
        s_event_properties properties = { _event_status, 0, category_index };
        c_event_wrapper event_wrapper(&properties);
        if (event_query(&properties))
        {
            long category = event_wrapper.process("tags:resources:cache:unloading: %s: state: %d", datum.describe_resource().get_string(), datum.get_state());
            if (properties.category_index == -1)
            {
                event_store_category(category, &category_index);
            }
        }
    }
    resource_unpin(internal_index);
    orphan_resource_data(internal_index);
}

void c_tag_resource_cache_controller::resource_unpin(long internal_index)
{
    c_tag_resource_control_datum datum = get_resource_control_from_handle(internal_index);
    if (datum.get_state() != _tag_resource_control_state_none)
    {
        static long category_index = -1;
        s_event_properties properties = { _event_status, 0, category_index };
        c_event_wrapper event_wrapper(&properties);
        if (event_query(&properties))
        {
            long category = event_wrapper.process("tags:resources:cache:unpinning: %s: state: %d", datum.describe_resource().get_string(), datum.get_state());
            if (properties.category_index == -1)
            {
                event_store_category(category, &category_index);
            }
        }
    }
    resource_prepare_for_unloading(internal_index);
    resource_tear_down_references(internal_index);
}

void c_tag_resource_cache_controller::try_to_unpin_unlocked_deferred_resource(long internal_index)
{
}

void c_tag_resource_cache_controller::begin_tracking_resource(long cache_resource_handle, bool unmodifiable)
{
    long resource_handle = datum_new_at_index(m_resource_control_data, cache_resource_handle);
    assert_tag_debug_untracked_jul_11_2011(1853, resource_handle==cache_resource_handle);
    c_tag_resource_control_datum monolithic_resource = get_resource_control_from_handle(resource_handle);
    monolithic_resource.set_state(_tag_resource_control_state_none);
    if (unmodifiable)
    {
        monolithic_resource.set_flag(_tag_resource_control_datum_unmodifiable_bit, unmodifiable);
    }
    if (!unmodifiable)
    {
        assert_tag_debug_untracked_jul_11_2011(1866, !monolithic_resource.is_streamed());
        monolithic_resource.set_flag(_tag_resource_control_datum_should_have_page_data_bit, monolithic_resource.should_have_page_data_slow());
        if (monolithic_resource.should_have_page_data())
        {
            monolithic_resource.set_page_handle(
                monolithic_resource.is_optional()
                    ? m_datum_handler->get_optional_location_handle(monolithic_resource.get_external_resource_handle())
                    : m_datum_handler->get_pageable_location_handle(monolithic_resource.get_external_resource_handle()));
        }
        if (monolithic_resource.is_optional())
        {
            m_optional_resources.set(monolithic_resource.get_absolute_internal_index(), true);
        }
        long external_handle = tag_resource_cache_handle_get_external_handle(cache_resource_handle);
        long required_res_handle = tag_resource_cache_make_internal_handle(external_handle, false);
        long optional_res_handle = tag_resource_cache_make_internal_handle(external_handle, true);
        vassert_tag_debug_untracked_jul_11_2011(
            1887,
            DATUM_INDEX_TO_ABSOLUTE_INDEX(required_res_handle) > DATUM_INDEX_TO_ABSOLUTE_INDEX(optional_res_handle),
            "we rely on optional resources coming before required resources; see the publish logic");
        c_tag_resource_fixup resource_fixup = m_datum_handler->get_root_address_fixup(external_handle);
        assert_tag_debug_untracked_jul_11_2011(1890, resource_fixup.get_type()==_tag_resource_fixup_control_offset || resource_fixup.get_type()==_tag_resource_fixup_value);
    }

    {
        static long category_index = -1;
        s_event_properties properties = { _event_status, 0, category_index };
        c_event_wrapper event_wrapper(&properties);
        if (event_query(&properties))
        {
            long category = event_wrapper.process("tags:resources:cache:control:tracking: %s", monolithic_resource.describe_resource().get_string());
            if (properties.category_index == -1)
            {
                event_store_category(category, &category_index);
            }
        }
    }
}

void c_tag_resource_cache_controller::unload_resource(long internal_index)
{
    c_tag_resource_control_datum datum = get_resource_control_from_handle(internal_index);
    vassert_tag_debug_untracked_jul_11_2011(1904, datum.test_flag(_tag_resource_control_datum_unmodifiable_bit), datum.describe_resource());
    datum.set_flag(_tag_resource_control_datum_active_bit, false);
    datum.set_flag(_tag_resource_control_datum_deferred_bit, false);
    resource_decommit(internal_index);
    release_page_reservation(internal_index);
}

bool c_tag_resource_cache_controller::tracking_any_optional_data(long external_handle)
{
    bool result = false;
    long const internal_index = tag_resource_cache_make_internal_handle(external_handle, true);
    if (datum_try_and_get(m_resource_control_data, internal_index) != NULL)
    {
        result = true;
    }
    return result;
}

void c_tag_resource_cache_controller::end_tracking_resource(long internal_index)
{
    c_tag_resource_control_datum datum = get_resource_control_from_handle(internal_index);
    datum.set_flag(_tag_resource_control_datum_active_bit, false);
    datum.set_flag(_tag_resource_control_datum_deferred_bit, false);
    resource_decommit(internal_index);
    release_page_reservation(internal_index);
    if (datum.is_optional())
    {
        m_optional_resources.set(datum.get_absolute_internal_index(), false);
    }
    datum_delete(m_resource_control_data, internal_index);
}

void * c_tag_resource_cache_controller::get_permanent_resource_root_address(long internal_index)
{
    c_tag_resource_control_datum datum = get_resource_control_from_handle(internal_index);
    void * root_address = m_datum_handler->get_permanent_resource_root_address(datum.get_external_resource_handle(), datum.is_optional());
    return root_address;
}

bool c_tag_resource_cache_controller::should_have_page_handle(long internal_index)
{
    c_tag_resource_control_datum datum = get_resource_control_from_handle(internal_index);
    return datum.should_have_page_data();
}

s_tag_resource_location_handle_struct * c_tag_resource_cache_controller::resource_get_internal_page_handle(long internal_index)
{
    c_tag_resource_control_datum datum = get_resource_control_from_handle(internal_index);
    return datum.get_page_handle();
}

void c_tag_resource_cache_controller::verify_resource_unlocked(long internal_index)
{
    c_tag_resource_control_datum datum = get_resource_control_from_handle(internal_index);
    if (datum.get_state() >= _tag_resource_control_state_valid)
    {
        if (datum.has_valid_interop_locations())
        {
            s_tag_resource_interop_fixup_setup interop_setup =
            {
                datum.get_control_data(),
                datum.get_cache_data(),
                datum.try_to_get_optional_data(),
                datum.get_interop_buffer(),
                datum.get_interop_locations()
            };
            tag_resource_verify_not_locked(&interop_setup);
        }
        else
        {
            tag_resource_verify_not_locked_for_tags_build(datum.get_root_address(), datum.get_resource_definition());
        }
    }
}

bool c_tag_resource_cache_controller::resource_is_desired_this_frame(long internal_index)
{
    c_tag_resource_control_datum datum = get_resource_control_from_handle(internal_index);
    return datum.deferred()
        ? (m_can_load_all_desired_resources || (m_optional_caching_enabled && m_demanded_deferred_resources.test(datum.get_absolute_internal_index())))
        : datum.always_required();
}

void c_tag_resource_cache_controller::prepare_resource_for_page_deletion(long internal_index, c_tag_resource_address_cache_control_interface * address_cache)
{
    release_resource_page_references(internal_index, address_cache);
    c_tag_resource_control_datum datum = get_resource_control_from_handle(internal_index);
    m_ready_resources.set(datum.get_absolute_internal_index(), false);
}

void c_tag_resource_cache_controller::prepare_resource_for_page_move(long internal_index, c_tag_resource_address_cache_control_interface * address_cache)
{
    release_resource_page_references(internal_index, address_cache);
}

void c_tag_resource_cache_controller::prepare_resource_for_page_read_success(long internal_index)
{
    c_tag_resource_control_datum datum = get_resource_control_from_handle(internal_index);
    m_ready_resources.set(datum.get_absolute_internal_index(), true);
}

void c_tag_resource_cache_controller::release_resource_page_references(long resource_handle, c_tag_resource_address_cache_control_interface * address_cache)
{
    c_tag_resource_control_datum monolithic_resource = get_resource_control_from_handle(resource_handle);
    if (monolithic_resource.deferred())
    {
        assert_tag_debug_untracked_jul_11_2011(
            2061,
            address_cache->resource_address_published(resource_handle)==m_last_published_deferred_resources.test(monolithic_resource.get_absolute_internal_index()));
        if (m_last_published_deferred_resources.test(monolithic_resource.get_absolute_internal_index()))
        {
            assert_tag_debug_untracked_jul_11_2011(2065, monolithic_resource.get_state()==_tag_resource_control_state_valid);
            m_last_published_deferred_resources.set(monolithic_resource.get_absolute_internal_index(), false);
        }
    }
    address_cache->staleify_resource_address(resource_handle);

    {
        static long category_index = -1;
        s_event_properties properties = { _event_verbose, 0, category_index };
        c_event_wrapper event_wrapper(&properties);
        if (event_query(&properties))
        {
            long category = event_wrapper.process(
                "tags:resources:cache:control:release_references: releasing [%c][%d]%s",
                all_pages_loaded(resource_handle) ? 'y' : 'n',
                monolithic_resource.get_state(),
                monolithic_resource.describe_resource().get_string());
            if (properties.category_index == -1)
            {
                event_store_category(category, &category_index);
            }
        }
    }
    verify_resource_unlocked(resource_handle);
    resource_unpin(resource_handle);
}

void c_tag_resource_cache_controller::acquire_page_reservation(long internal_index)
{
    c_tag_resource_control_datum datum = get_resource_control_from_handle(internal_index);
    if (datum.should_have_page_data())
    {
        e_tag_resource_page_reservation desired = datum.get_desired_page_reservation();
        e_tag_resource_page_reservation expected_reservation = datum.pending() ? _tag_resource_page_reservation_pending : (datum.deferred() ? _tag_resource_page_reservation_deferred : _tag_resource_page_reservation_required);
        vassert_tag_debug_untracked_jul_11_2011(
            2093,
            desired == expected_reservation,
            datum.describe_resource());
        if (!m_resource_page_table->page_reservation_is_at_least(datum.get_page_handle(), desired))
        {
            m_resource_page_table->set_page_reservation(datum.get_page_handle(), desired);
        }
        datum.set_flag(_tag_resource_control_datum_unknown6_bit, true);
    }
    m_potentially_active_resources.set(datum.get_absolute_internal_index(), !datum.pending());
    m_pending_resources.set(datum.get_absolute_internal_index(), datum.pending());
}

void c_tag_resource_cache_controller::release_page_reservation(long internal_index)
{
    c_tag_resource_control_datum datum = get_resource_control_from_handle(internal_index);
    vassert_tag_debug_untracked_jul_11_2011(2116, !datum.active(), datum.describe_resource());
    vassert_tag_debug_untracked_jul_11_2011(2117, datum.get_desired_page_reservation() == _tag_resource_page_reservation_none, datum.describe_resource());
    release_page_reservation_force(internal_index);
}

void c_tag_resource_cache_controller::release_page_reservation_force(long internal_index)
{
    c_tag_resource_control_datum datum = get_resource_control_from_handle(internal_index);
    if (datum.test_flag(_tag_resource_control_datum_unknown6_bit))
    {
        vassert_tag_debug_untracked_jul_11_2011(2131, datum.should_have_page_data(), datum.describe_resource());
        datum.set_flag(_tag_resource_control_datum_unknown6_bit, false);
        m_resource_page_table->set_page_reservation(datum.get_page_handle(), _tag_resource_page_reservation_none);
    }
    m_potentially_active_resources.set(datum.get_absolute_internal_index(), false);
    m_pending_resources.set(datum.get_absolute_internal_index(), false);
}

void c_tag_resource_cache_controller::adopt_resource_data(long internal_index)
{
    c_tag_resource_control_datum datum = get_resource_control_from_handle(internal_index);
    if (datum.get_state() == _tag_resource_control_state_none)
    {
        datum.set_state(_tag_resource_control_state_reserved);
    }
}

void c_tag_resource_cache_controller::orphan_resource_data(long internal_index)
{
    c_tag_resource_control_datum monolithic_resource = get_resource_control_from_handle(internal_index);
    assert_tag_debug_untracked_jul_11_2011(2160, monolithic_resource.get_state()<=_tag_resource_control_state_ready_to_fixup);
    monolithic_resource.set_state(_tag_resource_control_state_none);
}

c_basic_buffer<void> c_tag_resource_cache_controller::resource_get_pageable_data(long internal_index)
{
    c_tag_resource_control_datum monolithic_resource = get_resource_control_from_handle(internal_index);
    assert_tag_debug_untracked_jul_11_2011(2172, !monolithic_resource.is_optional());
    assert_tag_debug_untracked_jul_11_2011(
        2173,
        monolithic_resource.get_state()>=_tag_resource_control_state_ready_to_fixup || m_resource_page_table->verify_page_is_pinned(monolithic_resource.get_page_handle()));
    return monolithic_resource.should_have_page_data()
        ? m_resource_page_table->get_page_buffer_slow(monolithic_resource.get_page_handle())
        : c_basic_buffer<void>();
}

c_basic_buffer<void> c_tag_resource_cache_controller::optional_resource_get_pageable_data(long internal_index)
{
    long required_handle = tag_resource_cache_optional_handle_get_required_handle(internal_index);
    return resource_get_pageable_data(required_handle);
}

c_basic_buffer<void> c_tag_resource_cache_controller::optional_resource_get_optional_data(long internal_index)
{
    c_tag_resource_control_datum monolithic_resource = get_resource_control_from_handle(internal_index);
    assert_tag_debug_untracked_jul_11_2011(2192, monolithic_resource.is_optional());
    assert_tag_debug_untracked_jul_11_2011(2193, monolithic_resource.get_state()>=_tag_resource_control_state_ready_to_fixup);
    assert_tag_debug_untracked_jul_11_2011(2194, monolithic_resource.should_have_page_data());
    return m_resource_page_table->get_page_buffer_slow(monolithic_resource.get_page_handle());
}

long c_tag_resource_cache_controller::optional_resource_get_optional_data_snapshot(long internal_index)
{
    c_tag_resource_control_datum monolithic_resource = get_resource_control_from_handle(internal_index);
    assert_tag_debug_untracked_jul_11_2011(2204, monolithic_resource.is_optional());
    assert_tag_debug_untracked_jul_11_2011(2205, monolithic_resource.get_state()>=_tag_resource_control_state_ready_to_fixup);
    return monolithic_resource.should_have_page_data()
        ? m_resource_page_table->get_page_snapshot(monolithic_resource.get_page_handle())
        : NONE;
}

long c_tag_resource_cache_controller::optional_resource_get_pageable_data_snapshot(long internal_index)
{
    long required_handle = tag_resource_cache_optional_handle_get_required_handle(internal_index);
    return required_resource_get_pageable_data_snapshot(required_handle);
}

long c_tag_resource_cache_controller::required_resource_get_pageable_data_snapshot(long internal_index)
{
    c_tag_resource_control_datum monolithic_resource = get_resource_control_from_handle(internal_index);
    assert_tag_debug_untracked_jul_11_2011(2224, !monolithic_resource.is_optional());
    assert_tag_debug_untracked_jul_11_2011(2225, monolithic_resource.get_state()>=_tag_resource_control_state_ready_to_fixup);
    return monolithic_resource.should_have_page_data()
        ? m_resource_page_table->get_page_snapshot(monolithic_resource.get_page_handle())
        : NONE;
}

bool c_tag_resource_cache_controller::pageable_data_needs_byteswapping(long internal_index)
{
    long cache_resource_handle = tag_resource_cache_handle_is_optional(internal_index)
        ? tag_resource_cache_optional_handle_get_required_handle(internal_index)
        : internal_index;
    c_tag_resource_control_datum monolithic_resource = get_resource_control_from_handle(cache_resource_handle);
    halt_tag_debug_untracked_jul_11_2011(2242, "verify for multiple resources in single page");
    return m_resource_page_table->page_needs_byteswapping(monolithic_resource.get_page_handle());
}

void c_tag_resource_cache_controller::pageable_data_set_needs_byteswapping(long internal_index, bool needs_byteswapping)
{
    long cache_resource_handle = tag_resource_cache_handle_is_optional(internal_index)
        ? tag_resource_cache_optional_handle_get_required_handle(internal_index)
        : internal_index;
    c_tag_resource_control_datum monolithic_resource = get_resource_control_from_handle(cache_resource_handle);
    halt_tag_debug_untracked_jul_11_2011(2258, "verify for multiple resources in single page");
    monolithic_resource.set_flag(_tag_resource_control_datum_needs_byteswapping_bit, needs_byteswapping);
    m_resource_page_table->set_page_needs_byteswapping(monolithic_resource.get_page_handle(), needs_byteswapping);
}

c_tag_resource_control_datum c_tag_resource_cache_controller::get_resource_control_from_handle(long internal_index)
{
    s_tag_resource_control_datum * raw_datum = static_cast<s_tag_resource_control_datum *>(datum_get(m_resource_control_data, internal_index));
    return c_tag_resource_control_datum(m_optional_caching_enabled, internal_index, &m_datum_info, raw_datum, m_datum_handler);
}

void c_tag_resource_cache_control_datum_info::initialize_for_new_map(c_tag_resource_cache_controller * controller)
{
    m_controller = controller;
}

void c_tag_resource_cache_control_datum_info::dispose_from_old_map(void)
{
    m_controller = NULL;
}

c_basic_buffer<void> c_tag_resource_cache_control_datum_info::get_pageable_data(long internal_index, bool is_optional)
{
    return is_optional ? m_controller->optional_resource_get_pageable_data(internal_index) : m_controller->resource_get_pageable_data(internal_index);
}

c_basic_buffer<void> c_tag_resource_cache_control_datum_info::get_optional_data(long internal_index)
{
    return m_controller->optional_resource_get_optional_data(internal_index);
}

long c_tag_resource_cache_control_datum_info::required_resource_get_pageable_data_snapshot(long internal_index)
{
    return m_controller->required_resource_get_pageable_data_snapshot(internal_index);
}

long c_tag_resource_cache_control_datum_info::optional_resource_get_pageable_data_snapshot(long internal_index)
{
    return m_controller->optional_resource_get_pageable_data_snapshot(internal_index);
}

long c_tag_resource_cache_control_datum_info::optional_resource_get_optional_data_snapshot(long internal_index)
{
    return m_controller->optional_resource_get_optional_data_snapshot(internal_index);
}

void c_tag_resource_cache_control_datum_info::record_new_state(
    long internal_index,
    e_tag_resource_control_datum_state old_state,
    e_tag_resource_control_datum_state new_state)
{
    m_controller->record_new_resource_state(internal_index, old_state, new_state);
}

void c_tag_resource_cache_controller::prepare_for_tag_reload(c_tag_resource_address_cache_control_interface * address_cache)
{
    c_data_iterator<s_tag_resource_control_datum> iterator;
    iterator.begin(m_resource_control_data);
    while (iterator.next())
    {
        long internal_index = iterator.get_index();
        c_tag_resource_control_datum datum = get_resource_control_from_handle(internal_index);
        if (m_runtime_listener->resource_owner_is_reloading(datum.get_resource_owner()))
        {
            release_resource_page_references(internal_index, address_cache);
            resource_decommit(internal_index);
            datum.set_flag(_tag_resource_control_datum_active_bit, false);
            datum.set_flag(_tag_resource_control_datum_deferred_bit, false);
            release_page_reservation(internal_index);
        }
    }
}

void c_tag_resource_cache_controller::prepare_for_full_defragmentation(c_tag_resource_address_cache_control_interface * address_cache)
{
    return;
    c_data_iterator<s_tag_resource_control_datum> iterator;
    iterator.begin(m_resource_control_data);
    while (iterator.next())
    {
        long internal_index = iterator.get_index();
        release_resource_page_references(internal_index, address_cache);
    }
}

void c_tag_resource_cache_controller::prepare_for_memory_stealing(c_tag_resource_address_cache_control_interface * address_cache)
{
    c_data_iterator<s_tag_resource_control_datum> iterator;
    iterator.begin(m_resource_control_data);
    while (iterator.next())
    {
        long internal_index = iterator.get_index();
        c_tag_resource_control_datum datum = get_resource_control_from_handle(internal_index);
        release_resource_page_references(internal_index, address_cache);
        resource_decommit(internal_index);
        release_page_reservation_force(internal_index);
    }
}

c_tag_resource_control_datum::c_tag_resource_control_datum(
    bool optional_caching_enabled,
    long internal_index,
    c_tag_resource_cache_control_datum_info * info,
    s_tag_resource_control_datum * datum,
    c_tag_resource_cache_file_datum_handler * datum_handler)
{
    m_internal_index = internal_index;
    m_external_handle = tag_resource_cache_handle_get_external_handle(internal_index);
    m_optional = tag_resource_cache_handle_is_optional(internal_index);
    m_optional_caching_enabled = optional_caching_enabled;
    m_info = info;
    m_datum = datum;
    m_datum_handler = datum_handler;
    m_cached_resource_owner = m_datum_handler->get_resource_owner(get_external_resource_handle());
}

bool c_tag_resource_control_datum::test_flag(e_tag_resource_control_datum_bit bit) const
{
    return m_datum->test_flag(bit);
}

bool s_tag_resource_control_datum::test_flag(e_tag_resource_control_datum_bit bit) const
{
    return flags.test(bit);
}

void c_tag_resource_control_datum::set_flag(e_tag_resource_control_datum_bit bit, bool value)
{
    m_datum->set_flag(bit, value);
}

void s_tag_resource_control_datum::set_flag(e_tag_resource_control_datum_bit bit, bool value)
{
    flags.set(bit, value);
}

e_tag_resource_control_datum_state c_tag_resource_control_datum::get_state(void) const
{
    return m_datum->get_state();
}

e_tag_resource_control_datum_state s_tag_resource_control_datum::get_state(void) const
{
    return state;
}

void c_tag_resource_control_datum::set_state(e_tag_resource_control_datum_state new_state)
{
    e_tag_resource_control_datum_state old_state = m_datum->get_state();
    m_datum->set_state(new_state);
    m_info->record_new_state(m_internal_index, old_state, new_state);
}

void s_tag_resource_control_datum::set_state(e_tag_resource_control_datum_state new_state)
{
    c_enum<e_tag_resource_control_datum_state, unsigned char, 0, k_number_of_tag_resource_control_datum_states> new_enum(new_state);
    state = new_enum;
}

c_basic_buffer<void> c_tag_resource_control_datum::get_control_data(void)
{
    return m_datum_handler->get_control_data(m_external_handle, m_optional);
}

c_basic_buffer<void> c_tag_resource_control_datum::get_cache_data(void)
{
    c_basic_buffer<void> result = m_info->get_pageable_data(m_internal_index, m_optional);
    unsigned long offset = 0;
    return offset != 0 ? c_basic_buffer<void>(result, offset, result.size() - offset) : result;
}

c_basic_buffer<void> c_tag_resource_control_datum::get_optional_data(void)
{
    c_basic_buffer<void> optional_data = m_info->get_optional_data(m_internal_index);
    unsigned long offset = 0;
    return (m_optional && offset != 0) ? c_basic_buffer<void>(optional_data, offset, optional_data.size() - offset) : optional_data;
}

c_basic_buffer<void> c_tag_resource_control_datum::try_to_get_optional_data(void)
{
    c_basic_buffer<void> result = m_optional ? get_optional_data() : c_basic_buffer<void>();
    return result;
}

void * c_tag_resource_control_datum::get_root_address(void)
{
    c_tag_resource_fixup root_address_fixup = m_datum_handler->get_root_address_fixup(m_external_handle);
    assert_tag_debug_untracked_jul_11_2011(2528, root_address_fixup.get_type()==_tag_resource_fixup_control_offset || root_address_fixup.get_type()==_tag_resource_fixup_value);
    void * root_address = NULL;
    if (m_optional)
    {
        root_address = get_address_from_fixup(root_address_fixup, get_control_data(), NULL, NULL);
    }
    else
    {
        root_address = get_address_from_fixup(root_address_fixup, get_control_data(), NULL, NULL);
    }
    assert_tag_debug_untracked_jul_11_2011(2541, root_address);
    return root_address;
}

unsigned __int64 c_tag_resource_control_datum::get_state_snapshot_slowish(void) const
{
    assert_tag_debug_untracked_jul_11_2011(2549, usable());
    struct s_snapshot
    {
        unsigned __int64 pageable_snapshot : 17;
        unsigned __int64 optional_snapshot : 17;
        unsigned __int64 absolute_index : 15;
        unsigned __int64 identifier : 15;
    };
    union
    {
        s_snapshot fields;
        unsigned __int64 value;
    } result;
    result.fields.absolute_index = DATUM_INDEX_TO_ABSOLUTE_INDEX(m_external_handle);
    result.fields.identifier = m_external_handle >> 16;
    if (m_optional)
    {
        result.fields.optional_snapshot = m_info->optional_resource_get_optional_data_snapshot(m_internal_index);
        result.fields.pageable_snapshot = m_info->optional_resource_get_pageable_data_snapshot(m_internal_index);
    }
    else
    {
        result.fields.optional_snapshot = -1;
        result.fields.pageable_snapshot = m_info->required_resource_get_pageable_data_snapshot(m_internal_index);
    }
    return result.value;
}

bool c_tag_resource_control_datum::is_streamed(void) const
{
    return m_datum_handler->is_streamed(m_external_handle);
}

bool c_tag_resource_control_datum::is_optional(void) const
{
    return m_optional;
}

s_tag_resource_location_handle_struct * c_tag_resource_control_datum::get_page_handle(void) const
{
    vassert_tag_debug_untracked_jul_11_2011(2585, should_have_page_data(), describe_resource());
    return m_datum->page_handle;
}

void c_tag_resource_control_datum::set_page_handle(s_tag_resource_location_handle_struct * page_handle)
{
    m_datum->page_handle = page_handle;
}

s_tag_resource_definition const * c_tag_resource_control_datum::get_resource_definition(void) const
{
    return m_datum_handler->get_resource_definition(m_external_handle);
}

long c_tag_resource_control_datum::get_resource_owner(void) const
{
    return m_datum_handler->get_resource_owner(m_external_handle);
}

long c_tag_resource_control_datum::get_external_resource_handle(void) const
{
    return m_external_handle;
}

long c_tag_resource_control_datum::get_absolute_internal_index(void) const
{
    return DATUM_INDEX_TO_ABSOLUTE_INDEX(m_internal_index);
}

c_wrapped_array<s_tag_resource_fixup_location const> c_tag_resource_control_datum::get_control_fixups(void)
{
    return m_datum_handler->get_control_fixups(m_external_handle);
}

c_wrapped_array<s_tag_resource_interop_location const> c_tag_resource_control_datum::get_interop_locations(void)
{
    return m_datum_handler->get_interop_locations(m_external_handle);
}

bool c_tag_resource_control_datum::can_modify(void) const
{
    return !m_datum->test_flag(_tag_resource_control_datum_unmodifiable_bit);
}

bool c_tag_resource_control_datum::should_try_to_fixup(void) const
{
    return !can_modify() || get_resource_owner() != NONE;
}

bool c_tag_resource_control_datum::should_have_page_data(void) const
{
    return m_datum->test_flag(_tag_resource_control_datum_should_have_page_data_bit);
}

bool c_tag_resource_control_datum::should_have_page_data_slow(void) const
{
    bool result;
    if (m_optional)
    {
        result = m_datum_handler->any_optional_data(m_external_handle);
    }
    else
    {
        result = m_datum_handler->any_pageable_data(m_external_handle);
    }
    return result;
}

bool c_tag_resource_control_datum::usable(void) const
{
    return get_state() >= _tag_resource_control_state_valid;
}

bool c_tag_resource_control_datum::active(void) const
{
    return m_datum->test_flag(_tag_resource_control_datum_active_bit) || m_datum->test_flag(_tag_resource_control_datum_deferred_bit);
}

bool c_tag_resource_control_datum::deferred(void) const
{
    return m_optional ? active() : (!m_datum->test_flag(_tag_resource_control_datum_active_bit) && m_datum->test_flag(_tag_resource_control_datum_deferred_bit));
}

bool c_tag_resource_control_datum::pending(void) const
{
    return !m_optional && !m_datum->test_flag(_tag_resource_control_datum_active_bit) && m_datum->test_flag(_tag_resource_control_datum_pending_bit);
}

e_tag_resource_page_reservation c_tag_resource_control_datum::get_desired_page_reservation(void) const
{
    e_tag_resource_page_reservation result = _tag_resource_page_reservation_none;
    if (should_have_page_data())
    {
        if (pending())
        {
            result = _tag_resource_page_reservation_pending;
        }
        else if (deferred())
        {
            result = _tag_resource_page_reservation_deferred;
        }
        else if (active())
        {
            result = _tag_resource_page_reservation_required;
        }
    }
    return result;
}

bool c_tag_resource_control_datum::always_required(void) const
{
    return active() && !m_optional && !deferred() && !pending();
}

bool c_tag_resource_control_datum::has_valid_interop_locations(void)
{
    return m_datum_handler->has_valid_interop_locations(m_external_handle);
}

c_basic_buffer<void> c_tag_resource_control_datum::get_interop_buffer(void)
{
    return m_datum_handler->get_interop_buffer(m_external_handle, is_optional());
}

c_static_string<512> c_tag_resource_control_datum::describe_resource(void) const
{
    c_static_string<512> result;
    if (m_datum_handler->describe_resource(m_external_handle, result.get_buffer()))
    {
        result.null_terminate();
    }
    else
    {
        result.set("<UNKNOWN!>");
    }

    result.append(pending() ? " pending" : (is_optional() ? " optional" : " required"));
    result.append_print("[%04x]", get_absolute_internal_index());
    return result;
}
