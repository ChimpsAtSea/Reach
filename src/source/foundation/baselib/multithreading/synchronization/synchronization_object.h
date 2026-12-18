#ifndef __SYNCHRONIZATION_OBJECT_H__
#define __SYNCHRONIZATION_OBJECT_H__
#pragma once

/* ---------- headers */

/* ---------- constants */

enum
{
    k_synchronization_maximum_registered_threads = 23
};

/* ---------- definitions */

struct s_synchronization_handle
{
    unsigned long m_group : 4;
    unsigned long m_rest : 28;
};

/* ---------- prototypes */

extern bool synchronization_object_group_created(long group_index);

/* ---------- globals */

/* ---------- public code */

#endif // __SYNCHRONIZATION_OBJECT_H__

