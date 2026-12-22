#pragma once
#ifndef __HAVOK_MOPP_CODE_DEFINITIONS_H__
#define __HAVOK_MOPP_CODE_DEFINITIONS_H__

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

/* ---------- prototypes */

extern void mopp_code_data_byte_swap_data(void * source, void * dest, long size, bool unknown);
extern void mopp_code_data_teardown_hack(void * dest, long size);

/* ---------- globals */

/* ---------- public code */

#endif // __HAVOK_MOPP_CODE_DEFINITIONS_H__
