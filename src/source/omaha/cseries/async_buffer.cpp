/* ---------- headers */

#include "omaha\cseries\async_buffer.h"

#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\cseries\\async_buffer.cpp"

/* ---------- constants */

/* ---------- definitions */

/* ---------- prototypes */

extern "C" void * memcpy(void * dst, void const * src, unsigned int size);
extern void * offset_pointer(void * pointer, long offset);
extern void const * offset_pointer(void const * pointer, long offset);

/* ---------- globals */

/* ---------- public code */

c_async_buffer_set::c_async_buffer_set(long buffer_count, long priority, long category) :
    c_async_buffer_set_base(buffer_count)
{
    initialize();
    m_storage_initialized = false;
    m_async_priority = priority;
    m_async_category = category;
}

void c_async_buffer_set::initialize(void)
{
    initialize_internal();
}

bool c_async_buffer_set::allocate_storage(c_allocation_interface * allocator, long buffer_size)
{
    bool failed = false;
    assert_tag_debug_untracked_jul_11_2011(44, allocator);
    assert_tag_debug_untracked_jul_11_2011(45, buffer_size > 0);
    assert_tag_debug_untracked_jul_11_2011(46, !m_storage_initialized);

    for (long index = 0; index < get_buffer_count(); index++)
    {
        s_async_buffer * buffer = get_buffer(index);
        buffer->data = allocator->allocate(buffer_size, __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 52, NULL, NULL, "dbl buffer");
        buffer->external_buffer = false;
        if (!buffer->data)
        {
            static long event_category = -1;
            s_event_properties properties = { _event_critical, 0, event_category };
            c_event_wrapper event_wrapper(&properties);
            if (event_query(&properties))
            {
                long category = event_wrapper.process("### async_double_bufffer: failed to allocate %d bytes for buffer %d", buffer_size, index);
                if (properties.category_index == -1)
                {
                    event_store_category(category, &event_category);
                }
            }
            failed = true;
            break;
        }
        else
        {
            buffer->data_size = buffer_size;
        }
    }

    if (failed)
    {
        for (long index = 0; index < get_buffer_count(); index++)
        {
            s_async_buffer * buffer = get_buffer(index);
            if (buffer->data)
            {
                allocator->deallocate(buffer->data, __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 77);
            }
            buffer->data_size = 0;
        }
    }

    m_storage_initialized = !failed;
    return m_storage_initialized;
}

void c_async_buffer_set::use_external_storage(char ** buffers, long buffer_count, long buffer_size)
{
    assert_tag_debug_untracked_jul_11_2011(97, buffer_count == get_buffer_count());
    assert_tag_debug_untracked_jul_11_2011(98, buffer_size > 0);
    assert_tag_debug_untracked_jul_11_2011(99, !m_storage_initialized);

    for (long index = 0; index < get_buffer_count(); index++)
    {
        s_async_buffer * buffer = get_buffer(index);
        buffer->data = buffers[index];
        buffer->data_size = buffer_size;
        buffer->external_buffer = true;
    }

    m_storage_initialized = true;
}

void c_async_buffer_set::release_storage(c_allocation_interface * allocator)
{
    if (m_storage_initialized)
    {
        close_file();
        for (long index = 0; index < get_buffer_count(); index++)
        {
            s_async_buffer * buffer = get_buffer(index);
            assert_tag_debug_untracked_jul_11_2011(126, buffer->data);
            if (!buffer->external_buffer)
            {
                assert_tag_debug_untracked_jul_11_2011(130, allocator);
                allocator->deallocate(buffer->data, __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 133);
            }
            buffer->data_size = 0;
            buffer->external_buffer = false;
        }
        m_storage_initialized = false;
    }
}

