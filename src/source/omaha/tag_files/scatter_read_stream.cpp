/* ---------- headers */

#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\tag_files\\scatter_read_stream.cpp"

#include <string.h>
#include <ppcintrinsics.h>

#include "omaha\cseries\cseries.h"
#include "core\corelib\cseries\cseries_asserts.h"
#include "core\corelib\cseries\cseries_macros.h"
#include "omaha\cseries\async_spasm.h"
#include "foundation\baselib\datatypes\static_string.h"
#include "omaha\tag_files\files.h"
#include "omaha\tag_files\tag_files.h"
#include "omaha\tag_files\scatter_read_stream.h"

/* ---------- constants */

/* ---------- definitions */

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

c_scatter_entry_read_stream::c_scatter_entry_read_stream(
    c_basic_buffer<void> buffer,
    c_scatter_read_entry_iterator * iterator,
    c_scatter_entry_reader * reader) :
    m_total_time(0),
    m_read_count(0)
{
    m_stream_storage.construct(buffer, iterator, reader);
    m_stream = m_stream_storage.get();
}

c_scatter_entry_read_stream::~c_scatter_entry_read_stream(void)
{
}

c_string_builder c_scatter_entry_read_stream::report_blocking_time(void) const
{
    return c_string_builder(
        "%d reads, %.2f scatter read time, %.2f reader blocking time, %.2f reader read time",
        m_read_count,
        static_cast<double>(m_total_time) / 49875.0 / 1000.0,
        static_cast<double>(m_stream->get_blocking_time()),
        static_cast<double>(m_stream->get_read_time()));
}

float c_scatter_read_stream::get_blocking_time(void) const
{
    return static_cast<float>((static_cast<double>(m_blocking_time) / 49875.0) / 1000.0);
}

float c_scatter_read_stream::get_read_time(void) const
{
    return static_cast<float>((static_cast<double>(m_read_time) / 49875.0) / 1000.0);
}

bool c_scatter_entry_read_stream::read(unsigned long file_index, unsigned long offset, c_basic_buffer<void> buffer)
{
    __int64 start = __mftb();
    bool success = true;
    c_basic_buffer<void> buffer_left = buffer;
    unsigned long bytes_read = 0;

    while (!m_stream->epic_failure() && !buffer_left.empty())
    {
        if (true)
        {
            unsigned long bytes_copied;
            if (m_stream->try_to_read(file_index, offset + bytes_read, buffer_left, &bytes_copied))
            {
                bytes_read += bytes_copied;
                buffer_left.advance_start(bytes_copied);
                m_stream->purge_up_to(file_index, offset + bytes_read);
            }
            else
            {
                m_stream->ensure_up_to(file_index, offset + bytes_read);
            }
        }
        else
        {
            m_stream->ensure_up_to(file_index, offset + bytes_read);
            unsigned long fallback_bytes_read;
            m_stream->read(file_index, offset + bytes_read, buffer_left, &fallback_bytes_read);
            bytes_read += fallback_bytes_read;
            buffer_left.advance_start(fallback_bytes_read);
            m_stream->purge_up_to(file_index, offset + bytes_read);
        }
    }

    success = !m_stream->epic_failure();
    __int64 now = __mftb();
    m_total_time += now - start;
    m_read_count++;
    return success;
}

void c_scatter_read_stream::ensure_up_to(unsigned long file_index, unsigned long offset)
{
    __int64 start_time = __mftb();
    m_input.set_position(file_index, offset);
    while (!m_input.epic_failure() && !m_output.ensure_up_to(file_index, offset))
    {
        m_input.do_work();
    }
    __int64 finish_time = __mftb();
    m_blocking_time += finish_time - start_time;
}

void c_scatter_entry_input::set_position(unsigned long file_index, unsigned long offset)
{
    assert_tag_debug_untracked_jul_11_2011(
        61,
        make_uint64(offset, file_index)>=make_uint64(m_last_explicit_file_offset, m_last_explicit_file_index));

    while (!m_entry_iteration_done &&
        make_uint64(offset, file_index) >= make_uint64(m_current_entry.file_offset + m_current_entry.size, m_current_entry.file_index))
    {
        try_to_advance_to_next_read_entry();
    }

    if (!m_entry_iteration_done)
    {
        assert_tag_debug_untracked_jul_11_2011(
            72,
            make_uint64(offset, file_index)<make_uint64(m_current_entry.file_offset + m_current_entry.size, m_current_entry.file_index));
    }

    m_last_explicit_file_index = file_index;
    m_last_explicit_file_offset = offset;
}

