#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\memory\\ring_buffer.cpp"

/* ---------- headers */

#include "omaha\memory\ring_buffer.h"
#include "core\corelib\cseries\cseries_asserts.h"
#include <string.h>

/* ---------- constants */

/* ---------- definitions */

/* ---------- prototypes */

template<typename t_type>
bool operator!=(t_type const & lhs, e_none_sentinel const & rhs);

/* ---------- globals */

/* ---------- public code */

long c_ring_buffer::size(void) const
{
    return m_size;
}

long c_ring_buffer::count(void) const
{
    vassert_tag_debug_untracked_jul_11_2011(25, m_count >= 0 && m_count <= m_size, "element_count>=0 && element_count<=ring_size");
    return m_count;
}

long c_ring_buffer::available(void) const
{
    return m_size - count();
}

bool c_ring_buffer::empty(void) const
{
    return count() == 0;
}

bool c_ring_buffer::full(void) const
{
    return count() == m_size;
}

long c_ring_buffer::first_element(void) const
{
    return empty() ? NONE : m_first_element;
}

long c_ring_buffer::next_element(long element_index) const
{
    long next_index = NONE;

    if (element_index != NONE)
    {
        long offset = (element_index - m_first_element + m_size) % m_size;
        if (offset >= 0 && offset < m_count - 1)
        {
            next_index = (element_index + 1) % m_size;
        }
    }

    return next_index;
}

long c_ring_buffer::last_element(void) const
{
    long element_index = empty() ? NONE : (m_first_element + count() - 1) % m_size;
    return element_index;
}

long c_ring_buffer::current_element(void) const
{
    return (m_first_element + count()) % m_size;
}

long c_ring_buffer::previous_element(long element_index) const
{
    long previous_element_index = NONE;

    if (element_index != NONE)
    {
        long offset = (element_index - m_first_element + m_size) % m_size;
        if (offset > 0 && offset < m_count)
        {
            previous_element_index = (element_index + m_size - 1) % m_size;
            assert_tag_debug_untracked_jul_11_2011(101, next_element(previous_element_index)==element_index);
        }
    }

    return previous_element_index;
}

long c_ring_buffer::nth_element(long element_offset_from_first) const
{
    long element_index = (m_first_element + element_offset_from_first) % m_size;
    vassert_tag_debug_untracked_jul_11_2011(113, element_offset_from_first >= 0 && element_offset_from_first < count(), "element_offset_from_first >= 0 && element_offset_from_first < count()");
    return element_index;
}

void c_ring_buffer::clear(void)
{
    m_first_element = 0;
    m_count = 0;
}

long c_ring_buffer::add_element(void)
{
    assert_tag_debug_untracked_jul_11_2011(133, !full());
    long element_index = (m_first_element + m_count) % m_size;
    m_count++;
    return element_index;
}

long c_ring_buffer::remove_element(void)
{
    long element_index = NONE;

    if (!empty())
    {
        element_index = m_first_element;
        m_first_element = (m_first_element + 1) % m_size;
        m_count--;
    }

    return element_index;
}

long c_ring_buffer::add_elements(long add_element_count)
{
    vassert_tag_debug_untracked_jul_11_2011(162, add_element_count>0 && add_element_count<=m_size, "add_element_count>0 && add_element_count<=ring_size");
    vassert_tag_debug_untracked_jul_11_2011(163, m_count + add_element_count <= m_size, "element_count + add_element_count <= ring_size");
    long element_index = (m_first_element + m_count) % m_size;
    m_count += add_element_count;
    return element_index;
}

long c_ring_buffer::remove_elements(long remove_element_count)
{
    long element_index = NONE;

    vassert_tag_debug_untracked_jul_11_2011(175, remove_element_count>0 && remove_element_count<=m_size, "remove_element_count>0 && remove_element_count<=ring_size");

    if (m_count >= remove_element_count)
    {
        element_index = m_first_element;
        m_first_element = (m_first_element + remove_element_count) % m_size;
        m_count -= remove_element_count;
    }

    return element_index;
}

void c_ring_stream::attach(long storage_size, unsigned char * storage_buffer)
{
    assert_tag_debug_untracked_jul_11_2011(193, !attached());
    vassert_tag_debug_untracked_jul_11_2011(194, storage_size>0, "storage_size>0");
    assert_tag_debug_untracked_jul_11_2011(195, storage_buffer);

    m_size = storage_size;
    m_storage = storage_buffer;
    clear();
}

void c_ring_stream::detach(void)
{
    assert_tag_debug_untracked_jul_11_2011(208, attached());

    m_size = 0;
    m_storage = NULL;
}

