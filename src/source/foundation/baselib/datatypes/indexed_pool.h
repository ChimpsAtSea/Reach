#ifndef __INDEXED_POOL_H__
#define __INDEXED_POOL_H__
#pragma once

/* ---------- headers */

#include "core\corelib\cseries\cseries_asserts.h"

#pragma push_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "c:\\sd\\reach\\publishing\\main\\shared\\engine\\source\\foundation\\baselib\\datatypes\\indexed_pool.h"

/* ---------- constants */

/* ---------- definitions */

template<typename t_type, long k_size>
class c_indexed_pool
{
public:
    enum
    {
        k_invalid_handle = 0xFFFF,
    };

    union u_pool_entry
    {
        t_type element;
        unsigned short next_free;
    };

    c_indexed_pool(void)
    {
    }

    ~c_indexed_pool(void)
    {
    }

    void initialize(void)
    {
        m_free_head = 0;
        for (unsigned short i = 0; i < k_size - 1; i++)
        {
            m_entries[i].next_free = i + 1;
        }
        m_entries[k_size - 1].next_free = k_invalid_handle;
        m_num_free = k_size;
    }

    void dispose(void)
    {
        assert_tag_debug_untracked_jul_11_2011(87, m_num_free == k_size);
    }

    unsigned short alloc_handle(void)
    {
        unsigned short data_handle = k_invalid_handle;
        assert_tag_debug_untracked_jul_11_2011(96, m_num_free > 0);
        if (m_num_free != 0)
        {
            data_handle = m_free_head;
            m_num_free--;
            m_free_head = m_entries[data_handle].next_free;
        }
        return data_handle;
    }

    void free_handle(unsigned short & data_handle)
    {
        assert_tag_debug_untracked_jul_11_2011(112, data_handle < k_size);
        u_pool_entry * entry = &m_entries[data_handle];
        entry->next_free = m_free_head;
        m_free_head = data_handle;
        data_handle = k_invalid_handle;
        m_num_free++;
    }

    t_type * get_element(unsigned short const & data_handle)
    {
        assert_tag_debug_untracked_jul_11_2011(126, data_handle < k_size);
        return &m_entries[data_handle].element;
    }

private:
    u_pool_entry m_entries[k_size];
    unsigned long m_num_free;
    unsigned short m_free_head;
};

#pragma pop_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")

#endif // __INDEXED_POOL_H__
