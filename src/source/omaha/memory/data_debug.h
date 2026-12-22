#ifndef __DATA_DEBUG_H__
#define __DATA_DEBUG_H__
#pragma once

/* ---------- headers */

#include "core\corelib\cseries\cseries_asserts.h"
#include "foundation\baselib\datatypes\data_array.h"

#pragma push_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\memory\\data_debug.h"

/* ---------- constants */

/* ---------- definitions */

template<typename t_datum_type>
class c_smart_data_array
{
public:
    operator s_data_array *(void) const { return m_data; }
    s_data_array * operator->(void) { return m_data; }
    s_data_array const * operator->(void) const { return m_data; }

    s_data_array *& get_restricted_data_array_address(void)
    {
        return m_data;
    }

    c_smart_data_array<t_datum_type> & operator=(s_data_array * rhs)
    {
        assert_tag_debug_untracked_jul_11_2011(25, !rhs || sizeof(t_datum_type)==rhs->size);
        m_data = rhs;
        return *this;
    }

private:
    s_data_array * m_data;
};

#pragma pop_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __DATA_DEBUG_H__
