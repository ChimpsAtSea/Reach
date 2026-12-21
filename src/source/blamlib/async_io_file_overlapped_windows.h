#pragma once
#ifndef __ASYNC_IO_FILE_OVERLAPPED_WINDOWS_H__
#define __ASYNC_IO_FILE_OVERLAPPED_WINDOWS_H__

/* ---------- headers */

#include <xtl.h>
#include "baselib\synchronized_value_windows.h"

/* ---------- constants */

/* ---------- definitions */

struct s_simple_read_file_ex_overlapped_result
{
    c_synchronized_int32 m_completed;
    unsigned long m_error_code;
    unsigned long m_bytes_transferred;
    unsigned long m_unused;

    s_simple_read_file_ex_overlapped_result(void)
    {
        m_completed.set(0);
    }

    void reset(void);
};

/* ---------- prototypes */

extern void initialize_simple_overlapped(
    unsigned long file_offset,
    unsigned long bytes_to_read,
    struct _OVERLAPPED * overlapped,
    s_simple_read_file_ex_overlapped_result * result);
extern void WINAPI simple_read_file_ex_completion_routine(
    unsigned long error_code,
    unsigned long bytes_transferred,
    struct _OVERLAPPED * overlapped);

/* ---------- globals */

/* ---------- public code */

#endif // __ASYNC_IO_FILE_OVERLAPPED_WINDOWS_H__
