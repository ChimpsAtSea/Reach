#pragma once
#ifndef __TAG_RESOURCE_CACHE_INTERFACES_H__
#define __TAG_RESOURCE_CACHE_INTERFACES_H__

/* ---------- headers */

#include "core\corelib\cseries\cseries_asserts.h"
#include "omaha\cseries\cseries_strings.h"
#include "omaha\memory\wrapped_arrays.h"
#include "omaha\tag_files\tag_group_series.h"

/* ---------- constants */

enum e_tag_resource_fixup_type
{
    _tag_resource_fixup_type_invalid = 0,
    _tag_resource_fixup_type_control,
    _tag_resource_fixup_type_pageable,
    _tag_resource_fixup_type_optional,
    k_number_of_tag_resource_fixup_types,
    _tag_resource_fixup_value = _tag_resource_fixup_type_invalid,
    _tag_resource_fixup_control_offset = _tag_resource_fixup_type_control
};

enum e_tag_resource_memory_type
{
    _tag_resource_memory_type_control = 0,
    _tag_resource_memory_type_pageable,
    _tag_resource_memory_type_optional,
    _tag_resource_memory_type_pageable_fallback,
    k_number_of_tag_resource_memory_types
};

enum e_tag_memory_type
{
    _tag_memory_type_none = 0,
};

enum e_tag_resource_lod
{
    _tag_resource_lod_pageable = 0,
    _tag_resource_lod_optional,
    k_number_of_tag_resource_lods
};

/* ---------- definitions */

struct s_cache_file_resource_checksum;
struct s_tag_resource_location_handle_struct;
class c_cache_file_decompressor_service;

struct s_tag_resource_cache_file_config
{
    s_tag_resource_cache_file_config(void) {}
    c_static_string<256> filename;
    long unknown100;
};

struct s_tag_resource_cache_file_location :
    public s_tag_resource_cache_file_config
{
    long section_index;
    unsigned long offset;
    unsigned long size;
    unsigned long cache_file_type;
};

struct s_indirect_cache_file_location
{
    unsigned char data[264];
};

struct s_indirect_cache_file_sub_location
{
    unsigned long offset;
    unsigned long size;
    unsigned long used_storage_size;
    long checksum_index;
    bool has_checksum;
    unsigned long m_padding[5];
};

struct s_indirect_cache_file_read_request
{
    s_indirect_cache_file_read_request(void);

    c_basic_buffer<void> destination_buffer;
    unsigned __int64 file_location;
    s_indirect_cache_file_sub_location sub_location;
};

template<long k_bit_count, long k_flag_offset>
class c_long_designator
{
public:
    c_long_designator(void) {}
    void set_raw_designator(long value);
    long get_primary_index(void) const;
    long get_secondary_index(void) const;
    void set_primary_index(long index);
    void set_secondary_index(long index);

protected:
    long m_value;
};

class c_tag_resource_fixup : public c_long_designator<2, 0>
{
public:
    c_tag_resource_fixup(void);
    unsigned long get_fixup_value(void) const;
    e_tag_resource_fixup_type get_type(void) const;
    void set_fixup_value(unsigned long value);
    void set_type(e_tag_resource_fixup_type type);
    void clear(void);
};

struct s_tag_resource_fixup_location
{
    unsigned long block_offset;
    c_tag_resource_fixup fixup;
};

struct s_tag_resource_interop_location
{
    c_tag_resource_fixup fixup;
    long type_index;
};

struct s_tag_resource_fixup_setup
{
    c_basic_buffer<void> control_data;
    c_basic_buffer<void> cache_data;
    c_wrapped_array<s_tag_resource_fixup_location const> control_fixups;
};

struct s_tag_resource_interop_fixup_setup
{
    c_basic_buffer<void> control_data;
    c_basic_buffer<void> cache_data;
    c_basic_buffer<void> optional_data;
    c_basic_buffer<void> interop_buffer;
    c_wrapped_array<s_tag_resource_interop_location const> interop_locations;
};

struct s_tag_resource_interop_rebuild_setup
{
    c_basic_buffer<void> control_data;
    c_basic_buffer<void> cache_data;
    c_basic_buffer<void> optional_data;
};

template<typename t_type>
class c_checkpoint_output_stream
{
public:
    virtual void write(t_type const & entry) = 0;
    virtual unsigned long checkpoint(void) = 0;
    virtual void revert(unsigned long checkpoint_value) = 0;
};

