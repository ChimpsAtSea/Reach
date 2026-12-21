#pragma once
#ifndef __TAG_RESOURCE_CACHE_DPC_H__
#define __TAG_RESOURCE_CACHE_DPC_H__

/* ---------- headers */

#include "baselib\synchronized_value_windows.h"

/* ---------- constants */

/* ---------- definitions */

class c_tag_resource_cache_dpc_event
{
public:
    void allocate_dpc_event(void) volatile;
    bool wait_on_dpc_event(bool wait_blocking);
    void clear_dpc_event(void);

private:
    c_interlocked_int64 m_dpc_event;
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __TAG_RESOURCE_CACHE_DPC_H__