void c_ring_stream::set_enforcement(bool enforce)
{
    assert_tag_debug_untracked_jul_11_2011(218, !attached());

    m_enforcement = enforce;
}

bool c_ring_stream::attached(void) const
{
    return m_storage != NULL;
}

long c_ring_stream::size(void) const
{
    assert_tag_debug_untracked_jul_11_2011(235, attached());
    return m_size;
}

long c_ring_stream::current_size(void) const
{
    assert_tag_debug_untracked_jul_11_2011(242, attached());
    vassert_tag_debug_untracked_jul_11_2011(243, m_data_size>=0 && m_data_size<=m_size, "data_size>=0 && data_size<=ring_size");
    return m_data_size;
}

bool c_ring_stream::empty(void) const
{
    assert_tag_debug_untracked_jul_11_2011(250, attached());
    return current_size() == 0;
}

bool c_ring_stream::can_add_block(long block_data_size) const
{
    long needed_size = block_data_size;

    assert_tag_debug_untracked_jul_11_2011(259, attached());

    if (m_enforcement)
    {
        needed_size += sizeof(s_ring_stream_block_signature);
    }

    return current_size() + needed_size <= size();
}

void c_ring_stream::clear(void)
{
    assert_tag_debug_untracked_jul_11_2011(273, attached());

    m_start_offset = 0;
    m_data_size = 0;
    write_garbage_internal(0, m_size);
}

long c_ring_stream::add_block(long block_data_size, void const * block_data)
{
    long block_index = NONE;

    assert_tag_debug_untracked_jul_11_2011(293, attached());

    if (can_add_block(block_data_size))
    {
        block_index = (m_start_offset + m_data_size) % m_size;
        long write_index = block_index;
        long total_size = block_data_size;

        if (m_enforcement)
        {
            s_ring_stream_block_signature signature;
            signature.signature = k_ring_stream_block_signature;
            signature.block_size = block_data_size;
            write_data_internal(write_index, sizeof(signature), &signature);
            write_index = (write_index + sizeof(signature)) % m_size;
            total_size += sizeof(signature);
        }

        if (block_data_size > 0)
        {
            write_data_internal(write_index, block_data_size, block_data);
        }

        vassert_tag_debug_untracked_jul_11_2011(326, m_data_size+total_size <= m_size, "data_size+block_data_size <= ring_size");
        m_data_size += total_size;
    }

    return block_index;
}

void c_ring_stream::retrieve_block(long block_index, long block_size, void * out_block_data)
{
    long read_offset = block_index;

    assert_tag_debug_untracked_jul_11_2011(341, attached());
    vassert_tag_debug_untracked_jul_11_2011(344, block_index>=0 && block_index<m_size, "block_index>=0 && block_index<ring_size");

    if (m_enforcement)
    {
        s_ring_stream_block_signature signature;
        read_data_internal(read_offset, sizeof(signature), &signature);
        assert_tag_debug_untracked_jul_11_2011(353, signature.signature==k_ring_stream_block_signature);
        assert_tag_debug_untracked_jul_11_2011(354, signature.block_size==block_size);
        read_offset = (read_offset + sizeof(signature)) % m_size;
    }

    if (out_block_data != NULL)
    {
        read_data_internal(read_offset, block_size, out_block_data);
    }
}

long c_ring_stream::remove_block(long block_data_size, void * out_block_data)
{
    long total_block_size = block_data_size;
    long start_offset = m_start_offset;

    assert_tag_debug_untracked_jul_11_2011(377, attached());

    retrieve_block(m_start_offset, block_data_size, out_block_data);

    if (m_enforcement)
    {
        total_block_size += sizeof(s_ring_stream_block_signature);
    }

    write_garbage_internal(m_start_offset, total_block_size);

    vassert_tag_debug_untracked_jul_11_2011(395, m_data_size>=total_block_size, "data_size>=block_data_size");
    m_start_offset = (m_start_offset + total_block_size) % m_size;
    m_data_size -= total_block_size;

    return start_offset;
}

/* ---------- private code */

void c_ring_stream::write_data_internal(long start_relative_offset, long write_size, void const * data)
{
    void const * data_ptr = data;
    long offset = (start_relative_offset - m_start_offset + m_size) % m_size;

    vassert_tag_debug_untracked_jul_11_2011(418, offset>=m_data_size, "start_relative_offset>=data_size");
    vassert_tag_debug_untracked_jul_11_2011(419, offset+write_size<=m_size, "start_relative_offset+write_size<=ring_size");

    long first_size = (m_size - start_relative_offset > write_size) ? write_size : (m_size - start_relative_offset);
    long tail_size = write_size - first_size;

    if (first_size > 0)
    {
        memcpy(m_storage + start_relative_offset, data_ptr, first_size);
    }
    if (tail_size > 0)
    {
        memcpy(m_storage, static_cast<unsigned char const *>(data_ptr) + first_size, tail_size);
    }
}

