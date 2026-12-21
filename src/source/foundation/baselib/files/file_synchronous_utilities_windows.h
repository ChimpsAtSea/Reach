#pragma once
#ifndef __FILE_SYNCHRONOUS_UTILITIES_WINDOWS_H__
#define __FILE_SYNCHRONOUS_UTILITIES_WINDOWS_H__

/* ---------- headers */

#include <xtl.h>

#include "core\corelib\cseries\cseries_asserts.h"
#include "core\corelib\cseries\cseries_events.h"
#include "core\corelib\cseries\cseries_string.h"
#include "foundation\baselib\datatypes\flags.h"
#include "foundation\baselib\datatypes\static_array.h"
#include "foundation\baselib\datatypes\static_string.h"
#include "foundation\baselib\files\file_errors.h"
#include "foundation\baselib\files\file_path.h"
#include "foundation\baselib\files\file_synchronous_io.h"
#include "foundation\baselib\files\file_time_windows.h"

/* ---------- constants */

/* ---------- definitions */

enum e_file_overwrite_mode
{
    _file_overwrite_never = 0,
    _file_overwrite_always = 1,
};

/* ---------- prototypes */

extern "C"
{
    void * csmemset(void * buffer, int c, unsigned int size);
    void * csmemcpy(void * destination, void const * source, unsigned int size);
}

extern bool file_create_parent_directories(c_file_path const * path);

extern bool file_exists(c_file_path const * path);
extern bool file_is_read_only(c_file_path const * path);
extern bool file_set_read_only(c_file_path const * path, bool read_only);
extern bool file_get_size(c_file_path const * path, unsigned int * out_size);
extern bool file_create(c_file_path const * path, e_file_overwrite_mode overwrite_mode);
extern bool file_delete(c_file_path const * path);
extern bool file_rename(c_file_path const * path, char const * new_name);
extern bool file_copy(c_file_path const * source_path, c_file_path const * destination_path, e_file_overwrite_mode overwrite_mode);
extern bool file_move(c_file_path const * source_path, c_file_path const * destination_path, e_file_overwrite_mode overwrite_mode);
extern bool file_build_temporary_path(char const * prefix, c_file_path * out_path);
extern bool directory_exists(c_file_path const * path);
extern bool directory_create(c_file_path const * path);
extern bool directory_delete_recursive(c_file_path const * path);
extern bool directory_rename(c_file_path const * path, char const * new_name);
extern bool directory_move(c_file_path const * source_path, c_file_path const * destination_path, e_file_overwrite_mode overwrite_mode);
extern void find_files_start(s_flags<e_find_files_flags, unsigned long, 3> flags, c_file_path const * directory, char const * search_spec, s_find_files_data * state);
extern void find_files_end(s_find_files_data * state);
extern bool find_files_next(s_find_files_data * state, c_file_path * out_path, s_file_time * out_modification_time);

/* ---------- globals */

extern char const * const k_find_files_default_search_spec;

/* ---------- public code */

#endif // __FILE_SYNCHRONOUS_UTILITIES_WINDOWS_H__
