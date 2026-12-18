#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\foundation\\baselib\\errors\\events\\event_log_cache.cpp"

/* ---------- headers */

#include "foundation\baselib\errors\events\event_log_cache.h"
#include "foundation\baselib\errors\events\event_log_manager.h"
#include "core\corelib\cseries\cseries_string.h"
#include "core\corelib\cseries\cseries_asserts.h"
#include "baselib\system_time_xenon.h"

/* ---------- constants */

/* ---------- definitions */

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

void c_event_log_cache::initialize(c_event_log_manager * manager)
{
    assert_tag_debug_untracked_jul_11_2011(21, manager!=NULL);
    m_manager = manager;
    m_enabled = false;
    m_last_flush_time = system_milliseconds();
    m_cached_log_mask.clear();
    m_entries.clear();
    m_string_buffer_size = 0;
}

void c_event_log_cache::dispose(void)
{
    assert_tag_debug_untracked_jul_11_2011(35, is_empty());
}

bool c_event_log_cache::is_empty(void) const
{
    return m_entries.empty();
}

bool c_event_log_cache::is_space_available(long size) const
{
    bool available = !m_entries.full();
    available = available && (m_string_buffer_size + size <= m_string_buffer.get_count());
    return available;
}

bool c_event_log_cache::add_to_cache(long event_log_count, e_event_log_index const * event_log_indices, char const * string, bool * out_request_flush)
{
    long string_size_required = csstrnlen(string, 2048) + 1;
    bool added = false;

    assert_tag_debug_untracked_jul_11_2011(63, event_log_count>0);
    assert_tag_debug_untracked_jul_11_2011(64, event_log_indices);
    assert_tag_debug_untracked_jul_11_2011(65, string);
    assert_tag_debug_untracked_jul_11_2011(66, out_request_flush);

    if (get_enabled() && is_space_available(string_size_required))
    {
        s_flags<e_event_log_index, unsigned long, 32> cached_logs;
        cached_logs.clear();
        for (long index = 0; index < event_log_count; index++)
        {
            e_event_log_index event_log_index = event_log_indices[index];
            assert_tag_debug_untracked_jul_11_2011(79, m_manager->log_is_valid(event_log_index));
            if (m_manager->log_is_valid(event_log_index))
            {
                cached_logs.set(event_log_index, true);
            }
        }
        assert_tag_debug_untracked_jul_11_2011(88, m_string_buffer_size>=0 && m_string_buffer_size+string_size_required<=m_string_buffer.get_count());
        char * destination = &m_string_buffer[m_string_buffer_size];
        csstrnzcpy(destination, string, string_size_required);
        m_string_buffer_size += string_size_required;
        {
            s_cache_entry * entry = m_entries.get(m_entries.push());
            entry->cached_logs = cached_logs;
            entry->message = destination;
        }
        m_cached_log_mask |= cached_logs;
        added = true;
        if (m_entries.full() || m_string_buffer_size >= 30720)
        {
            *out_request_flush = true;
        }
    }
    return added;
}

void c_event_log_cache::flush(void)
{
    for (e_event_log_index event_log_index = _event_log_index_first; event_log_index < k_maximum_event_logs; ++event_log_index)
    {
        if (m_cached_log_mask.test(event_log_index))
        {
            m_manager->begin_writing(event_log_index);
        }
    }
    {
        long count = m_entries.count();
        for (long entry_index = 0; entry_index < count; entry_index++)
        {
            s_cache_entry * entry = m_entries.get(entry_index);
            for (e_event_log_index event_log_index = _event_log_index_first; event_log_index < k_maximum_event_logs; ++event_log_index)
            {
                if (entry->cached_logs.test(event_log_index))
                {
                    assert_tag_debug_untracked_jul_11_2011(141, m_cached_log_mask.test(event_log_index));
                    m_manager->write_to_log(event_log_index, c_event_log_manager::_write_buffer_mode_cache, entry->message);
                }
            }
        }
    }
    m_manager->flush_all_open_logs();
    m_entries.clear();
    m_string_buffer_size = 0;
    m_cached_log_mask.clear();
    m_last_flush_time = system_milliseconds();
}

unsigned long c_event_log_cache::get_last_flush_time(void) const
{
    return m_last_flush_time;
}

/* ---------- private code */
