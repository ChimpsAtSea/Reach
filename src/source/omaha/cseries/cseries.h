#ifndef __CSERIES_H__
#define __CSERIES_H__
#pragma once

/* ---------- headers */

/* ---------- constants */

enum e_none_sentinel
{
    NONE = -1,
};

template<typename t_type>
extern bool operator==(t_type const & lhs, e_none_sentinel const & rhs);
template<typename t_type>
extern bool operator!=(t_type const & lhs, e_none_sentinel const & rhs);
template<typename t_type>
extern bool operator==(e_none_sentinel const & lhs, t_type const & rhs);
template<typename t_type>
bool operator!=(e_none_sentinel const & lhs, t_type const & rhs)
{
    return !(lhs == rhs);
}

#ifndef TEST_BIT
#define TEST_BIT(flags, bit) ((flags) & FLAG(bit))
#endif

#ifndef SET_FLAG
#define SET_FLAG(flags, bit, value) ((value) ? ((flags) |= FLAG(bit)) : ((flags) &= ~FLAG(bit)))
#endif

/* ---------- definitions */

/* ---------- prototypes */

extern __int64 make_int64(long low, long high);
extern long extract_high_long(__int64 value);
extern long extract_low_long(__int64 value);
extern unsigned long align_up(unsigned long size, long alignment_bits);
extern void * align_pointer(void * pointer, long alignment_bits);
extern void * offset_pointer(void * pointer, long offset);
extern void const * offset_pointer(void const * pointer, long offset);
extern long pointer_distance(void const * p1, void const * p2);
extern long pointer_distance32(void const * p1, void const * p2);
extern void debug_notify_out_of_memory(char const * file, long line);
extern void status_printf(char const * format, ...);

extern "C"
{
    void * csmemcpy(void * destination, void const * source, unsigned int size);
    void * csmemmove(void * destination, void const * source, unsigned int size);
    void * csmemset(void * buffer, int c, unsigned int size);
}

template<typename t_type>
t_type int_min(t_type const & a, t_type const & b)
{
    return a > b ? b : a;
}

template<typename t_type>
unsigned long count_bits(t_type value)
{
    unsigned long result = 0;
    while (value != 0)
    {
        value &= value - 1;
        result++;
    }
    return result;
}

/* ---------- globals */

extern char const g_zero_buffer[];

/* ---------- public code */


enum { CHAR_BITS = 8 };

template<typename t_type, typename t_min, typename t_max>
inline t_type int_pin(t_type const & value, t_min const & min_value, t_max const & max_value)
{
    return value < min_value ? static_cast<t_type>(min_value) : (value > max_value ? static_cast<t_type>(max_value) : value);
}

#endif // __CSERIES_H__
