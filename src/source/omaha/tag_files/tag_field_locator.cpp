#include "omaha\tag_files\tag_field_locator.h"

#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\tag_files\\tag_field_locator.cpp"

bool tag_get_next_link_in_definition_from_locator_offset(
	s_tag_struct_definition const *struct_definition,
	__int64 locator_offset,
	s_tag_locator_next_link_in_definition *out_next_link_in_definition)
{
	assert_tag_debug_untracked_jul_11_2011(46, struct_definition);
	assert_tag_debug_untracked_jul_11_2011(47, out_next_link_in_definition);
	assert_tag_debug_untracked_jul_11_2011(48, locator_offset>=0);

	bool found = false;
	if (locator_offset >= struct_definition->get_struct_size())
	{
		__int64 locator_offset_left = locator_offset - struct_definition->get_struct_size();
		c_tag_field_scanner scanner(struct_definition, NULL);
		scanner.add_all_external_aggregate_types();
		while (scanner.next())
		{
			s_tag_struct_definition const *child_definition = tag_field_get_aggregate_definition(scanner.field());
			__int64 exploded_block_element_size = child_definition->get_exploded_struct_size();
			__int64 max_element_count = tag_field_get_external_maximum_element_count(scanner.field());
			__int64 actual_locator_offset_left = locator_offset - scanner.external_element_locator_base();
			assert_tag_debug_untracked_jul_11_2011(66, locator_offset_left==actual_locator_offset_left);

			if (locator_offset_left >= exploded_block_element_size * max_element_count)
			{
				locator_offset_left -= exploded_block_element_size * max_element_count;
			}
			else
			{
				__int64 original_locator_offset = locator_offset_left;
				__int64 next_element_index = locator_offset_left / exploded_block_element_size;
				locator_offset_left %= exploded_block_element_size;
				assert_tag_debug_untracked_jul_11_2011(79, locator_offset_left >= 0);
				assert_tag_debug_untracked_jul_11_2011(81, original_locator_offset==locator_offset_left + next_element_index*exploded_block_element_size);

				out_next_link_in_definition->remaining_locator_offset = locator_offset_left;
				out_next_link_in_definition->element_index = next_element_index;
				out_next_link_in_definition->field = scanner.field();
				out_next_link_in_definition->field_locator_offset = scanner.base_address_offset();
				found = true;
				break;
			}
		}
	}
	return found;
}

bool tag_get_next_link_from_locator_offset(
	c_tag_aggregate_wrapper const &aggregate,
	__int64 locator_offset,
	s_tag_locator_next_link *out_next_link)
{
	assert_tag_debug_untracked_jul_11_2011(102, aggregate.valid());

	s_tag_locator_next_link_in_definition next_link_in_definition;
	bool result = tag_get_next_link_in_definition_from_locator_offset(
		aggregate.get_element_definition(),
		locator_offset,
		&next_link_in_definition);
	if (result)
	{
		out_next_link->remaining_locator_offset = next_link_in_definition.remaining_locator_offset;
		out_next_link->aggregate = c_tag_aggregate_wrapper(
			next_link_in_definition.field,
			offset_pointer(aggregate.get_element_address(), static_cast<long>(next_link_in_definition.field_locator_offset)),
			static_cast<long>(next_link_in_definition.element_index));
		out_next_link->field = next_link_in_definition.field;
	}
	return result;
}

bool tag_get_block_from_offset(
	long tag_index,
	__int64 locator_offset,
	s_tag_block_from_offset_result *result_out)
{
	s_tag_block *root_block;
	bool success = false;
	__int64 block_relative_offset;
	bool has_root = tag_get_root_block_containing_locator_offset(tag_index, locator_offset, &root_block, &block_relative_offset);
	if (has_root)
	{
		success = tag_get_block_from_aggregate_and_offset(
			c_tag_aggregate_wrapper(root_block, 0),
			block_relative_offset,
			result_out);
		if (success)
		{
			result_out->block_locator_offset += locator_offset - block_relative_offset;
		}
	}
	return success;
}

