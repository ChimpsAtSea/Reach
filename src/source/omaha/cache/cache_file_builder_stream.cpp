/* ---------- headers */

#include "omaha\cache\cache_file_builder_stream.h"

#include "core\corelib\cseries\cseries_asserts.h"
#include "core\corelib\cseries\cseries_events.h"
#include "core\corelib\cseries\cseries_macros.h"
#include "core\corelib\cseries\cseries_memory.h"
#include "core\corelib\cseries\cseries_string.h"
#include "foundation\baselib\datatypes\data_array.h"
#include "omaha\cache\cache_file_tag_builder_copy.h"
#include "omaha\cseries\cseries.h"
#include "omaha\memory\byte_swapping.h"
#include "omaha\memory\crc.h"
#include "omaha\memory\wrapped_arrays.h"
#include "omaha\physics\havok_mopp_code_definitions.h"
#include "omaha\tag_files\tag_field_locator.h"
#include "omaha\tag_files\tag_field_scan.h"
#include "omaha\tag_files\tag_group_definitions.h"
#include "omaha\tag_files\tag_group_series.h"
#include "omaha\tag_files\tag_groups.h"
#include "omaha\tag_files\tag_resource_cache_scratch_allocator.h"
#include "omaha\toolbox\tag_helpers.h"

#include <set>
#include <utility>

#pragma push_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\cache\\cache_file_builder_stream.cpp"

/* ---------- constants */

#define MAXIMUM_SIMULTANEOUS_TAG_INSTANCES 20000
typedef unsigned char byte;
typedef unsigned long dword;

/* ---------- definitions */

class c_cache_file_resource_library
{
public:
    virtual bool query_sharing(void const * definition, long alignment_bits, c_tag_memory_attributes const & attributes, void const * data, unsigned long size, void ** out_virtual_base_address) = 0;
    virtual long track_allocation(c_tag_memory_attributes const & attributes, void * data, unsigned long size) = 0;
    virtual void log_allocation(long handle, void * virtual_base_address) = 0;
    virtual void add_data_sharing(s_tag_data_definition const * definition, unsigned long size) = 0;
    virtual void add_block_sharing(s_tag_block_definition const * definition, unsigned long size) = 0;
    virtual bool query_struct_sharing(s_tag_struct_definition const * definition, void * address) = 0;
    virtual void add_struct_sharing(s_tag_struct_definition const * definition, void * address) = 0;
    virtual void update_struct_sharing(s_tag_struct_definition const * definition) = 0;
};

class c_cache_file_tracer
{
public:
    virtual void vslot0(void) = 0;
    virtual void * begin_block_data_trace(long tag_index, s_tag_data_definition const * definition) = 0;
    virtual void * trace_data_header(long tag_index, s_tag_data_definition const * definition) = 0;
    virtual long begin_block(c_wrapped_array<char const> name) = 0;
    virtual void step_element(long element_index) = 0;
    virtual void end_block(long handle) = 0;
    virtual void trace_allocation(long unknown, long memory_type, unsigned long size) = 0;
    virtual void vslot7(void * handle, long count, unsigned long size) = 0;
    virtual void vslot8(void * handle, long pad_size) = 0;
    virtual void vslot9(void * handle, long size) = 0;
};

class c_cache_file_tag_memory_query
{
public:
    virtual c_tag_memory_attributes query_memory_attributes(long tag_index, void const * field_address, c_tag_memory_attributes default_attributes) = 0;
};

class c_cache_file_determinism_log
{
public:
    virtual void append_line(char const * format, ...) = 0;
    virtual void vslot1(void) = 0;
    virtual void append(char const * format, ...) = 0;
};

class c_tag_field_custom_stream_interface
{
public:
    virtual void stream(
        long tag_index,
        void const * source,
        void * dest,
        c_cache_file_scratch_allocator * scratch_allocator,
        c_cache_file_resource_library * resource_library,
        c_cache_file_tracer * tracer) const = 0;
};

/* ---------- prototypes */

/* ---------- globals */

bool g_cache_file_builder_allow_sharing;
bool dump_cache_builder_determinism_log;
bool dump_cache_builder_determinism_log_full;

/* ---------- public code */

void c_cache_file_scratch_allocator::commit_tag_allocation(
    void ** out_virtual_base_address,
    unsigned long * out_offset,
    s_tag_struct_definition const * struct_definition,
    unsigned long count,
    void const * pointer)
{
    commit_allocation(out_virtual_base_address, out_offset, pointer);
}

