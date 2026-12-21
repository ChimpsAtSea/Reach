#ifndef __CSERIES_WRAPPED_H__
#define __CSERIES_WRAPPED_H__
#pragma once

/* ---------- headers */

#include "core\corelib\cseries\cseries_asserts.h"

/* ---------- constants */

/* ---------- definitions */

#pragma push_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\cseries\\cseries_wrapped.h"

template<typename t_type, t_type failure_value>
class c_status_value
{
public:
	c_status_value(t_type const & t) :
		m_value(t)
	{
	}

	t_type & operator=(t_type const & t)
	{
		assert_tag_debug_untracked_jul_11_2011(305, t!=failure_value);
		m_value = t;
		return *this;
	}

	operator t_type &(void)
	{
		return m_value;
	}

private:
	t_type m_value;
};

#pragma pop_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __CSERIES_WRAPPED_H__