bool tag_get_block_from_aggregate_and_offset(
	c_tag_aggregate_wrapper const &aggregate,
	__int64 locator_offset,
	s_tag_block_from_offset_result *result)
{
	bool success = false;
	assert_tag_debug_untracked_jul_11_2011(151, result);

	if (locator_offset != NONE)
	{
		c_tag_aggregate_wrapper current_aggregate(aggregate);
		bool found_next = false;
		__int64 left_offset = locator_offset;
		__int64 next_parent_offset = 0;
		__int64 parent_offset = 0;

		s_tag_locator_next_link block_link;
		while (tag_get_next_link_from_locator_offset(current_aggregate, left_offset, &block_link))
		{
			__int64 aggregate_field_locator_offset = pointer_distance32(
				current_aggregate.get_element_address(),
				block_link.aggregate.get_external_aggregate());
			vassert_tag_debug_untracked_jul_11_2011(
				177,
				VALID_INDEX(aggregate_field_locator_offset, current_aggregate.get_element_definition()->get_struct_size()),
				"VALID_INDEX(aggregate_field_locator_offset, current_aggregate.get_element_definition()->get_struct_size())");

			found_next = true;
			next_parent_offset = parent_offset + aggregate_field_locator_offset;
			vassert_tag_debug_untracked_jul_11_2011(
				184,
				next_parent_offset - parent_offset < (__int64)current_aggregate.get_element_definition()->get_struct_size(),
				"parent_locator_offset - next_parent_locator_offset_offset<(int64)current_aggregate.get_element_definition()->get_struct_size()");

			__int64 new_parent_locator_offset = locator_offset - block_link.remaining_locator_offset;
			parent_offset = new_parent_locator_offset;
			current_aggregate = block_link.aggregate;
			left_offset = block_link.remaining_locator_offset;
		}

		if (left_offset >= 0 && left_offset <= current_aggregate.get_element_definition()->get_struct_size() - 1)
		{
			result->aggregate = current_aggregate;
			result->block_locator_offset = next_parent_offset;
			result->field_address = offset_pointer(current_aggregate.get_element_address(), static_cast<long>(left_offset));
			result->field_locator_offset = left_offset;
			success = true;
		}
	}
	return success;
}

bool tag_field_locator_exists(
	long tag_index,
	__int64 locator_offset)
{
	bool found = false;
	if (locator_offset != NONE)
	{
		c_tag_aggregate_wrapper target_aggregate(tag_get_root_block(tag_index), 0);
		__int64 remaining_locator = locator_offset;
		s_tag_locator_next_link tag_link;
		while (target_aggregate.valid() && tag_get_next_link_from_locator_offset(target_aggregate, remaining_locator, &tag_link))
		{
			target_aggregate = tag_link.aggregate;
			remaining_locator = tag_link.remaining_locator_offset;
		}
		found = target_aggregate.valid();
	}
	return found;
}

bool address_in_tag_struct(
	void const *struct_address,
	s_tag_struct_definition const *struct_definition,
	void const *address)
{
	return address >= struct_address && address <= offset_pointer(address, struct_definition->get_struct_size());
}

__int64 offset_to_element_field(
	c_tag_aggregate_wrapper const &aggregate,
	void const *address)
{
	vassert_tag_debug_untracked_jul_11_2011(
		274,
		address_in_tag_struct(aggregate.get_element_address(), aggregate.get_element_definition(), address),
		"address_in_tag_struct(aggregate.get_element_address(), aggregate.get_element_definition(), address)");
	return pointer_distance32(aggregate.get_element_address(), address);
}

__int64 tag_block_get_locator_offset_to_child_block_element(
	void const *struct_address,
	s_tag_struct_definition const *struct_definition,
	void const *external_aggregate,
	long element_index)
{
	assert_tag_debug_untracked_jul_11_2011(306, external_aggregate);
	assert_tag_debug_untracked_jul_11_2011(307, address_in_tag_struct(struct_address, struct_definition, external_aggregate));

	__int64 offset = 0;
	offset += struct_definition->get_struct_size();
	c_tag_field_scanner block_scanner(struct_definition, struct_address);
	block_scanner.add_all_external_aggregate_types();
	while (block_scanner.next())
	{
		if (block_scanner.address() != external_aggregate)
		{
			s_tag_struct_definition const *child_definition = tag_field_get_aggregate_definition(block_scanner.field());
			offset += tag_field_get_external_maximum_element_count(block_scanner.field()) * child_definition->get_exploded_struct_size();
		}
		else
		{
			offset += offset_to_first_field_of_external_memory_aggregate(block_scanner.field(), external_aggregate, element_index);
			break;
		}
	}
	vassert_tag_debug_untracked_jul_11_2011(329, block_scanner.address() == external_aggregate, "block_scanner.address()==external_aggregate");
	return offset;
}