unsigned __int64 make_uint64(unsigned long low, unsigned long high)
{
    return (static_cast<unsigned __int64>(high) << 32) | (static_cast<unsigned __int64>(low) & 0xFFFFFFFFui64);
}

void c_scatter_entry_input::do_work(void)
{
    if (!m_entry_iteration_done && m_pipe->input_available() && m_read_position < m_current_entry.size)
    {
        unsigned long bytes_left = m_current_entry.size - m_read_position;
        s_scatter_entry_packet * read_packet = m_pipe->prepare_input();
        unsigned long bytes_to_read = (bytes_left > read_packet->buffer.size()) ? read_packet->buffer.size() : bytes_left;

        read_packet->file_group_index = m_file_group_index;
        read_packet->file_index = m_current_entry.file_index;
        read_packet->file_offset = m_current_entry.file_offset + m_read_position;
        read_packet->valid_size = bytes_to_read;
        assert_tag_debug_untracked_jul_11_2011(105, bytes_to_read<=read_packet->buffer.size());

        if (m_reader->start_read(read_packet, bytes_to_read))
        {
            m_file_group_index++;
            m_read_position += bytes_to_read;
            assert_tag_debug_untracked_jul_11_2011(112, m_read_position<=m_current_entry.size);
            if (m_read_position >= m_current_entry.size)
            {
                try_to_advance_to_next_read_entry();
            }
        }
        else
        {
            halt_tag_debug_untracked_jul_11_2011(121, "halt()");
        }
    }

    bool io_error = false;
    s_scatter_entry_packet * completed_packet;
    while (m_reader->try_to_get_completed_packet(&completed_packet, &io_error))
    {
        m_pipe->commit_input(completed_packet);
    }
    if (io_error)
    {
        m_epic_failure = io_error;
    }
}

bool c_scatter_entry_input::epic_failure(void) const
{
    return m_epic_failure;
}

void c_scatter_entry_input::try_to_advance_to_next_read_entry(void)
{
    assert_tag_debug_untracked_jul_11_2011(152, !m_entry_iteration_done);
    if (m_iterator->next(&m_current_entry))
    {
        m_read_position = 0;
    }
    else
    {
        m_entry_iteration_done = true;
    }
}

bool c_scatter_entry_output::ensure_up_to(unsigned long file_index, unsigned long offset)
{
    verify_position_monotonically_increasing(file_index, offset);
    while (!(m_current_packet && position_in_current_packet(file_index, offset)))
    {
        assert_tag_debug_untracked_jul_11_2011(204, !valid_position(file_index, offset));
        if (m_current_packet)
        {
            assert_tag_debug_untracked_jul_11_2011(208, !position_in_packet(m_current_packet, file_index, offset));
            release_current_packet();
        }
        try_to_get_new_packet();
        if (!m_pipe->output_available())
        {
            break;
        }
    }

    return m_current_packet && position_in_current_packet(file_index, offset);
}

bool c_scatter_entry_output::valid_position(unsigned long file_index, unsigned long offset) const
{
    return m_current_packet && position_in_current_packet(file_index, offset);
}

bool c_scatter_entry_output::position_in_current_packet(unsigned long file_index, unsigned long offset) const
{
    return position_in_packet(m_current_packet, file_index, offset);
}

void c_scatter_entry_output::release_current_packet(void)
{
    assert_tag_debug_untracked_jul_11_2011(285, m_current_packet);
    m_pipe->release_output(m_current_packet);
    m_current_packet = NULL;
}

void c_scatter_entry_output::try_to_get_new_packet(void)
{
    assert_tag_debug_untracked_jul_11_2011(297, m_current_packet==NULL);
    if (m_pipe->output_available())
    {
        m_current_packet = m_pipe->acquire_output();
        verify_position_monotonically_increasing(m_current_packet->file_index, m_current_packet->file_offset);
        m_last_file_index = m_current_packet->file_index;
        m_last_file_offset = m_current_packet->file_offset;
    }
}

void c_scatter_entry_output::verify_position_monotonically_increasing(unsigned long file_index, unsigned long offset)
{
    assert_tag_debug_untracked_jul_11_2011(
        317,
        make_uint64(m_last_file_offset, m_last_file_index)<=make_uint64(offset, file_index));
}

