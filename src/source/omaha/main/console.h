#pragma once
#ifndef __CONSOLE_H__
#define __CONSOLE_H__

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

struct c_status_line
{
    unsigned char m_storage[292];
};

/* ---------- prototypes */

void status_lines_initialize_simple(struct c_status_line * lines, bool * initialized, char const * name, long count);
char const * status_line_printf(struct c_status_line * line, char const * format, ...);

/* ---------- globals */

/* ---------- public code */

#endif // __CONSOLE_H__

