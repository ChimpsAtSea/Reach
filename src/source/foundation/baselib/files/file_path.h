#pragma once
#ifndef __FILE_PATH_H__
#define __FILE_PATH_H__

/* ---------- headers */

#include "foundation\baselib\datatypes\flags.h"
#include "foundation\baselib\datatypes\static_string.h"

/* ---------- constants */

#ifndef TEST_BIT
#define TEST_BIT(flags, bit) ((flags) & FLAG(bit))
#endif

enum e_file_location
{
    k_file_location_invalid = -1,
    k_file_location_count = 5,
};

enum
{
    k_maximum_filename_length = 256,
};

enum e_file_path_get_flags
{
    _file_path_get_directory_bit = 0,
    _file_path_get_parent_directory_bit = 1,
    _file_path_get_filename_bit = 2,
    _file_path_get_extension_bit = 3,
    _file_path_get_location_relative_bit = 4,
};

/* ---------- definitions */

class c_file_path
{
public:
    enum e_file_path_flags
    {
        _file_path_has_filename_bit = 0,
        k_file_path_flags_count = 1,
    };

    void clear(void);
    void set_root(e_file_location location);
    void set_file_path(e_file_location location, char const * path);
    void set_directory_path(e_file_location location, char const * path);
    void copy(c_file_path const * source);
    bool is_directory(void) const;
    bool is_equal(c_file_path const * path) const;
    e_file_location get_location(void) const;
    char const * get_filename_direct(void) const;
    void add_directory(char const * directory);
    void remove_directory(void);
    void set_filename(char const * name);
    void remove_filename(void);

    template<long k_maximum_count>
    char * get_full_path(s_static_string<k_maximum_count> * buffer) const;
    char * get_full_path(char * out_name, long name_length) const;

    template<long k_maximum_count>
    char * get_name(unsigned long flags, s_static_string<k_maximum_count> * buffer) const
    {
        return get(flags, buffer->get_buffer(), s_static_string<k_maximum_count>::max_length());
    }
    template<long k_maximum_count>
    char * get_filename(s_static_string<k_maximum_count> * buffer) const;
    template<long k_maximum_count>
    char * get_parent_directory(s_static_string<k_maximum_count> * buffer) const
    {
        return get_parent_directory(buffer->get_buffer(), s_static_string<k_maximum_count>::max_length());
    }
    char * get_parent_directory(char * buffer, long length) const
    {
        return get(2, buffer, length);
    }
    char * get(unsigned long path_flags, char * out_name, long name_length) const;

private:
    void initialize(e_file_location location);
    static void path_add_name(char * path, long maximum_length, char const * name);
    static void path_add_extension(char * path, long maximum_length, char const * extension);
    static void path_remove_name(char * path);
    static void path_split(char * path, char ** out_directory, char ** out_parent_directory, char ** out_filename, char ** out_extension, bool has_filename);

    s_static_string<k_maximum_filename_length> m_name;
    e_file_location m_location;
    s_flags<e_file_path_flags, unsigned long, k_file_path_flags_count> m_flags;
};

/* ---------- prototypes */

extern long int_max(long a, int b);

/* ---------- globals */

extern char const * k_file_extension_string;
extern char const * k_file_directory_string;
extern char const * k_file_current_directory_string;
extern char const * k_file_parent_directory_string;

/* ---------- public code */

#endif // __FILE_PATH_H__

