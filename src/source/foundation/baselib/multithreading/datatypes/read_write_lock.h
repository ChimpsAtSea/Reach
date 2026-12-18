#pragma once
#ifndef __READ_WRITE_LOCK_H__
#define __READ_WRITE_LOCK_H__

/* ---------- headers */

#include "foundation\baselib\multithreading\synchronization\critical_section_windows.h"
#include "foundation\baselib\multithreading\synchronization\semaphore_windows.h"

/* ---------- constants */

/* ---------- definitions */

class c_read_write_lock
{
private:
    bool m_initialized;
    long m_semaphore_maximum_count;
    s_critical_section m_write_lock;
    s_semaphore m_read_lock;
public:
    void initialize_automatic(char const * critical_section_name, char const * semaphore_name);
    void initialize_manual(s_critical_section write_lock, s_semaphore read_lock);
    void dispose(void);
    bool ready_for_use(void) const;
    void get_synchronization_objects(s_critical_section * out_write_lock, s_semaphore * out_read_lock) const;
    void read_lock(void);
    bool read_try_and_lock(void);
    void read_unlock(void);
    void write_lock(void);
    bool write_try_and_lock(void);
    void write_unlock(void);
    static void declare_synchronization_objects(long critical_section_index, long semaphore_index, char const * critical_section_name, char const * semaphore_name, s_critical_section * out_write_lock, s_semaphore * out_read_lock);
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __READ_WRITE_LOCK_H__

