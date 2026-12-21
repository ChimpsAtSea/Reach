#pragma once
#ifndef __SEMAPHORE_WINDOWS_H__
#define __SEMAPHORE_WINDOWS_H__

/* ---------- headers */

#include "foundation\baselib\multithreading\synchronization\synchronization_object.h"

/* ---------- constants */

/* ---------- definitions */

struct s_semaphore
{
    s_synchronization_handle handle;
};

struct s_semaphore_definition
{
    char const * name;
    long initial_count;
    long maximum_count;
    long _unk12;
};

/* ---------- prototypes */

extern s_semaphore semaphore_declare(long block_id, s_semaphore_definition const * definition);
extern void semaphore_take_internal(s_semaphore sem);
extern bool semaphore_try_and_take_internal(s_semaphore sem);
extern long semaphore_release_internal(s_semaphore sem, bool * out_released);
extern long semaphore_get_maximum_count(s_semaphore sem);
extern long semaphore_get_initial_count(s_semaphore sem);
extern long semaphore_get_current_thread_reference_count(s_semaphore sem);

/* ---------- globals */

/* ---------- public code */

#endif // __SEMAPHORE_WINDOWS_H__

