#pragma once
#ifndef __CSERIES_STRINGS_H__
#define __CSERIES_STRINGS_H__

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

template<long k_maximum_count>
struct s_static_string
{
    char m_string[k_maximum_count];
    operator char const *(void) const { return m_string; }
};

class c_string_builder : public s_static_string<256>
{
public:
    c_string_builder(char const * format, ...);
    ~c_string_builder(void);
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __CSERIES_STRINGS_H__

