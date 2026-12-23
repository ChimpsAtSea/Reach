#pragma once
#ifndef __FILES_WINDOWS_H__
#define __FILES_WINDOWS_H__

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

struct s_file_reference;

struct s_file_handle
{
    unsigned long m_handle;
};

/* ---------- prototypes */

extern bool file_handle_is_valid(s_file_handle file_handle);
extern void invalidate_file_handle(s_file_handle * file_handle);
extern bool file_reference_get_file_handle(s_file_reference const * reference, s_file_handle * handle);
template<long k_maximum_length> extern char * file_reference_get_fullpath(s_file_reference const * reference, char (&path)[k_maximum_length]);

/* ---------- globals */

extern bool g_force_aligned_utility_drive;

/* ---------- public code */

#endif // __FILES_WINDOWS_H__