c_tag_memory_attributes get_field_memory_attributes(
    c_cache_file_tag_memory_query * memory_query,
    long tag_index,
    void const * field_address,
    c_tag_memory_attributes default_memory_attributes)
{
    c_tag_memory_attributes memory_attributes;
    if (memory_query != NULL)
    {
        memory_attributes = memory_query->query_memory_attributes(tag_index, field_address, default_memory_attributes);
        if (memory_attributes == default_memory_attributes)
        {
        }
        else
        {
            unsigned long override_flags = memory_attributes.get_usage_flags();
            unsigned long default_flags = default_memory_attributes.get_usage_flags();
            assert_tag_debug_untracked_jul_11_2011(68, memory_attributes.get_memory_type()==default_memory_attributes.get_memory_type());
            vassert_tag_debug_untracked_jul_11_2011(71, ((override_flags & FLAG(_tag_memory_unknown3_bit)) != 0)==((default_flags & FLAG(_tag_memory_unknown3_bit)) != 0), "overridden memory attributes must keep the same write-combined-ness");
            vassert_tag_debug_untracked_jul_11_2011(75, ((override_flags & FLAG(_tag_memory_unknown4_bit)) != 0)==((default_flags & FLAG(_tag_memory_unknown4_bit)) != 0), "overridden memory attributes must keep the same streaming-ness");
            vassert_tag_debug_untracked_jul_11_2011(79, (override_flags & FLAG(_tag_memory_writeable_bit)) || !(default_flags & FLAG(_tag_memory_writeable_bit)), "overridden memory attributes cannot go from writeable to read-only!");
            vassert_tag_debug_untracked_jul_11_2011(83, (override_flags & FLAG(_tag_memory_unknown5_bit)) || !(default_flags & FLAG(_tag_memory_unknown5_bit)), "overridden memory attributes cannot go from non-aliased to not-non-aliased!");
        }
    }
    else
    {
        memory_attributes = default_memory_attributes;
    }
    return memory_attributes;
}

void cache_file_builder_track_aggregate_sharing(
    void * aggregate_address,
    s_tag_struct_definition const * aggregate_definition,
    c_cache_file_resource_library * cache_file_resources)
{
    assert_tag_debug_untracked_jul_11_2011(100, cache_file_resources);
    assert_tag_debug_untracked_jul_11_2011(101, aggregate_address);
    assert_tag_debug_untracked_jul_11_2011(102, aggregate_definition);

    c_tag_field_scanner scanner(aggregate_definition, NULL);
    scanner.add_scan_type(_field_struct);
    scanner.set_scan_flags(1);
    while (scanner.next())
    {
        void * struct_addr = offset_pointer(aggregate_address, scanner.cache_file_address_offset());
        s_tag_struct_definition * struct_definition = get_field_definition<_field_struct>(scanner.field());
        if (cache_file_resources->query_struct_sharing(struct_definition, struct_addr))
        {
            cache_file_resources->update_struct_sharing(struct_definition);
        }
        else
        {
            cache_file_resources->add_struct_sharing(struct_definition, struct_addr);
        }
        cache_file_builder_track_aggregate_sharing(struct_addr, struct_definition, cache_file_resources);
    }
}

