/* ---------- headers */

#include "omaha\tag_files\tag_resource_cache_scratch_allocator.h"

#include "core\corelib\cseries\cseries_asserts.h"
#include "core\corelib\cseries\cseries_macros.h"
#include "foundation\baselib\memory\allocation_interface.h"
#include "omaha\cache\cache_file_builder_stream.h"
#include "omaha\cseries\cseries.h"
#include "omaha\cseries\cseries_wrapped.h"
#include "omaha\memory\persist.h"
#include "omaha\toolbox\tag_helpers.h"

#pragma push_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\tag_files\\tag_resource_cache_scratch_allocator.cpp"

class c_cache_file_tracer
{
public:
    virtual void vslot0(void) = 0;
    virtual void vslot1(void) = 0;
    virtual void vslot2(void) = 0;
    virtual void vslot3(void) = 0;
    virtual void vslot4(void) = 0;
    virtual void vslot5(void) = 0;
    virtual void trace_allocation(long unknown, e_tag_memory_type memory_type, unsigned long size) = 0;
};

static long const k_cache_file_resource_minimum_alignment_bits = 2;

static void get_aligned_stream_position(c_persist_stream * stream, long alignment_bits, unsigned long * out_aligned_position);
static void align_and_write_to_stream(c_persist_stream * stream, long alignment_bits, c_basic_buffer<void const> buffer, unsigned long * out_aligned_position, unsigned long * out_used_size);

c_tag_resource_cache_scratch_allocator::c_tag_resource_cache_scratch_allocator(
    c_allocation_interface * allocator,
    c_persist_stream * control_stream,
    c_persist_stream * pageable_stream,
    c_persist_stream * optional_stream,
    c_checkpoint_output_stream<s_tag_resource_fixup_location> * control_fixup_stream,
    c_checkpoint_output_stream<s_tag_persistent_identifier> * interop_type_stream,
    c_checkpoint_output_stream<s_tag_resource_interop_location> * interop_location_stream,
    long maximum_control_data_alignment_bits,
    long maximum_alignment_bits,
    bool byte_swap_destination) :
    c_cache_file_scratch_allocator(),
    m_allocator(allocator),
    m_control_stream(control_stream),
    m_pageable_stream(pageable_stream),
    m_optional_stream(optional_stream),
    m_control_fixup_stream(control_fixup_stream),
    m_interop_type_stream(interop_type_stream),
    m_interop_location_stream(interop_location_stream),
    m_uncommitted_allocation_stack(),
    m_locked_allocation(false),
    m_maximum_control_alignment_bits(0),
    m_maximum_control_data_alignment_bits(maximum_control_data_alignment_bits),
    m_maximum_alignment_bits(maximum_alignment_bits),
    m_byte_swap_destination(byte_swap_destination)
{
}

void c_tag_resource_cache_scratch_allocator::reset_allocation_checksum(void)
{
}

c_string_builder c_tag_resource_cache_scratch_allocator::report_allocation_checksum(void) const
{
    return c_string_builder("");
}

c_cache_file_scratch_allocator::c_cache_file_scratch_allocator(void)
{
}

void * c_tag_resource_cache_scratch_allocator::allocate_scratch(
    unsigned long size,
    long alignment_bits,
    c_tag_memory_attributes const & attributes,
    void ** out_virtual_base_address)
{
#line 51
    assert_tag_debug_untracked_jul_11_2011(51, !m_locked_allocation);
#line 52
    assert_tag_debug_untracked_jul_11_2011(52, out_virtual_base_address);

    long used_alignment = m_maximum_control_data_alignment_bits > alignment_bits ? m_maximum_control_data_alignment_bits : alignment_bits;

#line 57
    void * result = m_allocator->allocate(size, "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\tag_files\\tag_resource_cache_scratch_allocator.cpp", 57, NULL, NULL, NULL);
#line 58
    assert_tag_debug_untracked_jul_11_2011(58, result);

    e_tag_resource_memory_type memory_type = get_memory_type_from_attributes(attributes);

    s_allocation_record entry =
    {
        m_control_fixup_stream->checkpoint(),
        m_interop_type_stream->checkpoint(),
        m_interop_location_stream->checkpoint(),
        used_alignment,
        memory_type,
        c_basic_buffer<void>(result, size),
        out_virtual_base_address
    };
    m_uncommitted_allocation_stack.push_back(entry);

    return result;
}

