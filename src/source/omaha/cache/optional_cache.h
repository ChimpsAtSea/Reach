#pragma once
#ifndef __OPTIONAL_CACHE_H__
#define __OPTIONAL_CACHE_H__

/* ---------- headers */

/* ---------- constants */

enum e_optional_cache_user
{
    k_optional_cache_user_count = 6,
};

/* ---------- definitions */

class c_optional_cache_user_callback
{
public:
    virtual void vslot0(void const *) {}
    virtual void idle(void const *) {}
    virtual void vslot2(void const *) {}
    virtual void terminate(void const *) {}
};

/* ---------- prototypes */

char const * optional_cache_user_get_name(enum e_optional_cache_user user);

/* ---------- globals */

/* ---------- public code */

#endif // __OPTIONAL_CACHE_H__

