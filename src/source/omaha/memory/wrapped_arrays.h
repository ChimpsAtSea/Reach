#ifndef __WRAPPED_ARRAYS_H__
#define __WRAPPED_ARRAYS_H__
#pragma once

/* ---------- headers */

#include <algorithm>

#include "core\corelib\cseries\cseries_asserts.h"

extern long pointer_distance32(void const * p0, void const * p1);

#pragma push_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\memory\\wrapped_arrays.h"

/* ---------- constants */

/* ---------- definitions */

template<typename t_super>
class c_recursive_template_pattern
{
public:
	t_super *get_super_class(void)
	{
		return static_cast<t_super *>(this);
	}

	t_super const *get_super_class(void) const
	{
		return static_cast<t_super const *>(this);
	}
};

template<typename t_interface, typename t_element>
class c_array_operator_interface :
	public c_recursive_template_pattern<t_interface>
{
public:
	t_element &operator[](long index)
	{
#line 36
		assert_tag_debug_untracked_jul_11_2011(36, valid_index(index));
		return get_super_class()->begin()[index];
	}

	t_element const &operator[](long index) const
	{
		assert_tag_debug_untracked_jul_11_2011(42, valid_index(index));
		return get_super_class()->begin()[index];
	}

	t_element *begin(void)
	{
		return get_super_class()->begin();
	}

	t_element const *begin(void) const
	{
		return get_super_class()->begin();
	}

	t_element *end(void)
	{
		return get_super_class()->end();
	}

	void set_all(t_element const &value)
	{
		std::fill(begin(), end(), value);
	}

	t_element *get_element(long index)
	{
		assert_tag_debug_untracked_jul_11_2011(68, valid_index(index));
		return &begin()[index];
	}

	t_element *get_elements(void);

	long count(void) const
	{
		return get_super_class()->count();
	}

	bool valid_index(long index) const
	{
		return static_cast<unsigned long>(index) < static_cast<unsigned long>(count());
	}
};

template<typename t_element>
class c_wrapped_array_no_init :
	public c_array_operator_interface<c_wrapped_array_no_init<t_element>, t_element>
{
public:
	t_element *begin(void)
	{
		return m_elements;
	}

	t_element const *begin(void) const
	{
		return m_elements;
	}

	t_element *end(void)
	{
		return m_elements + m_count;
	}

	long count(void) const
	{
		return m_count;
	}

	void set_elements(t_element *elements, long element_count)
	{
		assert_tag_debug_untracked_jul_11_2011(233, element_count>=0);
		m_elements = elements;
		m_count = element_count;
	}

	void clear(void)
	{
		set_elements(NULL, 0);
	}

protected:
	long m_count;
	t_element *m_elements;
};

template<typename t_element>
class c_wrapped_array :
	public c_wrapped_array_no_init<t_element>
{
public:
	c_wrapped_array(void)
	{
		set_elements(NULL, 0);
	}

	c_wrapped_array(t_element *elements, long element_count)
	{
		set_elements(elements, element_count);
	}

	template<long k_count>
	c_wrapped_array(t_element (&elements)[k_count])
	{
		set_elements(elements, k_count);
	}
};

template<typename t_interface, typename t_element>
class c_resizeable_array_operator_interface :
	public c_array_operator_interface<t_interface, t_element>
{
public:
	t_element &new_element(void)
	{
		return add_element();
	}

	t_element &add_element(void)
	{
		long new_index = new_element_index();
		assert_tag_debug_untracked_jul_11_2011(128, valid_index(new_index));
		t_element &result = *get_element(new_index);
		return result;
	}

	long new_element_index(void)
	{
		return get_super_class()->new_element_index();
	}

private:
	t_interface *get_super_class(void)
	{
		return static_cast<t_interface *>(this);
	}
};

template<typename t_element>
class c_fixed_sized_dynamic_array :
	public c_resizeable_array_operator_interface<c_fixed_sized_dynamic_array<t_element>, t_element>
{
public:
	c_fixed_sized_dynamic_array(void)
	{
		m_count = 0;
	}

	void initialize(c_wrapped_array<t_element> const &storage, long initial_count)
	{
		m_storage = storage;
		m_count = initial_count;
	}

	t_element *begin(void)
	{
		return m_storage.begin();
	}

	t_element *end(void)
	{
		return begin() + m_count;
	}

	long get_maximum_count(void) const
	{
		return m_storage.count();
	}

	bool full(void) const
	{
		return m_storage.count() == m_count;
	}

	long count(void) const
	{
		return m_count;
	}

	long new_element_index(void)
	{
		long new_index = m_count;
		assert_tag_debug_untracked_jul_11_2011(392, m_storage.valid_index(new_index));
		m_count++;
		return new_index;
	}

private:
	c_wrapped_array<t_element> m_storage;
	long m_count;
};

