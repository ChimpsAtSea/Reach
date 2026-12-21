#pragma once
#ifndef __SYNCHRONIZED_POINTER_H__
#define __SYNCHRONIZED_POINTER_H__

/* ---------- headers */

#include <xtl.h>
#include <ppcintrinsics.h>

/* ---------- constants */

/* ---------- definitions */

template<typename t_type>
class c_synchronized_pointer
{
public:
    t_type * peek(void) const volatile
    {
        t_type * value = m_value;
        __lwsync();
        return value;
    }

    t_type * set(t_type * value) volatile
    {
        __lwsync();
        return reinterpret_cast<t_type *>(InterlockedExchange(reinterpret_cast<long volatile *>(&m_value), reinterpret_cast<long>(value)));
    }

private:
    t_type * volatile m_value;
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __SYNCHRONIZED_POINTER_H__