void c_ring_stream::read_data_internal(long start_relative_offset, long read_size, void * data)
{
    void * destination = data;
    long second_size = (start_relative_offset - m_start_offset + m_size) % m_size;

    vassert_tag_debug_untracked_jul_11_2011(453, second_size+read_size<=m_data_size, "start_relative_offset+read_size<=data_size");

    long first_size = (m_size - start_relative_offset > read_size) ? read_size : (m_size - start_relative_offset);
    long tail_size = read_size - first_size;

    if (first_size > 0)
    {
        memcpy(destination, m_storage + start_relative_offset, first_size);
    }
    if (tail_size > 0)
    {
        memcpy(static_cast<unsigned char *>(destination) + first_size, m_storage, tail_size);
    }
}

void c_ring_stream::write_garbage_internal(long start_relative_offset, long garbage_size)
{
    long head_size = (m_size - start_relative_offset > garbage_size) ? garbage_size : (m_size - start_relative_offset);
    long second_chunk_size = garbage_size - head_size;

    vassert_tag_debug_untracked_jul_11_2011(482, m_storage, "storage");

    if (head_size > 0)
    {
        memset(m_storage + start_relative_offset, 0xcd, head_size);
    }
    if (second_chunk_size > 0)
    {
        memset(m_storage, 0xcd, second_chunk_size);
    }
}

/* ---------- public code */

c_coherent_ring_buffer::c_coherent_ring_buffer(void)
{
    detach();
}

c_coherent_ring_buffer::~c_coherent_ring_buffer(void)
{
}

void c_coherent_ring_buffer::clear(void)
{
    m_write_offset = 0;
    m_read_offset = 0;
    m_used_size = 0;
}

void c_coherent_ring_buffer::attach(long storage_size, unsigned char * storage_buffer)
{
    assert_tag_debug_untracked_jul_11_2011(522, storage_buffer);

    m_storage = storage_buffer;
    m_size = storage_size;
    clear();
}

void c_coherent_ring_buffer::detach(void)
{
    m_storage = NULL;
    m_size = 0;
}

bool c_coherent_ring_buffer::allocate_block(long block_size, long alignment, void ** out_block, unsigned int * out_allocated_size)
{
    bool success = false;
    long allocated_size = next_multiple(block_size, alignment);
    long write_offset = m_write_offset;

    if (static_cast<unsigned long>(write_offset + allocated_size) <= static_cast<unsigned long>(m_size))
    {
        if (static_cast<unsigned long>(write_offset) >= static_cast<unsigned long>(m_read_offset))
        {
            success = true;
        }
        else if (static_cast<unsigned long>(write_offset + allocated_size) < static_cast<unsigned long>(m_read_offset))
        {
            success = true;
        }
    }
    else
    {
        if (static_cast<unsigned long>(allocated_size) < static_cast<unsigned long>(m_read_offset))
        {
            success = true;
            write_offset = 0;
        }
    }

    if (success)
    {
        *out_block = m_storage + write_offset;
        m_write_offset = write_offset + allocated_size;
        m_used_size += allocated_size;
        *out_allocated_size = allocated_size;
    }
    else
    {
        *out_allocated_size = 0;
        *out_block = NULL;
    }

    return success;
}

void c_coherent_ring_buffer::release_block(long block_size)
{
    long next_read_offset = m_read_offset + block_size;
    if (static_cast<unsigned long>(next_read_offset) > static_cast<unsigned long>(m_size))
    {
        next_read_offset = block_size;
    }
    m_read_offset = next_read_offset;
    m_used_size -= block_size;
}

bool c_coherent_ring_buffer::can_allocate_block(long block_size, long alignment) const
{
    bool success = false;
    long allocated_size = next_multiple(block_size, alignment);
    long write_offset = m_write_offset;

    if (static_cast<unsigned long>(write_offset + allocated_size) <= static_cast<unsigned long>(m_size))
    {
        if (static_cast<unsigned long>(write_offset) >= static_cast<unsigned long>(m_read_offset))
        {
            success = true;
        }
        else if (static_cast<unsigned long>(write_offset + allocated_size) < static_cast<unsigned long>(m_read_offset))
        {
            success = true;
        }
    }
    else
    {
        if (static_cast<unsigned long>(allocated_size) < static_cast<unsigned long>(m_read_offset))
        {
            success = true;
        }
    }

    return success;
}