bool c_async_buffer_set::open_file(char const * file_path, e_async_buffer_file_access file_access, e_async_buffer_disposition disposition)
{
    bool succeeded = false;
    assert_tag_debug_untracked_jul_11_2011(156, m_storage_initialized);

    if (async_usable())
    {
        c_async_completion_flag wait_flag(0);
        s_async_task_id async_task = k_invalid_async_task_id;
        unsigned long desired_access = (unsigned long)-1;
        e_file_open_disposition open_disposition = (e_file_open_disposition)-1;

        assert_tag_debug_untracked_jul_11_2011(166, file_path);
        assert_tag_debug_untracked_jul_11_2011(167, !file_handle_is_valid(m_async_file_handle));

        switch (disposition)
        {
        case _async_buffer_disposition_create_new:
            open_disposition = _file_open_disposition_open_existing;
            break;
        case _async_buffer_disposition_open_existing:
            open_disposition = _file_open_disposition_create_always;
            break;
        default:
            halt_tag_debug_untracked_jul_11_2011(178, "unreachable");
            break;
        }

        switch (file_access)
        {
        case _async_buffer_file_access_write:
            desired_access = 2;
            break;
        case _async_buffer_file_access_read:
            desired_access = 1;
            break;
        case _async_buffer_file_access_read_write:
            desired_access = 3;
            break;
        default:
            halt_tag_debug_untracked_jul_11_2011(194, "unreachable");
            break;
        }

        m_is_utility_drive = (desired_access & 2) && shell_file_is_utility_drive_path(file_path);

        async_task = async_create_file(
            file_path,
            desired_access,
            open_disposition,
            0,
            m_async_priority,
            m_async_category,
            &m_async_file_handle,
            &wait_flag);

        if (!async_task_id_is_valid(async_task))
        {
            static long event_category = -1;
            s_event_properties properties = { _event_warning, 0, event_category };
            c_event_wrapper event_wrapper(&properties);
            if (event_query(&properties))
            {
                long category = event_wrapper.process("async:double_buffer: failed to open %s (invalid task id)", file_path);
                if (properties.category_index == -1)
                {
                    event_store_category(category, &event_category);
                }
            }
            invalidate_file_handle(&m_async_file_handle);
        }
        else
        {
            async_yield_until_done_internal(&wait_flag, false, false);
            if (!file_handle_is_valid(m_async_file_handle))
            {
                static long event_category = -1;
                s_event_properties properties = { _event_warning, 0, event_category };
                c_event_wrapper event_wrapper(&properties);
                if (event_query(&properties))
                {
                    long category = event_wrapper.process("async:double_buffer: file %s create/open failed", file_path);
                    if (properties.category_index == -1)
                    {
                        event_store_category(category, &event_category);
                    }
                }
            }
            else
            {
                bool got_file_size = false;
                m_file_access = file_access;
                if (disposition == _async_buffer_disposition_open_existing)
                {
                    unsigned long volatile file_size = 0;
                    c_async_completion_flag size_flag(0);
                    s_async_task_id size_task_id = k_invalid_async_task_id;
                    size_task_id = async_get_file_size(
                        m_async_file_handle,
                        &file_size,
                        m_async_priority,
                        m_async_category,
                        &size_flag);
                    if (!async_task_id_is_valid(size_task_id))
                    {
                        static long event_category = -1;
                        s_event_properties properties = { _event_error, 0, event_category };
                        c_event_wrapper event_wrapper(&properties);
                        if (event_query(&properties))
                        {
                            long category = event_wrapper.process("async:double_buffer: failed to get file size for %s", file_path);
                            if (properties.category_index == -1)
                            {
                                event_store_category(category, &event_category);
                            }
                        }
                    }
                    else
                    {
                        async_yield_until_done_internal(&size_flag, false, false);
                        m_file_size = file_size;
                        got_file_size = true;
                    }
                }
                else
                {
                    got_file_size = true;
                }

                if (file_access == _async_buffer_file_access_read)
                {
                    m_state = _async_buffer_state_reading;
                    prime_buffers_for_reading();
                    succeeded = true;
                }
                else if (file_access == _async_buffer_file_access_write)
                {
                    m_state = _async_buffer_state_writing;
                    succeeded = true;
                }
                else if (file_access == _async_buffer_file_access_read_write)
                {
                    succeeded = true;
                }
                else
                {
                    halt_tag_debug_untracked_jul_11_2011(279, "unreachable");
                }

                succeeded = succeeded && got_file_size;
            }
        }
    }

    return succeeded;
}

bool c_async_buffer_set::close_file(void)
{
    bool closed = false;
    if (async_usable())
    {
        if (file_handle_is_valid(m_async_file_handle))
        {
            assert_tag_debug_untracked_jul_11_2011(300, m_storage_initialized);
            complete_pending_async_buffer_activity();
            c_async_completion_flag io_flag(0);
            s_async_task_id async_task = async_close_file(m_async_file_handle, m_async_priority, m_async_category, &io_flag);
            if (!async_task_id_is_valid(async_task))
            {
                static long event_category = -1;
                s_event_properties properties = { _event_warning, 0, event_category };
                c_event_wrapper event_wrapper(&properties);
                if (event_query(&properties))
                {
                    long category = event_wrapper.process("async:double_buffer: failed to close file");
                    if (properties.category_index == -1)
                    {
                        event_store_category(category, &event_category);
                    }
                }
            }
            else
            {
                async_yield_until_done_internal(&io_flag, false, false);
                closed = true;
            }
        }
        else
        {
            static long event_category = -1;
            s_event_properties properties = { _event_message, 0, event_category };
            c_event_wrapper event_wrapper(&properties);
            if (event_query(&properties))
            {
                long category = event_wrapper.process("async:double_buffer: c_async_buffer_set::close_file() - m_async_file_handle is not a valid file handle");
                if (properties.category_index == -1)
                {
                    event_store_category(category, &event_category);
                }
            }
        }
    }
    initialize_internal();
    return closed;
}

