#pragma once
#ifndef __SYNCHRONIZATION_SPASM_H__
#define __SYNCHRONIZATION_SPASM_H__

/* ---------- headers */

#include "foundation\baselib\datatypes\static_array.h"
#include "foundation\baselib\multithreading\synchronization\critical_section_windows.h"
#include "foundation\baselib\multithreading\synchronization\semaphore_windows.h"

/* ---------- constants */

enum e_critical_sections
{
    _critical_section_tag_resource_thread_access = 54,
    _critical_section_tag_resource_cache_thread_lock_rw = 55,
    _critical_section_tag_resource_cache_thread_lock_publish = 56,
    k_critical_section_count = 84
};

enum e_synchronization_semaphore
{
    _synchronization_semaphore_tag_resource_thread_access = 4,
    _synchronization_semaphore_tag_resource_cache_thread_lock = 5,
    k_synchronization_semaphore_count = 11
};

/* ---------- definitions */

/* ---------- prototypes */

/* ---------- globals */

extern struct s_critical_section g_omaha_invalid_critical_section;
extern class s_static_array<struct s_critical_section, 84> g_omaha_critical_sections;
extern class s_static_array<struct s_semaphore, 11> g_omaha_semaphores;

/* ---------- public code */

#endif // __SYNCHRONIZATION_SPASM_H__