template<typename t_type>
class c_basic_buffer
{
public:
	class c_basic_buffer_checked_caster
	{
	public:
		template<typename t_cast_type>
		operator t_cast_type *(void)
		{
			return m_buffer->get_as_type<t_cast_type>();
		}

	private:
		c_basic_buffer<t_type> * m_buffer;
	};

	class c_basic_buffer_checked_caster_const
	{
	public:
		template<typename t_cast_type>
		operator t_cast_type const *(void)
		{
			return m_buffer->get_as_type<t_cast_type const>();
		}

	private:
		c_basic_buffer<t_type> const * m_buffer;
	};

	c_basic_buffer(void);
	c_basic_buffer(t_type * start, t_type * end)
	{
		m_data = start;
		m_size = pointer_distance32(start, end);
#line 588
		assert_tag_debug_untracked_jul_11_2011(588, start<=end);
	}
	c_basic_buffer(t_type * buffer, unsigned long size);
	c_basic_buffer(c_basic_buffer<t_type> buffer, unsigned long offset, unsigned long size);
	template<typename t_other_type> c_basic_buffer(c_basic_buffer<t_other_type> const & other);
	c_basic_buffer_checked_caster checked_cast(void);
	c_basic_buffer_checked_caster_const checked_cast(void) const;
	void set_buffer(t_type * buffer, unsigned long size);
	t_type * begin(void) const;
	bool empty(void) const;
	unsigned long size(void) const;
	t_type * get_range(unsigned long offset, unsigned long size);
	t_type const * get_range(unsigned long offset, unsigned long size) const;

	template<typename T>
	T * get_as_type(void)
	{
#line 749
		assert_tag_debug_untracked_jul_11_2011(749, size()==sizeof(T));
		return get_as_type_from_offset<T>(0);
	}

	template<typename T>
	T * get_as_type(void) const
	{
#line 755
		assert_tag_debug_untracked_jul_11_2011(755, size()==sizeof(T));
		return get_as_type_from_offset<T>(0);
	}

	template<typename T>
	T * get_as_type_array(unsigned long count)
	{
		assert_tag_debug_untracked_jul_11_2011(761, size()==sizeof(T)*count);
		return static_cast<T *>(get_range(0, sizeof(T) * count));
	}

	template<typename t_cast_type>
	t_cast_type * get_as_type_from_offset(unsigned long offset)
	{
		return static_cast<t_cast_type *>(get_range(offset, sizeof(t_cast_type)));
	}

	template<typename t_cast_type>
	t_cast_type * get_as_type_from_offset(unsigned long offset) const
	{
		return static_cast<t_cast_type *>(get_range(offset, sizeof(t_cast_type)));
	}

private:
	t_type * m_data;
	unsigned long m_size;
};

#define k_int32_bits 32
#define k_int32_bits_bits 5
typedef long int32;

template<typename t_interface>
class c_bit_vector_operator_interface :
	public c_recursive_template_pattern<t_interface>
{
public:
	void clear(void);
	void set(long index, bool value);
	bool test(long index) const;
	long bit_count(void) const;
};

class c_wrapped_flags :
	public c_bit_vector_operator_interface<c_wrapped_flags>
{
public:
	long bit_count(void) const;
	void set_bits(void * bits, unsigned long max_bit_count);
	inline void set_bits(c_basic_buffer<void> storage, unsigned long max_bit_count)
	{
		assert_tag_debug_untracked_jul_11_2011(1236, storage.size()>=(((((max_bit_count)+(k_int32_bits-1))>>k_int32_bits_bits))*sizeof(int32)));
		m_bit_storage = storage.begin();
		m_bit_count = max_bit_count;
	}

private:
	void * m_bit_storage;
	long m_bit_count;
};

#pragma pop_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")

/* ---------- prototypes */

class c_allocation_interface;

extern c_basic_buffer<void> allocate_scratch_buffer(c_allocation_interface * allocator, unsigned long size);
extern void free_scratch_buffer(c_allocation_interface * allocator, c_basic_buffer<void> * buffer);

/* ---------- globals */

/* ---------- public code */

template<typename t_element>
c_wrapped_array<t_element> make_wrapped_array(t_element * elements, long element_count)
{
	return c_wrapped_array<t_element>(elements, element_count);
}

template<typename t_element>
c_wrapped_array<t_element> allocate_wrapped_array(c_allocation_interface * allocator, unsigned long element_count)
{
	c_basic_buffer<void> buffer = allocate_scratch_buffer(allocator, sizeof(t_element) * element_count);
	return make_wrapped_array(buffer.get_as_type_array<t_element>(element_count), element_count);
}

template<typename t_element>
void free_wrapped_array(c_allocation_interface * allocator, c_wrapped_array<t_element> * array)
{
	c_basic_buffer<void> buffer(array->begin(), array->end());
	free_scratch_buffer(allocator, &buffer);
	array->clear();
}

#endif // __WRAPPED_ARRAYS_H__

