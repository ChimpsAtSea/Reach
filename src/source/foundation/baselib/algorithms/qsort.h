#pragma once
#ifndef __QSORT_H__
#define __QSORT_H__

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

template<typename t_type>
class templated_sort
{
public:
    void qsort(t_type * base, long num, bool (*comp)(t_type, t_type, void const *), void const * data);
    static void shortsort(t_type * lo, t_type * hi, bool (*comp)(t_type, t_type, void const *), void const * data);
};

/* ---------- prototypes */

void qsort_2byte(void * elements, long count, bool (*const compare_function)(short, short, void const *), void const * sort_data);
void qsort_4byte(void * elements, long count, bool (*const compare_function)(long, long, void const *), void const * sort_data);
void qsort_elements(void * base, long num, unsigned int width, bool (*const comp)(void const *, void const *, void const *), void const * data);
void insertion_sort_elements(char * lo, char * hi, unsigned int width, bool align_long, bool (*const comp)(void const *, void const *, void const *), void const * data);

/* ---------- globals */

/* ---------- public code */

#endif // __QSORT_H__

