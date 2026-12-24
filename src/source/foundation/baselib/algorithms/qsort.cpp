#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\foundation\\baselib\\algorithms\\qsort.cpp"
/* ---------- headers */

#include "foundation\baselib\algorithms\qsort.h"
#include "core\corelib\cseries\cseries_asserts.h"

/* ---------- constants */

/* ---------- definitions */

#define QSORT_SWAP(left_ptr, right_ptr, elem_size, word_aligned, line_num) \
    do \
    { \
        if (word_aligned) \
        { \
            unsigned int c = (elem_size) / 4; \
            long * a = reinterpret_cast<long *>(left_ptr); \
            long * b = reinterpret_cast<long *>(right_ptr); \
            assert_tag_debug_untracked_jul_11_2011(line_num, c > 0); \
            do \
            { \
                long tmp = *a; \
                *a++ = *b; \
                *b++ = tmp; \
            } while (--c > 0); \
        } \
        else \
        { \
            unsigned int c = (elem_size); \
            char * a = reinterpret_cast<char *>(left_ptr); \
            char * b = reinterpret_cast<char *>(right_ptr); \
            assert_tag_debug_untracked_jul_11_2011(line_num, c > 0); \
            do \
            { \
                char tmp = *a; \
                *a++ = *b; \
                *b++ = tmp; \
            } while (--c > 0); \
        } \
    } while (0)

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

template<typename t_type>
void templated_sort<t_type>::qsort(t_type * base, long num, bool (*comp)(t_type, t_type, void const *), void const * data)
{
    if (num < 2)
    {
        goto done;
    }

    {
        t_type * lo;
        t_type * mid;
        t_type * histk[30];
        t_type * loguy;
        t_type saved;
        long stkptr = 0;
        unsigned int size;
        t_type * lostk[30];
        t_type * hi;
        t_type * higuy;

        lo = base;
        hi = base + (num - 1);

    recurse:
        size = static_cast<unsigned int>(hi - lo) + 1;
        if (size <= 8)
        {
            shortsort(lo, hi, comp, data);
        }
        else
        {
            mid = lo + (size / 2);
            saved = *mid;
            *mid = *lo;
            *lo = saved;

            loguy = lo;
            higuy = hi + 1;

            for (;;)
            {
                do
                {
                    ++loguy;
                } while (loguy <= hi && !comp(*loguy, *lo, data));

                do
                {
                    --higuy;
                } while (higuy > lo && !comp(*lo, *higuy, data));

                if (higuy < loguy)
                {
                    break;
                }

                saved = *loguy;
                *loguy = *higuy;
                *higuy = saved;
            }

            saved = *lo;
            *lo = *higuy;
            *higuy = saved;

            if (higuy - 1 - lo >= hi - loguy)
            {
                if (lo + 1 < higuy)
                {
                    lostk[stkptr] = lo;
                    histk[stkptr] = higuy - 1;
                    ++stkptr;
                }

                if (loguy < hi)
                {
                    lo = loguy;
                    goto recurse;
                }
            }
            else
            {
                if (loguy < hi)
                {
                    lostk[stkptr] = loguy;
                    histk[stkptr] = hi;
                    ++stkptr;
                }

                if (lo + 1 < higuy)
                {
                    hi = higuy - 1;
                    goto recurse;
                }
            }
        }

        --stkptr;
        if (stkptr >= 0)
        {
            lo = lostk[stkptr];
            hi = histk[stkptr];
            goto recurse;
        }
    }

done:
    return;
}

template<typename t_type>
void templated_sort<t_type>::shortsort(t_type * lo, t_type * hi, bool (*comp)(t_type, t_type, void const *), void const * data)
{
    t_type * p;
    t_type swap_temp;
    t_type * max_elem;

    while (hi > lo)
    {
        max_elem = lo;
        for (p = lo + 1; p <= hi; ++p)
        {
            if (comp(*p, *max_elem, data))
            {
                max_elem = p;
            }
        }

        swap_temp = *max_elem;
        *max_elem = *hi;
        *hi = swap_temp;
        --hi;
    }
}

void qsort_2byte(void * elements, long count, bool (*const compare_function)(short, short, void const *), void const * sort_data)
{
    templated_sort<short> sorter;
    sorter.qsort(reinterpret_cast<short *>(elements), count, compare_function, sort_data);
}

void qsort_4byte(void * elements, long count, bool (*const compare_function)(long, long, void const *), void const * sort_data)
{
    templated_sort<long> sorter;
    sorter.qsort(reinterpret_cast<long *>(elements), count, compare_function, sort_data);
}

void qsort_elements(void * base, long num, unsigned int width, bool (*const comp)(void const *, void const *, void const *), void const * data)
{
    if (num < 2 || width == 0)
    {
        return;
    }

    char * lo;
    char * mid;
    char * histk[30];
    char * loguy;
    bool swap_4;
    long stkptr = 0;
    unsigned int size;
    char * lostk[30];
    char * hi;
    char * higuy;

    swap_4 = ((width % 4) == 0) && ((reinterpret_cast<unsigned long>(base) % 4) == 0);
    lo = reinterpret_cast<char *>(base);
    hi = reinterpret_cast<char *>(base) + width * (num - 1);

recurse:
    size = static_cast<unsigned int>(hi - lo) / width + 1;
    if (size <= 8)
    {
        insertion_sort_elements(lo, hi, width, swap_4, comp, data);
    }
    else
    {
        mid = lo + (size >> 1) * width;
        QSORT_SWAP(mid, lo, width, swap_4, 335);

        loguy = lo;
        higuy = hi + width;

        for (;;)
        {
            do
            {
                loguy += width;
            } while (loguy <= hi && !comp(loguy, lo, data));

            do
            {
                higuy -= width;
            } while (higuy > lo && !comp(lo, higuy, data));

            if (higuy < loguy)
            {
                break;
            }

            QSORT_SWAP(loguy, higuy, width, swap_4, 384);
        }

        QSORT_SWAP(lo, higuy, width, swap_4, 398);

        if (higuy - 1 - lo >= hi - loguy)
        {
            if (lo + width < higuy)
            {
                lostk[stkptr] = lo;
                histk[stkptr] = higuy - width;
                ++stkptr;
            }

            if (loguy < hi)
            {
                lo = loguy;
                goto recurse;
            }
        }
        else
        {
            if (loguy < hi)
            {
                lostk[stkptr] = loguy;
                histk[stkptr] = hi;
                ++stkptr;
            }

            if (lo + width < higuy)
            {
                hi = higuy - width;
                goto recurse;
            }
        }
    }

    --stkptr;
    if (stkptr >= 0)
    {
        lo = lostk[stkptr];
        hi = histk[stkptr];
        goto recurse;
    }
}

void insertion_sort_elements(char * lo, char * hi, unsigned int width, bool align_long, bool (*const comp)(void const *, void const *, void const *), void const * data)
{
    char * p;
    char * max_elem;

    while (hi > lo)
    {
        max_elem = lo;
        for (p = lo + width; p <= hi; p += width)
        {
            if (comp(p, max_elem, data))
            {
                max_elem = p;
            }
        }

        QSORT_SWAP(max_elem, hi, width, align_long, 496);
        hi -= width;
    }
}

/* ---------- private code */

/* ---------- reverse engineering */
