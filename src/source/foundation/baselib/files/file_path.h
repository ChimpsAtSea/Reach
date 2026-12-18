#pragma once
#ifndef __FILE_PATH_H__
#define __FILE_PATH_H__

/* ---------- headers */

#include "foundation\baselib\datatypes\static_string.h"

/* ---------- constants */

/* ---------- definitions */

enum e_file_location;

class c_file_path
{
public:
    void clear(void);
    void copy(c_file_path const * source);
    template<long k_maximum_count>
    char * get_full_path(s_static_string<k_maximum_count> * buffer) const;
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
    char * get(unsigned long flags, char * buffer, long length) const;
    bool is_directory(void) const;
    e_file_location get_location(void) const;
    void set_directory_path(e_file_location location, char const * path);
    void add_directory(char const * directory);
    void set_filename(char const * filename);

private:
    unsigned char m_storage[264];
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __FILE_PATH_H__

