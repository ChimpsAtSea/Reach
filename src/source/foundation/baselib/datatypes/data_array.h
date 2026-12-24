#pragma once
#ifndef __DATA_ARRAY_H__
#define __DATA_ARRAY_H__

/* ---------- headers */

#include "foundation\baselib\memory\allocation_interface.h"

/* ---------- constants */

#define DATUM_INDEX_TO_ABSOLUTE_INDEX(datum_index) ((datum_index) & 0xFFFF)

/* ---------- definitions */

struct s_data_array
{
    unsigned char pad0[32];
    long size;
    long alignment_bits;
    long maximum_count;
    bool m_unknown2C;
    bool valid;
    unsigned char pad1[10];
    long active_count;
    long actual_count;
};

struct s_data_iterator
{
    s_data_array const * data;
    long index;
    long absolute_index;
    unsigned long signature;
};

template<typename t_datum>
class c_data_iterator
{
public:
    void begin(s_data_array * data);
    bool next(void);
    t_datum * get_datum(void) const;
    long get_index(void) const;
    long get_absolute_index(void) const;

    t_datum * m_datum;
    s_data_iterator m_iterator;
};

template<typename t_datum>
class c_data_iterator_const
{
public:
    void begin(s_data_array const * data);
    bool next(void);
    t_datum const * get_datum(void) const;
    long get_index(void) const;
    long get_absolute_index(void) const;

    t_datum const * m_datum;
    s_data_iterator m_iterator;
};

/* ---------- prototypes */

extern s_data_array * data_new(char const * name, long maximum_count, unsigned int size, long alignment_bits, char const * file, long line, c_allocation_interface * allocation);
extern void data_dispose(s_data_array * data, char const * file, long line);
extern unsigned int data_allocation_size(long maximum_count, unsigned int size, long alignment_bits);
extern void data_initialize(s_data_array * data, char const * name, long maximum_count, unsigned int size, long alignment_bits, c_allocation_interface * allocation);
extern void data_make_valid(s_data_array * data);
extern void data_make_invalid(s_data_array * data);
extern void data_verify(s_data_array const * data);
extern void data_delete_all(s_data_array * data);
extern long datum_new(s_data_array * data);
extern long datum_new_at_index(s_data_array * data, long index);
extern long datum_absolute_index_to_index(s_data_array const * data, long absolute_index);
extern void datum_delete(s_data_array * data, long datum_index);
extern void * datum_get(s_data_array * data, long datum_index);
extern void * datum_get_absolute(s_data_array * data, long index);
extern void * datum_try_and_get_absolute(s_data_array * data, long index);
extern void * datum_try_and_get(s_data_array * data, long datum_index);
extern void const * datum_try_and_get_const(s_data_array const * data, long datum_index);
extern void data_iterator_begin(s_data_iterator * iterator, s_data_array const * data);
extern void const * data_iterator_next(s_data_iterator * iterator);
extern long data_previous_index(s_data_array const * data, long datum_index);
extern long data_next_index(s_data_array const * data, long datum_index);
extern long data_get_count(s_data_array const * data);
extern bool data_is_empty(s_data_array const * data);
extern long data_get_watermark(s_data_array const * data);

/* ---------- globals */

/* ---------- public code */

template<typename t_datum>
void c_data_iterator<t_datum>::begin(s_data_array * data)
{
    data_iterator_begin(&m_iterator, data);
}

template<typename t_datum>
bool c_data_iterator<t_datum>::next(void)
{
    m_datum = const_cast<t_datum *>(static_cast<t_datum const *>(data_iterator_next(&m_iterator)));
    return m_datum != NULL;
}

template<typename t_datum>
t_datum * c_data_iterator<t_datum>::get_datum(void) const
{
    return m_datum;
}

template<typename t_datum>
long c_data_iterator<t_datum>::get_index(void) const
{
    return m_iterator.index;
}

template<typename t_datum>
long c_data_iterator<t_datum>::get_absolute_index(void) const
{
    return DATUM_INDEX_TO_ABSOLUTE_INDEX(m_iterator.index);
}

template<typename t_datum>
void c_data_iterator_const<t_datum>::begin(s_data_array const * data)
{
    data_iterator_begin(&m_iterator, data);
}

template<typename t_datum>
bool c_data_iterator_const<t_datum>::next(void)
{
    m_datum = static_cast<t_datum const *>(data_iterator_next(&m_iterator));
    return m_datum != NULL;
}

template<typename t_datum>
t_datum const * c_data_iterator_const<t_datum>::get_datum(void) const
{
    return m_datum;
}

template<typename t_datum>
long c_data_iterator_const<t_datum>::get_index(void) const
{
    return m_iterator.index;
}

template<typename t_datum>
long c_data_iterator_const<t_datum>::get_absolute_index(void) const
{
    return DATUM_INDEX_TO_ABSOLUTE_INDEX(m_iterator.index);
}

#endif // __DATA_ARRAY_H__