void c_tag_resource_cache_scratch_allocator::discard_duplicate_scratch(
    void ** out_virtual_base_address,
    void * pointer,
    void * duplicate_pointer)
{
#line 84
    assert_tag_debug_untracked_jul_11_2011(84, allow_allocation_aliasing(pointer));
#line 85
    assert_tag_debug_untracked_jul_11_2011(85, !m_uncommitted_allocation_stack.empty());

    s_allocation_record * last_allocation = m_uncommitted_allocation_stack.get_top();
#line 88
    assert_tag_debug_untracked_jul_11_2011(88, last_allocation->allocated_buffer.begin()==pointer);

    m_control_fixup_stream->revert(last_allocation->control_fixup_checkpoint);
    m_interop_type_stream->revert(last_allocation->interop_type_checkpoint);
    m_interop_location_stream->revert(last_allocation->interop_location_checkpoint);
#line 94
    m_allocator->deallocate(last_allocation->allocated_buffer.begin(), "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\tag_files\\tag_resource_cache_scratch_allocator.cpp", 94);
    m_uncommitted_allocation_stack.pop();
}

void c_tag_resource_cache_scratch_allocator::prepare_allocation_for_commitment(void * pointer)
{
}

void c_tag_resource_cache_scratch_allocator::track_allocation(void ** tracked_allocation_address)
{
    m_locked_allocation = true;
#line 111
    assert_tag_debug_untracked_jul_11_2011(111, tracked_allocation_address);
#line 112
    assert_tag_debug_untracked_jul_11_2011(112, valid_control_scratch_address(tracked_allocation_address));

    if (*tracked_allocation_address != NULL)
    {
        s_tag_resource_fixup_location location =
        {
            get_control_offset(tracked_allocation_address),
            *reinterpret_cast<c_tag_resource_fixup const *>(tracked_allocation_address)
        };
        m_control_fixup_stream->write(location);
    }
}

void c_tag_resource_cache_scratch_allocator::commit_allocation(
    void ** out_virtual_base_address,
    unsigned long * out_offset,
    void const * pointer)
{
    commit_custom_allocation(out_virtual_base_address, out_offset, pointer, NULL, -1, _tag_memory_type_none);
}

static void get_aligned_stream_position(c_persist_stream * stream, long alignment_bits, unsigned long * out_aligned_position)
{
#line 141
    assert_tag_debug_untracked_jul_11_2011(141, stream);
#line 142
    assert_tag_debug_untracked_jul_11_2011(142, out_aligned_position);

    c_status_value<bool, false> status(true);
    unsigned long current_position;
    status = stream->get_absolute_position(&current_position);
    *out_aligned_position = align_up(current_position, alignment_bits);
}

static void align_and_write_to_stream(
    c_persist_stream * stream,
    long alignment_bits,
    c_basic_buffer<void const> buffer,
    unsigned long * out_aligned_position,
    unsigned long * out_used_size)
{
#line 159
    assert_tag_debug_untracked_jul_11_2011(159, stream);
#line 160
    assert_tag_debug_untracked_jul_11_2011(160, out_aligned_position);
#line 161
    assert_tag_debug_untracked_jul_11_2011(161, out_used_size);

    c_status_value<bool, false> success(true);
    get_aligned_stream_position(stream, alignment_bits, out_aligned_position);

    unsigned long start_pos;
    success = stream->get_absolute_position(&start_pos);

    unsigned long check_aligned_position;
    success = stream->seek_to_align_absolute_position(alignment_bits, &check_aligned_position);
#line 173
    assert_tag_debug_untracked_jul_11_2011(173, check_aligned_position==*out_aligned_position);

    success = stream->write(buffer.begin(), buffer.size());

    unsigned long final_pos;
    success = stream->get_absolute_position(&final_pos);

    *out_used_size = final_pos - start_pos;
}

