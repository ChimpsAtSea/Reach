#pragma once
#ifndef __CACHE_FILE_IO_FAILURE_H__
#define __CACHE_FILE_IO_FAILURE_H__

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

class c_io_result
{
public:
    c_io_result(void);
    virtual void set_fail_boat(void) = 0;
    virtual void set_disk_failure(void) = 0;
    virtual void set_checksum_failure(void) = 0;
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __CACHE_FILE_IO_FAILURE_H__
