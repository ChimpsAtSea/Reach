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
    virtual void vslot0(void) = 0;
    virtual void vslot1(void) = 0;
    virtual void vslot2(void) = 0;
    virtual void vslot3(void) = 0;
    virtual void vslot4(void) = 0;
    virtual void vslot5(void) = 0;
    virtual void vslot6(void) = 0;
    virtual void vslot7(void) = 0;
    virtual void vslot8(void) = 0;
    virtual void vslot9(void) = 0;
    virtual void vslot10(void) = 0;
    virtual void vslot11(void) = 0;
    virtual void vslot12(void) = 0;
    virtual void vslot13(void) = 0;
    virtual void vslot14(void) = 0;
    virtual bool read(void * buffer, long element_size, long count, byte_swap_definition * bs_definition) = 0;
    virtual bool write(void const * buffer, long element_size, long count, byte_swap_definition * bs_definition) = 0;

    template<typename t_type>
    bool write_typed(t_type * data, long count)
    {
        return write(data, sizeof(t_type), count, c_byte_swap_traits<t_type>::g_bs_definition);
    }

    template<typename t_type>
    bool read_typed(t_type * data, long count)
    {
        return read(data, sizeof(t_type), count, c_byte_swap_traits<t_type>::g_bs_definition);
    }
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __PERSIST_H__

