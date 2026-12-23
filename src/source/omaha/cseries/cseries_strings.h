#pragma once
#ifndef __CSERIES_STRINGS_H__
#define __CSERIES_STRINGS_H__

/* ---------- headers */

#include "core\corelib\cseries\cseries_string.h"

/* ---------- constants */

/* ---------- definitions */

template<long k_maximum_count>
struct s_static_string
{
    char m_string[k_maximum_count];
    typedef char t_buffer[k_maximum_count];
    operator char const *(void) const { return m_string; }
    t_buffer & get_buffer(void)
    {
        return m_string;
    }
    char const * get_string(void) const;
    void set(char const * string);
    void clear(void);
    void null_terminate(void)
    {
        m_string[k_maximum_count - 1] = '\0';
    }
    char const * print(char const * format, ...);
    long length(void) const;
    bool is_equal(char const * string) const;
    char const * append(char const * string)
    {
        csstrnzcat(m_string, string, k_maximum_count);
        return m_string;
    }
    char const * append_print(char const * format, ...);
};

template<long k_maximum_count>
class c_static_string : public s_static_string<k_maximum_count>
{
public:
    c_static_string(void);
    c_static_string(char const * string);
};

class c_string_builder : public s_static_string<256>
{
public:
    c_string_builder(char const * format, ...);
    ~c_string_builder(void);
};

/* ---------- prototypes */

extern void wchar_string_to_ascii_string(wchar_t const * source, char * destination, long destination_length, long * out_length);

/* ---------- globals */

/* ---------- public code */

#endif // __CSERIES_STRINGS_H__
