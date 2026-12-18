#pragma once
#ifndef __FILE_SYNCHRONOUS_UTILITIES_H__
#define __FILE_SYNCHRONOUS_UTILITIES_H__

/* ---------- headers */

#include "omaha\cseries\cseries.h"
#include "core\corelib\cseries\cseries_asserts.h"
#include "core\corelib\cseries\cseries_macros.h"
#include "core\corelib\cseries\cseries_memory.h"
#include "foundation\baselib\datatypes\flags.h"
#include "foundation\baselib\datatypes\static_string.h"
#include "foundation\baselib\files\file_errors.h"
#include "foundation\baselib\files\file_path.h"
#include "foundation\baselib\files\file_synchronous_io.h"
#include "foundation\baselib\memory\allocation_interface.h"

/* ---------- constants */

/* ---------- definitions */

/* ---------- prototypes */

template<typename t_type>
t_type int_min(t_type const & a, t_type const & b)
{
    return a < b ? a : b;
}

extern bool file_delete(c_file_path const * path);
extern bool file_is_readable(c_file_path const * path);
extern bool file_create_parent_directories(c_file_path const * path);
extern bool file_read_into_memory(c_file_path const * path, c_allocation_interface * allocator, unsigned int extra_padding_size, void ** out_buffer, unsigned int * out_total_size, unsigned int * out_buffer_size);
extern bool file_read_into_buffer(c_file_path const * path, void * buffer, unsigned int buffer_size, unsigned int * out_bytes_read, unsigned int * out_file_size);
extern bool file_trim(c_file_path const * path, unsigned int trim_size);
extern bool file_trim_fast(c_file_path const * path, unsigned int trim_size, void * working_buffer, unsigned int working_buffer_size);
extern bool directory_create_and_delete_contents(c_file_path const * path);
extern bool directory_create_recursive(c_file_path const * path);
extern bool directory_copy_recursive(c_file_path const * source_path, c_file_path const * destination_path, e_file_overwrite_mode overwrite_mode);
extern long find_files(s_flags<e_find_files_flags, unsigned long, 3> flags, c_file_path const * path, char const * extension, long maximum_result_count, c_file_path * out_results);

/* ---------- globals */

/* ---------- public code */

#endif // __FILE_SYNCHRONOUS_UTILITIES_H__

