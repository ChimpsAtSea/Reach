#ifndef __STATIC_ARRAY_H__
#define __STATIC_ARRAY_H__
#pragma once

/* ---------- headers */

#include "core\corelib\cseries\cseries_asserts.h"

#pragma push_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\foundation\\baselib/datatypes/static_array.h"

/* ---------- constants */

/* ---------- definitions */

template<typename t_type, long k_element_count>
class s_static_array
{
public:
    static long get_count(void)
    {
        return k_element_count;
    }

    static unsigned int get_element_size(void)
    {
        return sizeof(t_type);
    }

    unsigned int get_total_element_size(void) const
    {
        return k_element_count * sizeof(t_type);
    }

    t_type const * get_elements(void) const
    {
        return m_elements;
    }

    t_type * get_elements(void)
    {
        return m_elements;
    }

    t_type * begin(void)
    {
        return m_elements;
    }

    t_type * end(void)
    {
        return m_elements + k_element_count;
    }

    t_type const * begin(void) const
    {
        return m_elements;
    }

    t_type const * end(void) const
    {
        return m_elements + k_element_count;
    }

    void set_all(t_type const & value)
    {
        for (long index = 0; index < k_element_count; index++)
        {
            m_elements[index] = value;
        }
    }

    void set_memory(long value)
    {
        if ((k_element_count * sizeof(t_type)) >= 4096 || (k_element_count * sizeof(t_type)) % sizeof(unsigned long) != 0)
        {
            memset_big_crossplatform_internal(m_elements, value, k_element_count * sizeof(t_type));
        }
        else if (!pointer_is_aligned(m_elements, 2) || ((k_element_count * sizeof(t_type)) % sizeof(unsigned long) != 0))
        {
            memset_big_crossplatform_internal(m_elements, value, k_element_count * sizeof(t_type));
        }
        else
        {
            unsigned long word_count = (k_element_count * sizeof(t_type)) / sizeof(unsigned long);
            unsigned long byte_val = value;
            unsigned long fill_word = (byte_val << 24) | (byte_val << 16) | (byte_val << 8) | byte_val;
            for (unsigned long word_index = 0; word_index < (k_element_count * sizeof(t_type)) / sizeof(unsigned long); word_index++)
            {
                reinterpret_cast<unsigned long *>(m_elements)[word_index] = fill_word;
            }
        }
    }

    typedef long int32;

    template<typename t_index>
    t_type & operator[](t_index index)
    {
        assert_tag_debug_untracked_jul_11_2011(31, valid(index));
        return m_elements[index];
    }

    template<typename t_index>
    t_type const & operator[](t_index index) const
    {
        assert_tag_debug_untracked_jul_11_2011(30, valid(index));
        return m_elements[index];
    }

    template<>
    t_type & operator[](bool index)
    {
        assert_tag_debug_untracked_jul_11_2011(38, valid(static_cast<int32>(index)));
        return m_elements[index];
    }

    template<typename t_index>
    static bool valid(t_index index)
    {
        return index >= 0 && index < k_element_count;
    }

    t_type m_elements[k_element_count];
};

#pragma pop_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")

/* ---------- prototypes */

#ifndef __CSERIES_MEMORY_H__
extern void * memset_big_crossplatform_internal(void * destination, int c, size_t size);
extern bool pointer_is_aligned(void const * pointer, long alignment_bits);
#endif

/* ---------- globals */

/* ---------- public code */

#endif // __STATIC_ARRAY_H__

