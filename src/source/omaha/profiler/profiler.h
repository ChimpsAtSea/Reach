#pragma once
#ifndef __PROFILER_H__
#define __PROFILER_H__

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

class c_profile_instance
{
public:
    c_profile_instance(long definition_index);
    ~c_profile_instance(void);
    void begin(void);
    void end(void);

private:
    unsigned char m_storage[120];
};

/* ---------- prototypes */

extern long profiler_add_new_definition(char const * name, long flags, char const * file, long line);

/* ---------- globals */

extern bool g_profiler_collection_enabled;

/* ---------- public code */

#endif // __PROFILER_H__
