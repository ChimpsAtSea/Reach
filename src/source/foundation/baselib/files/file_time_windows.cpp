#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\foundation\\baselib\\files\\file_time_windows.cpp"

/* ---------- headers */

#include "foundation\baselib\files\file_time_windows.h"

#include "core\corelib\cseries\cseries_asserts.h"
#include "core\corelib\cseries\cseries_macros.h"
#include "core\corelib\cseries\cseries_memory.h"

/* ---------- constants */

/* ---------- definitions */

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

long file_time_compare(s_file_time const * time1, s_file_time const * time2)
{
    FILETIME const *file_time1 = reinterpret_cast<FILETIME const *>(time1);
    FILETIME const *file_time2 = reinterpret_cast<FILETIME const *>(time2);

    assert_tag_debug_untracked_jul_11_2011(28, time1!=NULL);
    assert_tag_debug_untracked_jul_11_2011(29, time2!=NULL);

    return CompareFileTime(file_time1, file_time2);
}

void file_time_get_current_time(s_file_time * out_time)
{
    assert_tag_debug_untracked_jul_11_2011(40, out_time);

    FILETIME system_time;
    GetSystemTimeAsFileTime(&system_time);
    csmemcpy(out_time, &system_time, sizeof(s_file_time));
}

bool file_time_unpack(s_file_time const * time, e_file_time_unpack_mode unpack_mode, s_file_time_unpacked * out_unpacked_time)
{
    FILETIME const *win32_time = reinterpret_cast<FILETIME const *>(time);
    bool success = false;

    assert_tag_debug_untracked_jul_11_2011(55, time);
    assert_tag_debug_untracked_jul_11_2011(56, VALID_INDEX(unpack_mode, k_file_time_unpack_mode_count));
    assert_tag_debug_untracked_jul_11_2011(57, out_unpacked_time);

    SYSTEMTIME system_time;
    csmemset(&system_time, 0, sizeof(SYSTEMTIME));

    if (unpack_mode == _file_time_unpack_mode_utc)
    {
        if (FileTimeToSystemTime(win32_time, &system_time))
        {
            success = true;
        }
    }
    else
    {
        success = file_time_to_local_system_time(win32_time, &system_time);
    }

    csmemset(out_unpacked_time, 0, sizeof(s_file_time_unpacked));
    if (success)
    {
        out_unpacked_time->year = system_time.wYear;
        out_unpacked_time->month = system_time.wMonth;
        out_unpacked_time->day = system_time.wDay;
        out_unpacked_time->hour = system_time.wHour;
        out_unpacked_time->minute = system_time.wMinute;
        out_unpacked_time->second = system_time.wSecond;
        out_unpacked_time->milliseconds = system_time.wMilliseconds;
    }

    return success;
}

bool file_time_pack(s_file_time_unpacked const * unpacked_time, e_file_time_unpack_mode unpack_mode, s_file_time * out_time)
{
    bool success = true;

    assert_tag_debug_untracked_jul_11_2011(99, unpacked_time);
    assert_tag_debug_untracked_jul_11_2011(100, VALID_INDEX(unpack_mode, k_file_time_unpack_mode_count));
    assert_tag_debug_untracked_jul_11_2011(101, out_time);

    SYSTEMTIME system_time;
    csmemset(&system_time, 0, sizeof(SYSTEMTIME));
    system_time.wYear = unpacked_time->year;
    system_time.wMonth = unpacked_time->month;
    system_time.wDay = unpacked_time->day;
    system_time.wHour = unpacked_time->hour;
    system_time.wMinute = unpacked_time->minute;
    system_time.wSecond = unpacked_time->second;
    system_time.wMilliseconds = unpacked_time->milliseconds;

    FILETIME file_time;
    if (unpack_mode == _file_time_unpack_mode_utc)
    {
        if (SystemTimeToFileTime(&system_time, &file_time))
        {
            success = true;
        }
    }
    else
    {
        success = local_system_time_to_file_time(&system_time, &file_time);
    }

    if (success)
    {
        csmemcpy(out_time, &file_time, sizeof(s_file_time));
    }
    else
    {
        csmemset(out_time, 0, sizeof(s_file_time));
    }

    return success;
}

bool file_time_to_local_system_time(_FILETIME const * file_time, _SYSTEMTIME * out_local_system_time)
{
    bool success = false;

    assert_tag_debug_untracked_jul_11_2011(150, file_time);
    assert_tag_debug_untracked_jul_11_2011(151, out_local_system_time);

    csmemset(out_local_system_time, 0, sizeof(SYSTEMTIME));

    FILETIME local_file_time;
    if (FileTimeToLocalFileTime(file_time, &local_file_time) && FileTimeToSystemTime(&local_file_time, out_local_system_time))
    {
        success = true;
    }

    return success;
}

bool local_system_time_to_file_time(_SYSTEMTIME const * local_system_time, _FILETIME * out_file_time)
{
    bool success = false;

    assert_tag_debug_untracked_jul_11_2011(178, local_system_time);
    assert_tag_debug_untracked_jul_11_2011(179, out_file_time);

    csmemset(out_file_time, 0, sizeof(FILETIME));

    FILETIME local_file_time;
    if (SystemTimeToFileTime(local_system_time, &local_file_time) && LocalFileTimeToFileTime(&local_file_time, out_file_time))
    {
        success = true;
    }

    return success;
}

/* ---------- private code */

