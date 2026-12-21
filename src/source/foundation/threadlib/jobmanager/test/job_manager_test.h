#pragma once
#ifndef __JOB_MANAGER_TEST_H__
#define __JOB_MANAGER_TEST_H__

/* ---------- headers */

#include "foundation\threadlib\jobmanager\work_unit\work_unit.h"

/* ---------- constants */

/* ---------- definitions */

/* ---------- prototypes */

namespace JMTest
{
    void simple_runonce(void);
    void simple_run_many(void);
    void check_timed(void);
    void check_dependency(void);
    void check_dependency_already_executing(void);
    unsigned long find_in_list(unsigned long value, unsigned long * list, unsigned long start, unsigned long count);
    void check_thrash(void);
    void check_add_from_job(void);
}

namespace IndexedTest
{
    void test_pool(void);
    void test_linked_list(void);
}

void job_manager_test_hook(void);

/* ---------- globals */

extern c_job_signature test_signature;
extern c_job_signature test_signature2;
extern c_job_signature test_signature3;
extern c_job_signature test_signature4;

/* ---------- public code */

#endif // __JOB_MANAGER_TEST_H__