void c_tag_resource_cache_scratch_allocator::commit_custom_allocation(
    void ** out_virtual_base_address,
    unsigned long * out_offset,
    void const * pointer,
    c_cache_file_tracer * tracer,
    long unknown,
    e_tag_memory_type memory_type)
{
#line 193
    assert_tag_debug_untracked_jul_11_2011(193, !m_uncommitted_allocation_stack.empty());

    s_allocation_record * last_allocation = m_uncommitted_allocation_stack.get_top();
#line 196
    assert_tag_debug_untracked_jul_11_2011(196, last_allocation->allocated_buffer.begin()==pointer);
#line 197
    assert_tag_debug_untracked_jul_11_2011(197, out_virtual_base_address==last_allocation->tracked_virtual_base_address_address);

    c_persist_stream * memory_stream = get_memory_stream(last_allocation->memory_type);
#line 200
    assert_tag_debug_untracked_jul_11_2011(200, memory_stream);

    unsigned long aligned_position;
    unsigned long used_size;
    align_and_write_to_stream(memory_stream, last_allocation->alignment_bits, last_allocation->allocated_buffer, &aligned_position, &used_size);

    if (last_allocation->memory_type == _tag_resource_memory_type_control)
    {
        m_maximum_control_alignment_bits = last_allocation->alignment_bits > m_maximum_control_alignment_bits ? last_allocation->alignment_bits : m_maximum_control_alignment_bits;
#line 211
        assert_tag_debug_untracked_jul_11_2011(211, m_maximum_control_alignment_bits<=m_maximum_alignment_bits);
    }

    if (tracer != NULL)
    {
        tracer->trace_allocation(unknown, memory_type, used_size);
    }

    *out_virtual_base_address = get_virtual_address_from_memory_type_and_offset(last_allocation->memory_type, aligned_position);
#line 221
    m_allocator->deallocate(last_allocation->allocated_buffer.begin(), "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\tag_files\\tag_resource_cache_scratch_allocator.cpp", 221);
    m_locked_allocation = false;
    m_uncommitted_allocation_stack.pop();
}

bool c_tag_resource_cache_scratch_allocator::allow_allocation_aliasing(void * scratch_address) const
{
    s_allocation_record const * last_allocation = m_uncommitted_allocation_stack.get_top();
#line 234
    assert_tag_debug_untracked_jul_11_2011(234, last_allocation->allocated_buffer.begin()==scratch_address);
    bool result = last_allocation->memory_type != _tag_resource_memory_type_control;
    return result;
}

unsigned long c_tag_resource_cache_scratch_allocator::get_aliasable_space_from_allocation(void * scratch_address) const
{
    s_allocation_record const * last_allocation = m_uncommitted_allocation_stack.get_top();
#line 245
    assert_tag_debug_untracked_jul_11_2011(245, last_allocation->allocated_buffer.begin()==scratch_address);
    return last_allocation->allocated_buffer.size();
}

unsigned long c_tag_resource_cache_scratch_allocator::get_alignment_padding(void) const
{
    return 0;
}

bool c_tag_resource_cache_scratch_allocator::byte_swap_destination(void) const
{
    return m_byte_swap_destination;
}

void c_tag_resource_cache_scratch_allocator::track_interop(void * scratch_address, s_tag_interop_definition const * definition)
{
    m_locked_allocation = true;

    c_tag_resource_fixup fixup = get_fixup_from_scratch_address(scratch_address);
    s_tag_resource_interop_location interop_record =
    {
        fixup,
        cache_file_tag_interop_get_type_index(definition->get_interop_type_identifier())
    };

    m_interop_location_stream->write(interop_record);
    m_interop_type_stream->write(definition->get_interop_type_identifier());
}

long c_tag_resource_cache_scratch_allocator::get_maximum_control_alignment_bits(void) const
{
    return m_maximum_control_alignment_bits;
}

