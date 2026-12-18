#pragma once
#ifndef __SYNCHRONIZATION_DEPENDENCIES_H__
#define __SYNCHRONIZATION_DEPENDENCIES_H__

/* ---------- headers */

#include "foundation\baselib\multithreading\synchronization\critical_section_windows.h"
#include "foundation\baselib\multithreading\synchronization\semaphore_windows.h"

/* ---------- constants */

/* ---------- definitions */

/* ---------- prototypes */

extern void critical_section_semaphore_dependency(s_critical_section cs, s_semaphore sem);

/* ---------- globals */

/* ---------- public code */

#endif // __SYNCHRONIZATION_DEPENDENCIES_H__

