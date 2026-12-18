#ifndef __STATIC_STRING_H__
#define __STATIC_STRING_H__
#pragma once

/* ---------- headers */

#include <stdarg.h>

/* ---------- constants */

/* ---------- definitions */

template<long k_maximum_count>
class s_static_string
{
public:
    char m_string[k_maximum_count];
    void clear(void);
    void set(char const * string);
    void set_bounded(char const * string, long length);
    char const * append(char const * string);
    void print_va(char const * format, va_list list);
    char const * get_string(void) const;
    operator char const *(void) const;
    char (&get_buffer(void))[k_maximum_count];
    static long max_length(void);
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __STATIC_STRING_H__