void cache_file_builder_stream_tag_block_default(
    long tag_index,
    s_tag_block * block,
    s_cache_file_builder_stream_context const * context,
    void ** out_virtual_base_address)
{
    c_tag_memory_attributes block_memory_attributes = get_field_memory_attributes(
        context->memory_query,
        tag_index,
        block,
        block->definition->get_memory_attributes());
    unsigned long flags = context->flags;
    c_cache_file_scratch_allocator * cache_file_allocator = context->scratch_allocator;
    c_cache_file_resource_library * cache_file_resources = context->resource_library;
    c_cache_file_tracer * cache_file_trace = context->tracer;
    s_tag_block_definition const * source_block_def = block->definition;
    bool trace_active = cache_file_trace != NULL && (flags & FLAG(0)) != 0;
    bool stream_contents = !TEST_BIT(flags, 1);
    bool skip_data = (flags & FLAG(3)) != 0;

    assert_tag_debug_untracked_jul_11_2011(148, block && block->definition);
    assert_tag_debug_untracked_jul_11_2011(149, cache_file_allocator);
    assert_tag_debug_untracked_jul_11_2011(150, out_virtual_base_address);

    long block_pad_size = 0;
    bool dedup_block;
    long useless_pad_bytes = 0;
    long pad_strings = 0;
    long fixup_pad_size = 0;
    void * block_storage;
    void * cached_vba;

    {
    tag_field_scan_state pad_scan_state;
    tag_field_scan_state_new(&pad_scan_state, block->definition, NULL);
    tag_field_scan_state_add_field_type(&pad_scan_state, _field_pad);
    tag_field_scan_state_add_field_type(&pad_scan_state, _field_useless_pad);
    tag_field_scan_state_add_field_type(&pad_scan_state, _field_string);
    tag_field_scan_state_add_field_type(&pad_scan_state, _field_long_string);
    tag_field_scan_state_add_field_type(&pad_scan_state, _field_block);
    tag_field_scan_state_add_field_type(&pad_scan_state, _field_array);
    tag_field_scan_state_add_field_type(&pad_scan_state, _field_resource);
    while (tag_field_scan(&pad_scan_state))
    {
        switch (pad_scan_state.field->type)
        {
        case _field_pad:
        case _field_useless_pad:
            if (trace_active)
            {
                block_pad_size += tag_field_size(pad_scan_state.field);
                if (pad_scan_state.field->type == _field_useless_pad)
                {
                    useless_pad_bytes += tag_field_size(pad_scan_state.field);
                }
            }
            break;
        case _field_string:
            pad_strings += tag_field_size(pad_scan_state.field) - 4;
            break;
        case _field_long_string:
            pad_strings += 256;
            break;
        case _field_block:
            fixup_pad_size += 4;
            break;
        case _field_data:
            fixup_pad_size += 12;
            break;
        case _field_tag_reference:
            fixup_pad_size += 8;
            break;
        case _field_resource:
            fixup_pad_size += 4;
            break;
        case _field_interop:
            fixup_pad_size += 4;
            break;
        }
    }
    }

    block_pad_size *= block->count;
    useless_pad_bytes *= block->count;
    pad_strings *= block->count;

    long allocation_alignment = NONE;
    if (block->definition->get_alignment_bits() != 0)
    {
        allocation_alignment = block->definition->get_alignment_bits();
    }
    long sizeof_element = block->definition->get_cache_file_element_size();
    long block_cache_file_size = block->count * sizeof_element;

    block_storage = cache_file_allocator->allocate_scratch(
        block_cache_file_size,
        allocation_alignment,
        block_memory_attributes,
        &cached_vba);

    assert_tag_debug_untracked_jul_11_2011(247, block_pad_size<=block_cache_file_size);

    dedup_block = g_cache_file_builder_allow_sharing && cache_file_resources != NULL;
    bool query_sharing = dedup_block && cache_file_allocator->allow_allocation_aliasing(block_storage);

    for (long element_index = 0; element_index < block->count; element_index++)
    {
        if (cache_file_trace != NULL)
        {
            cache_file_trace->step_element(element_index);
        }
        long block_cache_element_size = block->definition->get_cache_file_element_size();
        void * dest_element_ptr = (byte *)block_storage + element_index * block_cache_element_size;
        void const * source_element_ptr = tag_block_get_element(block, element_index);
        long copy_size = 0;

        {
        tag_field_scan_state source_scan_state;
        tag_field_scan_state_new(&source_scan_state, block->definition, source_element_ptr);
        tag_field_scan_state_add_all_field_types(&source_scan_state);
        while (tag_field_scan(&source_scan_state))
        {
            void const * source_field = source_scan_state.address;
            void * dest_field = offset_pointer(dest_element_ptr, source_scan_state.cache_file_base_address_offset);
            {
            c_cache_file_tag_object_writer writer(cache_file_allocator, dest_field, skip_data, &copy_size);

            assert_tag_debug_untracked_jul_11_2011(280, source_scan_state.cache_file_base_address_offset<=block_cache_file_size);
            assert_tag_debug_untracked_jul_11_2011(281, source_scan_state.cache_file_base_address_offset==copy_size);
            assert_tag_debug_untracked_jul_11_2011(282, source_scan_state.cache_file_base_address_offset + tag_field_cache_size(source_scan_state.field)<=block_cache_file_size);

            switch (source_scan_state.field->type)
            {
            case _field_interop:
                {
                    s_tag_interop const * source_interop = (s_tag_interop const *)source_field;
                    s_tag_interop dest_interop = {};
                    cache_file_builder_stream_tag_interop(tag_index, source_interop, &dest_interop, context);
                    writer.write_tag_interop(&dest_interop);
                }
                break;
            case _field_resource:
                {
                    s_tag_resource const * source_resource = (s_tag_resource const *)source_field;
                    writer.write_tag_resource(source_resource);
                }
                break;
            case _field_data:
                {
                    s_tag_data const * source_data = (s_tag_data const *)source_field;
                    s_tag_data dest_data = {};
                    if (source_data->definition != NULL)
                    {
                        if (!TEST_BIT(source_data->definition->flags, 3))
                        {
                        if (stream_contents && source_data->size > 0 && source_data->address != NULL)
                        {
                            c_tag_memory_attributes data_memory_attributes = get_field_memory_attributes(
                                context->memory_query,
                                tag_index,
                                source_data,
                                source_data->definition->get_memory_attributes());
                            bool shared_data = false;
                            void * data_address;
                            unsigned long allocation_offset;
                            void * data_buffer = cache_file_allocator->allocate_scratch(
                                source_data->size,
                                source_data->definition->alignment_bits,
                                data_memory_attributes,
                                &data_address);
                            memcpy(data_buffer, source_data->address, source_data->size);
                            if (source_data->definition->byte_swap_proc == mopp_code_data_byte_swap_data)
                            {
                                assert_tag_debug_untracked_jul_11_2011(342, data_memory_attributes.get_usage_flags() & FLAG(_tag_memory_writeable_bit));
                                mopp_code_data_teardown_hack(data_buffer, source_data->size);
                            }
                            if (cache_file_allocator->byte_swap_destination() && source_data->definition->byte_swap_proc != NULL)
                            {
                                void const * owner_element = (source_scan_state.state_index == 0) ? source_element_ptr : NULL;
                                source_data->definition->byte_swap_proc((void *)owner_element, data_buffer, source_data->size, false);
                            }
                            if (context->determinism_log != NULL && dump_cache_builder_determinism_log)
                            {
                                context->determinism_log->append_line("%s %d:", source_data->definition->name, source_data->size);
                                if (dump_cache_builder_determinism_log_full)
                                {
                                    unsigned long chunk = 1024;
                                    for (unsigned long byte_index = 0; byte_index < (unsigned long)source_data->size; byte_index++)
                                    {
                                        if ((byte_index % 1024) == 0)
                                        {
                                            context->determinism_log->append("  %d: ", byte_index);
                                        }
                                        context->determinism_log->append("%02x", ((byte *)data_buffer)[byte_index]);
                                        if (((byte_index + 1) % 1024) == 0 || (byte_index + 1) == (unsigned long)source_data->size)
                                        {
                                            context->determinism_log->append_line("");
                                        }
                                    }
                                }
                                else
                                {
                                    unsigned long stride = 32;
                                    unsigned long step = 32;
                                    unsigned long total_chunks = ((unsigned long)source_data->size + 32 - 1) / 32u;
                                    for (unsigned long chunk_index = 0; chunk_index < total_chunks; chunk_index++)
                                    {
                                        unsigned long crc = crc_checksum_buffer(
                                            crc_new(),
                                            offset_pointer(data_buffer, chunk_index * 32),
                                            (((unsigned long)source_data->size - (chunk_index * 32)) > 32) ? 32 : ((unsigned long)source_data->size - (chunk_index * 32)));
                                        if ((chunk_index % 32) == 0)
                                        {
                                            context->determinism_log->append(" ");
                                        }
                                        context->determinism_log->append(" %d: %08x", chunk_index * 32, crc);
                                        if (((chunk_index + 1) % 32) == 0 || (chunk_index + 1) == total_chunks)
                                        {
                                            context->determinism_log->append_line("");
                                        }
                                    }
                                }
                            }
                            if (dedup_block && cache_file_allocator->allow_allocation_aliasing(data_buffer))
                            {
                                shared_data = cache_file_resources->query_sharing(
                                    source_data->definition,
                                    source_data->definition->alignment_bits,
                                    data_memory_attributes,
                                    data_buffer,
                                    source_data->size,
                                    &data_address);
                            }
                            if (shared_data)
                            {
                                cache_file_allocator->discard_duplicate_scratch(&data_address, data_buffer, data_address);
                            }
                            else
                            {
                                bool allow_tracking = dedup_block && cache_file_allocator->allow_allocation_aliasing(data_buffer);
                                long tracked_handle;
                                if (allow_tracking)
                                {
                                    tracked_handle = cache_file_resources->track_allocation(data_memory_attributes, data_buffer, source_data->size);
                                }
                                cache_file_allocator->commit_allocation(&data_address, &allocation_offset, data_buffer);
                                if (allow_tracking)
                                {
                                    cache_file_resources->log_allocation(tracked_handle, data_address);
                                }
                            }
                            if (context->determinism_log != NULL && dump_cache_builder_determinism_log)
                            {
                                context->determinism_log->append_line("  %s%s", cache_file_allocator->report_allocation_checksum().get_string(), shared_data ? " shared" : "");
                            }
                            dest_data.address = data_address;
                            dest_data.size = source_data->size;
                            if (shared_data)
                            {
                                assert_tag_debug_untracked_jul_11_2011(449, cache_file_resources);
                                cache_file_resources->add_data_sharing(source_data->definition, source_data->size);
                            }
                            else if (trace_active)
                            {
                                assert_tag_debug_untracked_jul_11_2011(456, cache_file_trace);
                                void * data_trace_handle = cache_file_trace->trace_data_header(tag_index, source_data->definition);
                                cache_file_trace->trace_allocation(tag_index, 0, allocation_offset);
                                cache_file_trace->vslot9(data_trace_handle, allocation_offset);
                            }
                        }
                        else
                        {
                            dest_data.size = source_data->size;
                            dest_data.address = NULL;
                        }
                        }
                        else
                        {
                            dest_data.size = 0;
                            dest_data.address = NULL;
                        }
                    }
                    writer.write_tag_data(&dest_data);
                }
                break;
            case _field_block:
                {
                    s_tag_block * source_block = (s_tag_block *)source_field;
                    s_tag_block dest_block = {};
                    if (stream_contents && source_block->count > 0 && !source_block->definition->does_not_exist_in_cache_build())
                    {
                        long trace_handle = (cache_file_trace != NULL)
                            ? cache_file_trace->begin_block(get_bounded_tag_field_name(source_scan_state.field->name))
                            : NONE;
                        cache_file_builder_stream_tag_block(tag_index, source_block, context, &dest_block.address);
                        dest_block.count = source_block->count;
                        if (cache_file_trace != NULL)
                        {
                            cache_file_trace->end_block(trace_handle);
                        }
                    }
                    else
                    {
                        dest_block.address = NULL;
                        dest_block.count = 0;
                    }
                    writer.write_tag_block(&dest_block);
                }
                break;
            case _field_tag_reference:
                {
                    s_tag_reference const * source_reference = (s_tag_reference const *)source_field;
                    assert_tag_debug_untracked_jul_11_2011(532, source_reference->index==NONE || ( DATUM_INDEX_TO_ABSOLUTE_INDEX(source_reference->index)>=0 && DATUM_INDEX_TO_ABSOLUTE_INDEX(source_reference->index)<MAXIMUM_SIMULTANEOUS_TAG_INSTANCES));
                    writer.write_tag_reference(source_reference);
                }
                break;
            default:
                {
                    long cached_file_size = sizeof_element - source_scan_state.cache_file_base_address_offset;
                    long actual_field_size = tag_field_size(source_scan_state.field);
                    long field_copy_size = (cached_file_size > actual_field_size) ? actual_field_size : cached_file_size;
                    if (source_scan_state.field->type == _field_pad && (unsigned long)source_scan_state.field->custom_data == 'algn')
                    {
                        assert_tag_debug_untracked_jul_11_2011(550, cached_file_size<=actual_field_size);
                    }
                    else
                    {
                        assert_tag_debug_untracked_jul_11_2011(554, field_copy_size==actual_field_size);
                    }
                    if ((unsigned long)source_scan_state.field->custom_data == 'ick!')
                    {
                        assert_tag_debug_untracked_jul_11_2011(559, source_scan_state.field->type!=_field_pad);
                        assert_tag_debug_untracked_jul_11_2011(560, source_scan_state.field->type!=_field_skip);
                        assert_tag_debug_untracked_jul_11_2011(561, tag_field_size(source_scan_state.field)==sizeof(void *));
                        assert_tag_debug_untracked_jul_11_2011(562, source_scan_state.field->definition);
                        void * source = *(void * const *)source_field;
                        void * destination = dest_field;
                        c_tag_field_custom_stream_interface const * custom_streamer = (c_tag_field_custom_stream_interface const *)source_scan_state.field->definition;
                        custom_streamer->stream(tag_index, source, destination, cache_file_allocator, cache_file_resources, cache_file_trace);
                    }
                    else if ((unsigned long)source_scan_state.field->custom_data == 'nuke')
                    {
                        memset(dest_field, 0, field_copy_size);
                    }
                    else
                    {
                        if (cache_file_allocator->byte_swap_destination())
                        {
                            if (source_scan_state.field->type == _field_pad || source_scan_state.field->type == _field_skip)
                            {
                            typedef std::pair<std::pair<s_tag_field const *, unsigned long>, s_tag_block_definition const *> t_stupid_field_key;
                            t_stupid_field_key key(std::make_pair(source_scan_state.field, source_scan_state.cache_file_base_address_offset), source_block_def);
                            {
                            static std::set<t_stupid_field_key> m_stupid_fields;
                            long field_size = tag_field_size(source_scan_state.field);
                            if (!memory_is_zeroed(source_scan_state.address, field_size))
                            {
                                if (m_stupid_fields.insert(key).second)
                                {
                                c_tag_field_scanner scanner(&source_scan_state);
                                char path[256];
                                if (!tag_field_scanner_extract_field_path(&scanner, path, ':'))
                                {
                                    path[0] = '\0';
                                    append_tag_field_name(path, source_scan_state.field->name, sizeof(path));
                                }
                                if (field_size > 1)
                                {
                                    static volatile long x_event_category_index = NONE;
                                    s_event_properties props = { _event_critical, 0, x_event_category_index };
                                    c_event_wrapper wrapper(&props);
                                    if (event_query(&props))
                                    {
                                        long category = wrapper.process(
                                            "tags:cache:byte_swapping_error: padding field '%s' in '%s' in '%s' has non-zero value, will probably not be correct on target platform!",
                                            path,
                                            block->definition->get_block_name(),
                                            tag_dump_name(tag_index).get_string());
                                        if (props.category_index == -1)
                                        {
                                            event_store_category(category, &x_event_category_index);
                                        }
                                    }
                                }
                                else
                                {
                                    static volatile long x_event_category_index = NONE;
                                    s_event_properties props = { _event_warning, 0, x_event_category_index };
                                    c_event_wrapper wrapper(&props);
                                    if (event_query(&props))
                                    {
                                        long category = wrapper.process(
                                            "tags:cache:byte_swapping_error: padding field '%s' in '%s' in '%s' has non-zero value",
                                            path,
                                            block->definition->get_block_name(),
                                            tag_dump_name(tag_index).get_string());
                                        if (props.category_index == -1)
                                        {
                                            event_store_category(category, &x_event_category_index);
                                        }
                                    }
                                }
                                }
                            }
                            }
                            }
                        }
                        memcpy(dest_field, source_field, field_copy_size);
                    }
                    copy_size += field_copy_size;
                }
                break;
            }
            assert_tag_debug_untracked_jul_11_2011(632, source_scan_state.cache_file_base_address_offset + tag_field_cache_size(source_scan_state.field)==copy_size);
            }
        }
        }
        assert_tag_debug_untracked_jul_11_2011(635, copy_size==block_cache_element_size);
        if (false)
        {
            cache_file_builder_track_aggregate_sharing(dest_element_ptr, source_block_def->struct_definition, cache_file_resources);
        }
    }

    cache_file_allocator->prepare_allocation_for_commitment(block_storage);

    for (long element_index = 0; element_index < block->count; element_index++)
    {
        long block_cache_element_size = block->definition->get_cache_file_element_size();
        void * target_element = (byte *)block_storage + element_index * block_cache_element_size;
        void * track_source_element = tag_block_get_element(block, element_index);
        tag_field_scan_state track_scan_state;
        tag_field_scan_state_new(&track_scan_state, block->definition, track_source_element);
        tag_field_scan_state_add_field_type(&track_scan_state, _field_interop);
        tag_field_scan_state_add_field_type(&track_scan_state, _field_data);
        tag_field_scan_state_add_field_type(&track_scan_state, _field_block);
        while (tag_field_scan(&track_scan_state))
        {
            void * dest_field = offset_pointer(target_element, track_scan_state.cache_file_base_address_offset);
            {
            c_cache_file_tag_object_writer writer(cache_file_allocator, dest_field, skip_data, NULL);
            switch (track_scan_state.field->type)
            {
            case _field_block:
                writer.track_tag_block();
                break;
            case _field_data:
                writer.track_tag_data();
                break;
            case _field_interop:
                writer.track_tag_interop(track_scan_state.field);
                break;
            default:
                halt_tag_debug_untracked_jul_11_2011(689, "unreachable");
                break;
            }
            }
        }
    }

    if (cache_file_allocator->byte_swap_destination())
    {
        byte_swap_data(block->definition->get_byte_swap_definition(), block_storage, block->count);
    }

    {
    if (context->determinism_log != NULL && dump_cache_builder_determinism_log)
    {
        context->determinism_log->append_line("%s %dx%d:", source_block_def->get_block_name(), block->count, sizeof_element);
        if (dump_cache_builder_determinism_log_full)
        {
            unsigned long chunk = (sizeof_element > 1) ? sizeof_element : 1024;
            unsigned long total_bytes = block->count * sizeof_element;
            for (unsigned long byte_index = 0; byte_index < total_bytes; byte_index++)
            {
                if ((byte_index % chunk) == 0)
                {
                    context->determinism_log->append("  %d: ", byte_index / sizeof_element);
                }
                context->determinism_log->append("%02x", ((byte *)block_storage)[byte_index]);
                if (((byte_index + 1) % chunk) == 0 || (byte_index + 1) == total_bytes)
                {
                    context->determinism_log->append_line("");
                }
            }
        }
        else
        {
            unsigned long stride = 32;
            unsigned long step = 32;
            unsigned long total_chunks = ((unsigned long)block_cache_file_size + 32 - 1) / 32u;
            for (unsigned long chunk_index = 0; chunk_index < total_chunks; chunk_index++)
            {
                unsigned long crc = crc_checksum_buffer(
                    crc_new(),
                    offset_pointer(block_storage, chunk_index * 32),
                    (((unsigned long)block_cache_file_size - (chunk_index * 32)) > 32) ? 32 : ((unsigned long)block_cache_file_size - (chunk_index * 32)));
                if ((chunk_index % 32) == 0)
                {
                    context->determinism_log->append(" ");
                }
                context->determinism_log->append(" %d: %08x", chunk_index * 32, crc);
                if (((chunk_index + 1) % 32) == 0 || (chunk_index + 1) == total_chunks)
                {
                    context->determinism_log->append_line("");
                }
            }
        }
    }

    unsigned long actual_used_block_size;
    bool block_shared = false;
    if (query_sharing && cache_file_allocator->allow_allocation_aliasing(block_storage))
    {
        assert_tag_debug_untracked_jul_11_2011(761, cache_file_resources);
        unsigned long block_size = cache_file_allocator->get_aliasable_space_from_allocation(block_storage);
        void * shared_virtual_base_address;
        block_shared = cache_file_resources->query_sharing(
            source_block_def,
            allocation_alignment,
            block_memory_attributes,
            block_storage,
            block_size,
            &shared_virtual_base_address);
        assert_tag_debug_untracked_jul_11_2011(768, block_size==(dword)block_cache_file_size || block_memory_attributes.get_memory_type()==_tag_memory_node);
        if (block_shared)
        {
            cache_file_resources->add_block_sharing(source_block_def, block_size);
            *out_virtual_base_address = shared_virtual_base_address;
            cache_file_allocator->discard_duplicate_scratch(out_virtual_base_address, block_storage, shared_virtual_base_address);
        }
        if (!block_shared)
        {
            long tracked_handle = cache_file_resources->track_allocation(block_memory_attributes, block_storage, block_size);
            cache_file_allocator->commit_tag_allocation(&cached_vba, &actual_used_block_size, source_block_def->struct_definition, block->count, block_storage);
            cache_file_resources->log_allocation(tracked_handle, cached_vba);
            *out_virtual_base_address = cached_vba;
        }
    }
    else
    {
        cache_file_allocator->commit_tag_allocation(&cached_vba, &actual_used_block_size, source_block_def->struct_definition, block->count, block_storage);
        *out_virtual_base_address = cached_vba;
    }

    if (context->determinism_log != NULL && dump_cache_builder_determinism_log)
    {
        context->determinism_log->append_line("  %s%s", cache_file_allocator->report_allocation_checksum().get_string(), block_shared ? " shared" : "");
    }

    if (!block_shared && trace_active)
    {
        assert_tag_debug_untracked_jul_11_2011(803, cache_file_trace);
        assert_tag_debug_untracked_jul_11_2011(805, actual_used_block_size>=block_cache_file_size);
        void * block_trace_handle = cache_file_trace->begin_block_data_trace(tag_index, (s_tag_data_definition const *)source_block_def);
        cache_file_trace->trace_allocation(tag_index, 0, actual_used_block_size);
        cache_file_trace->vslot7(block_trace_handle, block->count, actual_used_block_size);
        cache_file_trace->trace_allocation(tag_index, 2, block_pad_size);
        cache_file_trace->trace_allocation(tag_index, 4, fixup_pad_size);
        cache_file_trace->trace_allocation(tag_index, 1, pad_strings);
        cache_file_trace->vslot8(block_trace_handle, block_pad_size);
    }

    if (!TEST_BIT(flags, 2))
    {
        static volatile long x_event_category_index = NONE;
        s_event_properties props = { _event_status, 0, x_event_category_index };
        c_event_wrapper wrapper(&props);
        if (event_query(&props))
        {
            long category = wrapper.process(
                "tags:cache:fixed_address: %s:%s:%p",
                tag_dump_name(tag_index).get_string(),
                source_block_def->name,
                *out_virtual_base_address);
            if (props.category_index == -1)
            {
                event_store_category(category, &x_event_category_index);
            }
        }
    }
    }
}

