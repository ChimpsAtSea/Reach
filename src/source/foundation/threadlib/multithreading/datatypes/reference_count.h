#pragma once
#ifndef __REFERENCE_COUNT_H__
#define __REFERENCE_COUNT_H__

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

template<typename t_type>
class c_reference_count
{
public:
    void acquire(void);
    void release(void);
    bool unlocked(void) const;

private:
    t_type m_count;
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __REFERENCE_COUNT_H__