__int64 offset_to_first_field_of_external_memory_aggregate(
	s_tag_field const *field,
	void const *external_aggregate,
	long element_index)
{
	vassert_tag_debug_untracked_jul_11_2011(
		292,
		VALID_INDEX(element_index, tag_field_get_external_element_count(field, external_aggregate)),
		"VALID_INDEX(element_index, tag_field_get_external_element_count(field, external_aggregate))");
	s_tag_struct_definition const *struct_definition = tag_field_get_aggregate_definition(field);
	__int64 result = static_cast<__int64>(element_index) * struct_definition->get_exploded_struct_size();
	return result;
}

__int64 tag_update_locator_offset_for_index_resolve(
	__int64 locator_offset,
	void const *struct_address,
	s_tag_struct_definition const *struct_definition,
	c_tag_aggregate_wrapper const *update_input,
	long update_count,
	s_tag_block const *referenced_block)
{
	assert_tag_debug_untracked_jul_11_2011(342, update_input || update_count==0);
	assert_tag_debug_untracked_jul_11_2011(343, struct_definition);
	assert_tag_debug_untracked_jul_11_2011(344, referenced_block);

	__int64 result_offset = locator_offset;
	void const *current_address = struct_address;
	s_tag_struct_definition const *current_definition = struct_definition;

	for (long index = 0; index < update_count; index++)
	{
		c_tag_aggregate_wrapper const *aggregate = &update_input[index];
		result_offset += tag_block_get_locator_offset_to_child_block_element(
			current_address,
			current_definition,
			aggregate->get_external_aggregate(),
			aggregate->get_element_index());
		current_definition = aggregate->get_element_definition();
		current_address = aggregate->get_element_address();
	}

	result_offset += offset_to_element_field(c_tag_aggregate_wrapper(current_address, current_definition), referenced_block);
	return result_offset;
}

__int64 tag_get_locator_offset_to_block_with_parent_block_chain(
	long tag_index,
	c_tag_aggregate_wrapper const *parent_chain,
	long parent_count,
	s_tag_block const *referenced_block)
{
	s_tag_block *root_block = tag_get_root_block(tag_index);
	__int64 result = tag_update_locator_offset_for_index_resolve(
		0,
		root_block->address,
		root_block->definition->struct_definition,
		parent_chain,
		parent_count,
		referenced_block);
	return result;
}

__int64 tag_get_locator_offset_to_block(
	long tag_index,
	s_tag_block const *referenced_block)
{
	return tag_get_locator_offset_to_block_with_parent_block_chain(tag_index, NULL, 0, referenced_block);
}

__int64 tag_aggregate_get_locator_to_element_field(
	c_tag_aggregate_wrapper const &aggregate,
	void const *address)
{
	__int64 offset = 0;
	offset += offset_to_first_field_of_element_of_aggregate(aggregate);
	offset += offset_to_element_field(aggregate, address);
	return offset;
}

__int64 offset_to_first_field_of_element_of_aggregate(
	c_tag_aggregate_wrapper const &aggregate)
{
	__int64 result = aggregate.get_element_locator_offset();
	return result;
}

bool tag_is_field_locator_valid(
	long tag_index,
	__int64 locator_offset,
	void const *address)
{
	s_tag_block *root_block;
	bool valid = false;
	__int64 block_relative_offset;
	bool has_root = tag_get_root_block_containing_locator_offset(tag_index, locator_offset, &root_block, &block_relative_offset);
	if (has_root)
	{
		valid = tag_is_field_locator_valid_relative_to_aggregate(
			c_tag_aggregate_wrapper(root_block, 0),
			block_relative_offset,
			address);
	}
	return valid;
}

