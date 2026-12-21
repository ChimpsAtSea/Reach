#pragma once
#ifndef __DATA_PERSIST_H__
#define __DATA_PERSIST_H__

/* ---------- headers */

#include "omaha\memory\wrapped_arrays.h"

/* ---------- constants */

/* ---------- definitions */

struct byte_swap_definition;
class c_allocation_interface;
class c_persist_stream;
struct s_data_array;

class c_datum_persister
{
public:
    c_datum_persister(void);
    virtual bool write_datum_for_save(c_basic_buffer<void const> const & datum, c_persist_stream * persist_stream) = 0;
};

class c_datum_restorer
{
public:
    c_datum_restorer(void);
    virtual bool restore_datum_from_load(c_basic_buffer<void> & datum, c_persist_stream * persist_stream) = 0;
    virtual bool is_supported_datum_size(unsigned long datum_size);
};

/* ---------- prototypes */

extern long data_persist_compact_size(s_data_array const * data);
extern bool data_persist(s_data_array const * data, c_persist_stream * persist_stream, byte_swap_definition * bs_definition, c_datum_persister * datum_persister);
extern bool data_restore(s_data_array * data, c_persist_stream * persist_stream, byte_swap_definition * bs_definition, c_datum_restorer * datum_restorer);
extern bool data_recreate_from_stream(s_data_array ** data_out, c_persist_stream * persist_stream, char const * name, unsigned int size, long maximum_count, long alignment_bits, c_allocation_interface * allocation, byte_swap_definition * bs_definition, c_datum_restorer * datum_restorer);

/* ---------- globals */

/* ---------- public code */

#endif // __DATA_PERSIST_H__

