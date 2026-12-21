#pragma once
#ifndef __ALLOCATION_INTERFACE_H__
#define __ALLOCATION_INTERFACE_H__

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

class c_allocation_interface
{
public:
    virtual void * allocate(unsigned int size, char const * file, long line, char const * group, char const * type, char const * name) = 0;
    virtual void deallocate(void * ptr, char const * file, long line) = 0;
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __ALLOCATION_INTERFACE_H__
