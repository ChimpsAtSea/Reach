#pragma once
#ifndef __REFERENCE_COUNT_H__
#define __REFERENCE_COUNT_H__

/* ---------- headers */

#include "core\corelib\cseries\cseries_asserts.h"

#pragma push_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\cseries\\cseries_wrapped.h"

/* ---------- constants */

/* ---------- definitions */

template<typename t_type>
class c_reference_count
{
public:
    void acquire(void);
    void release(void);
    bool locked(void) const;
    bool unlocked(void) const;

private:
    t_type m_reference_count;
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

template<typename t_type>
void c_reference_count<t_type>::acquire(void)
{
    assert_tag_debug_untracked_jul_11_2011(205, m_reference_count>=0);
    assert_tag_debug_untracked_jul_11_2011(206, m_reference_count+1>m_reference_count);
    m_reference_count += 1;
}

template<typename t_type>
void c_reference_count<t_type>::release(void)
{
    assert_tag_debug_untracked_jul_11_2011(215, m_reference_count>0);
    m_reference_count -= 1;
}

#pragma pop_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")

template<typename t_type>
bool c_reference_count<t_type>::locked(void) const
{
    return m_reference_count > 0;
}

template<typename t_type>
bool c_reference_count<t_type>::unlocked(void) const
{
    return m_reference_count == 0;
}

#endif // __REFERENCE_COUNT_H__
