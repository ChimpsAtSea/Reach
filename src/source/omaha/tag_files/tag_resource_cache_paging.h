#ifndef __TAG_RESOURCE_CACHE_PAGING_H__
#define __TAG_RESOURCE_CACHE_PAGING_H__
#pragma once

/* ---------- headers */

#include "baselib\synchronized_value_windows.h"
#include "foundation\baselib\datatypes\data_array.h"
#include "foundation\baselib\datatypes\static_array.h"
#include "foundation\threadlib\multithreading\datatypes\reference_count.h"
#include "omaha\cache\cache_file_bulk_reader.h"
#include "omaha\cseries\cseries_strings.h"
#include "omaha\cseries\cseries_wrapped.h"
#include "omaha\main\console.h"
#include "omaha\memory\data_debug.h"
#include "omaha\memory\static_arrays.h"
#include "omaha\memory\wrapped_arrays.h"
#include "omaha\memory\wrapped_data_array.h"
#include "omaha\profiler\profiler_stopwatch.h"
#include "omaha\tag_files\tag_resource_cache_interfaces.h"

/* ---------- constants */

enum e_tag_resource_page_reservation
{
    _tag_resource_page_reservation_none = 0,
    _tag_resource_page_reservation_deferred,
    _tag_resource_page_reservation_pending,
    _tag_resource_page_reservation_required,
    k_number_of_tag_resource_page_reservations
};

enum e_tag_resource_page_datum_bit
{
    _tag_resource_page_allocated_bit = 0,
    _tag_resource_page_disk_failure_bit,
    _tag_resource_page_checksum_failure_bit,
    _tag_resource_page_needs_byteswap_bit,
    _tag_resource_page_unknown4_bit,
    _tag_resource_page_prefetch_bit,
    _tag_resource_page_unknown6_bit,
    k_number_of_tag_resource_page_datum_bits
};

enum e_tag_resource_page_datum_state
{
    _tag_resource_page_state_unready = 0,
    _tag_resource_page_state_allocated,
    _tag_resource_page_state_read_in_progress,
    _tag_resource_page_state_valid,
    _tag_resource_page_state_pinned,
    k_number_of_tag_resource_page_datum_states
};

/* ---------- definitions */

class c_allocation_interface;
class c_data_iterator_base;
class c_formatted_output;
class c_io_result;
class c_tag_resource_cache_file_datum_handler;
class c_tag_resource_cache_file_location_handler;
class c_tag_resource_cache_file_page_persister;
class c_tag_resource_cache_file_page_restorer;
class c_tag_resource_cache_file_prefetch_set;
class c_tag_resource_cache_file_reader;
class c_tag_resource_cache_published_location_interface;
class c_tag_resource_page_range_allocator;
class c_tag_resource_page_table;
class c_tag_resource_page_table_io_listener;
struct s_cache_file_resource_checksum;
struct s_indirect_cache_file_read_request;
struct s_indirect_cache_file_sub_location;
struct s_lruv_cache;
struct s_tag_resource_location_handle_struct;

struct s_tag_resource_page_datum
{
    bool test_flag(e_tag_resource_page_datum_bit bit) const;
    void set_flag(e_tag_resource_page_datum_bit bit, bool value);
    e_tag_resource_page_datum_state get_state(void) const;
    void set_state(e_tag_resource_page_datum_state state);
    e_tag_resource_page_reservation get_reservation(void) const;
    void set_reservation(e_tag_resource_page_reservation reservation);

    short m_identifier;
    c_flags_no_init<e_tag_resource_page_datum_bit, unsigned char, 7, s_default_enum_string_resolver> m_flags;
    c_enum_no_init<e_tag_resource_page_datum_state, unsigned char, 0, 5, s_default_enum_string_resolver> m_state;
    c_reference_count<short> m_pin_count;
    c_enum_no_init<e_tag_resource_page_reservation, short, 0, 4, s_default_enum_string_resolver> m_reservation;
    c_reference_count<short> m_control_references;
    long m_lruv_page_handle;
    unsigned long m_priority;
    c_basic_buffer<void> allocated_data;
};

