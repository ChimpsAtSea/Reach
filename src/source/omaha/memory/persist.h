#pragma once
#ifndef __PERSIST_H__
#define __PERSIST_H__

/* ---------- headers */

#include "omaha\memory\byte_swapping.h"

/* ---------- constants */

/* ---------- definitions */

class c_persist_stream
{
public:
    virtual ~c_persist_stream(void);
    virtual bool read(void * buffer, unsigned long size) = 0;
    virtual bool write(void const * buffer, unsigned long size) = 0;
    virtual bool write_extend_to_position(void) = 0;
    virtual bool reserve_write(unsigned long size, unsigned long alignment);
    virtual bool seek_to_align_absolute_position(long alignment_bits, unsigned long * position);
    virtual bool seek_relative(long offset) = 0;
    virtual bool seek_absolute(unsigned long offset) = 0;
    virtual bool get_absolute_position(unsigned long * position) = 0;
    virtual bool get_total_size(unsigned long * size) = 0;
    virtual bool needs_byteswapping(void) = 0;
    virtual void set_needs_byteswapping(bool needs_byteswapping) = 0;
    virtual bool get_position_relative_to_stream(c_persist_stream * other, unsigned long * position);
    virtual bool get_absolute_position_relative_to_stream(c_persist_stream * other, unsigned long offset, unsigned long * position);
    virtual c_persist_stream * get_ancestor_stream(void);
    virtual bool read_bs(void * buffer, long element_size, long count, byte_swap_definition * bs_definition);
    virtual bool write_bs(void const * buffer, long element_size, long count, byte_swap_definition * bs_definition);

    template<typename t_type>
    bool write_typed(t_type * data, long count)
    {
        return write_bs(data, sizeof(t_type), count, c_byte_swap_traits<t_type>::g_bs_definition);
    }

    template<typename t_type>
    bool read_typed(t_type * data, long count)
    {
        return read_bs(data, sizeof(t_type), count, c_byte_swap_traits<t_type>::g_bs_definition);
    }
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __PERSIST_H__
