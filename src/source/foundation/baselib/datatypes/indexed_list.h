#ifndef __INDEXED_LIST_H__
#define __INDEXED_LIST_H__
#pragma once

/* ---------- headers */

#include "core\corelib\cseries\cseries_asserts.h"

#pragma push_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "c:\\sd\\reach\\publishing\\main\\shared\\engine\\source\\foundation\\baselib\\datatypes\\indexed_list.h"

/* ---------- constants */

unsigned short const k_il_index_null = 0xFFFF;

/* ---------- definitions */

struct s_il_node
{
    unsigned short next;
    unsigned short prev;
};

template<typename t_type, long k_size>
class c_indexed_list
{
public:
    class iterator
    {
    public:
        iterator(c_indexed_list * list, unsigned short prev, unsigned short current, unsigned short next) :
            m_list(list),
            m_prev(prev),
            m_current(current),
            m_next(next)
        {
        }

        t_type & operator*(void)
        {
            return m_list->get_data(m_current);
        }

        iterator & operator++(void)
        {
            m_prev = m_current;
            m_current = m_next;
            m_next = m_list->get_next(m_current);
            return *this;
        }

        bool operator==(iterator const & other) const
        {
            return other.m_current == m_current && other.m_list == m_list;
        }

        bool operator!=(iterator const & other) const
        {
            return !(*this == other);
        }

        c_indexed_list * m_list;
        unsigned short m_prev;
        unsigned short m_current;
        unsigned short m_next;
    };

    class const_iterator
    {
    public:
        const_iterator(iterator const & it) :
            m_list(it.m_list),
            m_prev(it.m_prev),
            m_current(it.m_current),
            m_next(it.m_next)
        {
        }

        t_type const & operator*(void) const
        {
            return m_list->get_data(m_current);
        }

        const_iterator & operator++(void)
        {
            m_prev = m_current;
            m_current = m_next;
            m_next = m_list->get_next(m_current);
            return *this;
        }

        bool operator==(const_iterator const & other) const
        {
            return other.m_current == m_current && other.m_list == m_list;
        }

        bool operator!=(const_iterator const & other) const
        {
            return !(*this == other);
        }

        c_indexed_list const * m_list;
        unsigned short m_prev;
        unsigned short m_current;
        unsigned short m_next;
    };

    void initialize(void)
    {
        clear();
    }

    void dispose(void)
    {
        assert_tag_debug_untracked_jul_11_2011(383, m_num_nodes == 0);
    }

    void clear(void)
    {
        m_capacity = k_size;
        m_num_nodes = 0;
        m_num_free = 0;
        m_free = k_il_index_null;
        m_head = k_il_index_null;
        m_tail = k_il_index_null;
        for (long i = k_size; i != 0;)
        {
            i--;
            s_il_node * node = &m_nodes[i];
            node->next = k_il_index_null;
            node->prev = k_il_index_null;
            push(node);
        }
    }

    bool push_front(t_type const & data)
    {
        bool pushed = false;
        if (m_num_nodes == 0)
        {
            m_head = pop();
            m_tail = m_head;
            assert_tag_debug_untracked_jul_11_2011(427, m_head != k_il_index_null);
            pushed = true;
        }
        else
        {
            unsigned short old_head = m_head;
            unsigned short new_head = pop();
            if (new_head != k_il_index_null)
            {
                m_head = new_head;
                pushed = true;
                m_nodes[m_head].next = old_head;
                m_nodes[old_head].prev = m_head;
            }
        }
        if (pushed)
        {
            m_data[m_head] = data;
            m_num_nodes++;
        }
        return pushed;
    }

    bool push_back(t_type const & data)
    {
        bool pushed = false;
        if (m_num_nodes == 0)
        {
            m_head = pop();
            m_tail = m_head;
            assert_tag_debug_untracked_jul_11_2011(471, m_head != k_il_index_null);
            pushed = true;
        }
        else
        {
            unsigned short tail_index = m_tail;
            unsigned short free_index = pop();
            if (free_index != k_il_index_null)
            {
                m_tail = free_index;
                pushed = true;
                m_nodes[m_tail].prev = tail_index;
                m_nodes[tail_index].next = m_tail;
            }
        }
        if (pushed)
        {
            m_data[m_tail] = data;
            m_num_nodes++;
        }
        return pushed;
    }