struct s_tag_resource_cache_file_async_read_datum
{
    unsigned short m_identifier;
    unsigned short m_padding;
    s_tag_resource_location_handle_struct * m_location_handle;
    c_synchronized_int32 m_finished;
    c_asynchronous_io_marker m_io_marker;
};

class c_tag_resource_page_table_control_interface
{
public:
    unsigned long align_page_size(unsigned long size);
    void set_page_reservation(s_tag_resource_location_handle_struct * page_handle, e_tag_resource_page_reservation reservation);
    bool page_reservation_is_at_least(s_tag_resource_location_handle_struct * page_handle, e_tag_resource_page_reservation reservation);
    bool page_reservation_is_at_most(s_tag_resource_location_handle_struct * page_handle, e_tag_resource_page_reservation reservation);
    void pin_page(s_tag_resource_location_handle_struct * page_handle);
    void unpin_page(s_tag_resource_location_handle_struct * page_handle);
    bool verify_page_is_pinned(s_tag_resource_location_handle_struct * page_handle);
    void demand_page(s_tag_resource_location_handle_struct * page_handle, unsigned long priority, c_tag_resource_page_table_io_listener * io_listener);
    void touch_page(s_tag_resource_location_handle_struct * page_handle);
    bool page_failed_to_load(s_tag_resource_location_handle_struct * page_handle);
    bool can_demand_more_pages(void);
    bool can_demand_more_pages_for_io(void);
    bool valid_page_not_loaded(s_tag_resource_location_handle_struct * page_handle);
    bool page_is_loading(s_tag_resource_location_handle_struct * page_handle);
    bool page_loaded(s_tag_resource_location_handle_struct * page_handle);
    c_basic_buffer<void> get_page_buffer_slow(s_tag_resource_location_handle_struct * page_handle);
    long get_page_snapshot(s_tag_resource_location_handle_struct * page_handle);
    unsigned long get_page_size(s_tag_resource_location_handle_struct * page_handle);
    bool page_needs_byteswapping(s_tag_resource_location_handle_struct * page_handle);
    void set_page_needs_byteswapping(s_tag_resource_location_handle_struct * page_handle, bool needs_byteswapping);
    c_wrapped_flags const & get_ready_pages(void);
    void advance_cache_frame(void);

private:
    friend class c_tag_resource_page_table;
    void initialize_for_new_map(c_tag_resource_page_table * page_table);
    void dispose_from_old_map(void);

    c_tag_resource_page_table * m_page_table;
};

class c_tag_resource_page_table
{
public:
    class c_tag_resource_page_table_lruv_handler
    {
    public:
        void on_delete_tag_resource_page(long block_index, bool force_delete);
        bool on_is_tag_resource_page_locked(long block_index);
        void on_move_tag_resource_page(long block_index, unsigned long source_page, unsigned long dest_page);
        bool on_clone_tag_resource_page(long source_block_index, long dest_block_index, unsigned long source_page, unsigned long dest_page);

    private:
        friend class c_tag_resource_page_table;
        void initialize_for_new_map(c_tag_resource_page_table * page_table);
        void dispose_from_old_map(void);

        c_tag_resource_page_table * m_page_table;
    };

    class c_tag_resource_lruv_cache
    {
    public:
        struct s_lruv_block_reverse_mapping
        {
            short m_identifier;
            short m_padding;
            c_tag_resource_page_table_lruv_handler * handler;
            long page_handle;
        };

