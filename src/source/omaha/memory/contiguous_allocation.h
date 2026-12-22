#pragma once
#ifndef __CONTIGUOUS_ALLOCATION_H__
#define __CONTIGUOUS_ALLOCATION_H__

/* ---------- headers */

#include "omaha\memory\data_debug.h"
#include "omaha\memory\wrapped_arrays.h"
#include "omaha\memory\wrapped_data_array.h"

/* ---------- constants */

/* ---------- definitions */

class c_allocation_interface;

struct s_allocation_description_holder
{
	s_allocation_description_holder(void);
	s_allocation_description_holder(s_allocation_description_holder const & other);
	long m_unknown0;
	unsigned char m_data[32];
};

class c_raw_storage_buffer_iterator
{
public:
	void * get_array_elements_explicit(unsigned long element_size, long alignment_bits, long count);

	template<typename t_element>
	t_element * get_array_elements(long count)
	{
		t_element * result = count == 0 ? NULL : static_cast<t_element *>(get_array_elements_explicit(sizeof(t_element), (__alignof(t_element) >= 16 ? 4 : (__alignof(t_element) >= 8 ? 3 : 2)), count));
		return result;
	}

	template<template<typename> class t_array, typename t_element>
	void set_wrapped_array(t_array<t_element> & array, long count)
	{
		t_element * elements = get_array_elements<t_element>(count);
		array.set_elements(elements, count);
	}
};

class c_allocation_description
{
public:
	c_allocation_description(void);
	virtual unsigned long get_unaligned_size(void) const = 0;
	virtual unsigned long get_alignment_bits(void) const = 0;
	virtual void assign_storage(c_raw_storage_buffer_iterator & iterator) const = 0;
};

template<typename t_element>
unsigned long get_total_unaligned_raw_size(long count)
{
	return (sizeof(t_element) * count) + (1 << (__alignof(t_element) >= 16 ? 4 : (__alignof(t_element) >= 8 ? 3 : 2))) - 1;
}

template<typename t_element>
class c_wrapped_array_allocation_description :
	public c_allocation_description
{
public:
	c_wrapped_array_allocation_description(c_wrapped_array<t_element> & array, unsigned long count) :
		m_array(array),
		m_count(count)
	{
	}

	virtual unsigned long get_unaligned_size(void) const
	{
		unsigned long size = get_total_unaligned_raw_size<t_element>(m_count);
		return size;
	}

	virtual unsigned long get_alignment_bits(void) const
	{
		return (__alignof(t_element) >= 16 ? 4 : (__alignof(t_element) >= 8 ? 3 : 2));
	}

	virtual void assign_storage(c_raw_storage_buffer_iterator & iterator) const
	{
		iterator.set_wrapped_array(m_array, m_count);
	}

private:
	c_wrapped_array<t_element> & m_array;
	unsigned long m_count;
};

class c_wrapped_flags_allocation_description :
	public c_allocation_description
{
public:
	c_wrapped_flags_allocation_description(c_wrapped_flags & flags, unsigned long bit_count);
	virtual unsigned long get_unaligned_size(void) const;
	virtual unsigned long get_alignment_bits(void) const;
	virtual void assign_storage(c_raw_storage_buffer_iterator & iterator) const;

private:
	c_wrapped_flags & m_flags;
	unsigned long m_bit_count;
};

template<typename t_description>
s_allocation_description_holder make_into_description_holder(t_description description)
{
	s_allocation_description_holder result;
	memset(result.m_data, 0, 32);
	memcpy(result.m_data, &description, sizeof(t_description));
	return result;
}

template<typename t_element>
s_allocation_description_holder make_allocation_description(c_wrapped_array<t_element> & array, unsigned long count)
{
	return make_into_description_holder(c_wrapped_array_allocation_description<t_element>(array, count));
}

/* ---------- prototypes */

extern s_allocation_description_holder make_allocation_description(c_basic_buffer<void> & buffer, unsigned long size, unsigned long alignment_bits);
extern s_allocation_description_holder make_allocation_description(c_wrapped_flags & flags, unsigned long bit_count);
extern s_allocation_description_holder make_allocation_description(s_data_array *& data_array, char const * file, long line, char const * name, long maximum_count, long size, long alignment_bits);

template<typename t_datum>
s_allocation_description_holder make_allocation_description(c_smart_data_array<t_datum> & data_array, char const * file, long line, char const * name, long maximum_count)
{
	return make_allocation_description(data_array.get_restricted_data_array_address(), file, line, name, maximum_count, sizeof(t_datum), 2);
}

template<typename t_datum>
s_allocation_description_holder make_allocation_description(c_wrapped_data_array<t_datum> & data_array, char const * file, long line, char const * name, long maximum_count)
{
	return make_allocation_description(data_array.get_data_array_reference(), file, line, name, maximum_count, sizeof(t_datum), 2);
}

extern bool allocate_list_contiguous(char const * file, long line, c_allocation_interface * allocator, c_wrapped_array<s_allocation_description_holder> descriptions, char const * name, void ** out_allocation, unsigned long * out_size);

/* ---------- globals */

/* ---------- public code */

#endif // __CONTIGUOUS_ALLOCATION_H__
