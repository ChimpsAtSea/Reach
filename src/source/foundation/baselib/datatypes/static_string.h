#ifndef __STATIC_STRING_H__
#define __STATIC_STRING_H__
#pragma once

/* ---------- headers */

#include <stdarg.h>
#include "core\corelib\cseries\cseries_string.h"

/* ---------- constants */

/* ---------- definitions */

template<long k_maximum_count>
class s_static_string
{
public:
    char m_string[k_maximum_count];
    void clear(void);
    void set(char const * string)
    {
        csstrnzcpy(m_string, string, k_maximum_count);
    }
    void set_bounded(char const * string, long length);
    char const * append(char const * string);
    char const * print(char const * format, ...);
    void print_va(char const * format, va_list list);
    char const * get_string(void) const
    {
        return m_string;
    }
    operator char const *(void) const
    {
        return m_string;
    }
    char (&get_buffer(void))[k_maximum_count]
    {
        return m_string;
    }
    static long max_length(void)
    {
        return k_maximum_count;
    }
    bool is_equal(char const * string) const
    {
        bool equal = (strncmp_debug(m_string, string, k_maximum_count) == 0) ? true : false;
        return equal;
    }
    long length(void) const;
    bool is_empty(void) const;
    void replace(char find, char replace_char);
    void strip_leading(char c);
    void strip_trailing(char c);
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __STATIC_STRING_H__