        void initialize(void);
        void dispose(void);
        void allocate_storage(long page_count, unsigned long alignment_bits, c_allocation_interface * allocator);
        void initialize_for_new_map(long page_count, unsigned long alignment_bits, c_tag_resource_page_range_allocator * allocator, c_allocation_interface * allocation_interface);
        void free_storage(void);
        void dispose_from_old_map(void);
        unsigned long get_total_available_size(void) const;
        unsigned long align_allocation_size(unsigned long size);
        long restore_page(c_tag_resource_page_table_lruv_handler * handler, long page_handle, c_basic_buffer<void> page_buffer);
        long allocate_page(c_tag_resource_page_table_lruv_handler * handler, long page_handle, unsigned long size, bool optional);
        void compact(void);
        void compact_keep_optional_up(long target_size);
        void idle(void);
        bool defrag(c_tag_resource_cache_published_location_interface * published_location_interface);
        bool is_defrag_busy(void);
        void touch_page(long lruv_block_index);
        void update_status_lines(void);
        void mark_page_always_locked(long lruv_block_index, bool always_locked);
        void release_physical_allocation(void);
        void make_entire_range_writeable(void);
        void make_entire_range_read_only(void);
        void make_page_writeable(long lruv_block_index);
        void make_page_read_only(long lruv_block_index);
        unsigned long get_used_size(void);
        unsigned long get_potentially_available_extra_memory_size(void);
        void try_to_buyback_unused_pages(unsigned long target_size);
        void try_to_reclaim_pages(void);
        void shrink(unsigned long new_size);
        bool resize(unsigned long required_size, unsigned long optional_size, unsigned long alignment, bool allow_partial, bool * out_can_completely_load_optional);
        unsigned long get_page_index(long lruv_block_index) const;
        unsigned long get_block_size(long lruv_block_index) const;
        c_basic_buffer<void> get_page_buffer(unsigned long page_index, unsigned long size) const;
        c_basic_buffer<void> get_block_page_buffer(long lruv_block_index) const;
        s_lruv_cache * get_lruv_cache_for_lock(void);
        void deallocate(long lruv_block_index);
        bool grab_restore_buffer(c_basic_buffer<void> restore_buffer);
        c_basic_buffer<void> try_to_steal_memory(unsigned long size);
        void return_memory(c_basic_buffer<void> stolen_memory);
        bool reverse_map_block_index(long block_index, c_tag_resource_page_table_lruv_handler ** out_handler, long * out_page_handle) const;
        s_lruv_cache * get_lruv_cache_for_reporting(void);

    private:
        long allocate_block_at_index(long block_index, long page_index, long size);
        long restore_page_at_index(long page_handle, long page_index, long size);
        void connect_page_to_handler(long lruv_block_index, c_tag_resource_page_table_lruv_handler * handler, long page_handle);
        void disconnect_page_from_handler(long lruv_block_index);
        static void lruv_delete_block_thunk(void * context, long block_index, bool force_delete, bool from_resize);
        void lruv_delete_block(long block_index, bool force_delete, bool from_resize);
        static bool lruv_is_block_locked_thunk(void * context, long block_index);
        bool lruv_is_block_locked(long block_index);
        static void lruv_move_block_thunk(void * context, long block_index, unsigned long source_page, unsigned long dest_page);
        void lruv_move_block(long block_index, unsigned long source_page, unsigned long dest_page);
        static bool lruv_clone_block_thunk(void * context, long source_block_index, long dest_block_index, unsigned long source_page, unsigned long dest_page);
        bool lruv_clone_block(long source_block_index, long dest_block_index, unsigned long source_page, unsigned long dest_page);
        c_tag_resource_page_range_allocator * get_storage_allocator(void);

        unsigned long m_allocation_alignment;
        c_tag_resource_page_range_allocator * m_storage_allocator;
        s_lruv_cache * m_lruv_cache;
        long m_defrag_state;
        long m_defrag_source_block;
        long m_defrag_dest_block;
        unsigned long m_defrag_hole_page;
        c_wrapped_data_array<s_lruv_block_reverse_mapping> m_lruv_reverse_mapping;
        c_basic_buffer<void> m_lruv_data;
        bool m_memory_stolen;
        bool m_status_lines_initialized;
        c_status_line m_status_lines[2];
    };

