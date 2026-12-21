#pragma once
#ifndef __ASYNC_PROFILE_H__
#define __ASYNC_PROFILE_H__

/* ---------- headers */

/* ---------- constants */

enum e_async_profile_blocks
{
    _async_profile_block_add_task = 1
};

/* ---------- definitions */

class c_async_profile_block
{
public:
    c_async_profile_block(char const * name);
    ~c_async_profile_block(void);

    unsigned char m_data[128];
};

/* ---------- prototypes */

extern char const * async_profile_get_block_name(e_async_profile_blocks block);

/* ---------- globals */

/* ---------- public code */

#endif // __ASYNC_PROFILE_H__

