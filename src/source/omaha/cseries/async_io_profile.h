#pragma once
#ifndef __ASYNC_IO_PROFILE_H__
#define __ASYNC_IO_PROFILE_H__

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

/* ---------- prototypes */

extern void async_io_record_seek(void);
extern void async_io_record_read(long bytes);
extern void async_io_record_write(long bytes);
extern void async_io_record_read_history(void const * task_data, long task_data_size, void const * buffer, long bytes);

/* ---------- globals */

/* ---------- public code */

#endif // __ASYNC_IO_PROFILE_H__