bool tag_is_field_locator_valid_relative_to_aggregate(
	c_tag_aggregate_wrapper const &aggregate,
	__int64 locator_offset,
	void const *address)
{
	s_tag_block_from_offset_result lookup_result;
	bool match = tag_get_block_from_aggregate_and_offset(aggregate, locator_offset, &lookup_result);
	bool valid = match && lookup_result.field_address == address;
	return valid;
}

char *build_path_from_locator_offset(
	s_tag_struct_definition const *struct_definition,
	__int64 locator_offset,
	char *path_buffer,
	long buffer_length,
	s_tag_field const **out_field)
{
	assert_tag_debug_untracked_jul_11_2011(441, path_buffer);
	assert_tag_debug_untracked_jul_11_2011(442, buffer_length>0);

	path_buffer[0] = '\0';
	s_tag_struct_definition const *current_definition = struct_definition;
	__int64 path_offset = locator_offset;
	s_tag_locator_next_link_in_definition next_link;
	while (tag_get_next_link_in_definition_from_locator_offset(current_definition, path_offset, &next_link))
	{
		current_definition = tag_field_get_aggregate_definition(next_link.field);
		path_offset = next_link.remaining_locator_offset;
		append_tag_field_name(path_buffer, next_link.field->name, buffer_length);
		csnzappendf(path_buffer, buffer_length, "[%d]", next_link.element_index);
		csnzappendf(path_buffer, buffer_length, "(%I64d).", next_link.remaining_locator_offset);
	}

	c_tag_field_scanner scanner(current_definition, NULL);
	scanner.add_all_scan_types();
	while (scanner.next())
	{
		if (scanner.base_address_offset() == path_offset)
		{
			append_tag_field_name(path_buffer, scanner.name(), buffer_length);
			*out_field = scanner.field();
		}
	}
	return path_buffer;
}

c_tag_aggregate_wrapper::c_tag_aggregate_wrapper(void)
{
	m_type = _tag_aggregate_none;
}

c_tag_aggregate_wrapper::c_tag_aggregate_wrapper(
	s_tag_field const *field,
	void const *address,
	long element_index)
{
	m_type = _tag_aggregate_none;
	assert_tag_debug_untracked_jul_11_2011(488, field);
	assert_tag_debug_untracked_jul_11_2011(489, address);

	switch (field->type)
	{
	case _field_block:
		m_type = _tag_aggregate_block;
		m_aggregate = address;
		m_element_index = element_index;
		break;
	case _field_resource:
		m_type = _tag_aggregate_resource;
		m_aggregate = address;
		m_element_index = element_index;
		break;
	case _field_interop:
		m_type = _tag_aggregate_interop;
		m_aggregate = address;
		m_element_index = element_index;
		break;
	}
}

c_tag_aggregate_wrapper::c_tag_aggregate_wrapper(
	void const *address,
	s_tag_struct_definition const *struct_definition)
{
	m_type = _tag_aggregate_struct;
	assert_tag_debug_untracked_jul_11_2011(526, address);
	assert_tag_debug_untracked_jul_11_2011(527, struct_definition);
	m_aggregate = address;
	m_struct_definition = struct_definition;
}

c_tag_aggregate_wrapper::c_tag_aggregate_wrapper(
	s_tag_block const *block,
	long element_index)
{
	m_type = _tag_aggregate_block;
	assert_tag_debug_untracked_jul_11_2011(540, block);
	vassert_tag_debug_untracked_jul_11_2011(541, VALID_INDEX(element_index, block->count), "VALID_INDEX(element_index, block->count)");
	m_aggregate = block;
	m_element_index = element_index;
}

c_tag_aggregate_wrapper::c_tag_aggregate_wrapper(
	s_tag_resource const *resource)
{
	m_type = _tag_aggregate_resource;
	assert_tag_debug_untracked_jul_11_2011(553, resource);
	assert_tag_debug_untracked_jul_11_2011(554, tag_resource_available(resource));
	m_aggregate = resource;
}

