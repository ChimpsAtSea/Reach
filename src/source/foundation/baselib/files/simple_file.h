#pragma once
#ifndef __SIMPLE_FILE_H__
#define __SIMPLE_FILE_H__

/* ---------- headers */

#include "omaha\cseries\cseries.h"
#include "core\corelib\cseries\cseries_macros.h"
#include "foundation\baselib\files\file_path.h"
#include "foundation\baselib\files\file_errors.h"
#include <stdio.h>
#include <stdarg.h>

/* ---------- constants */

#ifndef TEST_BIT
#define TEST_BIT(flags, bit) ((flags) & FLAG(bit))
#endif
#ifndef SET_FLAG
#define SET_FLAG(flags, bit, value) ((value) ? ((flags) |= FLAG(bit)) : ((flags) &= ~FLAG(bit)))
#endif

/* ---------- definitions */

enum e_simple_file_open_flags
{
    _simple_file_open_binary_bit = 0,
    _simple_file_open_read_bit,
    _simple_file_open_write_bit,
    _simple_file_open_write_append_bit,
    _simple_file_open_write_allow_read_bit,
    _simple_file_open_silent_bit,
    _simple_file_open_delete_on_close_bit,
};

enum e_simple_file_flags
{
    _simple_file_reading_bit = 0,
    _simple_file_writing_bit,
    _simple_file_silent_bit,
    _simple_file_delete_on_close_bit,
};

class c_simple_file
{
public:
    c_simple_file(void);
    c_simple_file(char const * filename);
    c_simple_file(c_file_path const * path);
    ~c_simple_file(void);

    e_file_error_mode get_error_mode(void) const;
    bool is_silent(void) const;
    void set_debug_filename(char const * filename);
    void set_path(c_file_path const * path);
    bool is_open(void) const { return m_file_handle != NULL; }
    bool open(long flags);
    void close(void);
    unsigned int get_position(void);
    bool set_position(unsigned int position);
    bool set_position_eof(void);
    bool at_eof(void);
    void flush(void);
    void print(char const * string);
    void printf(char const * format, ...);
    void vprintf(char const * format, va_list list);
    bool read(unsigned int size, void * buffer);
    bool write(unsigned int size, void const * buffer);
    bool read_from_position(unsigned int position, unsigned int size, void * buffer);
    bool write_to_position(unsigned int position, unsigned int size, void const * buffer);

private:
    long m_flags;
    c_file_path m_file_path;
    FILE * m_file_handle;
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __SIMPLE_FILE_H__