bool c_scatter_entry_output::position_in_packet(s_scatter_entry_packet const * packet, unsigned long file_index, unsigned long offset)
{
    return packet->file_index == file_index && (offset - packet->file_offset) <= packet->valid_size;
}

bool c_scatter_read_stream::epic_failure(void) const
{
    return m_input.epic_failure();
}

bool c_scatter_read_stream::read(unsigned long file_index, unsigned long offset, c_basic_buffer<void> buffer, unsigned long * out_bytes_read)
{
    bool success = false;
    __int64 start = __mftb();
    if (m_output.valid_position(file_index, offset))
    {
        c_basic_buffer<void> source_buffer = m_output.get_current_scatter_buffer(file_index, offset);
        unsigned long copy_size = (buffer.size() > source_buffer.size()) ? source_buffer.size() : buffer.size();
        copy_buffer(
            c_basic_buffer<void>(buffer, 0, copy_size),
            c_basic_buffer<void>(source_buffer, 0, copy_size));
        *out_bytes_read = copy_size;
        success = true;
    }
    else
    {
        halt_tag_debug_untracked_jul_11_2011(414, "halt()");
    }
    __int64 now = __mftb();
    m_read_time += now - start;
    return success;
}

c_basic_buffer<void> c_scatter_entry_output::get_current_scatter_buffer(unsigned long file_index, unsigned long offset) const
{
    assert_tag_debug_untracked_jul_11_2011(245, position_in_current_packet(file_index, offset));
    unsigned long packet_offset = offset - m_current_packet->file_offset;
    return c_basic_buffer<void>(m_current_packet->buffer, packet_offset, m_current_packet->valid_size - packet_offset);
}

bool c_scatter_read_stream::try_to_read(unsigned long file_index, unsigned long offset, c_basic_buffer<void> buffer, unsigned long * out_bytes_read)
{
    bool success = false;
    __int64 start = __mftb();
    if (m_output.try_to_read(file_index, offset, buffer, out_bytes_read))
    {
        success = true;
    }
    __int64 now = __mftb();
    m_read_time += now - start;
    return success;
}

bool c_scatter_entry_output::try_to_read(unsigned long file_index, unsigned long offset, c_basic_buffer<void> buffer, unsigned long * out_bytes_read)
{
    bool success = false;
    if (valid_position(file_index, offset))
    {
        unsigned long packet_offset = offset - m_current_packet->file_offset;
        unsigned long bytes_to_copy = (buffer.size() > (m_current_packet->valid_size - packet_offset)) ? (m_current_packet->valid_size - packet_offset) : buffer.size();
        memcpy(buffer.begin(), m_current_packet->buffer.get_range(packet_offset, bytes_to_copy), bytes_to_copy);
        *out_bytes_read = bytes_to_copy;
        success = true;
    }
    return success;
}

void c_scatter_read_stream::purge_up_to(unsigned long file_index, unsigned long offset)
{
    __int64 start_time = __mftb();
    m_input.set_position(file_index, offset);
    m_output.purge_up_to(file_index, offset);
    __int64 finish_time = __mftb();
    m_blocking_time += finish_time - start_time;
}

void c_scatter_entry_output::purge_up_to(unsigned long file_index, unsigned long offset)
{
    assert_tag_debug_untracked_jul_11_2011(
        228,
        file_index==m_current_packet->file_index && (offset-m_current_packet->file_offset<=m_current_packet->valid_size));
    if (file_index == m_current_packet->file_index && (offset - m_current_packet->file_offset) == m_current_packet->valid_size)
    {
        release_current_packet();
    }
}

c_scatter_entry_reader::c_scatter_entry_reader(void)
{
}

c_async_scatter_entry_reader::s_async_read_entry::s_async_read_entry(void)
{
}

c_async_scatter_entry_reader::s_async_read_entry::~s_async_read_entry(void)
{
}

