#pragma once
#ifndef __QSORT_H__
#define __QSORT_H__

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

/* ---------- prototypes */

void qsort_elements(void * base, long num, unsigned int width, bool (*const comp)(void const *, void const *, void const *), void const * data);

/* ---------- globals */

/* ---------- public code */

#endif // __QSORT_H__

