#ifndef __STATIC_STACK_H__
#define __STATIC_STACK_H__
#pragma once

/* ---------- headers */

#include "core\corelib\cseries\cseries_asserts.h"

#pragma push_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\foundation\\baselib/datatypes/static_stack.h"

/* ---------- constants */

/* ---------- definitions */

template<typename t_type, long k_maximum_count>
class c_static_stack
{
public:
    bool valid(long index) const
    {
        assert_tag_debug_untracked_jul_11_2011(22, valid());
        return index >= 0 && index < m_count;
    }

    bool empty(void) const
    {
        assert_tag_debug_untracked_jul_11_2011(23, valid());
        return m_count == 0;
    }

    bool full(void) const
    {
        assert_tag_debug_untracked_jul_11_2011(24, valid());
        return m_count == k_maximum_count;
    }

    long count(void) const
    {
        return m_count;
    }

    void clear(void)
    {
        m_count = 0;
    }

    long push(void)
    {
        assert_tag_debug_untracked_jul_11_2011(33, !full());
        return m_count++;
    }

    t_type * get(long index)
    {
        assert_tag_debug_untracked_jul_11_2011(42, valid(index));
        return &m_elements[index];
    }

    bool valid(void) const
    {
        return m_count >= 0 && m_count <= k_maximum_count;
    }

private:
    long m_count;
    t_type m_elements[k_maximum_count];
};

#pragma pop_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __STATIC_STACK_H__

