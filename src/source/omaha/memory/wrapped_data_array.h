#ifndef __WRAPPED_DATA_ARRAY_H__
#define __WRAPPED_DATA_ARRAY_H__
#pragma once

/* ---------- headers */

#include "core\corelib\cseries\cseries_asserts.h"
#include "foundation\baselib\datatypes\data_array.h"
#include "omaha\memory\data_debug.h"

#pragma push_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\memory\\wrapped_data_array.h"

/* ---------- constants */

/* ---------- definitions */

template<typename t_datum_type>
class c_wrapped_data_array
{
public:
    void initialize(s_data_array * data)
    {
        m_data_array = data;
        assert_tag_debug_untracked_jul_11_2011(18, sizeof(t_datum_type)==m_data_array->size);
    }

    void dispose(void)
    {
        data_dispose((s_data_array *)m_data_array, __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 19);
    }

    t_datum_type const * try_to_get(long datum_index) const
    {
        return (t_datum_type const *)datum_try_and_get((s_data_array *)m_data_array, datum_index);
    }

    t_datum_type * get_mutable(long datum_index)
    {
        return (t_datum_type *)datum_get((s_data_array *)m_data_array, datum_index);
    }

    t_datum_type const * get(long datum_index) const
    {
        return (t_datum_type const *)datum_get((s_data_array *)m_data_array, datum_index);
    }

    operator s_data_array *(void)
    {
        return m_data_array;
    }

    s_data_array const * get_data(void) const
    {
        return m_data_array;
    }

    s_data_array *& get_restricted_data_array_address(void)
    {
        return m_data_array.get_restricted_data_array_address();
    }

    s_data_array *& get_data_array_reference(void)
    {
        return m_data_array.get_restricted_data_array_address();
    }

private:
    c_smart_data_array<t_datum_type> m_data_array;
};

#pragma pop_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __WRAPPED_DATA_ARRAY_H__
