#pragma once
#ifndef __DATA_ARRAY_H__
#define __DATA_ARRAY_H__

/* ---------- headers */

#include "foundation\baselib\memory\allocation_interface.h"

/* ---------- constants */

/* ---------- definitions */

struct s_data_array;

struct s_data_iterator
{
    s_data_array const * data;
    long index;
    long absolute_index;
};

template<typename t_datum>
class c_data_iterator
{
public:
    void begin(s_data_array * data);
    bool next(void);

    t_datum * m_datum;
    s_data_iterator m_iterator;
};

/* ---------- prototypes */

extern s_data_array * data_new(char const * name, long maximum_count, unsigned int size, long alignment_bits, char const * file, long line, c_allocation_interface * allocation);
extern void data_dispose(s_data_array * data, char const * file, long line);
extern void data_make_valid(s_data_array * data);
extern void data_delete_all(s_data_array * data);
extern long datum_new(s_data_array * data);
extern void datum_delete(s_data_array * data, long datum_index);
extern void * datum_get(s_data_array * data, long datum_index);
extern void data_iterator_begin(s_data_iterator * iterator, s_data_array const * data);
extern void const * data_iterator_next(s_data_iterator * iterator);
extern long data_get_count(s_data_array const * data);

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

#endif // __DATA_ARRAY_H__
