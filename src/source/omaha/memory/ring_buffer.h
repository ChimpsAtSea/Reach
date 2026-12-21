#ifndef __RING_BUFFER_H__
#define __RING_BUFFER_H__
#pragma once

/* ---------- headers */

#include "core\corelib\cseries\cseries_asserts.h"
#include "omaha\cseries\cseries.h"

#pragma push_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\memory\\ring_buffer.h"

/* ---------- constants */

/* ---------- definitions */

class c_ring_buffer
{
private:
    long m_size;
    long m_first_element;
    long m_count;
public:
    c_ring_buffer(long size);
    ~c_ring_buffer(void);
    long size(void) const;
    long count(void) const;
    long available(void) const;
    bool empty(void) const;
    bool full(void) const;
    long first_element(void) const;
    long next_element(long element_index) const;
    long last_element(void) const;
    long current_element(void) const;
    long previous_element(long element_index) const;
    long nth_element(long element_offset_from_first) const;
    void clear(void);
    long add_element(void);
    long remove_element(void);
    long add_elements(long add_element_count);
    long remove_elements(long remove_element_count);
};

template<typename t_element, long k_element_count>
class t_static_ring_buffer : public c_ring_buffer
{
public:
    t_static_ring_buffer(void) :
        c_ring_buffer(k_element_count)
    {
    }
    ~t_static_ring_buffer(void)
    {
    }
    t_element & get_element(long element_index)
    {
        vassert_tag_debug_untracked_jul_11_2011(75, element_index>=0 && element_index<k_element_count, "element_index>=0 && element_index<COUNT");
        return m_elements[element_index];
    }

private:
    t_element m_elements[k_element_count];
};

struct s_ring_stream_block_signature
{
    unsigned long signature;
    long block_size;
};

class c_ring_stream
{
public:
    void attach(long storage_size, unsigned char * storage_buffer);
    void detach(void);
    void set_enforcement(bool enforce);
    bool attached(void) const;
    long size(void) const;
    long current_size(void) const;
    bool empty(void) const;
    bool can_add_block(long block_data_size) const;
    void clear(void);
    long add_block(long block_data_size, void const * block_data);
    void retrieve_block(long block_index, long block_size, void * out_block_data);
    long remove_block(long block_data_size, void * out_block_data);

private:
    void write_data_internal(long start_relative_offset, long write_size, void const * data);
    void read_data_internal(long start_relative_offset, long read_size, void * data);
    void write_garbage_internal(long start_relative_offset, long garbage_size);

    bool m_enforcement;
    long m_size;
    unsigned char * m_storage;
    long m_start_offset;
    long m_data_size;
};

class c_coherent_ring_buffer
{
public:
    c_coherent_ring_buffer(void);
    ~c_coherent_ring_buffer(void);
    void clear(void);
    void attach(long storage_size, unsigned char * storage_buffer);
    void detach(void);
    bool allocate_block(long block_size, long alignment, void ** out_block, unsigned int * out_allocated_size);
    void release_block(long block_size);
    bool can_allocate_block(long block_size, long alignment) const;

private:
    unsigned char * m_storage;
    long m_write_offset;
    long m_read_offset;
    long m_used_size;
    long m_size;
};

/* ---------- prototypes */

inline long next_multiple(unsigned int value, unsigned int multiple)
{
    return ((value + multiple - 1) / multiple) * multiple;
}

/* ---------- globals */

const unsigned long k_ring_stream_block_signature = 'ring';

/* ---------- public code */

#pragma pop_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")

#endif // __RING_BUFFER_H__
