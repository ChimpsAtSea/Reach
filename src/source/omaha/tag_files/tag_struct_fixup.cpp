#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\tag_files\\tag_struct_fixup.cpp"

/* ---------- headers */

#include "omaha\tag_files\tag_struct_fixup.h"

/* ---------- constants */

/* ---------- definitions */

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

void tag_struct_initialize(c_basic_buffer<void> & struct_buffer, s_tag_struct_definition const * struct_definition)
{
    tag_struct_construct_in_place(struct_definition, struct_buffer, 1);
}

void tag_struct_dispose(c_basic_buffer<void> & struct_buffer, s_tag_struct_definition const * struct_definition, c_tag_allocator * allocator)
{
    tag_struct_destroy_in_place(struct_definition, struct_buffer, 1);
}

bool tag_struct_fixup_manually(
    s_tag_struct_definition const * root_struct_definition,
    c_basic_buffer<void> & source_struct,
    s_tag_struct_definition const * source_struct_definition,
    c_basic_buffer<void> & dest_struct,
    s_tag_struct_definition const * dest_struct_definition,
    c_tag_allocator * allocator,
    bool source_from_disk)
{
    bool result = true;
    c_tag_struct_fixup_iterator iterator(source_struct, source_struct_definition, dest_struct, dest_struct_definition, allocator);
    bool from_disk = source_from_disk;
    while (result && iterator.next())
    {
        c_basic_buffer<void> source = iterator.get_source_struct();
        c_basic_buffer<void> dest = iterator.get_dest_struct();
        {
            s_tag_struct_definition const * dest_struct_definition = iterator.get_dest_struct_definition();
            s_tag_struct_definition const * source_struct_definition = iterator.get_source_struct_definition();

            assert_tag_debug_untracked_jul_11_2011(183, dest_struct_definition);
            assert_tag_debug_untracked_jul_11_2011(184, source_struct_definition);
            assert_tag_debug_untracked_jul_11_2011(186, dest_struct_definition->get_ancestor_definition()==source_struct_definition);
            assert_tag_debug_untracked_jul_11_2011(187, dest_struct_definition->get_struct_vtable()->has_fixup_old_struct_proc() || dest_struct_definition->get_struct_vtable()->has_fixup_old_struct_from_disk_proc());
            assert_tag_debug_untracked_jul_11_2011(188, dest_struct_definition->get_struct_vtable()->has_fixup_old_struct_definition());

            tag_struct_initialize(dest, dest_struct_definition);
            if (dest_struct_definition->get_struct_vtable()->has_fixup_old_struct_proc())
            {
                result = dest_struct_definition->get_struct_vtable()->fixup_old_struct_thunk(
                    source,
                    source_struct_definition,
                    dest,
                    dest_struct_definition,
                    allocator,
                    from_disk);
            }
            else
            {
                assert_tag_debug_untracked_jul_11_2011(198, dest_struct_definition->get_struct_vtable()->has_fixup_old_struct_from_disk_proc());
                result = dest_struct_definition->get_struct_vtable()->fixup_old_struct_from_disk_thunk(
                    root_struct_definition,
                    source,
                    source_struct_definition,
                    dest,
                    dest_struct_definition,
                    allocator,
                    from_disk);
            }

            if (iterator.can_dispose_source_struct())
            {
                tag_struct_dispose(source, source_struct_definition, allocator);
            }
            from_disk = false;
        }
    }
    return result;
}

c_tag_struct_fixup_iterator::c_tag_struct_fixup_iterator(
    c_basic_buffer<void> & source_struct,
    s_tag_struct_definition const * source_struct_definition,
    c_basic_buffer<void> & dest_struct,
    s_tag_struct_definition const * dest_struct_definition,
    c_tag_allocator * allocator) :
    m_source_struct_definition(source_struct_definition),
    m_dest_struct_definition(dest_struct_definition),
    m_allocator(allocator),
    m_source_struct(source_struct),
    m_dest_struct(dest_struct),
    m_step_index(NONE)
{
    long max_struct_size = 0;
    long maximum_alignment_bits = 0;
    long fixup_count = 0;
    for (s_tag_struct_definition const * struct_definition_iterator = source_struct_definition;
        struct_definition_iterator != dest_struct_definition;
        struct_definition_iterator = struct_definition_iterator->get_descendent_definition(), fixup_count++)
    {
        assert_tag_debug_untracked_jul_11_2011(56, struct_definition_iterator);
        max_struct_size = MAX(max_struct_size, struct_definition_iterator->get_struct_size());
        maximum_alignment_bits = MAX(maximum_alignment_bits, struct_definition_iterator->get_alignment_bits());
    }
    m_maximum_alignment_bits = maximum_alignment_bits;
    if (fixup_count > 1)
    {
        m_temp_buffers[0].set_buffer(m_allocator->allocate_buffer(max_struct_size, maximum_alignment_bits, m_source_struct_definition->get_name()), max_struct_size);
    }
    if (fixup_count > 2)
    {
        m_temp_buffers[1].set_buffer(m_allocator->allocate_buffer(max_struct_size, maximum_alignment_bits, m_source_struct_definition->get_name()), max_struct_size);
    }
    m_current_source_definition = NULL;
    m_current_dest_definition = source_struct_definition;
}

c_tag_struct_fixup_iterator::~c_tag_struct_fixup_iterator(void)
{
    for (long index = 0; index < s_static_array<c_basic_buffer<void>, 2>::get_count(); index++)
    {
        if (!m_temp_buffers[index].empty())
        {
            m_allocator->deallocate_buffer(m_temp_buffers[index].begin(), m_maximum_alignment_bits);
            m_temp_buffers[index].set_buffer(NULL, 0);
        }
    }
}

bool c_tag_struct_fixup_iterator::next(void)
{
    m_step_index++;
    m_current_source_definition = m_current_dest_definition;
    m_current_dest_definition = m_current_source_definition->get_descendent_definition();
    return m_current_source_definition != m_dest_struct_definition;
}

s_tag_struct_definition const * c_tag_struct_fixup_iterator::get_dest_struct_definition(void) const
{
    return m_current_dest_definition;
}

s_tag_struct_definition const * c_tag_struct_fixup_iterator::get_source_struct_definition(void) const
{
    return m_current_source_definition;
}

c_basic_buffer<void> & c_tag_struct_fixup_iterator::get_source_struct(void)
{
    c_basic_buffer<void> * buffer;
    if (m_current_source_definition == m_source_struct_definition)
    {
        buffer = &m_source_struct;
    }
    else
    {
        buffer = &m_temp_buffers[(m_step_index & 1) == 0];
    }
    c_basic_buffer<void> & result = *buffer;
    return result;
}

c_basic_buffer<void> & c_tag_struct_fixup_iterator::get_dest_struct(void)
{
    c_basic_buffer<void> * buffer;
    if (m_current_dest_definition == m_dest_struct_definition)
    {
        buffer = &m_dest_struct;
    }
    else
    {
        buffer = &m_temp_buffers[m_step_index & 1];
    }
    c_basic_buffer<void> & result = *buffer;
    return result;
}

bool c_tag_struct_fixup_iterator::can_dispose_source_struct(void) const
{
    return m_step_index != 0;
}

/* ---------- private code */
