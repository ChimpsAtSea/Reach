#ifndef __TAG_RESOURCE_CACHE_CONTROL_H__
#define __TAG_RESOURCE_CACHE_CONTROL_H__
#pragma once

/* ---------- headers */

#include "omaha\cseries\cseries_strings.h"
#include "omaha\memory\data_debug.h"
#include "omaha\memory\static_arrays.h"
#include "omaha\memory\wrapped_arrays.h"
#include "omaha\tag_files\tag_resource_cache_paging.h"

/* ---------- constants */

enum e_tag_resource_control_datum_bit
{
    _tag_resource_control_datum_valid_bit = 0,
    _tag_resource_control_datum_active_bit,
    _tag_resource_control_datum_deferred_bit,
    _tag_resource_control_datum_pending_bit,
    _tag_resource_control_datum_unmodifiable_bit,
    _tag_resource_control_datum_should_have_page_data_bit,
    _tag_resource_control_datum_unknown6_bit,
    _tag_resource_control_datum_needs_byteswapping_bit = 7,
    k_number_of_tag_resource_control_datum_bits = 8
};

enum e_tag_resource_control_datum_state
{
    _tag_resource_control_state_none = 0,
    _tag_resource_control_state_reserved,
    _tag_resource_control_state_ready_to_fixup,
    _tag_resource_control_state_fixupped,
    _tag_resource_control_state_valid,
    k_number_of_tag_resource_control_datum_states
};

/* ---------- definitions */

class c_allocation_interface;
class c_tag_resource_address_cache_control_interface;
class c_tag_resource_cache_controller;
class c_tag_resource_cache_file_datum_handler;
class c_tag_resource_control_datum_visitor;
class c_tag_resource_runtime_active_set;
class c_tag_resource_runtime_listener;
struct s_tag_resource_definition;
struct s_tag_resource_fixup_location;
struct s_tag_resource_interop_location;
struct s_tag_resource_location_handle_struct;

struct s_tag_resource_control_datum
{
    bool test_flag(e_tag_resource_control_datum_bit bit) const;
    void set_flag(e_tag_resource_control_datum_bit bit, bool value);
    e_tag_resource_control_datum_state get_state(void) const;
    void set_state(e_tag_resource_control_datum_state state);

    short identifier;
    c_flags_no_init<e_tag_resource_control_datum_bit, unsigned char, k_number_of_tag_resource_control_datum_bits> flags;
    c_enum_no_init<e_tag_resource_control_datum_state, unsigned char, 0, k_number_of_tag_resource_control_datum_states> state;
    s_tag_resource_location_handle_struct * page_handle;
};

class c_tag_resource_cache_control_datum_info
{
public:
    c_basic_buffer<void> get_pageable_data(long internal_index, bool is_optional);
    c_basic_buffer<void> get_optional_data(long internal_index);
    long required_resource_get_pageable_data_snapshot(long internal_index);
    long optional_resource_get_pageable_data_snapshot(long internal_index);
    long optional_resource_get_optional_data_snapshot(long internal_index);
    void record_new_state(long internal_index, e_tag_resource_control_datum_state old_state, e_tag_resource_control_datum_state new_state);

private:
    friend class c_tag_resource_cache_controller;
    void initialize_for_new_map(c_tag_resource_cache_controller * controller);
    void dispose_from_old_map(void);

    c_tag_resource_cache_controller * m_controller;
};

class c_tag_resource_control_datum
{
public:
    c_tag_resource_control_datum(
        bool optional,
        long internal_index,
        c_tag_resource_cache_control_datum_info * info,
        s_tag_resource_control_datum * datum,
        c_tag_resource_cache_file_datum_handler * datum_handler);

    bool test_flag(e_tag_resource_control_datum_bit bit) const;
    void set_flag(e_tag_resource_control_datum_bit bit, bool value);
    e_tag_resource_control_datum_state get_state(void) const;
    void set_state(e_tag_resource_control_datum_state state);

