#pragma once
#ifndef __FILE_ERRORS_H__
#define __FILE_ERRORS_H__

/* ---------- headers */

#include "foundation\baselib\files\file_path.h"

/* ---------- constants */

/* ---------- definitions */

enum e_file_error_mode
{
    _file_error_normal = 0,
    _file_error_silent = 1,
};

/* ---------- prototypes */

void file_utility_error(char const * function_name, e_file_error_mode error_mode, c_file_path const * path1, c_file_path const * path2);

/* ---------- globals */

/* ---------- public code */

#endif // __FILE_ERRORS_H__

