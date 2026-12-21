#pragma once
#ifndef __WIDE_DATA_ARRAY_H__
#define __WIDE_DATA_ARRAY_H__

/* ---------- headers */

#include "core\corelib\cseries\cseries_asserts.h"
#include "foundation\baselib\datatypes\data_array.h"
#include "foundation\baselib\memory\allocation_interface.h"
#include "omaha\cseries\cseries.h"
#include "omaha\cseries\cseries_strings.h"
#include "omaha\memory\byte_swapping.h"
#include "omaha\memory\data_debug.h"
#include "omaha\memory\data_persist.h"
#include "omaha\memory\persist.h"
#include "omaha\memory\wrapped_arrays.h"

/* ---------- constants */

/* ---------- definitions */

struct s_wide_data_partition
{
    long partition_index;
    s_data_array * data;
};

struct s_wide_data_array
{
    c_static_string<32> name;
    long partition_maximum_count;
    long datum_size;
    long alignment_bits;
    c_allocation_interface * allocation;
    c_smart_data_array<s_wide_data_partition> partition_data;
    bool fixed_partition_count;
    unsigned long signature;
};

struct s_wide_data_array_header
{
    s_wide_data_array_header(void);

    c_static_string<32> name;
    long partition_maximum_count;
    long datum_size;
    long alignment_bits;
    unsigned long signature;
};

class c_wide_data_partition_persister : public c_datum_persister
{
public:
    c_wide_data_partition_persister(s_wide_data_array * wide_data, byte_swap_definition * definition, c_datum_persister * persister);
    virtual bool write_datum_for_save(c_basic_buffer<void const> const & datum, c_persist_stream * persist_stream);

private:
    s_wide_data_array * m_wide_data;
    byte_swap_definition * m_definition;
    c_datum_persister * m_persister;
};

class c_wide_data_partition_restorer : public c_datum_restorer
{
public:
    c_wide_data_partition_restorer(s_wide_data_array * wide_data, byte_swap_definition * definition, c_datum_restorer * restorer);
    virtual bool restore_datum_from_load(c_basic_buffer<void> & datum, c_persist_stream * persist_stream);

private:
    s_wide_data_array * m_wide_data;
    byte_swap_definition * m_definition;
    c_datum_restorer * m_restorer;
};

class c_wide_data_partition_recreater : public c_datum_restorer
{
public:
    c_wide_data_partition_recreater(s_wide_data_array * wide_data, byte_swap_definition * definition, c_datum_restorer * restorer);
    virtual bool restore_datum_from_load(c_basic_buffer<void> & datum, c_persist_stream * persist_stream);

private:
    s_wide_data_array * m_wide_data;
    byte_swap_definition * m_definition;
    c_datum_restorer * m_restorer;
};

/* ---------- prototypes */

template<typename t_type>
extern bool operator==(t_type const & lhs, e_none_sentinel const & rhs);

template<typename t_type>
extern bool operator!=(t_type const & lhs, e_none_sentinel const & rhs);

extern __int64 wide_data_partition_datum_new(s_wide_data_array * wide_data, long partition_index);
extern __int64 wide_datum_index_from_partition_and_datum_index(long partition_index, long datum_index);
extern long partition_index_from_wide_datum_index(__int64 wide_datum_index);
extern long datum_index_from_wide_datum_index(__int64 wide_datum_index);
extern bool wide_data_initialize_partition(s_wide_data_array * wide_data, s_wide_data_partition * partition);
extern long wide_data_create_partition(s_wide_data_array * wide_data);
extern void wide_data_delete_all(s_wide_data_array * wide_data);
extern s_wide_data_array * wide_data_new(char const * name, long partition_maximum_count, long datum_size, long alignment_bits, long unused_maximum_count, c_allocation_interface * allocation, char const * file, long line);
extern void wide_data_dispose(s_wide_data_array * wide_data, char const * file, long line);
extern void * wide_datum_get(s_wide_data_array * wide_data, __int64 wide_index);
extern void * wide_datum_try_and_get(s_wide_data_array const * wide_data, __int64 wide_index);
extern __int64 wide_datum_new(s_wide_data_array * wide_data);
extern void wide_datum_delete(s_wide_data_array * wide_data, __int64 wide_index);
extern __int64 wide_data_first_index(s_wide_data_array const * wide_data);
extern __int64 wide_data_next_index(s_wide_data_array const * wide_data, __int64 wide_index);
extern long wide_data_persist_compact_size(s_wide_data_array const * wide_data);
extern bool wide_data_persist(s_wide_data_array const * wide_data, c_persist_stream * persist_stream, byte_swap_definition * datum_bs_definition, c_datum_persister * datum_persister);
extern bool wide_data_restore(s_wide_data_array * wide_data, c_persist_stream * persist_stream, byte_swap_definition * datum_bs_definition, c_datum_restorer * datum_restorer);
extern bool wide_data_recreate_from_stream(s_wide_data_array ** wide_data_out, char const * name, long partition_maximum_count, long datum_size, long alignment_bits, long unused_maximum_count, c_allocation_interface * allocation, c_persist_stream * persist_stream, byte_swap_definition * datum_bs_definition, c_datum_restorer * datum_restorer);

/* ---------- globals */

/* ---------- public code */

#endif // __WIDE_DATA_ARRAY_H__