    t_type pop_head(void)
    {
        assert_tag_debug_untracked_jul_11_2011(504, m_num_nodes > 0);
        m_num_nodes--;
        unsigned short popped_index = m_head;
        s_il_node * entry_node = &m_nodes[popped_index];
        m_head = entry_node->next;
        push(entry_node);
        if (m_head != k_il_index_null)
        {
            m_nodes[m_head].prev = k_il_index_null;
        }
        return m_data[popped_index];
    }

    void remove(iterator & it)
    {
        if (it.m_current != k_il_index_null)
        {
            unsigned short remove_idx = it.m_current;
            it.m_current = it.m_next;
            it.m_next = get_next(it.m_current);
            remove_indexed(remove_idx);
        }
    }

    iterator begin(void)
    {
        unsigned short current = get_head();
        unsigned short previous = get_prev(current);
        unsigned short next = get_next(current);
        return iterator(this, previous, current, next);
    }

    iterator end(void)
    {
        unsigned short tail_index = get_tail();
        unsigned short cur_node = k_il_index_null;
        unsigned short next_node = k_il_index_null;
        return iterator(this, tail_index, cur_node, next_node);
    }

private:
    unsigned short pop(void)
    {
        unsigned short index = m_free;
        if (index != k_il_index_null)
        {
            s_il_node * node = &m_nodes[m_free];
            if (node != NULL)
            {
                m_free = node->next;
            }
            else
            {
                m_free = k_il_index_null;
            }
            if (m_num_free > 1 && m_free == k_il_index_null)
            {
                assert_tag_debug_untracked_jul_11_2011(57, 0);
            }
            if (node != NULL)
            {
                node->next = k_il_index_null;
                node->prev = k_il_index_null;
            }
            if (index != k_il_index_null)
            {
                m_num_free--;
            }
        }
        return index;
    }

    void push(s_il_node * node)
    {
        node->next = m_free;
        m_free = static_cast<unsigned short>(node - m_nodes);
        m_num_free++;
    }

    void remove_indexed(unsigned short index)
    {
        if (index != k_il_index_null)
        {
            assert_tag_debug_untracked_jul_11_2011(531, m_num_nodes > 0);
            m_num_nodes--;
            s_il_node * node = &m_nodes[index];
            if (index == m_head)
            {
                m_head = node->next;
            }
            if (index == m_tail)
            {
                m_tail = node->prev;
            }
            if (node->prev != k_il_index_null)
            {
                m_nodes[node->prev].next = node->next;
            }
            if (node->next != k_il_index_null)
            {
                m_nodes[node->next].prev = node->prev;
            }
            push(node);
        }
    }

    unsigned short get_next(unsigned short index) const
    {
        unsigned short next;
        if (index != k_il_index_null)
        {
            next = m_nodes[index].next;
        }
        else
        {
            next = k_il_index_null;
        }
        return next;
    }

    unsigned short get_prev(unsigned short index) const
    {
        unsigned short prev;
        if (index != k_il_index_null)
        {
            prev = m_nodes[index].prev;
        }
        else
        {
            prev = k_il_index_null;
        }
        return prev;
    }

    unsigned short get_head(void) const
    {
        return m_head;
    }

    unsigned short get_tail(void) const
    {
        return m_tail;
    }

    t_type & get_data(unsigned short index)
    {
        return m_data[index];
    }

    t_type const & get_data(unsigned short index) const
    {
        return m_data[index];
    }

    s_il_node m_nodes[k_size];
    t_type m_data[k_size];
    long m_num_nodes;
    long m_num_free;
    long m_capacity;
    unsigned short m_head;
    unsigned short m_tail;
    unsigned short m_free;
};

#pragma pop_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")

#endif // __INDEXED_LIST_H__