void cache_file_builder_stream_tag_block(
    long tag_index,
    s_tag_block * block,
    s_cache_file_builder_stream_context const * context,
    void ** out_virtual_base_address)
{
    c_tag_struct_vtable_interface const * struct_vtable = block->definition->get_struct_vtable();
    if (struct_vtable->has_write_to_cache_file_proc())
    {
        block->definition->get_struct_vtable()->write_to_cache_file_thunk(tag_index, block, context, NULL, out_virtual_base_address);
    }
    else
    {
        cache_file_builder_stream_tag_block_default(tag_index, block, context, out_virtual_base_address);
    }
}

void cache_file_builder_stream_tag(
    long tag_index,
    s_cache_file_builder_stream_context const * context,
    void ** out_virtual_base_address)
{
    s_tag_group const * group = tag_group_get(tag_get_group_tag(tag_index));
    if (group->vtable->has_write_to_cache_file_proc())
    {
        group->vtable->write_tag_to_cache_file_thunk(
            tag_index,
            context->flags,
            context->scratch_allocator,
            context->resource_library,
            context->tracer,
            NULL,
            out_virtual_base_address);
    }
    else
    {
        cache_file_builder_stream_tag_block(tag_index, tag_get_root_block(tag_index), context, out_virtual_base_address);
    }
}

