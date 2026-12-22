#pragma once
#ifndef __TAG_FILE_LOAD_PREDICTOR_WINDOWS_H__
#define __TAG_FILE_LOAD_PREDICTOR_WINDOWS_H__

/* ---------- headers */

#include <xtl.h>
#include <algorithm>
#include <functional>

#include "omaha\cseries\cseries.h"
#include "core\corelib\cseries\cseries_asserts.h"
#include "core\corelib\cseries\cseries_events.h"
#include "core\corelib\cseries\cseries_macros.h"
#include "omaha\memory\static_arrays.h"
#include "omaha\memory\wrapped_arrays.h"
#include "omaha\tag_files\files.h"
#include "omaha\tag_files\monolithic_tag_file_index.h"
#include "omaha\toolbox\stop_watch.h"

/* ---------- constants */

/* ---------- definitions */

template<typename t_enum, typename t_storage, t_storage k_max>
class c_useful_flags :
    public c_flags_no_init<t_enum, t_storage, k_max, s_default_enum_string_resolver>
{
public:
    c_useful_flags(void)
    {
        this->clear();
    }

    c_useful_flags operator~(void) const
    {
        return c_useful_flags(~this->get_unsafe() & k_full_flags_mask);
    }

    bool is_clear(void) const
    {
        return this->get_unsafe() == 0;
    }

    bool is_full(void) const
    {
        return this->get_unsafe() == k_full_flags_mask;
    }

protected:
    c_useful_flags(t_storage raw_value)
    {
        this->set_unsafe(raw_value);
    }

    static t_storage const k_full_flags_mask = (static_cast<t_storage>(1) << k_max) - 1;
};

template<typename t_enum, long k_bit_count>
class c_big_flags_typed_no_init
{
public:
    void set(t_enum bit_index, bool value);
    bool test(t_enum bit_index) const;

protected:
    unsigned long m_storage[(k_bit_count + 31) >> 5];
};

template<typename t_enum, long k_bit_count>
class c_big_flags_typed :
    public c_big_flags_typed_no_init<t_enum, k_bit_count>
{
};

template<long k_bit_count>
class c_big_flags :
    public c_big_flags_typed<long, k_bit_count>
{
public:
    c_big_flags(void);
};

template<typename t_struct, typename t_member, typename t_predicate>
class member_compare_val_t
{
public:
    member_compare_val_t(t_member t_struct::* member, t_member const & value) :
        m_value(value),
        m_member(member)
    {
    }

    bool operator()(t_struct const & elem) const
    {
        t_predicate predicate;
        return predicate(m_value, elem.*m_member);
    }

private:
    t_member m_value;
    t_member t_struct::* m_member;
};

template<typename t_struct, typename t_member>
member_compare_val_t<t_struct, t_member, std::equal_to<t_member> > member_compare_val(
    t_member t_struct::* member,
    t_member const & value)
{
    return member_compare_val_t<t_struct, t_member, std::equal_to<t_member> >(member, value);
}

class c_rope_buffer :
    public c_wrapped_array<c_basic_buffer<void> >
{
public:
    c_rope_buffer(c_basic_buffer<void> * buffers, unsigned long buffer_count);

    bool copy_to(unsigned long offset, void * buffer, unsigned long size) const;
    bool setup_buffers(
        unsigned long offset,
        unsigned long size,
        c_basic_buffer<void> * out_buffers,
        unsigned long max_buffer_count,
        unsigned long * out_buffer_count);
    bool valid_range(unsigned long offset, unsigned long size) const;

private:
    bool valid_buffer_offset(unsigned long offset) const;

    unsigned long m_size;
};

class c_tag_file_load_predictor
{
public:
    struct s_tag_file_predicted_block
    {
        unsigned long priority;
        long transient_entry_index;
        void * data;
        s_tag_file_partition_block partition_block;

        bool operator<(s_tag_file_predicted_block const & other) const;
    };

    c_tag_file_load_predictor(
        c_monolithic_tag_file_index const * monolithic_index,
        c_wrapped_array<s_file_reference const *> const & tag_partition_files,
        long const * index_handles,
        unsigned long index_handle_count,
        unsigned long unused_parameter);
    ~c_tag_file_load_predictor(void);

    bool predict_more_tags(void);
    bool get_predicted_tag_buffer(long transient_entry_index, c_basic_buffer<void> * out_tag_buffer);
    void mark_as_visited(long transient_entry_index);

private:
    void predict_block_range(long start_block_index, long end_block_index);

    c_static_sized_dynamic_array<s_tag_file_predicted_block, 40000> m_predicted_blocks;
    s_static_array<HANDLE, 32> m_partition_handles;
    HANDLE m_io_completion_port;
    c_basic_buffer<void> m_prediction_storage;
    unsigned long m_next_prediction_storage_offset;
    unsigned long m_reserved_a694;
    unsigned long m_reserved_a698;
    unsigned short m_priority_prefix;
    unsigned short m_pad_a69e;
    long m_visited_bytes;
    bool m_async_io_enabled;
};

/* ---------- prototypes */

extern long lowest_bit_set(unsigned long value);

template<long k_maximum_length>
extern char * file_reference_get_fullpath(s_file_reference const * reference, char (&fullpath)[k_maximum_length]);

/* ---------- globals */

/* ---------- public code */

#endif // __TAG_FILE_LOAD_PREDICTOR_WINDOWS_H__