c_tag_aggregate_wrapper::c_tag_aggregate_wrapper(
	s_tag_interop const *interop)
{
	m_type = _tag_aggregate_interop;
	assert_tag_debug_untracked_jul_11_2011(565, interop);
	assert_tag_debug_untracked_jul_11_2011(566, tag_interop_descriptor_exists(interop));
	m_aggregate = interop;
}

c_tag_aggregate_wrapper::c_tag_aggregate_wrapper(
	c_tag_aggregate_wrapper const &other)
{
	*this = other;
}

bool c_tag_aggregate_wrapper::valid(void) const
{
	bool result = false;
	switch (m_type)
	{
	case _tag_aggregate_block:
		result = m_element_index >= 0 && m_element_index < static_cast<s_tag_block const *>(m_aggregate)->count;
		break;
	case _tag_aggregate_resource:
		result = m_element_index == 0 && tag_resource_available(static_cast<s_tag_resource const *>(m_aggregate));
		break;
	case _tag_aggregate_interop:
		result = m_element_index == 0 && tag_interop_descriptor_exists(static_cast<s_tag_interop const *>(m_aggregate));
		break;
	case _tag_aggregate_struct:
		result = m_aggregate != NULL;
		break;
	case _tag_aggregate_none:
		result = false;
		break;
	default:
		halt_tag_debug_untracked_jul_11_2011(609, "unreachable");
		break;
	}
	return result;
}

void const *c_tag_aggregate_wrapper::get_external_aggregate(void) const
{
	void const *result = NULL;
	switch (m_type)
	{
	case _tag_aggregate_block:
		result = m_aggregate;
		break;
	case _tag_aggregate_resource:
		result = m_aggregate;
		break;
	case _tag_aggregate_interop:
		result = m_aggregate;
		break;
	default:
		halt_tag_debug_untracked_jul_11_2011(638, "unreachable");
		break;
	}
	return result;
}

void const *c_tag_aggregate_wrapper::get_element_address(void) const
{
	assert_tag_debug_untracked_jul_11_2011(648, valid());
	void const *result = NULL;
	switch (m_type)
	{
	case _tag_aggregate_block:
		result = tag_block_get_element(static_cast<s_tag_block const *>(m_aggregate), m_element_index);
		break;
	case _tag_aggregate_resource:
		result = tag_resource_get(static_cast<s_tag_resource const *>(m_aggregate));
		break;
	case _tag_aggregate_interop:
		result = tag_interop_descriptor_get(static_cast<s_tag_interop const *>(m_aggregate));
		break;
	case _tag_aggregate_struct:
		result = m_aggregate;
		break;
	default:
		halt_tag_debug_untracked_jul_11_2011(671, "unreachable");
		break;
	}
	return result;
}

s_tag_struct_definition const *c_tag_aggregate_wrapper::get_element_definition(void) const
{
	assert_tag_debug_untracked_jul_11_2011(681, valid());
	s_tag_struct_definition const *result = NULL;
	switch (m_type)
	{
	case _tag_aggregate_block:
		result = static_cast<s_tag_block const *>(m_aggregate)->definition->struct_definition;
		break;
	case _tag_aggregate_resource:
		result = static_cast<s_tag_resource const *>(m_aggregate)->definition->struct_definition;
		break;
	case _tag_aggregate_interop:
		result = static_cast<s_tag_interop const *>(m_aggregate)->definition->get_descriptor_definition();
		break;
	case _tag_aggregate_struct:
		result = m_struct_definition;
		break;
	default:
		halt_tag_debug_untracked_jul_11_2011(704, "unreachable");
		break;
	}
	return result;
}

long c_tag_aggregate_wrapper::get_element_index(void) const
{
	assert_tag_debug_untracked_jul_11_2011(714, valid());
	long result = NONE;
	switch (m_type)
	{
	case _tag_aggregate_block:
		result = m_element_index;
		break;
	case _tag_aggregate_resource:
	case _tag_aggregate_interop:
	case _tag_aggregate_struct:
		result = 0;
		break;
	default:
		halt_tag_debug_untracked_jul_11_2011(731, "unreachable");
		break;
	}
	return result;
}

