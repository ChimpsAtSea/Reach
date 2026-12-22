#pragma once
#ifndef __TAG_RESOURCE_CACHE_SCRATCH_ALLOCATOR_H__
#define __TAG_RESOURCE_CACHE_SCRATCH_ALLOCATOR_H__

/* ---------- headers */

#include "foundation\baselib\datatypes\static_stack.h"
#include "omaha\cseries\cseries_strings.h"
#include "omaha\memory\wrapped_arrays.h"
#include "omaha\tag_files\tag_group_definitions.h"
#include "omaha\tag_files\tag_resource_cache_interfaces.h"

/* ---------- constants */

/* ---------- definitions */

class c_allocation_interface;
class c_persist_stream;
class c_cache_file_tracer;
class c_cache_file_resource_library;
class c_cache_file_space_marker;
class c_string_builder;
struct s_tag_interop_definition;
struct s_tag_resource_definition;
struct s_tag_struct_definition;

class c_cache_file_scratch_allocator
{
public:
    c_cache_file_scratch_allocator(void);

    virtual void * allocate_scratch(unsigned long size, long alignment_bits, c_tag_memory_attributes const & attributes, void ** out_virtual_base_address) = 0;
    virtual void discard_duplicate_scratch(void ** out_virtual_base_address, void * pointer, void * duplicate_pointer) = 0;
    virtual void prepare_allocation_for_commitment(void * pointer) = 0;
    virtual void track_allocation(void ** tracked_allocation_address) = 0;
    virtual void commit_tag_allocation(void ** out_virtual_base_address, unsigned long * out_offset, s_tag_struct_definition const * struct_definition, unsigned long count, void const * pointer);
    virtual void commit_allocation(void ** out_virtual_base_address, unsigned long * out_offset, void const * pointer) = 0;
    virtual void commit_custom_allocation(void ** out_virtual_base_address, unsigned long * out_offset, void const * pointer, c_cache_file_tracer * tracer, long unknown, e_tag_memory_type memory_type) = 0;
    virtual bool allow_allocation_aliasing(void * scratch_address) const = 0;
    virtual unsigned long get_aliasable_space_from_allocation(void * scratch_address) const = 0;
    virtual bool byte_swap_destination(void) const = 0;
    virtual void track_interop(void * scratch_address, s_tag_interop_definition const * definition) = 0;
    virtual unsigned long get_alignment_padding(void) const = 0;
    virtual void reset_allocation_checksum(void) = 0;
    virtual c_string_builder report_allocation_checksum(void) const = 0;
};

class c_tag_resource_cache_scratch_allocator :
    public c_cache_file_scratch_allocator
{
public:
    struct s_allocation_record
    {
        long control_fixup_checkpoint;
        long interop_type_checkpoint;
        long interop_location_checkpoint;
        long alignment_bits;
        e_tag_resource_memory_type memory_type;
        c_basic_buffer<void> allocated_buffer;
        void ** tracked_virtual_base_address_address;
    };

    c_tag_resource_cache_scratch_allocator(
        c_allocation_interface * allocator,
        c_persist_stream * control_stream,
        c_persist_stream * pageable_stream,
        c_persist_stream * optional_stream,
        c_checkpoint_output_stream<s_tag_resource_fixup_location> * control_fixup_stream,
        c_checkpoint_output_stream<s_tag_persistent_identifier> * interop_type_stream,
        c_checkpoint_output_stream<s_tag_resource_interop_location> * interop_location_stream,
        long maximum_control_data_alignment_bits,
        long maximum_alignment_bits,
        bool byte_swap_destination);

    virtual void * allocate_scratch(unsigned long size, long alignment_bits, c_tag_memory_attributes const & attributes, void ** out_virtual_base_address);
    virtual void discard_duplicate_scratch(void ** out_virtual_base_address, void * pointer, void * duplicate_pointer);
    virtual void prepare_allocation_for_commitment(void * pointer);
    virtual void track_allocation(void ** tracked_allocation_address);
    virtual void commit_allocation(void ** out_virtual_base_address, unsigned long * out_offset, void const * pointer);
    virtual void commit_custom_allocation(void ** out_virtual_base_address, unsigned long * out_offset, void const * pointer, c_cache_file_tracer * tracer, long unknown, e_tag_memory_type memory_type);
    virtual bool allow_allocation_aliasing(void * scratch_address) const;
    virtual unsigned long get_aliasable_space_from_allocation(void * scratch_address) const;
    virtual bool byte_swap_destination(void) const;
    virtual void track_interop(void * scratch_address, s_tag_interop_definition const * definition);
    virtual unsigned long get_alignment_padding(void) const;
    virtual void reset_allocation_checksum(void);
    virtual c_string_builder report_allocation_checksum(void) const;

    long get_maximum_control_alignment_bits(void) const;

private:
    c_tag_resource_fixup get_fixup_from_scratch_address(void * scratch_address);
    c_persist_stream * get_memory_stream(e_tag_resource_memory_type resource_memory_type);
    bool valid_control_scratch_address(void * scratch_address);
    unsigned long get_control_offset(void * scratch_address);
    void * get_virtual_address_from_memory_type_and_offset(e_tag_resource_memory_type resource_memory_type, unsigned long offset);
    e_tag_resource_memory_type get_memory_type_from_attributes(c_tag_memory_attributes const & attributes) const;

    c_allocation_interface * m_allocator;
    c_persist_stream * m_control_stream;
    c_persist_stream * m_pageable_stream;
    c_persist_stream * m_optional_stream;
    c_checkpoint_output_stream<s_tag_resource_fixup_location> * m_control_fixup_stream;
    c_checkpoint_output_stream<s_tag_persistent_identifier> * m_interop_type_stream;
    c_checkpoint_output_stream<s_tag_resource_interop_location> * m_interop_location_stream;
    c_static_stack<s_allocation_record, 1024> m_uncommitted_allocation_stack;
    bool m_locked_allocation;
    long m_maximum_control_alignment_bits;
    long m_maximum_control_data_alignment_bits;
    long m_maximum_alignment_bits;
    bool m_byte_swap_destination;
};

/* ---------- prototypes */

extern bool write_tag_resource_to_scratch_buffers(
    c_allocation_interface * allocator,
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
    unsigned long * out_optional_size);

/* ---------- globals */

/* ---------- public code */

#endif // __TAG_RESOURCE_CACHE_SCRATCH_ALLOCATOR_H__
