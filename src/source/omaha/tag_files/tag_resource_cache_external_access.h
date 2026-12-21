#pragma once
#ifndef __TAG_RESOURCE_CACHE_EXTERNAL_ACCESS_H__
#define __TAG_RESOURCE_CACHE_EXTERNAL_ACCESS_H__

/* ---------- headers */

#include "omaha\memory\wrapped_arrays.h"

/* ---------- constants */

/* ---------- definitions */

/* ---------- prototypes */

extern long tag_resource_cache_make_internal_handle(long handle, bool optional);
extern long tag_resource_cache_handle_get_external_handle(long handle);
extern bool tag_resource_cache_handle_is_optional(long handle);
extern bool bit_vector_is_subset_of(c_wrapped_flags const & subset, c_wrapped_flags const & superset);

/* ---------- globals */

/* ---------- public code */

#endif // __TAG_RESOURCE_CACHE_EXTERNAL_ACCESS_H__