    class c_tag_resource_page_datum
    {
    public:
        c_tag_resource_page_datum(
            s_tag_resource_location_handle_struct * page_handle,
            s_tag_resource_page_datum * resource_datum,
            c_tag_resource_cache_file_location_handler * location_handler,
            c_tag_resource_cache_published_location_interface * published_location_interface,
            c_tag_resource_lruv_cache const * lruv_cache);
        bool test_flag(e_tag_resource_page_datum_bit bit) const;
        void set_flag(e_tag_resource_page_datum_bit bit, bool value);
        e_tag_resource_page_datum_state get_state(void) const;
        void set_state(e_tag_resource_page_datum_state state);
        void set_priority(unsigned long priority);
        unsigned long get_priority(void);
        c_basic_buffer<void> const get_buffer(void) const;
        c_basic_buffer<void> const get_allocated_buffer(void) const;
        void set_page_buffer(c_basic_buffer<void> new_buffer);
        void update_page_buffer_on_move(c_basic_buffer<void> new_buffer);
        void update_page_buffer_on_clone(c_basic_buffer<void> new_buffer, long new_lruv_handle);
        void clear_page_buffer(void);
        void set_lruv_page_handle(long lruv_page_handle);
        void clear_lruv_page_handle(void);
        bool is_usable(void) const;
        bool is_pending(void) const;
        bool is_optional(void) const;
        bool get_sub_location(s_indirect_cache_file_sub_location * out_sub_location) const;
        unsigned long get_file_size(void) const;
        unsigned long get_used_memory_size(void) const;
        bool try_to_get_checksum(s_cache_file_resource_checksum * out_checksum) const;
        unsigned __int64 get_cache_location_identifier(void);
        bool is_always_locked(void) const;
        bool can_free_for_required_memory(void) const;
        bool is_necessary(void) const;
        bool is_potentially_active(void) const;
        bool should_actually_prefetch(void) const;
        bool address_is_pinned(void) const;
        bool address_is_locked(void) const;
        bool address_is_published(void) const;
        e_tag_resource_page_reservation get_reservation(void) const;
        void set_reservation(e_tag_resource_page_reservation reservation);
        void pin(void);
        void unpin(void);
        void add_control_reference(void);
        void remove_control_reference(void);
        bool any_control_references(void) const;
        s_tag_resource_location_handle_struct * get_location_handle(void) const;
        long get_page_handle_for_lruv_mapping(void) const;
        long get_lruv_block_index(void) const;
        long get_absolute_internal_index(void) const;
        bool validate_buffer(void);
        bool failed(void) const;
        void clear_failures(void);
        c_static_string<512> describe_page(void);

    private:
        c_basic_buffer<void> const get_lruv_page_buffer(void) const;

        s_tag_resource_location_handle_struct * m_page_handle;
        s_tag_resource_page_datum * m_resource_datum;
        c_tag_resource_cache_file_location_handler * m_location_handler;
        c_tag_resource_cache_published_location_interface * m_published_location_interface;
        c_tag_resource_lruv_cache const * m_lruv_cache;
    };

    class c_page_io_interface
    {
    public:
        c_page_io_interface(void) {}
        virtual bool request_data(s_tag_resource_location_handle_struct * page_handle, s_indirect_cache_file_read_request const * read_request) = 0;
    };

