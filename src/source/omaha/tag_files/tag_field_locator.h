#pragma once
#ifndef __TAG_FIELD_LOCATOR_H__
#define __TAG_FIELD_LOCATOR_H__

/* ---------- headers */

#include "core\corelib\cseries\cseries_asserts.h"
#include "core\corelib\cseries\cseries_macros.h"
#include "core\corelib\cseries\cseries_string.h"
#include "omaha\cseries\cseries.h"
#include "omaha\memory\wrapped_arrays.h"
#include "omaha\tag_files\tag_groups.h"
#include "omaha\tag_files\tag_group_series.h"
#include "omaha\tag_files\tag_struct_fixup.h"

/* ---------- constants */

enum e_tag_aggregate_type
{
	_tag_aggregate_none = 0,
	_tag_aggregate_block = 1,
	_tag_aggregate_resource = 2,
	_tag_aggregate_interop = 3,
	_tag_aggregate_struct = 4,
};

/* ---------- definitions */

struct s_tag_resource
{
	long resource_handle;
	s_tag_resource_definition *definition;
};

struct s_tag_interop
{
	void *descriptor;
	void *address;
	s_tag_interop_definition const *definition;
};

class c_tag_group_vtable_interface;

struct s_tag_group
{
	char const *name;
	unsigned char pad[16];
	c_tag_group_vtable_interface const *vtable;
	s_tag_block_definition *header_block_definition;
};

struct s_tag_stream_definition
{
	unsigned char pad[16];
	s_tag_block_definition *block_definition;
};

struct tag_field_scan_state;

class c_tag_field_scanner
{
public:
	c_tag_field_scanner(s_tag_struct_definition const *struct_definition, void const *address);
	c_tag_field_scanner(tag_field_scan_state const *state);
	void set_scan_flags(unsigned long flags);
	void add_scan_type(e_tag_field field_type);
	void add_all_external_aggregate_types(void);
	void add_all_scan_types(void);
	bool next(void);
	bool any_fields_set_exist_recursively(void) const;
	s_tag_field const *field(void) const;
	void const *address(void) const;
	char const *name(void) const;
	long base_address_offset(void) const;
	long cache_file_address_offset(void) const;
	unsigned long size(void) const;
	__int64 external_element_locator_base(void) const;
	__int64 try_to_get_external_element_locator_base(void) const;

private:
	unsigned long m_storage[52];
};

class c_tag_aggregate_wrapper
{
public:
	c_tag_aggregate_wrapper(void);
	c_tag_aggregate_wrapper(s_tag_field const *field, void const *address, long element_index);
	c_tag_aggregate_wrapper(void const *address, s_tag_struct_definition const *struct_definition);
	c_tag_aggregate_wrapper(s_tag_block const *block, long element_index);
	c_tag_aggregate_wrapper(s_tag_resource const *resource);
	c_tag_aggregate_wrapper(s_tag_interop const *interop);
	c_tag_aggregate_wrapper(c_tag_aggregate_wrapper const &other);

	bool valid(void) const;
	void const *get_external_aggregate(void) const;
	void const *get_element_address(void) const;
	s_tag_struct_definition const *get_element_definition(void) const;
	long get_element_index(void) const;
	__int64 get_element_locator_offset(void) const;

private:
	e_tag_aggregate_type m_type;
	void const *m_aggregate;
	union
	{
		long m_element_index;
		s_tag_struct_definition const *m_struct_definition;
	};
};

struct s_tag_locator_next_link_in_definition
{
	__int64 field_locator_offset;
	s_tag_field const *field;
	__int64 element_index;
	__int64 remaining_locator_offset;
};

struct s_tag_locator_next_link
{
	c_tag_aggregate_wrapper aggregate;
	__int64 remaining_locator_offset;
	s_tag_field const *field;
	__int64 field_locator_offset;
};

struct s_tag_block_from_offset_result
{
	c_tag_aggregate_wrapper aggregate;
	__int64 block_locator_offset;
	void const *field_address;
	__int64 field_locator_offset;
};

/* ---------- prototypes */

template<typename t_type>
extern bool operator==(t_type const &, e_none_sentinel const &);

template<typename t_type>
extern bool operator!=(t_type const &, e_none_sentinel const &);

