#pragma once
#ifndef __FILE_SYNCHRONOUS_IO_H__
#define __FILE_SYNCHRONOUS_IO_H__

/* ---------- headers */

#include "foundation\baselib\datatypes\flags.h"
#include "foundation\baselib\files\file_errors.h"
#include "foundation\baselib\files\file_path.h"

/* ---------- constants */

enum e_file_open_flags
{
    _file_open_read_bit = 0,
    _file_open_write_bit = 1,
    k_num_file_open_flags = 8
};

enum e_find_files_flags
{
    _find_files_recursive_bit = 0,
    _find_files_files_bit = 1,
    _find_files_directories_bit = 2,
    k_num_find_files_flags = 3
};

enum e_file_open_result
{
    _file_open_succeeded = 0,
};

enum e_file_overwrite_mode;

/* ---------- definitions */

struct s_file_accessor
{
    unsigned char data[268];
};

struct s_find_files_data
{
    unsigned char data[976];
};

struct s_file_time;

/* ---------- prototypes */

extern e_file_open_result file_open(c_file_path const * path, c_flags_zero_init<e_file_open_flags, unsigned long, 8> flags, e_file_error_mode error_mode, s_file_accessor * out_file);
extern bool file_close(s_file_accessor * file);
extern unsigned int file_get_eof(s_file_accessor * file);
extern bool file_set_eof(s_file_accessor * file, unsigned int size);
extern bool file_read(s_file_accessor * file, unsigned int size, e_file_error_mode error_mode, void * buffer);
extern bool file_read_from_position(s_file_accessor * file, unsigned int position, unsigned int size, e_file_error_mode error_mode, void * buffer);
extern bool file_write_to_position(s_file_accessor * file, unsigned int position, unsigned int size, e_file_error_mode error_mode, void const * buffer);
extern bool file_copy(c_file_path const * source, c_file_path const * dest, e_file_overwrite_mode mode);
extern bool file_set_read_only(c_file_path const * path, bool read_only);
extern bool directory_exists(c_file_path const * path);
extern bool directory_create(c_file_path const * path);
extern void find_files_start(s_flags<e_find_files_flags, unsigned long, 3> flags, c_file_path const * path, char const * extension, s_find_files_data * data);
extern bool find_files_next(s_find_files_data * data, c_file_path * out_path, s_file_time * out_time);
extern void find_files_end(s_find_files_data * data);

/* ---------- globals */

extern char const * k_file_directory_string;

/* ---------- public code */

#endif // __FILE_SYNCHRONOUS_IO_H__