    void initialize(void);
    void dispose(void);
    void allocate_storage(unsigned long page_count, c_allocation_interface * allocator);
    void initialize_for_new_map(
        unsigned long page_count,
        c_tag_resource_cache_file_reader * reader,
        c_tag_resource_cache_file_datum_handler * datum_handler,
        c_tag_resource_cache_file_location_handler * location_handler,
        c_tag_resource_cache_published_location_interface * published_location_interface,
        c_allocation_interface * allocator,
        c_tag_resource_page_range_allocator * page_range_allocator);
    void free_storage(void);
    void dispose_from_old_map(void);
    void prepare_for_disposal_from_old_map(c_tag_resource_page_table_io_listener * io_listener);
    void begin_tracking_resource_page(s_tag_resource_location_handle_struct * internal_resource_handle);
    void end_tracking_resource_page(s_tag_resource_location_handle_struct * internal_resource_handle);
    void add_resource_page_control_reference(s_tag_resource_location_handle_struct * page_handle);
    void remove_resource_page_control_reference(s_tag_resource_location_handle_struct * page_handle);
    void report_memory_usage(c_formatted_output * output);
    void report_memory_brief(c_wrapped_array<char> output);
    unsigned long get_used_memory_size_from_handle(s_tag_resource_location_handle_struct * page_handle);
    void persist_pages(c_tag_resource_cache_file_page_persister * persister);
    void restore_pages(c_tag_resource_cache_file_page_restorer * restorer, c_tag_resource_page_table_io_listener * io_listener);
    bool load_required_pages(c_tag_resource_page_table_io_listener * io_listener, bool use_blocking_io, bool validate_checksums, c_io_result * io_result);
    bool resize(unsigned long required_size, unsigned long optional_storage_size, unsigned long alignment, bool allow_partial, bool * out_can_completely_load_optional_resources);
    void ensure_required_space(void);
    unsigned long get_total_available_size(void);
    c_tag_resource_page_table_control_interface * get_control_interface(void);
    void update_status_lines(void);
    void idle(void);
    bool run_defrag_loop(void);
    void verify_internal_state(void);
    void validate_all_pages(void);
    void demand_page(s_tag_resource_location_handle_struct * page_handle, unsigned long priority, c_tag_resource_page_table_io_listener * io_listener);
    void touch_page(s_tag_resource_location_handle_struct * page_handle);
    bool page_failed_to_load(s_tag_resource_location_handle_struct * page_handle);
    long get_resource_page_lruv_block_index(s_tag_resource_location_handle_struct * page_handle);
    void get_necessary_and_allocated_resource_space(unsigned long * out_required_size, unsigned long * out_optional_size, unsigned long * out_allocated_required_size, unsigned long * out_allocated_optional_size);
    void get_necessary_resource_space(unsigned long * out_required_size, unsigned long * out_optional_size, unsigned long * out_unknown3, unsigned long * out_unknown4);
    bool can_demand_more_pages(void);
    bool can_demand_more_pages_for_io(void);
    bool lock_prefetch_pages(bool lock);
    void reset_due_to_zone_state_changes(void);
    void try_to_load_more_pending_pages(c_tag_resource_page_table_io_listener * io_listener);
    unsigned long get_prefetch_paging_size(void);
    float prefetch_paging_progress(void);
    bool all_pending_pages_processed(void);
    void signal_stop_prefetching(void);
    void restart_prefetching(void);
    bool prefetching_is_idle(void);
    void update_async_requests(c_tag_resource_page_table_io_listener * io_listener);
    void mark_prefetch_pages(c_tag_resource_cache_file_prefetch_set * prefetch_set);
    bool async_requests_are_done(void);
    void flush_all_unnecessary_pages(void);
    unsigned long flush_optional_pages(unsigned long target_size, bool include_locked);
    void flush_unlocked_pages(void);
    void try_to_buyback_memory_from_optional_pages(unsigned long target_size);
    void try_to_buyback_memory_from_unused_pages(unsigned long target_size);
    void try_to_reclaim_memory(void);
    c_basic_buffer<void> try_to_steal_memory(unsigned long size);
    void return_memory(c_basic_buffer<void> stolen_memory);
    void defragment_pages(void);
    void defragment_pages_keep_optional_up(long target_size);
    void shrink_to_used_size(void);
    void release_physical_allocation(void);
    void cancel_async_and_block_until_async_done(c_tag_resource_page_table_io_listener * io_listener);
    unsigned long align_to_page_size(unsigned long size);
    bool can_get_page_data(s_tag_resource_location_handle_struct * page_handle);
    c_basic_buffer<void> get_page_data_slow(s_tag_resource_location_handle_struct * page_handle);
    long get_page_snapshot(s_tag_resource_location_handle_struct * page_handle);
    unsigned long get_page_size(s_tag_resource_location_handle_struct * page_handle);
    bool page_needs_byteswapping(s_tag_resource_location_handle_struct * page_handle);
    void set_page_always_needs_byteswapping(s_tag_resource_location_handle_struct * page_handle, bool needs_byteswapping);
    void set_page_currently_needs_byteswapping(s_tag_resource_location_handle_struct * page_handle, bool needs_byteswapping);
    c_wrapped_flags const & get_ready_pages(void) const;
    void advance_cache_frame(void);

private:
    friend class c_tag_resource_page_table_control_interface;
    friend class c_tag_resource_page_table_lruv_handler;
    friend class c_synchronous_resource_io;