__int64 c_tag_aggregate_wrapper::get_element_locator_offset(void) const
{
	assert_tag_debug_untracked_jul_11_2011(741, valid());
	__int64 result = NONE;
	switch (m_type)
	{
	case _tag_aggregate_block:
		result = static_cast<s_tag_block const *>(m_aggregate)->definition->struct_definition->get_exploded_struct_size() * static_cast<__int64>(m_element_index);
		break;
	case _tag_aggregate_resource:
	case _tag_aggregate_interop:
		result = 0;
		break;
	default:
		halt_tag_debug_untracked_jul_11_2011(759, "unreachable");
		break;
	}
	return result;
}

__int64 tag_group_get_locator_upper_bound(unsigned long group_tag)
{
	s_tag_group const *group = tag_group_get(group_tag);
	assert_tag_debug_untracked_jul_11_2011(770, group);
	return group->header_block_definition->get_exploded_maximum_block_size();
}

__int64 tag_stream_get_locator_upper_bound(unsigned long stream_tag)
{
	s_tag_stream_definition const *stream_definition = tag_stream_definition_get(stream_tag);
	assert_tag_debug_untracked_jul_11_2011(779, stream_definition);
	return stream_definition->block_definition->get_exploded_maximum_block_size();
}

__int64 tag_group_get_stream_locator_offset(unsigned long group_tag, unsigned long stream_tag)
{
	__int64 offset = NONE;
	assert_tag_debug_untracked_jul_11_2011(789, group_tag!=NONE);
	assert_tag_debug_untracked_jul_11_2011(790, tag_group_get(group_tag));

	if (stream_tag == NONE)
	{
		offset = 0;
	}
	else
	{
		unsigned long stream_tag_array[16];
		c_wrapped_array<unsigned long> stream_tags(stream_tag_array);
		long stream_count;
		if (tag_group_enumerate_stream_definition_tags(group_tag, &stream_tags, &stream_count))
		{
			__int64 current_offset = tag_group_get_locator_upper_bound(group_tag);
			for (long index = 0; index < stream_count; index++)
			{
				if (stream_tags[index] == stream_tag)
				{
					offset = current_offset;
					break;
				}
				else
				{
					current_offset += tag_stream_get_locator_upper_bound(stream_tags[index]);
				}
			}
		}
	}
	return offset;
}

bool tag_get_root_block_containing_locator_offset(
	long tag_index,
	__int64 locator_offset,
	s_tag_block **out_tag_block,
	__int64 *out_block_relative_locator_offset)
{
	assert_tag_debug_untracked_jul_11_2011(829, out_tag_block);
	assert_tag_debug_untracked_jul_11_2011(830, out_block_relative_locator_offset);

	bool success = false;
	unsigned long group_tag = tag_get_group_tag(tag_index);
	__int64 locator_offset_adjustment = tag_group_get_locator_upper_bound(group_tag);
	if (locator_offset >= 0 && locator_offset < locator_offset_adjustment)
	{
		*out_tag_block = tag_get_root_block(tag_index);
		*out_block_relative_locator_offset = locator_offset;
		success = true;
	}
	else if (locator_offset != NONE)
	{
		assert_tag_debug_untracked_jul_11_2011(846, locator_offset>=locator_offset_adjustment);
		unsigned long stream_tag_array[16];
		c_wrapped_array<unsigned long> stream_tags(stream_tag_array);
		long stream_count;
		if (tag_group_enumerate_stream_definition_tags(group_tag, &stream_tags, &stream_count))
		{
			for (long index = 0; index < stream_count; index++)
			{
				__int64 block_size = tag_stream_get_locator_upper_bound(stream_tags[index]);
				if (locator_offset - locator_offset_adjustment >= 0 && locator_offset - locator_offset_adjustment < block_size)
				{
					*out_tag_block = tag_try_and_get_alternate_stream_block(tag_index, stream_tags[index]);
					*out_block_relative_locator_offset = locator_offset - locator_offset_adjustment;
					success = *out_tag_block != NULL;
					break;
				}
				else
				{
					locator_offset_adjustment += block_size;
				}
			}
		}
	}
	return success;
}
