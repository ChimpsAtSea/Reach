#pragma once
#ifndef __ASYNC_SPASM_H__
#define __ASYNC_SPASM_H__

/* ---------- headers */

class c_async_completion_flag;

/* ---------- constants */

/* ---------- definitions */

/* ---------- prototypes */

extern bool async_usable(void);
extern void async_yield_until_done_internal(c_async_completion_flag * completion_flag, bool a2, bool a3);

/* ---------- globals */

/* ---------- public code */

#endif // __ASYNC_SPASM_H__