void c_async_buffer_set::write(void const * source, long bytes_to_write, long * out_bytes_written, bool * out_fatal_error)
{
    long bytes_written = 0;
    bool fatal = false;

    assert_tag_debug_untracked_jul_11_2011(345, source);
    assert_tag_debug_untracked_jul_11_2011(346, bytes_to_write > 0);

    if (async_usable() && ready_to_write() && handle_state(_async_buffer_state_writing))
    {
        assert_tag_debug_untracked_jul_11_2011(352, m_storage_initialized);
        if (m_explicit_flush_pending)
        {
            s_async_buffer * buffer = get_buffer(m_buffer_index);
            async_yield_until_done_internal(&buffer->async_ready, false, false);
            if (buffer->bytes_expected != (long)buffer->async_bytes_transferred)
            {
                static long event_category = -1;
                s_event_properties properties = { _event_critical, 0, event_category };
                c_event_wrapper event_wrapper(&properties);
                if (event_query(&properties))
                {
                    long category = event_wrapper.process(
                        "async:double_buffer: fatal error encountered during an explicit flush write (expected byte count %ld != %ld)",
                        buffer->bytes_expected,
                        buffer->async_bytes_transferred.m_value);
                    if (properties.category_index == -1)
                    {
                        event_store_category(category, &event_category);
                    }
                }
                m_fatal_error = true;
            }
            else
            {
                initialize_buffer(m_buffer_index);
            }
            m_explicit_flush_pending = false;
        }

        while (bytes_to_write > 0)
        {
            long bytes_consumed = consume_bytes(source, bytes_to_write);
            source = offset_pointer(source, bytes_consumed);
            bytes_to_write -= bytes_consumed;
            bytes_written += bytes_consumed;
            if (m_fatal_error)
            {
                break;
            }
        }

        if (m_fatal_error)
        {
            static long event_category = -1;
            s_event_properties properties = { _event_critical, 0, event_category };
            c_event_wrapper event_wrapper(&properties);
            if (event_query(&properties))
            {
                long category = event_wrapper.process("async:double_buffer: fatal error encountered, closing");
                if (properties.category_index == -1)
                {
                    event_store_category(category, &event_category);
                }
            }
            close_file();
            fatal = true;
        }
        else
        {
            assert_tag_debug_untracked_jul_11_2011(399, bytes_to_write == 0);
            m_virtual_position += bytes_written;
        }
    }

    if (out_bytes_written)
    {
        *out_bytes_written = bytes_written;
    }
    if (out_fatal_error)
    {
        *out_fatal_error = fatal;
    }
}

void c_async_buffer_set::read(void * destination, long bytes_to_read, long * bytes_read)
{
    long original_bytes_to_read = bytes_to_read;
    assert_tag_debug_untracked_jul_11_2011(424, destination);
    assert_tag_debug_untracked_jul_11_2011(425, bytes_to_read > 0);
    assert_tag_debug_untracked_jul_11_2011(426, bytes_read);
    *bytes_read = 0;

    if (async_usable() && ready_to_read() && handle_state(_async_buffer_state_reading))
    {
        assert_tag_debug_untracked_jul_11_2011(434, m_storage_initialized);
        while (bytes_to_read > 0)
        {
            long bytes_filled = fill_bytes(destination, bytes_to_read);
            destination = offset_pointer(destination, bytes_filled);
            bytes_to_read -= bytes_filled;
            *bytes_read += bytes_filled;
            if (m_fatal_error)
            {
                static long event_category = -1;
                s_event_properties properties = { _event_critical, 0, event_category };
                c_event_wrapper event_wrapper(&properties);
                if (event_query(&properties))
                {
                    long category = event_wrapper.process("async:double_buffer: fatal error encountered reading data, closing");
                    if (properties.category_index == -1)
                    {
                        event_store_category(category, &event_category);
                    }
                }
                close_file();
                break;
            }
            else if (bytes_filled == 0 && m_at_end_of_file)
            {
                break;
            }
        }
        m_virtual_position += *bytes_read;
    }
    if (*bytes_read != original_bytes_to_read)
    {
        if (m_at_end_of_file)
        {
            static long event_category = -1;
            s_event_properties properties = { _event_warning, 0, event_category };
            c_event_wrapper event_wrapper(&properties);
            if (event_query(&properties))
            {
                long category = event_wrapper.process("async:double_buffer: end of file reached before being able to read all %d required bytes (%d bytes read)", original_bytes_to_read, *bytes_read);
                if (properties.category_index == -1)
                {
                    event_store_category(category, &event_category);
                }
            }
        }
        else
        {
            static long event_category = -1;
            s_event_properties properties = { _event_warning, 0, event_category };
            c_event_wrapper event_wrapper(&properties);
            if (event_query(&properties))
            {
                long category = event_wrapper.process("async:double_buffer: Could not read all %d required bytes (%d bytes read)", original_bytes_to_read, *bytes_read);
                if (properties.category_index == -1)
                {
                    event_store_category(category, &event_category);
                }
            }
        }
    }
}

