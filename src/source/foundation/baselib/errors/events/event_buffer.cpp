#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\foundation\\baselib\\errors\\events\\event_buffer.cpp"

/* ---------- headers */

#include "foundation\baselib\errors\events\event_buffer.h"

#include "core\corelib\cseries\cseries_asserts.h"
#include "core\corelib\cseries\cseries_macros.h"
#include "core\corelib\cseries\cseries_memory.h"
#include "core\corelib\cseries\cseries_string.h"
#include "omaha\cseries\cseries.h"

/* ---------- constants */

/* ---------- definitions */

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

void c_event_buffer::reset(void)
{
    m_entry_count = 0;
    verify();
}

void c_event_buffer::add_event(char const * text)
{
    long text_length = csstrnlen(text, sizeof(m_data));
    long size = text_length + 1;
    long empty_start;
    long empty_end;
    get_empty_space(size, 0, &empty_start, &empty_end);

    if (empty_start + size > empty_end)
    {
        make_space(size);
    }
    if (m_entry_count + 1 > m_entries.get_count())
    {
        make_entries(1);
    }

    {
        s_event_buffer_entry * entry = &m_entries[m_entry_count];
        long write_offset;
        long end_offset;
        get_empty_space(size, 0, &write_offset, &end_offset);
        assert_tag_debug_untracked_jul_11_2011(66, end_offset>=write_offset+text_length+1);
        csstrnzcpy(&m_data[write_offset], text, end_offset - write_offset);
        m_data[write_offset + text_length] = '\0';
        entry->text = &m_data[write_offset];
        entry->text_size = size;
    }

    m_entry_count++;
    verify();
}

void c_event_buffer::verify(void) const
{
    assert_tag_debug_untracked_jul_11_2011(87, VALID_COUNT(m_entry_count, m_entries.get_count()));

    for (long index = 0; index < m_entry_count; index++)
    {
        s_event_buffer_entry const * entry = &m_entries[index];
        long offset = pointer_distance(m_data.get_elements(), entry->text);
        assert_tag_debug_untracked_jul_11_2011(93, entry->text_size>0);
        assert_tag_debug_untracked_jul_11_2011(94, VALID_INDEX(offset, m_data.get_count()));
        assert_tag_debug_untracked_jul_11_2011(95, VALID_COUNT(offset+entry->text_size, m_data.get_count()));
        assert_tag_debug_untracked_jul_11_2011(96, m_data[offset+entry->text_size-1]=='\0');

        for (long test_index = 0; test_index < index; test_index++)
        {
            s_event_buffer_entry const * test_entry = &m_entries[test_index];
            long test_offset = pointer_distance(m_data.get_elements(), test_entry->text);
            assert_tag_debug_untracked_jul_11_2011(103, test_offset+test_entry->text_size<=offset || test_offset>=offset+entry->text_size);
        }
    }
}

long c_event_buffer::get_event_history(s_event_buffer_entry const ** out_events) const
{
    assert_tag_debug_untracked_jul_11_2011(113, out_events);
    *out_events = m_entries.get_elements();
    return m_entry_count;
}

/* ---------- private code */

void c_event_buffer::get_empty_space(long size_required, long deleted_entries, long * out_write_offset, long * out_end_offset) const
{
    long write_offset = 0;
    long end_offset = m_data.get_count();

    assert_tag_debug_untracked_jul_11_2011(134, size_required>0 && size_required<=m_data.get_count());
    assert_tag_debug_untracked_jul_11_2011(135, VALID_COUNT(deleted_entries, m_entry_count));

    if (m_entry_count > deleted_entries)
    {
        s_event_buffer_entry const * first_entry = &m_entries[deleted_entries];
        s_event_buffer_entry const * last_entry = &m_entries[m_entry_count - 1];
        long last_end = pointer_distance32(m_data.get_elements(), last_entry->text) + last_entry->text_size;
        long first_offset = pointer_distance32(m_data.get_elements(), first_entry->text);

        if (first_offset >= last_end)
        {
            write_offset = last_end;
            end_offset = first_offset;
        }
        else
        {
            write_offset = last_end;
            end_offset = m_data.get_count();
            if (write_offset + size_required > end_offset && first_offset >= size_required)
            {
                write_offset = 0;
                end_offset = first_offset;
            }
        }
    }

    assert_tag_debug_untracked_jul_11_2011(165, end_offset>=write_offset);

    *out_write_offset = write_offset;
    *out_end_offset = end_offset;

    for (long test_index = deleted_entries; test_index < m_entry_count; test_index++)
    {
        s_event_buffer_entry const * test_entry = &m_entries[test_index];
        long test_offset = pointer_distance(m_data.get_elements(), test_entry->text);
        assert_tag_debug_untracked_jul_11_2011(176, test_offset+test_entry->text_size<=write_offset || test_offset>=end_offset);
    }
}

void c_event_buffer::make_entries(long entries_needed)
{
    long entries_to_delete = m_entry_count + entries_needed - m_entries.get_count();
    if (entries_to_delete > 0)
    {
        delete_entries(entries_to_delete);
    }
}

void c_event_buffer::make_space(long size_required)
{
    long write_offset = NONE;
    long end_offset = NONE;
    long entries_to_delete = 0;

    assert_tag_debug_untracked_jul_11_2011(202, size_required<=m_data.get_count());

    for (entries_to_delete = 0; entries_to_delete <= m_entry_count; entries_to_delete++)
    {
        get_empty_space(size_required, entries_to_delete, &write_offset, &end_offset);
        if (end_offset >= write_offset + size_required)
        {
            break;
        }
    }

    assert_tag_debug_untracked_jul_11_2011(220, entries_to_delete<=m_entry_count);

    if (entries_to_delete > 0)
    {
        delete_entries(entries_to_delete);
    }

    get_empty_space(size_required, 0, &write_offset, &end_offset);
    assert_tag_debug_untracked_jul_11_2011(230, end_offset>=write_offset+size_required);
}

void c_event_buffer::delete_entries(long delete_entry_count)
{
    assert_tag_debug_untracked_jul_11_2011(252, delete_entry_count>0 && delete_entry_count<=m_entry_count);

    if (delete_entry_count < m_entry_count)
    {
        memmove_guarded(
            m_entries.get_elements(),
            &m_entries[delete_entry_count],
            (m_entry_count - delete_entry_count) * m_entries.get_element_size(),
            m_entries.get_elements(),
            m_entries.get_total_element_size());
    }

    m_entry_count -= delete_entry_count;
    verify();
}

/* ---------- reverse engineering */
