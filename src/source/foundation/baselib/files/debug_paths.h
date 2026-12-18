#pragma once
#ifndef __DEBUG_PATHS_H__
#define __DEBUG_PATHS_H__

/* ---------- headers */

#include "foundation\baselib\files\file_path.h"

/* ---------- constants */

/* ---------- definitions */

class c_debug_path
{
public:
    c_debug_path(void);
    void get_path(char const * filename, c_file_path * out_path);

private:
    unsigned char m_storage[528];
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __DEBUG_PATHS_H__

