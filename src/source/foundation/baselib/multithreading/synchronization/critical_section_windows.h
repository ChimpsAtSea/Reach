#pragma once
#ifndef __CRITICAL_SECTION_WINDOWS_H__
#define __CRITICAL_SECTION_WINDOWS_H__

/* ---------- headers */

#include "foundation\baselib\multithreading\synchronization\synchronization_object.h"

/* ---------- constants */

/* ---------- definitions */

enum e_critical_section_recursive
{
    _critical_section_recursive_0 = 0
};

struct s_critical_section
{
    s_synchronization_handle handle;
};

struct s_critical_section_definition
{
    char const * name;
    long _unk4;
    long _unk8;
};

class c_critical_section_scope
{
    s_critical_section m_cs;
    long m_unk;
public:
    c_critical_section_scope(s_critical_section cs);
    ~c_critical_section_scope(void);
};

/* ---------- prototypes */

extern s_critical_section critical_section_declare(long block_id, s_critical_section_definition const * definition);
extern bool critical_section_try_and_enter_internal(s_critical_section cs);
extern void critical_section_leave_internal(s_critical_section cs, e_critical_section_recursive recursive);
extern void critical_section_enter_internal(s_critical_section cs, e_critical_section_recursive recursive);
extern bool critical_section_inside(s_critical_section cs);

/* ---------- globals */

/* ---------- public code */

#endif // __CRITICAL_SECTION_WINDOWS_H__