c_async_scatter_entry_reader::c_async_scatter_entry_reader(c_wrapped_array<s_file_reference const *> file_references)
{
    m_free_entries.set_all();
    m_file_handles.resize(file_references.count());
    for (long index = 0; index < file_references.count(); index++)
    {
        if (file_references[index])
        {
            c_static_string<256> fullpath;
            file_reference_get_fullpath(file_references[index], fullpath.get_buffer());
            fullpath.null_terminate();
            async_create_file_synchronous(
                fullpath,
                FLAG(_file_open_read_bit),
                _file_open_disposition_create_always,
                FLAG(_file_flag_no_buffering_bit),
                0,
                6,
                &m_file_handles[index]);
        }
        else
        {
            invalidate_file_handle(&m_file_handles[index]);
        }
    }
}

c_async_scatter_entry_reader::~c_async_scatter_entry_reader(void)
{
    for (long entry_index = 0; entry_index < m_tracking_entries.get_count(); entry_index++)
    {
        if (!m_free_entries.test(entry_index))
        {
            async_yield_until_done_internal(&m_tracking_entries[entry_index].done, false, false);
            assert_tag_debug_untracked_jul_11_2011(615, m_tracking_entries[entry_index].done);
        }
    }
    for (long file_index = 0; file_index < m_file_handles.count(); file_index++)
    {
        if (file_handle_is_valid(m_file_handles[file_index]))
        {
            async_close_file_synchronous(m_file_handles[file_index]);
        }
    }
}

bool c_async_scatter_entry_reader::start_read(s_scatter_entry_packet * packet, unsigned long size)
{
    bool success = false;
    long slot_index = lowest_bit_set(m_free_entries.get_unsafe());
    if (slot_index != NONE)
    {
        unsigned long bytes_to_read = align_up(size, 9);
        s_async_task_id task_id = async_read_position(
            m_file_handles[packet->file_index],
            packet->buffer.get_range(0, bytes_to_read),
            bytes_to_read,
            packet->file_offset,
            0,
            6,
            &m_tracking_entries[slot_index].bytes_read,
            &m_tracking_entries[slot_index].done);
        success = async_task_id_is_valid(task_id);
        if (success)
        {
            m_tracking_entries[slot_index].expected_size = size;
            m_tracking_entries[slot_index].packet = packet;
            m_free_entries.set(slot_index, false);
        }
    }
    return success;
}

bool c_async_scatter_entry_reader::try_to_get_completed_packet(s_scatter_entry_packet ** out_packet, bool * out_error)
{
    bool found = false;
    for (long entry_index = 0; entry_index < m_tracking_entries.get_count(); entry_index++)
    {
        if (!m_free_entries.test(entry_index) && m_tracking_entries[entry_index].done.peek())
        {
            *out_packet = m_tracking_entries[entry_index].packet;
            (*out_packet)->valid_size = m_tracking_entries[entry_index].bytes_read.peek();
            m_free_entries.set(entry_index, true);
            found = true;
            *out_error = (m_tracking_entries[entry_index].expected_size != (*out_packet)->valid_size);
            break;
        }
    }
    return found;
}

c_scatter_read_stream::c_scatter_read_stream(
    c_basic_buffer<void> buffer,
    c_scatter_read_entry_iterator * iterator,
    c_scatter_entry_reader * reader) :
    m_pipe(buffer),
    m_input(iterator, reader, &m_pipe),
    m_output(&m_pipe),
    m_blocking_time(0),
    m_read_time(0)
{
}

c_scatter_entry_pipe::c_scatter_entry_pipe(c_basic_buffer<void> buffer)
{
    long packet_count = total_packet_count();
    for (long packet_index = 0; packet_index < packet_count; packet_index++)
    {
        s_scatter_entry_packet * packet = get_raw_packet(packet_index);
        packet->buffer = c_basic_buffer<void>(buffer, (packet_index * buffer.size()) / packet_count, buffer.size() / packet_count);
    }
}

c_scatter_entry_input::c_scatter_entry_input(
    c_scatter_read_entry_iterator * iterator,
    c_scatter_entry_reader * reader,
    c_scatter_entry_pipe * pipe) :
    m_entry_iteration_done(false),
    m_epic_failure(false),
    m_iterator(iterator),
    m_pipe(pipe),
    m_reader(reader),
    m_file_group_index(0),
    m_last_explicit_file_index(0),
    m_last_explicit_file_offset(0)
{
    try_to_advance_to_next_read_entry();
}

c_scatter_entry_output::c_scatter_entry_output(c_scatter_entry_pipe * pipe) :
    m_pipe(pipe),
    m_current_packet(NULL),
    m_last_file_index(0),
    m_last_file_offset(0)
{
}