extern void const *offset_pointer(void const *pointer, long offset);
extern long pointer_distance32(void const *p0, void const *p1);
extern s_tag_group const *tag_group_get(unsigned long group_tag);
extern s_tag_stream_definition const *tag_stream_definition_get(unsigned long stream_tag);
extern s_tag_block *tag_get_root_block(long tag_index);
extern unsigned long tag_get_group_tag(long tag_index);
extern bool tag_group_enumerate_stream_definition_tags(unsigned long group_tag, c_wrapped_array<unsigned long> *stream_tags, long *count);
extern bool tag_resource_available(s_tag_resource const *resource);
extern void *tag_resource_get(s_tag_resource const *resource);
extern bool tag_resource_is_tracked_externally_from_tag(s_tag_resource const *resource);
extern bool tag_interop_descriptor_exists(s_tag_interop const *interop);
extern void *tag_interop_descriptor_get(s_tag_interop const *interop);
extern char *append_tag_field_name(char *buffer, char const *name, long buffer_length);

extern bool tag_field_scanner_extract_field_path(c_tag_field_scanner const *scanner, c_wrapped_array<char> path, char separator);
extern bool tag_get_next_link_in_definition_from_locator_offset(s_tag_struct_definition const *struct_definition, __int64 locator_offset, s_tag_locator_next_link_in_definition *out_next_link_in_definition);
extern bool tag_get_next_link_from_locator_offset(c_tag_aggregate_wrapper const &aggregate, __int64 locator_offset, s_tag_locator_next_link *out_next_link);
extern bool tag_get_block_from_offset(long tag_index, __int64 locator_offset, s_tag_block_from_offset_result *result_out);
extern bool tag_get_block_from_aggregate_and_offset(c_tag_aggregate_wrapper const &aggregate, __int64 locator_offset, s_tag_block_from_offset_result *result);
extern bool tag_field_locator_exists(long tag_index, __int64 locator_offset);
extern bool address_in_tag_struct(void const *struct_address, s_tag_struct_definition const *struct_definition, void const *address);
extern __int64 offset_to_element_field(c_tag_aggregate_wrapper const &aggregate, void const *address);
extern __int64 tag_block_get_locator_offset_to_child_block_element(void const *struct_address, s_tag_struct_definition const *struct_definition, void const *external_aggregate, long element_index);
extern __int64 offset_to_first_field_of_external_memory_aggregate(s_tag_field const *field, void const *external_aggregate, long element_index);
extern __int64 tag_update_locator_offset_for_index_resolve(__int64 locator_offset, void const *struct_address, s_tag_struct_definition const *struct_definition, c_tag_aggregate_wrapper const *update_input, long update_count, s_tag_block const *referenced_block);
extern __int64 tag_get_locator_offset_to_block_with_parent_block_chain(long tag_index, c_tag_aggregate_wrapper const *parent_chain, long parent_count, s_tag_block const *referenced_block);
extern __int64 tag_get_locator_offset_to_block(long tag_index, s_tag_block const *referenced_block);
extern __int64 tag_aggregate_get_locator_to_element_field(c_tag_aggregate_wrapper const &aggregate, void const *address);
extern __int64 offset_to_first_field_of_element_of_aggregate(c_tag_aggregate_wrapper const &aggregate);
extern bool tag_is_field_locator_valid(long tag_index, __int64 locator_offset, void const *address);
extern bool tag_is_field_locator_valid_relative_to_aggregate(c_tag_aggregate_wrapper const &aggregate, __int64 locator_offset, void const *address);
extern char *build_path_from_locator_offset(s_tag_struct_definition const *struct_definition, __int64 locator_offset, char *path_buffer, long buffer_length, s_tag_field const **out_field);
extern __int64 tag_group_get_locator_upper_bound(unsigned long group_tag);
extern __int64 tag_stream_get_locator_upper_bound(unsigned long stream_tag);
extern __int64 tag_group_get_stream_locator_offset(unsigned long group_tag, unsigned long stream_tag);
extern bool tag_get_root_block_containing_locator_offset(long tag_index, __int64 locator_offset, s_tag_block **out_tag_block, __int64 *out_block_relative_locator_offset);

/* ---------- globals */

/* ---------- public code */

#endif // __TAG_FIELD_LOCATOR_H__