c_tag_resource_fixup c_tag_resource_cache_scratch_allocator::get_fixup_from_scratch_address(void * scratch_address)
{
    unsigned long offset = get_control_offset(scratch_address);
    c_tag_resource_fixup fixup;
    fixup.set_fixup_value(offset);
    fixup.set_type(_tag_resource_fixup_type_control);
    return fixup;
}

c_persist_stream * c_tag_resource_cache_scratch_allocator::get_memory_stream(e_tag_resource_memory_type resource_memory_type)
{
    c_persist_stream * memory_stream = NULL;
    switch (resource_memory_type)
    {
    case _tag_resource_memory_type_control:
        memory_stream = m_control_stream;
        break;
    case _tag_resource_memory_type_pageable:
        memory_stream = m_pageable_stream;
        break;
    case _tag_resource_memory_type_optional:
        memory_stream = m_optional_stream;
        break;
    case _tag_resource_memory_type_pageable_fallback:
        memory_stream = m_pageable_stream;
        break;
    default:
#line 323
        halt_tag_debug_untracked_jul_11_2011(323, "unreachable");
        break;
    }
#line 326
    assert_tag_debug_untracked_jul_11_2011(326, memory_stream!=NULL);
    return memory_stream;
}

bool c_tag_resource_cache_scratch_allocator::valid_control_scratch_address(void * scratch_address)
{
    s_allocation_record * last_allocation = m_uncommitted_allocation_stack.get_top();
    return last_allocation->memory_type == _tag_resource_memory_type_control &&
        scratch_address >= last_allocation->allocated_buffer.begin() &&
        scratch_address <= last_allocation->allocated_buffer.end();
}

unsigned long c_tag_resource_cache_scratch_allocator::get_control_offset(void * scratch_address)
{
#line 343
    assert_tag_debug_untracked_jul_11_2011(343, scratch_address);
#line 344
    assert_tag_debug_untracked_jul_11_2011(344, valid_control_scratch_address(scratch_address));

    s_allocation_record * last_allocation = m_uncommitted_allocation_stack.get_top();
    unsigned long base_offset;
    get_aligned_stream_position(m_control_stream, last_allocation->alignment_bits, &base_offset);

    unsigned long offset = pointer_distance32(last_allocation->allocated_buffer.begin(), scratch_address);
    offset += base_offset;
    return offset;
}

void * c_tag_resource_cache_scratch_allocator::get_virtual_address_from_memory_type_and_offset(
    e_tag_resource_memory_type resource_memory_type,
    unsigned long offset)
{
    c_tag_resource_fixup fixup;
    switch (resource_memory_type)
    {
    case _tag_resource_memory_type_control:
        fixup.set_type(_tag_resource_fixup_type_control);
        break;
    case _tag_resource_memory_type_pageable:
        fixup.set_type(_tag_resource_fixup_type_pageable);
        break;
    case _tag_resource_memory_type_optional:
        fixup.set_type(_tag_resource_fixup_type_optional);
        break;
    case _tag_resource_memory_type_pageable_fallback:
        fixup.set_type(_tag_resource_fixup_type_pageable);
        break;
    }
    fixup.set_fixup_value(offset);
    return *reinterpret_cast<void **>(&fixup);
}

e_tag_resource_memory_type c_tag_resource_cache_scratch_allocator::get_memory_type_from_attributes(
    c_tag_memory_attributes const & attributes) const
{
    e_tag_resource_memory_type resource_memory_type = static_cast<e_tag_resource_memory_type>(-1);
    e_tag_memory_allocation_type type = attributes.get_memory_type();
    unsigned long usage_flags = attributes.get_usage_flags();

    switch (type)
    {
    case _tag_memory_unknown:
        if ((usage_flags & 2) != 0)
        {
            resource_memory_type = _tag_resource_memory_type_optional;
        }
        else
        {
            resource_memory_type = _tag_resource_memory_type_pageable;
        }
        break;
    case _tag_memory_node:
        resource_memory_type = _tag_resource_memory_type_control;
        break;
    default:
#line 414
        halt_tag_debug_untracked_jul_11_2011(414, "unreachable");
        break;
    }

#line 418
    assert_tag_debug_untracked_jul_11_2011(418, VALID_INDEX(resource_memory_type, k_number_of_tag_resource_memory_types));
    return resource_memory_type;
}