class c_tag_resource_cache_file_location_handler
{
public:
    c_tag_resource_cache_file_location_handler(void);
    virtual bool get_location_sub_location(s_tag_resource_location_handle_struct * handle, s_indirect_cache_file_sub_location * out_sub_location) = 0;
    virtual unsigned long get_location_memory_size(s_tag_resource_location_handle_struct * handle) = 0;
    virtual bool try_to_get_location_checksum(s_tag_resource_location_handle_struct * handle, s_cache_file_resource_checksum * out_checksum) = 0;
    virtual unsigned __int64 get_location_indirect_identifier(s_tag_resource_location_handle_struct * handle) = 0;
    virtual unsigned long get_location_file_sort_key(s_tag_resource_location_handle_struct * handle) = 0;
    virtual bool describe_location(s_tag_resource_location_handle_struct * handle, c_wrapped_array<char> out_description) = 0;
};

class c_tag_resource_cache_file_datum_handler
{
public:
    c_tag_resource_cache_file_datum_handler(void);
    virtual c_basic_buffer<void> get_control_data(long resource_handle, bool is_optional) = 0;
    virtual c_tag_resource_fixup get_root_address_fixup(long resource_handle) = 0;
    virtual bool is_streamed(long resource_handle) = 0;
    virtual void * get_permanent_resource_root_address(long resource_handle, bool is_optional);
    virtual s_tag_resource_definition const * get_resource_definition(long resource_handle) = 0;
    virtual long get_resource_owner(long resource_handle) = 0;
    virtual c_wrapped_array<s_tag_resource_fixup_location const> get_control_fixups(long resource_handle) = 0;
    virtual long get_control_data_alignment(long resource_handle) = 0;
    virtual bool has_valid_interop_locations(long resource_handle) = 0;
    virtual bool describe_resource_cache_location(long resource_handle, e_tag_resource_lod lod, s_tag_resource_cache_file_location * out_resource_layout) = 0;
    virtual c_basic_buffer<void> get_interop_buffer(long resource_handle, bool is_optional) = 0;
    virtual c_wrapped_array<s_tag_resource_interop_location const> get_interop_locations(long resource_handle) = 0;
    virtual bool describe_resource(long resource_handle, c_wrapped_array<char> out_description) = 0;
    virtual bool any_pageable_data(long resource_handle) = 0;
    virtual bool any_optional_data(long resource_handle) = 0;
    virtual s_tag_resource_location_handle_struct * get_pageable_location_handle(long resource_handle) = 0;
    virtual s_tag_resource_location_handle_struct * get_optional_location_handle(long resource_handle) = 0;
    virtual unsigned long get_pageable_location_offset(long resource_handle);
    virtual unsigned long get_optional_location_offset(long resource_handle);
};

/* ---------- prototypes */

extern s_tag_resource_location_handle_struct * datum_index_to_location_handle(long datum_index);
extern long location_handle_to_datum_index(s_tag_resource_location_handle_struct * location_handle);
extern long cache_file_tag_interop_get_type_index(s_tag_persistent_identifier const & type_identifier);
extern void * get_address_from_fixup(c_tag_resource_fixup fixup, c_basic_buffer<void> control_data, c_basic_buffer<void> * cache_data, c_basic_buffer<void> * optional_data);
extern void tag_resource_fixup_cache_data_references(s_tag_resource_fixup_setup * setup, c_basic_buffer<void> * out_cache_data);
extern void tag_resource_tear_down_cache_data_references(s_tag_resource_fixup_setup const * setup);
extern void tag_resource_fixup_interops(s_tag_resource_interop_fixup_setup * setup);
extern void tag_resource_teardown_interops(s_tag_resource_interop_fixup_setup * setup);
extern void tag_resource_verify_not_locked(s_tag_resource_interop_fixup_setup * setup);
extern void tag_resource_rebuild(s_tag_resource_interop_rebuild_setup const * setup, void * root_address, c_basic_buffer<void> scratch_buffer, bool is_optional, s_tag_resource_definition const * definition);
extern void tag_resource_teardown(void * root_address, c_basic_buffer<void> scratch_buffer, bool is_optional, s_tag_resource_definition const * definition);
extern void tag_resource_byteswap(void * data, s_tag_resource_definition const * definition, c_basic_buffer<void const> control_data, bool from_disk);
extern void tag_resource_verify_not_locked_for_tags_build(void * root_address, s_tag_resource_definition const * definition);
extern void tag_resource_invalidate_persisted_references(
    c_basic_buffer<void> control_data,
    c_wrapped_array<s_tag_resource_fixup_location const> fixups,
    c_tag_resource_fixup root_fixup,
    s_tag_resource_definition const * definition);

/* ---------- globals */

/* ---------- public code */

#endif // __TAG_RESOURCE_CACHE_INTERFACES_H__