bool c_async_buffer_set::at_end_of_file(void) const
{
    return m_at_end_of_file;
}

long c_async_buffer_set::consume_bytes(void const * source, long bytes_to_consume)
{
    s_async_buffer * buffer = get_buffer(m_buffer_index);
    long bytes_left = buffer->data_size - buffer->bytes_used;
    long bytes_consumed = bytes_to_consume > bytes_left ? bytes_left : bytes_to_consume;
    assert_tag_debug_untracked_jul_11_2011(488, buffer->async_ready);
    if (bytes_consumed > 0)
    {
        void * write_pointer = offset_pointer(buffer->data, buffer->bytes_used);
        memcpy(write_pointer, source, bytes_consumed);
        buffer->bytes_used += bytes_consumed;
    }
    else
    {
        swap_buffers();
    }
    return bytes_consumed;
}

long c_async_buffer_set::fill_bytes(void * destination, long bytes_to_fill)
{
    s_async_buffer * buffer = get_buffer(m_buffer_index);
    long bytes_available_to_read = (long)buffer->async_bytes_transferred - buffer->bytes_consumed;
    long bytes_filled = bytes_to_fill > bytes_available_to_read ? bytes_available_to_read : bytes_to_fill;
    assert_tag_debug_untracked_jul_11_2011(515, bytes_available_to_read >= 0);
    assert_tag_debug_untracked_jul_11_2011(516, buffer->async_ready);
    if (bytes_filled > 0)
    {
        void * read_pointer = offset_pointer(buffer->data, buffer->bytes_consumed);
        memcpy(destination, read_pointer, bytes_filled);
        buffer->bytes_consumed += bytes_filled;
    }
    else if ((long)buffer->async_bytes_transferred != buffer->data_size)
    {
        m_at_end_of_file = true;
    }
    else
    {
        swap_buffers();
    }
    return bytes_filled;
}

void c_async_buffer_set::complete_pending_async_buffer_activity(void)
{
    if (m_state == _async_buffer_state_writing)
    {
        assert_tag_debug_untracked_jul_11_2011(546, ready_to_write());
        for (long index = 0; index < get_buffer_count(); index++)
        {
            s_async_buffer * buffer = get_buffer(index);
            if (buffer->async_ready && buffer->bytes_used > 0 && buffer->bytes_expected == 0)
            {
                async_write_buffer(index);
            }
            if (!buffer->async_ready)
            {
                async_yield_until_done_internal(&buffer->async_ready, false, false);
                if (buffer->bytes_expected != (long)buffer->async_bytes_transferred)
                {
                    static long event_category = -1;
                    s_event_properties properties = { _event_critical, 0, event_category };
                    c_event_wrapper event_wrapper(&properties);
                    if (event_query(&properties))
                    {
                        long category = event_wrapper.process(
                            "async:double_buffer: fatal error encountered during complete_pending_async_buffer_activity() write (expected byte count %ld != %ld)",
                            buffer->bytes_expected,
                            buffer->async_bytes_transferred.m_value);
                        if (properties.category_index == -1)
                        {
                            event_store_category(category, &event_category);
                        }
                    }
                    m_fatal_error = true;
                }
                else
                {
                    initialize_buffer(index);
                }
            }
        }
    }
    else if (m_state == _async_buffer_state_reading)
    {
        assert_tag_debug_untracked_jul_11_2011(584, ready_to_read());
        for (long index = 0; index < get_buffer_count(); index++)
        {
            s_async_buffer * buffer = get_buffer(index);
            async_yield_until_done_internal(&buffer->async_ready, false, false);
        }
    }
    else if (m_state == k_async_buffer_state_none)
    {
        if (m_file_access != _async_buffer_file_access_read_write)
        {
            halt_tag_debug_untracked_jul_11_2011(598, "unreachable");
        }
    }
    else
    {
        halt_tag_debug_untracked_jul_11_2011(603, "unreachable");
    }
}

