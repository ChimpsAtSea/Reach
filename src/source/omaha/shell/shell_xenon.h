#pragma once
#ifndef __SHELL_XENON_H__
#define __SHELL_XENON_H__

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

struct s_file_reference;

/* ---------- prototypes */

extern bool shell_file_is_utility_drive_path(char const * path);
extern bool shell_file_is_utility_drive_path(s_file_reference const * reference);
extern void shell_flush_utility_drive(void);
extern void shell_utility_drive_flush_path(s_file_reference const * reference);
extern void shell_utility_drive_flush_path(char const * path);

/* ---------- globals */

/* ---------- public code */

#endif // __SHELL_XENON_H__