bool write_tag_resource_to_scratch_buffers(
    c_allocation_interface * scratch_allocator,
    long tag_index,
    void const * resource_data,
    s_tag_resource_definition const * resource_definition,
    c_cache_file_resource_library * resource_library,
    c_cache_file_tracer * tracer,
    c_cache_file_space_marker * space_marker,
    bool byte_swap_destination,
    long maximum_control_data_alignment_bits,
    c_persist_stream * in_out_control_stream,
    c_persist_stream * in_out_pageable_stream,
    c_persist_stream * in_out_optional_stream,
    c_tag_resource_fixup * out_root_fixup,
    c_checkpoint_output_stream<s_tag_resource_fixup_location> * control_fixup_stream,
    c_checkpoint_output_stream<s_tag_persistent_identifier> * interop_type_stream,
    c_checkpoint_output_stream<s_tag_resource_interop_location> * interop_location_stream,
    unsigned long * out_control_size,
    long * out_maximum_control_alignment_bits,
    unsigned long * out_pageable_size,
    unsigned long * out_optional_size)
{
#line 445
    assert_tag_debug_untracked_jul_11_2011(445, scratch_allocator);
#line 446
    assert_tag_debug_untracked_jul_11_2011(446, resource_data);
#line 447
    assert_tag_debug_untracked_jul_11_2011(447, resource_definition);
#line 448
    assert_tag_debug_untracked_jul_11_2011(448, maximum_control_data_alignment_bits>=0);
#line 449
    assert_tag_debug_untracked_jul_11_2011(449, out_control_size);
#line 450
    assert_tag_debug_untracked_jul_11_2011(450, out_pageable_size);
#line 451
    assert_tag_debug_untracked_jul_11_2011(451, out_optional_size);
#line 452
    assert_tag_debug_untracked_jul_11_2011(452, in_out_control_stream);
#line 453
    assert_tag_debug_untracked_jul_11_2011(453, in_out_pageable_stream);
#line 454
    assert_tag_debug_untracked_jul_11_2011(454, in_out_optional_stream);
#line 455
    assert_tag_debug_untracked_jul_11_2011(455, control_fixup_stream);
#line 456
    assert_tag_debug_untracked_jul_11_2011(456, interop_type_stream);
#line 457
    assert_tag_debug_untracked_jul_11_2011(457, interop_location_stream);
#line 458
    assert_tag_debug_untracked_jul_11_2011(458, out_maximum_control_alignment_bits);

    bool succeeded = true;
    c_tag_resource_cache_scratch_allocator scratch_context_allocator(
        scratch_allocator,
        in_out_control_stream,
        in_out_pageable_stream,
        in_out_optional_stream,
        control_fixup_stream,
        interop_type_stream,
        interop_location_stream,
        k_cache_file_resource_minimum_alignment_bits,
        maximum_control_data_alignment_bits,
        byte_swap_destination);

    c_tag_block_from_struct resource_root_block(resource_data, resource_definition->struct_definition);

    s_cache_file_builder_stream_context context;
    context.flags = 4;
    context.scratch_allocator = &scratch_context_allocator;
    context.resource_library = resource_library;
    context.tracer = tracer;
    context.space_marker = space_marker;
    context.extra_ptr = &context.extra_data;
    context.extra_ptr->unknown0 = 0;
    context.extra_ptr->unknown4 = 0;

    cache_file_builder_stream_tag_block(tag_index, &resource_root_block, &context, reinterpret_cast<void **>(out_root_fixup));

    in_out_control_stream->get_absolute_position(out_control_size);
    in_out_pageable_stream->get_absolute_position(out_pageable_size);
    in_out_optional_stream->get_absolute_position(out_optional_size);
    *out_maximum_control_alignment_bits = scratch_context_allocator.get_maximum_control_alignment_bits();

    return succeeded;
}
