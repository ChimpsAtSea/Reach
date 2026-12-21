#pragma once
#ifndef __WORK_UNIT_H__
#define __WORK_UNIT_H__

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

class c_job_signature
{
public:
    unsigned long m_data[3];
};

class c_job_handle
{
public:
    c_job_handle(void);

    unsigned __int64 m_handle;
};

class c_jm_work_unit_handle;

class c_job
{
public:
    c_job(void);
    c_job(c_job_signature & signature, unsigned long p0, unsigned long p1, unsigned long p2, unsigned long p3);
    ~c_job(void);

    void setup(c_job_signature & signature, unsigned long p0, unsigned long p1, unsigned long p2, unsigned long p3);
    void execute(unsigned long flags, c_job_handle handle, c_jm_work_unit_handle & work_unit);

    unsigned char m_data[56];
};

class c_jm_work_unit_handle
{
public:
    bool valid(void);
    c_job_handle add_job(c_job const & job, unsigned long flags);
    void activate(c_job_handle & handle);
    void activate_array(c_job_handle * handles, unsigned long count);
    bool a_depends_on_b(c_job_handle const & a, c_job_handle const & b);
    void block_wait_until_done(c_job_handle const & handle);
    void relinquish_until_done(c_job_handle const & handle);
    bool job_is_done(c_job_handle const & handle);
    void do_not_use_wait_until_all_work_done(void);

    unsigned long m_handle;
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __WORK_UNIT_H__
