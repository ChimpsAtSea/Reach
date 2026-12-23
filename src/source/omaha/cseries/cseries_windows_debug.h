#pragma once
#ifndef __CSERIES_WINDOWS_DEBUG_H__
#define __CSERIES_WINDOWS_DEBUG_H__

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

class c_debug_output_path
{
public:
    c_debug_output_path(void);
    char const * get_path(char const * file_name);
    char const * get_root(void);

private:
    void build_root_if_necessary(void);

    char m_root[32];
    char m_path[260];
};

/* ---------- prototypes */

extern void output_debug(char const * format, ...);
extern void output_debug_string(char const * string);

/* ---------- globals */

/* ---------- public code */

#endif // __CSERIES_WINDOWS_DEBUG_H__