    c_basic_buffer<void> get_control_data(void);
    c_basic_buffer<void> get_cache_data(void);
    c_basic_buffer<void> get_optional_data(void);
    c_basic_buffer<void> try_to_get_optional_data(void);
    void * get_root_address(void);
    unsigned __int64 get_state_snapshot_slowish(void) const;
    bool is_streamed(void) const;
    bool is_optional(void) const;
    s_tag_resource_location_handle_struct * get_page_handle(void) const;
    void set_page_handle(s_tag_resource_location_handle_struct * page_handle);
    s_tag_resource_definition const * get_resource_definition(void) const;
    long get_resource_owner(void) const;
    long get_external_resource_handle(void) const;
    long get_absolute_internal_index(void) const;
    c_wrapped_array<s_tag_resource_fixup_location const> get_control_fixups(void);
    c_wrapped_array<s_tag_resource_interop_location const> get_interop_locations(void);
    bool can_modify(void) const;
    bool should_try_to_fixup(void) const;
    bool should_have_page_data(void) const;
    bool should_have_page_data_slow(void) const;
    bool usable(void) const;
    bool active(void) const;
    bool deferred(void) const;
    bool pending(void) const;
    e_tag_resource_page_reservation get_desired_page_reservation(void) const;
    bool always_required(void) const;
    bool has_valid_interop_locations(void);
    c_basic_buffer<void> get_interop_buffer(void);
    c_static_string<512> describe_resource(void) const;

private:
    long m_internal_index;
    long m_external_handle;
    long m_cached_resource_owner;
    bool m_optional;
    bool m_optional_caching_enabled;
    c_tag_resource_cache_control_datum_info * m_info;
    s_tag_resource_control_datum * m_datum;
    c_tag_resource_cache_file_datum_handler * m_datum_handler;
};

class c_tag_resource_cache_controller
{
public:
    c_tag_resource_cache_controller(void);

    void initialize(void);
    void allocate_storage(unsigned long external_resource_count, c_allocation_interface * allocator);
    void initialize_for_new_map(
        unsigned long external_resource_count,
        c_tag_resource_page_table_control_interface * page_table,
        c_tag_resource_runtime_listener * runtime_listener,
        c_tag_resource_cache_file_datum_handler * datum_handler,
        c_allocation_interface * allocator);
    void free_storage(void);
    void dispose_from_old_map(void);
    void prepare_for_disposal_from_old_map(c_tag_resource_address_cache_control_interface * address_cache);
    void set_can_load_all_desired_optional_resources(bool can_load_all);
    void enable_optional_caching(bool enable);
    void enable_demand_throttle_to_io(bool enable);
    bool can_predict_optional_resources(void) const;
    void stagnate_deferred_resources(c_tag_resource_address_cache_control_interface * address_cache);
    void demand_resource_list(
        c_wrapped_flags const & demanded_resources,
        unsigned long priority,
        c_tag_resource_address_cache_control_interface * address_cache,
        c_tag_resource_page_table_io_listener * io_listener,
        bool * out_all_resources_demanded,
        bool * out_waiting_for_io,
        bool * out_any_deferred_demands_pending,
        unsigned long * out_demanded_count,
        unsigned long * out_loaded_count,
        c_fixed_sized_dynamic_array<long> * out_failed_resources);
    void demand_cached_resource_list(
        c_wrapped_array<long> resource_handles,
        unsigned long priority,
        c_tag_resource_address_cache_control_interface * address_cache,
        c_tag_resource_page_table_io_listener * io_listener,
        bool * out_all_resources_demanded);
    void resource_control_datum_visit(c_tag_resource_control_datum_visitor * visitor);
    void refresh_deferred_resources(bool * out_any_state_change);
    bool incremental_updates_pending(void) const;
    void mark_necessary_resources(
        c_tag_resource_runtime_active_set const * active_set,
        c_tag_resource_address_cache_control_interface * address_cache,
        bool * out_any_state_change);
    void verify_reservation_state(void);
    void orphan_unnecessary_unlocked_resources(c_tag_resource_address_cache_control_interface * address_cache);
    void adopt_necessary_resources(void);
    void update_active_resources(bool * out_any_state_change, c_tag_resource_address_cache_control_interface * address_cache);
    void update_required_resources(c_tag_resource_address_cache_control_interface * address_cache);
    void verify_published_state(c_tag_resource_address_cache_control_interface * address_cache);
    bool resource_available(long internal_index);
    void begin_tracking_resource(long internal_index, bool reload);
    void unload_resource(long internal_index);
    bool tracking_any_optional_data(long internal_index);
    void end_tracking_resource(long internal_index);
    void * get_permanent_resource_root_address(long internal_index);
    bool should_have_page_handle(long internal_index);
    s_tag_resource_location_handle_struct * resource_get_internal_page_handle(long internal_index);
    void verify_resource_unlocked(long internal_index);
    bool resource_is_desired_this_frame(long internal_index);
    void prepare_resource_for_page_deletion(long internal_index, c_tag_resource_address_cache_control_interface * address_cache);
    void prepare_resource_for_page_move(long internal_index, c_tag_resource_address_cache_control_interface * address_cache);
    void prepare_resource_for_page_read_success(long internal_index);
    void prepare_for_tag_reload(c_tag_resource_address_cache_control_interface * address_cache);
    void prepare_for_full_defragmentation(c_tag_resource_address_cache_control_interface * address_cache);
    void prepare_for_memory_stealing(c_tag_resource_address_cache_control_interface * address_cache);

private:
    friend class c_tag_resource_cache_control_datum_info;

