#pragma once
#ifndef __FILE_TIME_WINDOWS_H__
#define __FILE_TIME_WINDOWS_H__

/* ---------- headers */

#include <xtl.h>

/* ---------- constants */

enum e_file_time_unpack_mode
{
    _file_time_unpack_mode_local = 0,
    _file_time_unpack_mode_utc,
    k_file_time_unpack_mode_count
};

/* ---------- definitions */

struct s_file_time
{
    unsigned long low;
    unsigned long high;
};

struct s_file_time_unpacked
{
    unsigned short year;
    unsigned short month;
    unsigned short day;
    unsigned short hour;
    unsigned short minute;
    unsigned short second;
    unsigned short milliseconds;
};

/* ---------- prototypes */

extern long file_time_compare(s_file_time const * time1, s_file_time const * time2);
extern void file_time_get_current_time(s_file_time * out_time);
extern bool file_time_unpack(s_file_time const * time, e_file_time_unpack_mode unpack_mode, s_file_time_unpacked * out_unpacked_time);
extern bool file_time_pack(s_file_time_unpacked const * unpacked_time, e_file_time_unpack_mode unpack_mode, s_file_time * out_time);
extern bool file_time_to_local_system_time(_FILETIME const * file_time, _SYSTEMTIME * out_local_system_time);
extern bool local_system_time_to_file_time(_SYSTEMTIME const * local_system_time, _FILETIME * out_file_time);

/* ---------- globals */

/* ---------- public code */

#endif // __FILE_TIME_WINDOWS_H__