    void restore_page(s_tag_resource_location_handle_struct * page_handle, c_basic_buffer<void> page_buffer, bool is_prefetch, c_tag_resource_page_table_io_listener * io_listener);
    bool load_required_pages_synchronous_io(c_tag_resource_page_table_io_listener * io_listener, bool validate_checksums, bool a3, c_io_result * io_result);
    bool load_required_pages_nonblocking_io(c_tag_resource_page_table_io_listener * io_listener, bool validate_checksums, bool a3, c_io_result * io_result);
    void request_page_internal(s_tag_resource_location_handle_struct * page_handle, c_page_io_interface * io_interface, c_tag_resource_page_table_io_listener * io_listener);
    bool request_page_async(s_tag_resource_location_handle_struct * page_handle, s_indirect_cache_file_read_request const * read_request);
    void advance_to_next_unread_allocated_pending_page(void);
    void set_page_state(s_tag_resource_location_handle_struct * page_handle, e_tag_resource_page_datum_state new_state);
    void mark_valid_page(s_tag_resource_location_handle_struct * page_handle, c_tag_resource_page_table_io_listener * io_listener);
    void mark_valid_page_internal(s_tag_resource_location_handle_struct * page_handle, bool validate, c_tag_resource_page_table_io_listener * io_listener);
    void block_until_async_requests_done(c_tag_resource_page_table_io_listener * io_listener);
    bool build_page_read_request(s_tag_resource_location_handle_struct * page_handle, s_indirect_cache_file_read_request * out_read_request);
    void move_page_data(s_tag_resource_location_handle_struct * page_handle, c_basic_buffer<void> old_buffer, c_basic_buffer<void> new_buffer);
    void clone_page_data(s_tag_resource_location_handle_struct * page_handle, c_basic_buffer<void> old_buffer, c_basic_buffer<void> new_buffer);
    c_tag_resource_page_datum get_resource_page_from_handle(s_tag_resource_location_handle_struct * page_handle) const;
    c_tag_resource_page_datum get_resource_page_from_page_iterator(c_data_iterator<void> const & iterator) const;
    bool reserve_page_data(s_tag_resource_location_handle_struct * page_handle, c_tag_resource_page_table_io_listener * io_listener);
    bool allocate_page_data(s_tag_resource_location_handle_struct * page_handle);
    void flush_page_data(s_tag_resource_location_handle_struct * page_handle);
    void flush_page_data_no_notification(s_tag_resource_location_handle_struct * page_handle);
    void set_page_reservation(s_tag_resource_location_handle_struct * page_handle, e_tag_resource_page_reservation reservation);
    bool page_reservation_is_at_least(s_tag_resource_location_handle_struct * page_handle, e_tag_resource_page_reservation reservation);
    bool page_reservation_is_at_most(s_tag_resource_location_handle_struct * page_handle, e_tag_resource_page_reservation reservation);
    void pin_page(s_tag_resource_location_handle_struct * page_handle);
    void unpin_page(s_tag_resource_location_handle_struct * page_handle);
    bool page_is_usable(s_tag_resource_location_handle_struct * page_handle);
    bool page_is_pinned(s_tag_resource_location_handle_struct * page_handle);
    bool page_is_valid_but_not_loaded(s_tag_resource_location_handle_struct * page_handle);
    bool page_is_loading(s_tag_resource_location_handle_struct * page_handle);
    void lruv_delete_tag_resource_page(s_tag_resource_location_handle_struct * page_handle, bool force_delete);
    bool lruv_is_tag_resource_page_locked(s_tag_resource_location_handle_struct * page_handle);
    void lruv_move_tag_resource_page(s_tag_resource_location_handle_struct * page_handle, unsigned long source_page, unsigned long dest_page);
    bool lruv_clone_tag_resource_page(s_tag_resource_location_handle_struct * page_handle, long dest_block_index, unsigned long source_page, unsigned long dest_page);
    static bool page_handle_is_valid_handle(s_tag_resource_location_handle_struct * page_handle);