bool c_async_buffer_set::handle_state(e_async_buffer_state new_state)
{
    bool result = false;
    assert_tag_debug_untracked_jul_11_2011(614, new_state != k_async_buffer_state_none);
    if (async_usable())
    {
        switch (m_file_access)
        {
        case _async_buffer_file_access_write:
            if (new_state != _async_buffer_state_writing)
            {
                static long event_category = -1;
                s_event_properties properties = { _event_warning, 0, event_category };
                c_event_wrapper event_wrapper(&properties);
                if (event_query(&properties))
                {
                    long category = event_wrapper.process("async:double_buffer: can't change state while writing");
                    if (properties.category_index == -1)
                    {
                        event_store_category(category, &event_category);
                    }
                }
            }
            else
            {
                result = true;
            }
            break;
        case _async_buffer_file_access_read:
            if (new_state != _async_buffer_state_reading)
            {
                static long event_category = -1;
                s_event_properties properties = { _event_warning, 0, event_category };
                c_event_wrapper event_wrapper(&properties);
                if (event_query(&properties))
                {
                    long category = event_wrapper.process("async:double_buffer: can't change state while reading");
                    if (properties.category_index == -1)
                    {
                        event_store_category(category, &event_category);
                    }
                }
            }
            else
            {
                result = true;
            }
            break;
        case _async_buffer_file_access_read_write:
            if (m_state != new_state)
            {
                complete_pending_async_buffer_activity();
                m_buffer_index = 0;
                m_file_position = m_virtual_position;
                if (new_state == _async_buffer_state_reading)
                {
                    prime_buffers_for_reading();
                }
                m_state = new_state;
            }
            result = true;
            break;
        default:
            halt_tag_debug_untracked_jul_11_2011(661, "unreachable");
            break;
        }
    }
    return result;
}

void c_async_buffer_set::prime_buffers_for_reading(void)
{
    if (async_usable() && ready_to_read())
    {
        assert_tag_debug_untracked_jul_11_2011(674, m_buffer_index == 0);
        complete_pending_async_buffer_activity();
        for (long index = 0; index < get_buffer_count(); index++)
        {
            async_read_buffer(index);
        }
        async_yield_until_done_internal(&get_buffer(0)->async_ready, false, false);
    }
}

bool c_async_buffer_set::set_position(long file_position)
{
    bool result = false;
    assert_tag_debug_untracked_jul_11_2011(696, file_position >= 0);
    if (async_usable() && (ready_to_write() || ready_to_read()))
    {
        complete_pending_async_buffer_activity();
        for (long index = 0; index < get_buffer_count(); index++)
        {
            initialize_buffer(index);
        }
        if ((ready_to_write() || ready_to_read()) && file_position <= m_file_size)
        {
            m_file_position = file_position;
            m_virtual_position = file_position;
            m_buffer_index = 0;
            m_at_end_of_file = false;
            result = true;
        }
        if (result && m_state == _async_buffer_state_reading)
        {
            prime_buffers_for_reading();
        }
    }
    return result;
}

long c_async_buffer_set::get_position(void)
{
    long result = -1;
    if (async_usable() && (ready_to_write() || ready_to_read()))
    {
        result = m_virtual_position;
    }
    return result;
}

bool c_async_buffer_set::ready_to_write(void)
{
    bool result = file_handle_is_valid(m_async_file_handle) &&
        (m_file_access == _async_buffer_file_access_write || m_file_access == _async_buffer_file_access_read_write);
    return result;
}

bool c_async_buffer_set::ready_to_read(void)
{
    bool result = file_handle_is_valid(m_async_file_handle) &&
        (m_file_access == _async_buffer_file_access_read || m_file_access == _async_buffer_file_access_read_write);
    return result;
}

bool c_async_buffer_set::flush(void)
{
    bool result = false;
    if (async_usable() && ready_to_write())
    {
        s_async_buffer * buffer = get_buffer(m_buffer_index);
        if (buffer->bytes_used > 0)
        {
            async_write_buffer(m_buffer_index);
            m_buffer_index = (m_buffer_index + 1) % get_buffer_count();
            m_explicit_flush_pending = true;
        }
        result = true;
    }
    return result;
}

bool c_async_buffer_set::is_data_waiting(void)
{
    return async_usable() &&
        (ready_to_read() || ready_to_write()) &&
        get_buffer(m_buffer_index)->bytes_used > 0;
}

bool c_async_buffer_set::is_async_io_in_progress(void)
{
    bool result = false;
    for (long index = 0; index < get_buffer_count(); index++)
    {
        if (!get_buffer(index)->async_ready)
        {
            result = true;
            break;
        }
    }
    return result;
}

void c_async_buffer_set::block_until_not_busy(void)
{
    if (async_usable() && (ready_to_read() || ready_to_write()))
    {
        complete_pending_async_buffer_activity();
        flush();
        complete_pending_async_buffer_activity();
    }
}

bool c_async_buffer_set::set_state(e_async_buffer_state state)
{
    bool result = false;
    if (async_usable() && (ready_to_read() || ready_to_write()))
    {
        result = handle_state(state);
    }
    return result;
}

/* ---------- private code */

void c_async_buffer_set::initialize_internal(void)
{
    m_file_access = (e_async_buffer_file_access)-1;
    m_state = k_async_buffer_state_none;
    m_explicit_flush_pending = false;
    m_at_end_of_file = false;
    m_file_position = 0;
    m_virtual_position = 0;
    m_file_size = 0;
    m_buffer_index = 0;
    m_fatal_error = false;
    invalidate_file_handle(&m_async_file_handle);
    for (long index = 0; index < get_buffer_count(); index++)
    {
        initialize_buffer(index);
    }
}