    bool load_resources_in_order(c_wrapped_flags resources, c_tag_resource_page_table_io_listener * io_listener);
    bool demand_resource(
        long resource_handle,
        unsigned long priority,
        c_tag_resource_address_cache_control_interface * address_cache,
        c_tag_resource_page_table_io_listener * io_listener,
        bool * out_waiting_for_io,
        bool * out_deferred_demand_pending,
        bool * out_loaded_immediately,
        unsigned long * out_demanded_count,
        unsigned long * out_loaded_count);
    bool all_pages_loaded(long internal_index);
    void pin_resource_pages(long internal_index);
    void unpin_resource_pages(long internal_index);
    void verify_resource_external_state(long internal_index, c_tag_resource_address_cache_control_interface * address_cache);
    void record_new_resource_state(long internal_index, e_tag_resource_control_datum_state old_state, e_tag_resource_control_datum_state new_state);
    void fixup_resource(
        bool rebuild,
        long internal_index,
        bool * out_any_state_change,
        c_tag_resource_address_cache_control_interface * address_cache);
    void fixup_available_and_necessary_resources(bool * out_any_state_change, c_tag_resource_address_cache_control_interface * address_cache);
    void resource_update_state_to_valid(long internal_index);
    void resource_prepare_for_unloading(long internal_index);
    bool resource_rebuild_references(long internal_index);
    void resource_tear_down_references(long internal_index);
    void resource_decommit(long internal_index);
    void resource_unpin(long internal_index);
    static void __cdecl try_to_unpin_unlocked_deferred_resource(long internal_index);
    void release_resource_page_references(long internal_index, c_tag_resource_address_cache_control_interface * address_cache);
    void acquire_page_reservation(long internal_index);
    void release_page_reservation(long internal_index);
    void release_page_reservation_force(long internal_index);
    void adopt_resource_data(long internal_index);
    void orphan_resource_data(long internal_index);
    c_basic_buffer<void> resource_get_pageable_data(long internal_index);
    c_basic_buffer<void> optional_resource_get_pageable_data(long internal_index);
    c_basic_buffer<void> optional_resource_get_optional_data(long internal_index);
    long optional_resource_get_optional_data_snapshot(long internal_index);
    long optional_resource_get_pageable_data_snapshot(long internal_index);
    long required_resource_get_pageable_data_snapshot(long internal_index);
    bool pageable_data_needs_byteswapping(long internal_index);
    void pageable_data_set_needs_byteswapping(long internal_index, bool needs_byteswapping);
    c_tag_resource_control_datum get_resource_control_from_handle(long internal_index);

    c_allocation_interface * m_allocator;
    void * m_allocation_base;
    c_smart_data_array<s_tag_resource_control_datum> m_resource_control_data;
    c_wrapped_flags m_optional_resources;
    c_wrapped_flags m_usable_resources;
    c_wrapped_flags m_potentially_active_resources;
    c_wrapped_flags m_ready_resources;
    c_wrapped_flags m_pending_resources;
    c_wrapped_flags m_last_published_deferred_resources;
    c_wrapped_flags m_demanded_deferred_resources;
    c_tag_resource_page_table_control_interface * m_resource_page_table;
    c_tag_resource_runtime_listener * m_runtime_listener;
    c_tag_resource_cache_file_datum_handler * m_datum_handler;
    c_tag_resource_cache_control_datum_info m_datum_info;
    unsigned long m_cache_frame;
    long m_frame_index;
    bool m_any_deferred_demands_pending;
    bool m_optional_caching_enabled;
    bool m_prediction_can_occur;
    bool m_can_load_all_desired_resources;
    bool m_demand_throttle_to_io;
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __TAG_RESOURCE_CACHE_CONTROL_H__