void cache_file_builder_stream_tag_interop_default(
    long tag_index,
    s_tag_interop const * source_interop,
    s_tag_interop * out_interop,
    s_cache_file_builder_stream_context const * context)
{
    if (tag_interop_descriptor_exists(source_interop))
    {
        c_tag_block_from_struct block(tag_interop_descriptor_get(source_interop), source_interop->definition->descriptor_struct_definition);
        cache_file_builder_stream_tag_block(tag_index, &block, context, &out_interop->descriptor);
    }
    else
    {
        out_interop->descriptor = NULL;
    }
}

void cache_file_builder_stream_tag_interop(
    long tag_index,
    s_tag_interop const * source_interop,
    s_tag_interop * out_interop,
    s_cache_file_builder_stream_context const * context)
{
    if (context->space_marker != NULL && source_interop->definition->get_interop_vtable()->has_get_unused_cache_file_space_proc())
    {
        source_interop->definition->get_interop_vtable()->get_unused_cache_file_space_thunk(tag_index, source_interop, context->space_marker);
    }
    if (source_interop->definition->get_interop_vtable()->has_write_interop_to_cache_file_proc())
    {
        source_interop->definition->get_interop_vtable()->write_interop_to_cache_file_thunk(tag_index, source_interop, out_interop, context);
    }
    else
    {
        cache_file_builder_stream_tag_interop_default(tag_index, source_interop, out_interop, context);
    }
}

#pragma pop_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