void c_async_buffer_set::initialize_buffer(long buffer_index)
{
    s_async_buffer * buffer = get_buffer(buffer_index);
    buffer->async_bytes_transferred.set(0);
    buffer->bytes_expected = 0;
    buffer->bytes_used = 0;
    buffer->bytes_consumed = 0;
    c_async_completion_flag done_flag(1);
    buffer->async_ready = done_flag;
}

void c_async_buffer_set::async_write_buffer(long buffer_index)
{
    s_async_task_id task_id = k_invalid_async_task_id;
    s_async_buffer * buffer = get_buffer(buffer_index);
    assert_tag_debug_untracked_jul_11_2011(880, ready_to_write());
    assert_tag_debug_untracked_jul_11_2011(881, buffer->async_ready);
    vassert_tag_debug_untracked_jul_11_2011(882, buffer->bytes_used > 0, "buffer->data_size > 0");
    buffer->bytes_expected = buffer->bytes_used;
    task_id = async_write_position(
        m_async_file_handle,
        buffer->data,
        buffer->bytes_expected,
        m_file_position,
        m_async_priority,
        m_async_category,
        m_is_utility_drive,
        &buffer->async_bytes_transferred,
        &buffer->async_ready);
    if (!async_task_id_is_valid(task_id))
    {
        static long event_category = -1;
        s_event_properties properties = { _event_warning, 0, event_category };
        c_event_wrapper event_wrapper(&properties);
        if (event_query(&properties))
        {
            long category = event_wrapper.process("async:double_buffer: failed to get a task index for an async write");
            if (properties.category_index == -1)
            {
                event_store_category(category, &event_category);
            }
        }
        close_file();
    }
    else
    {
        m_file_position += buffer->bytes_expected;
        m_file_size = m_file_size > m_file_position ? m_file_size : m_file_position;
    }
}

void c_async_buffer_set::async_read_buffer(long buffer_index)
{
    s_async_task_id task_id = k_invalid_async_task_id;
    s_async_buffer * buffer = get_buffer(buffer_index);
    assert_tag_debug_untracked_jul_11_2011(917, ready_to_read());
    assert_tag_debug_untracked_jul_11_2011(918, buffer->async_ready);
    buffer->bytes_expected = buffer->data_size > (m_file_size - m_file_position) ? (m_file_size - m_file_position) : buffer->data_size;
    task_id = async_read_position(
        m_async_file_handle,
        buffer->data,
        buffer->bytes_expected,
        m_file_position,
        m_async_priority,
        m_async_category,
        &buffer->async_bytes_transferred,
        &buffer->async_ready);
    if (!async_task_id_is_valid(task_id))
    {
        static long event_category = -1;
        s_event_properties properties = { _event_warning, 0, event_category };
        c_event_wrapper event_wrapper(&properties);
        if (event_query(&properties))
        {
            long category = event_wrapper.process("async:double_buffer: failed to get a task index for an async read");
            if (properties.category_index == -1)
            {
                event_store_category(category, &event_category);
            }
        }
        close_file();
    }
    else
    {
        m_file_position += buffer->bytes_expected;
    }
}

void c_async_buffer_set::swap_buffers(void)
{
    if (m_state == _async_buffer_state_writing)
    {
        s_async_buffer * buffer = NULL;
        async_write_buffer(m_buffer_index);
        m_buffer_index = (m_buffer_index + 1) % get_buffer_count();
        buffer = get_buffer(m_buffer_index);
        async_yield_until_done_internal(&buffer->async_ready, false, false);
        if (buffer->bytes_expected != (long)buffer->async_bytes_transferred)
        {
            static long event_category = -1;
            s_event_properties properties = { _event_critical, 0, event_category };
            c_event_wrapper event_wrapper(&properties);
            if (event_query(&properties))
            {
                long category = event_wrapper.process(
                    "async:double_buffer: fatal error encountered during swap_buffers() write (expected byte count %ld != %ld)",
                    buffer->bytes_expected,
                    buffer->async_bytes_transferred.m_value);
                if (properties.category_index == -1)
                {
                    event_store_category(category, &event_category);
                }
            }
            m_fatal_error = true;
        }
        else
        {
            initialize_buffer(m_buffer_index);
        }
    }
    else if (m_state == _async_buffer_state_reading)
    {
        s_async_buffer * buffer = NULL;
        initialize_buffer(m_buffer_index);
        async_read_buffer(m_buffer_index);
        m_buffer_index = (m_buffer_index + 1) % get_buffer_count();
        buffer = get_buffer(m_buffer_index);
        async_yield_until_done_internal(&buffer->async_ready, false, false);
    }
    else
    {
        halt_tag_debug_untracked_jul_11_2011(991, "unreachable");
    }
}

/* ---------- reverse engineering */

