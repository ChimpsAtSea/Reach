#pragma push_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\foundation\\threadlib/multithreading/datatypes/thread_safe_linked_list.inl"

template<typename t_type>
struct t_thread_safe_list
{
    struct s_list_element : t_type
    {
        s_list_element * next;
    };

    s_list_element * m_head;
    s_critical_section m_critical_section;

    long size(void)
    {
        long count = 0;
        s_list_element * element = NULL;
        lock();
        element = m_head;
        while (element != NULL)
        {
            count++;
            element = element->next;
        }
        unlock();
        return count;
    }

    s_list_element * get_and_remove_head_element(void)
    {
        s_list_element * element = NULL;
        lock();
        element = m_head;
        if (element != NULL)
        {
            remove_element_assumes_locked(element);
        }
        unlock();
        return element;
    }

    void lock(void)
    {
        critical_section_enter_internal(m_critical_section, _critical_section_recursive_0);
    }

    void unlock(void)
    {
        critical_section_leave_internal(m_critical_section, _critical_section_recursive_0);
    }

    bool remove_element_assumes_locked(s_list_element * element)
    {
        bool found = false;
        assert_tag_debug_untracked_jul_11_2011(221, element!=NULL);
        assert_tag_debug_untracked_jul_11_2011(222, critical_section_inside(m_critical_section));
        if (m_head == element)
        {
            m_head = m_head->next;
            found = true;
        }
        else
        {
            s_list_element * current = m_head;
            while (current != NULL && !found)
            {
                if (current->next == element)
                {
                    current->next = element->next;
                    found = true;
                }
                current = current->next;
            }
        }
        assert_tag_debug_untracked_jul_11_2011(248, m_head!=element);
        return found;
    }

    template<typename t_visitor>
    void visit_list(t_visitor * visitor)
    {
        assert_tag_debug_untracked_jul_11_2011(72, visitor);
        lock();
        visitor->visit(m_head);
        unlock();
    }

    template<typename t_comparer>
    void add_element_ordered_assumes_locked(s_list_element * element, t_comparer & comparer)
    {
        assert_tag_debug_untracked_jul_11_2011(163, element!=NULL);
        assert_tag_debug_untracked_jul_11_2011(164, element!=m_head);
        assert_tag_debug_untracked_jul_11_2011(165, critical_section_inside(m_critical_section));
        if (m_head == NULL)
        {
            m_head = element;
            element->next = NULL;
        }
        else if (comparer(*element, *m_head))
        {
            element->next = m_head;
            m_head = element;
        }
        else
        {
            s_list_element * current = m_head;
            while (true)
            {
                if (current->next == NULL)
                {
                    current->next = element;
                    element->next = NULL;
                    break;
                }
                else if (comparer(*element, *current->next))
                {
                    element->next = current->next;
                    current->next = element;
                    break;
                }
                assert_tag_debug_untracked_jul_11_2011(206, current->next != NULL);
                current = current->next;
            }
        }
        assert_tag_debug_untracked_jul_11_2011(212, element->next != element);
    }
};

#pragma pop_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
