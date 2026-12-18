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
struct s_static_array
{
    static long get_count(void)
    {
        return k_element_count;
    }

    typedef long int32;

    template<typename t_index>
    t_type & operator[](t_index index)
    {
        assert_tag_debug_untracked_jul_11_2011(31, valid(index));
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

/* ---------- globals */

/* ---------- public code */

#endif // __STATIC_ARRAY_H__