// public: c_async_buffer_set::c_async_buffer_set(long, long, long);
// protected: c_async_buffer_set_base::c_async_buffer_set_base(long);
// public: s_static_array<struct s_async_buffer, 3>::s_static_array<struct s_async_buffer, 3>(void);
// public: s_async_buffer::s_async_buffer(void);
// public: void c_async_buffer_set::initialize(void);
// public: bool c_async_buffer_set::allocate_storage(class c_allocation_interface *, long);
// protected: long c_async_buffer_set_base::get_buffer_count(void) const;
// protected: struct s_async_buffer * c_async_buffer_set_base::get_buffer(long);
// public: void c_async_buffer_set::use_external_storage(char **, long, long);
// public: void c_async_buffer_set::release_storage(class c_allocation_interface *);
// public: bool c_async_buffer_set::open_file(char const *, enum e_async_buffer_file_access, enum e_async_buffer_disposition);
// public: bool c_async_buffer_set::close_file(void);
// public: void c_async_buffer_set::write(void const *, long, long *, bool *);
// public: void c_async_buffer_set::read(void *, long, long *);
// public: bool c_async_buffer_set::at_end_of_file(void) const;
// private: long c_async_buffer_set::consume_bytes(void const *, long);
// private: long c_async_buffer_set::fill_bytes(void *, long);
// private: void c_async_buffer_set::complete_pending_async_buffer_activity(void);
// private: bool c_async_buffer_set::handle_state(enum e_async_buffer_state);
// private: void c_async_buffer_set::prime_buffers_for_reading(void);
// public: bool c_async_buffer_set::set_position(long);
// public: long c_async_buffer_set::get_position(void);
// public: bool c_async_buffer_set::ready_to_write(void);
// public: bool c_async_buffer_set::ready_to_read(void);
// public: bool c_async_buffer_set::flush(void);
// public: bool c_async_buffer_set::is_data_waiting(void);
// public: bool c_async_buffer_set::is_async_io_in_progress(void);
// public: void c_async_buffer_set::block_until_not_busy(void);
// public: bool c_async_buffer_set::set_state(enum e_async_buffer_state);
// private: void c_async_buffer_set::initialize_internal(void);
// private: void c_async_buffer_set::initialize_buffer(long);
// private: void c_async_buffer_set::async_write_buffer(long);
// private: void c_async_buffer_set::async_read_buffer(long);
// private: void c_async_buffer_set::swap_buffers(void);
// public: static long s_static_array<struct s_async_buffer, 3>::get_count(void);
// public: struct s_async_buffer & s_static_array<struct s_async_buffer, 3>::operator[]<long>(long);
// public: static bool s_static_array<struct s_async_buffer, 3>::valid<long>(long);

//public: c_async_buffer_set::c_async_buffer_set(long, long, long)
//{
//    mangled_ppc("??0c_async_buffer_set@@QAA@JJJ@Z");
//};

//protected: c_async_buffer_set_base::c_async_buffer_set_base(long)
//{
//    mangled_ppc("??0c_async_buffer_set_base@@IAA@J@Z");
//};

//public: s_static_array<struct s_async_buffer, 3>::s_static_array<struct s_async_buffer, 3>(void)
//{
//    mangled_ppc("??0?$s_static_array@Us_async_buffer@@$02@@QAA@XZ");
//};

//public: s_async_buffer::s_async_buffer(void)
//{
//    mangled_ppc("??0s_async_buffer@@QAA@XZ");
//};

//public: void c_async_buffer_set::initialize(void)
//{
//    mangled_ppc("?initialize@c_async_buffer_set@@QAAXXZ");
//};

//public: bool c_async_buffer_set::allocate_storage(class c_allocation_interface *, long)
//{
//    mangled_ppc("?allocate_storage@c_async_buffer_set@@QAA_NPAVc_allocation_interface@@J@Z");
//};

//protected: long c_async_buffer_set_base::get_buffer_count(void) const
//{
//    mangled_ppc("?get_buffer_count@c_async_buffer_set_base@@IBAJXZ");
//};

//protected: struct s_async_buffer * c_async_buffer_set_base::get_buffer(long)
//{
//    mangled_ppc("?get_buffer@c_async_buffer_set_base@@IAAPAUs_async_buffer@@J@Z");
//};

//public: void c_async_buffer_set::use_external_storage(char **, long, long)
//{
//    mangled_ppc("?use_external_storage@c_async_buffer_set@@QAAXPAPADJJ@Z");
//};

//public: void c_async_buffer_set::release_storage(class c_allocation_interface *)
//{
//    mangled_ppc("?release_storage@c_async_buffer_set@@QAAXPAVc_allocation_interface@@@Z");
//};

//public: bool c_async_buffer_set::open_file(char const *, enum e_async_buffer_file_access, enum e_async_buffer_disposition)
//{
//    mangled_ppc("?open_file@c_async_buffer_set@@QAA_NPBDW4e_async_buffer_file_access@@W4e_async_buffer_disposition@@@Z");
//};

