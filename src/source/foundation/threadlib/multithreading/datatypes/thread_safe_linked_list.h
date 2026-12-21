#pragma once
#ifndef __THREAD_SAFE_LINKED_LIST_H__
#define __THREAD_SAFE_LINKED_LIST_H__

/* ---------- headers */

#include "core\corelib\cseries\cseries_asserts.h"
#include "foundation\baselib\multithreading\synchronization\critical_section_windows.h"

/* ---------- definitions */

#include "foundation\threadlib\multithreading\datatypes\thread_safe_linked_list.inl"

#endif // __THREAD_SAFE_LINKED_LIST_H__
