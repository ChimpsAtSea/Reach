#ifndef __STATIC_BITARRAY_H__
#define __STATIC_BITARRAY_H__
#pragma once

/* ---------- headers */

#include "core\corelib\cseries\cseries_asserts.h"
#include "omaha\cseries\cseries.h"

#pragma push_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\foundation\\baselib/datatypes/static_bitarray.h"

/* ---------- constants */

/* ---------- definitions */

template<long k_bit_count>
class s_static_bitarray
{
public:
    unsigned long m_storage[(k_bit_count + 31) >> 5];

    void clear(void)
    {
        csmemset(m_storage, 0, sizeof(m_storage));
    }

    bool test(long index) const
    {
        return (m_storage[index >> 5] & (1 << (index & 0x1F))) != 0;
    }

    void set(long index, bool value)
    {
        if (value)
        {
            m_storage[index >> 5] |= (1 << (index & 0x1F));
        }
        else
        {
            m_storage[index >> 5] &= ~(1 << (index & 0x1F));
        }
    }

    template<typename t_index>
    bool const operator[](t_index index) const
    {
        assert_tag_debug_untracked_jul_11_2011(32, valid(index));
        return test(index);
    }

    template<typename t_index>
    static bool valid(t_index index)
    {
        return index >= 0 && index < k_bit_count;
    }
};

#pragma pop_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __STATIC_BITARRAY_H__