//public: bool c_async_buffer_set::close_file(void)
//{
//    mangled_ppc("?close_file@c_async_buffer_set@@QAA_NXZ");
//};

//public: void c_async_buffer_set::write(void const *, long, long *, bool *)
//{
//    mangled_ppc("?write@c_async_buffer_set@@QAAXPBXJPAJPA_N@Z");
//};

//public: void c_async_buffer_set::read(void *, long, long *)
//{
//    mangled_ppc("?read@c_async_buffer_set@@QAAXPAXJPAJ@Z");
//};

//public: bool c_async_buffer_set::at_end_of_file(void) const
//{
//    mangled_ppc("?at_end_of_file@c_async_buffer_set@@QBA_NXZ");
//};

//private: long c_async_buffer_set::consume_bytes(void const *, long)
//{
//    mangled_ppc("?consume_bytes@c_async_buffer_set@@AAAJPBXJ@Z");
//};

//private: long c_async_buffer_set::fill_bytes(void *, long)
//{
//    mangled_ppc("?fill_bytes@c_async_buffer_set@@AAAJPAXJ@Z");
//};

//private: void c_async_buffer_set::complete_pending_async_buffer_activity(void)
//{
//    mangled_ppc("?complete_pending_async_buffer_activity@c_async_buffer_set@@AAAXXZ");
//};

//private: bool c_async_buffer_set::handle_state(enum e_async_buffer_state)
//{
//    mangled_ppc("?handle_state@c_async_buffer_set@@AAA_NW4e_async_buffer_state@@@Z");
//};

//private: void c_async_buffer_set::prime_buffers_for_reading(void)
//{
//    mangled_ppc("?prime_buffers_for_reading@c_async_buffer_set@@AAAXXZ");
//};

//public: bool c_async_buffer_set::set_position(long)
//{
//    mangled_ppc("?set_position@c_async_buffer_set@@QAA_NJ@Z");
//};

//public: long c_async_buffer_set::get_position(void)
//{
//    mangled_ppc("?get_position@c_async_buffer_set@@QAAJXZ");
//};

//public: bool c_async_buffer_set::ready_to_write(void)
//{
//    mangled_ppc("?ready_to_write@c_async_buffer_set@@QAA_NXZ");
//};

//public: bool c_async_buffer_set::ready_to_read(void)
//{
//    mangled_ppc("?ready_to_read@c_async_buffer_set@@QAA_NXZ");
//};

//public: bool c_async_buffer_set::flush(void)
//{
//    mangled_ppc("?flush@c_async_buffer_set@@QAA_NXZ");
//};

//public: bool c_async_buffer_set::is_data_waiting(void)
//{
//    mangled_ppc("?is_data_waiting@c_async_buffer_set@@QAA_NXZ");
//};

//public: bool c_async_buffer_set::is_async_io_in_progress(void)
//{
//    mangled_ppc("?is_async_io_in_progress@c_async_buffer_set@@QAA_NXZ");
//};

//public: void c_async_buffer_set::block_until_not_busy(void)
//{
//    mangled_ppc("?block_until_not_busy@c_async_buffer_set@@QAAXXZ");
//};

//public: bool c_async_buffer_set::set_state(enum e_async_buffer_state)
//{
//    mangled_ppc("?set_state@c_async_buffer_set@@QAA_NW4e_async_buffer_state@@@Z");
//};

//private: void c_async_buffer_set::initialize_internal(void)
//{
//    mangled_ppc("?initialize_internal@c_async_buffer_set@@AAAXXZ");
//};

//private: void c_async_buffer_set::initialize_buffer(long)
//{
//    mangled_ppc("?initialize_buffer@c_async_buffer_set@@AAAXJ@Z");
//};

//private: void c_async_buffer_set::async_write_buffer(long)
//{
//    mangled_ppc("?async_write_buffer@c_async_buffer_set@@AAAXJ@Z");
//};

//private: void c_async_buffer_set::async_read_buffer(long)
//{
//    mangled_ppc("?async_read_buffer@c_async_buffer_set@@AAAXJ@Z");
//};

//private: void c_async_buffer_set::swap_buffers(void)
//{
//    mangled_ppc("?swap_buffers@c_async_buffer_set@@AAAXXZ");
//};

//public: static long s_static_array<struct s_async_buffer, 3>::get_count(void)
//{
//    mangled_ppc("?get_count@?$s_static_array@Us_async_buffer@@$02@@SAJXZ");
//};

//public: struct s_async_buffer & s_static_array<struct s_async_buffer, 3>::operator[]<long>(long)
//{
//    mangled_ppc("??$?AJ@?$s_static_array@Us_async_buffer@@$02@@QAAAAUs_async_buffer@@J@Z");
//};

//public: static bool s_static_array<struct s_async_buffer, 3>::valid<long>(long)
//{
//    mangled_ppc("??$valid@J@?$s_static_array@Us_async_buffer@@$02@@SA_NJ@Z");
//};

