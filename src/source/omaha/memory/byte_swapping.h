#pragma once
#ifndef __BYTE_SWAPPING_H__
#define __BYTE_SWAPPING_H__

/* ---------- headers */

/* ---------- constants */

enum e_byte_order
{
    _byte_order_little_endian = 0,
    _byte_order_big_endian = 1,
    _byte_order_middle_endian = 2,
};

enum
{
    _2byte = -2,
    _4byte = -4,
    _8byte = -8,
    _begin_bs_array = -100,
    _end_bs_array = -101,
    _extern_bs_code = -102,
};

/* ---------- definitions */

struct byte_swap_definition
{
    char const * name;
    long size;
    long const * codes;
    char const * file;
    long line;
    unsigned long signature;
    bool verified;
};

/* ---------- prototypes */

extern e_byte_order byte_swap_get_runtime_byte_order(void);
extern void byte_swap_data_explicit(char const * name, long size, long const * codes, long data_count, void * data);
extern long byte_swap_codes_size(char const * name, long const * codes);
extern void byte_swap_data(byte_swap_definition * definition, void * data, long data_count);
extern void byte_swap_memory(void * memory, long count, long code);
extern byte_swap_definition * byte_swap_definition_verify(byte_swap_definition * definition);
extern void _byte_swap_data(byte_swap_definition * definition, void * data, long const * codes, long * total_size, long * code_count);

template<typename t_type>
class c_byte_swap_traits
{
public:
    static byte_swap_definition * get_bs_definition(void)
    {
        return byte_swap_definition_verify(&g_bs_definition_internal);
    }

    static byte_swap_definition * g_bs_definition;
    static byte_swap_definition g_bs_definition_internal;
    static long const g_bs_codes_internal[];
};

/* ---------- globals */

/* ---------- public code */

#endif // __BYTE_SWAPPING_H__