    c_smart_data_array<s_tag_resource_page_datum> m_resource_page_data;
    c_tag_resource_lruv_cache m_lruv_cache;
    c_wrapped_data_array<s_tag_resource_cache_file_async_read_datum> m_pending_resource_requests;
    c_wrapped_flags m_ready_pages_flags;
    c_wrapped_flags m_pinned_pages_flags;
    c_tag_resource_cache_file_reader * m_reader;
    c_tag_resource_cache_file_location_handler * m_location_handler;
    c_tag_resource_cache_published_location_interface * m_published_resource_interface;
    c_allocation_interface * m_allocator;
    void * m_allocation_base;
    c_tag_resource_page_table_control_interface m_control_interface;
    c_tag_resource_page_table_lruv_handler m_lruv_handler;
    c_data_iterator<void> m_pending_page_iterator;
    bool m_can_prefetch_more_pages;
    unsigned char m_padding2BD[3];
    unsigned long m_total_prefetch_size;
    unsigned long m_requested_prefetch_size;
    unsigned long m_loaded_prefetch_size;
    c_stop_watch_template<c_default_stop_watch_traits> m_prefetch_stopwatch;
    bool m_stop_prefetching_signaled;
    bool m_lock_prefetch_pages;
    bool m_status_lines_initialized;
    unsigned char m_padding2EB;
    s_static_array<c_status_line, 7> m_status_lines;
};

template<bool (c_tag_resource_page_table::*t_method)(s_tag_resource_location_handle_struct *, s_indirect_cache_file_read_request const *)>
class c_tag_resource_page_table_io_wrapper :
    public c_tag_resource_page_table::c_page_io_interface
{
public:
    c_tag_resource_page_table_io_wrapper(c_tag_resource_page_table * page_table) :
        m_page_table(page_table)
    {
    }

    virtual bool request_data(s_tag_resource_location_handle_struct * page_handle, s_indirect_cache_file_read_request const * read_request)
    {
        return (m_page_table->*t_method)(page_handle, read_request);
    }

private:
    c_tag_resource_page_table * m_page_table;
};

class c_synchronous_resource_io :
    public c_tag_resource_page_table::c_page_io_interface,
    public c_indirect_cache_file_bulk_read_iterator
{
public:
    c_synchronous_resource_io(
        c_tag_resource_page_table * page_table,
        c_tag_resource_cache_file_reader * reader,
        c_tag_resource_cache_file_location_handler * location_handler);

    virtual bool request_data(s_tag_resource_location_handle_struct * page_handle, s_indirect_cache_file_read_request const * read_request);
    bool block_until_done(void);
    bool any_outstanding_requests(void);
    unsigned long get_request_count(void) const;
    s_tag_resource_location_handle_struct * get_page_handle(unsigned long request_index);
    enum e_indirect_cache_file_read_result get_request_result(unsigned long request_index) const;

private:
    virtual void reset(void);
    virtual bool next(s_indirect_cache_file_read_request * out_read_request, unsigned long * out_request_identifier);
    virtual void finished(unsigned long request_identifier, enum e_indirect_cache_file_read_result result);
    virtual void read_progress(unsigned long bytes_read, bool unknown);
    unsigned long get_actual_request_index(unsigned long request_index) const;

    c_static_sized_dynamic_array<unsigned __int64, 1500> m_resource_sort_keys;
    c_static_sized_dynamic_array<s_indirect_cache_file_read_request, 1500> m_resource_read_requests;
    c_static_sized_dynamic_array<s_tag_resource_location_handle_struct *, 1500> m_requested_page_handles;
    c_static_sized_dynamic_array<e_indirect_cache_file_read_result, 1500> m_request_results;
    unsigned long m_total_request_size;
    unsigned long m_finished_io_request_size;
    unsigned long m_next_request_index;
    unsigned long m_outstanding_overflow_count;
    c_tag_resource_page_table * m_page_table;
    c_tag_resource_cache_file_reader * m_reader;
    c_tag_resource_cache_file_location_handler * m_location_handler;
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __TAG_RESOURCE_CACHE_PAGING_H__
