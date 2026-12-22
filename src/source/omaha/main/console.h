#pragma once
#ifndef __CONSOLE_H__
#define __CONSOLE_H__

/* ---------- headers */

/* ---------- constants */

enum e_status_line_flags
{
    _status_line_visible_bit = 2,
};

/* ---------- definitions */

struct c_status_line
{
    unsigned long m_storage[73];
};

/* ---------- prototypes */

void status_lines_initialize_simple(struct c_status_line * lines, bool * initialized, char const * name, long count);
void status_lines_dispose(struct c_status_line * lines, long count);
void status_line_set_flag(struct c_status_line * line, enum e_status_line_flags flag, bool value);
char const * status_line_printf(struct c_status_line * line, char const * format, ...);

/* ---------- globals */

/* ---------- public code */

#endif // __CONSOLE_H__
