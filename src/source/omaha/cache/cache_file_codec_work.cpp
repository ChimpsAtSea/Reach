/* ---------- headers */

#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\cache\\cache_file_codec_work.cpp"

#include <limits.h>
#include <string.h>
#include <xtl.h>

#include "omaha\cache\cache_file_codec_work.h"
#include "omaha\cseries\cseries.h"
#include "omaha\profiler\profiler.h"
#include "core\corelib\cseries\cseries_asserts.h"
#include "core\corelib\cseries\cseries_events.h"

#define MAX_INDEX_WITH_BITS(bits) ((1 << (bits)) - 1)
#define MIN_DECOMPRESS(a, b) (((a) < (b)) ? (a) : (b))
#define MIN_READ_CLAMP(a, b) (((a) > (b)) ? (b) : (a))

extern long lowest_bit_set(unsigned long mask);
extern unsigned long align_up(unsigned long value, long alignment_bits);

template<typename t_lhs, typename t_rhs>
int memcmp_type(t_lhs * lhs, t_rhs * rhs)
{
    return memcmp(lhs, rhs, sizeof(t_lhs));
}

/* ---------- constants */

/* ---------- definitions */

/* ---------- prototypes */

e_async_completion async_decompress_file_section_callback(void * context);

/* ---------- globals */

/* ---------- public code */

c_simple_io_pipe::c_simple_io_pipe(
    c_basic_buffer<void> buffer,
    unsigned long alignment_bits,
    unsigned long expected_total_io_size) :
    m_next_read_id(k_first_sequence_id),
    m_next_write_id(k_first_sequence_id)
{
    m_free_packets.clear();
    m_valid_packets.clear();

    unsigned long num_packets = MIN_DECOMPRESS((buffer.size() + k_recommended_read_buffer_size - 1) / k_recommended_read_buffer_size, k_maximum_number_of_decompression_packets);

    assert_tag_debug_untracked_jul_11_2011(41, k_recommended_read_buffer_size*MAX_INDEX_WITH_BITS(k_sequence_id_bits)>=expected_total_io_size);
    assert_tag_debug_untracked_jul_11_2011(43, num_packets < UCHAR_MAX);

    m_used_packets = static_cast<unsigned char>(num_packets);
    m_free_packets.set_unsafe(static_cast<unsigned char>((static_cast<unsigned __int64>(1) << m_used_packets) - 1));

    unsigned long packet_size = k_recommended_read_buffer_size;
    for (long packet_index = 0; packet_index < m_used_packets; packet_index++)
    {
        m_packets[packet_index].buffer = c_basic_buffer<void>(buffer, packet_index * packet_size, packet_size);
    }
}

bool c_simple_io_pipe::input_available(void) const
{
    return lowest_bit_set(m_free_packets.get_unsafe()) != NONE;
}

c_basic_buffer<void> c_simple_io_pipe::prepare_input(unsigned long * out_input_identifier)
{
    long first_free_packet_index = lowest_bit_set(m_free_packets.get_unsafe());
    assert_tag_debug_untracked_jul_11_2011(67, first_free_packet_index!=NONE);
    assert_tag_debug_untracked_jul_11_2011(68, !m_valid_packets.test(first_free_packet_index));
    assert_tag_debug_untracked_jul_11_2011(69, first_free_packet_index < m_used_packets);

    m_free_packets.set(first_free_packet_index, false);
    m_packets[first_free_packet_index].sequence_id = m_next_read_id;
    advance_read_identifier();
    m_packets[first_free_packet_index].used_size = 0;
    *out_input_identifier = first_free_packet_index;
    return m_packets[first_free_packet_index].buffer;
}

void c_simple_io_pipe::commit_input(unsigned long input_identifier, unsigned long actual_size)
{
    assert_tag_debug_untracked_jul_11_2011(89, !m_valid_packets.test(input_identifier));
    assert_tag_debug_untracked_jul_11_2011(90, !m_free_packets.test(input_identifier));
    assert_tag_debug_untracked_jul_11_2011(91, input_identifier < m_used_packets);

    s_pipe_packet * packet = &m_packets[input_identifier];
    packet->used_size = actual_size;
    m_valid_packets.set(input_identifier, true);
}

bool c_simple_io_pipe::output_available(void) const
{
    bool available = find_next_output_packet_index() != NONE;
    return available;
}

c_basic_buffer<void const> c_simple_io_pipe::acquire_output(unsigned long * out_output_identifier)
{
    long next_packet_index = find_next_output_packet_index();
    assert_tag_debug_untracked_jul_11_2011(118, next_packet_index!=NONE);
    assert_tag_debug_untracked_jul_11_2011(119, !m_free_packets.test(next_packet_index));
    assert_tag_debug_untracked_jul_11_2011(120, m_valid_packets.test(next_packet_index));
    assert_tag_debug_untracked_jul_11_2011(121, next_packet_index < m_used_packets);

    m_valid_packets.set(next_packet_index, false);
    *out_output_identifier = next_packet_index;
    advance_write_identifier();
    return c_basic_buffer<void>(m_packets[next_packet_index].buffer, 0, m_packets[next_packet_index].used_size);
}

void c_simple_io_pipe::release_output(unsigned long output_identifier, c_basic_buffer<void const> output_buffer)
{
    assert_tag_debug_untracked_jul_11_2011(136, !m_valid_packets.test(output_identifier));
    assert_tag_debug_untracked_jul_11_2011(137, !m_free_packets.test(output_identifier));
    assert_tag_debug_untracked_jul_11_2011(138, output_identifier < m_used_packets);
    assert_tag_debug_untracked_jul_11_2011(140, m_packets[output_identifier].buffer.begin()==output_buffer.begin());
    assert_tag_debug_untracked_jul_11_2011(141, m_packets[output_identifier].used_size==output_buffer.size());

    m_valid_packets.set(output_identifier, false);
    m_free_packets.set(output_identifier, true);
}

long c_simple_io_pipe::find_next_output_packet_index(void) const
{
    long result = NONE;
    for (long packet_index = 0; packet_index < static_cast<unsigned long>(k_maximum_number_of_decompression_packets); packet_index++)
    {
        if (m_valid_packets.test(packet_index))
        {
            if (m_packets[packet_index].sequence_id == m_next_write_id)
            {
                result = packet_index;
                break;
            }
        }
    }
    return result;
}

unsigned char c_simple_io_pipe::number_of_reads_outstanding(void) const
{
    unsigned long delta = m_next_read_id - m_next_write_id;
    assert_tag_debug_untracked_jul_11_2011(172, delta <= m_used_packets);
    assert_tag_debug_untracked_jul_11_2011(173, delta < UCHAR_MAX);
    return static_cast<unsigned char>(delta);
}

void c_simple_io_pipe::advance_read_identifier(void)
{
    m_next_read_id = m_next_read_id + 1;
    assert_tag_debug_untracked_jul_11_2011(181, m_next_read_id!=k_first_sequence_id);
}

void c_simple_io_pipe::advance_write_identifier(void)
{
    m_next_write_id = m_next_write_id + 1;
    assert_tag_debug_untracked_jul_11_2011(190, m_next_write_id!=k_first_sequence_id);
}

unsigned char c_simple_io_pipe::total_input_buffers(void) const
{
    return m_used_packets;
}

bool c_simple_io_pipe::is_buffer_free(unsigned char index) const
{
    return m_free_packets.test(index);
}

bool c_simple_io_pipe::is_buffer_read(unsigned char index) const
{
    return m_valid_packets.test(index);
}

c_cache_file_decompression_task::c_cache_file_decompression_task(
    unsigned long compressed_size,
    c_basic_buffer<void> read_buffer,
    c_cache_file_decompressor * decompressor,
    bool verify_hash) :
    m_pipe(read_buffer, 12, compressed_size)
{
    m_bytes_read = 0;
    m_total_bytes_completed = 0;
    m_processed_compressed_size = 0;
    m_compressed_size = compressed_size;
    m_decompressor = decompressor;
    m_decompression_finished = false;
    m_failed = false;
    m_hash_initialized = false;
    m_hash_failed = false;
    m_verify_hash = verify_hash;
}

void c_cache_file_decompression_task::initialize_hash_workspace(void)
{
    assert_tag_debug_untracked_jul_11_2011(218, !m_hash_initialized);
    if (m_verify_hash)
    {
        m_hash_initialized = security_incremental_hash_begin(m_hash_workspace, k_hash_workspace_size, true, NULL, 0);
    }
}

bool c_cache_file_decompression_task::finish_and_verify_hash(s_network_http_request_hash const * expected_hash)
{
    bool valid = false;
    if (m_verify_hash && m_hash_initialized && !m_hash_failed)
    {
        s_network_http_request_hash computed_hash;
        security_incremental_hash_finish(m_hash_workspace, k_hash_workspace_size, &computed_hash);
        if (expected_hash != NULL)
        {
            valid = memcmp_type(expected_hash, &computed_hash) == 0;
            if (!valid)
            {
                static volatile long x_event_category_index = -1;
                s_event_properties properties = { _event_error, 0, x_event_category_index };
                c_event_wrapper event_wrapper(&properties);
                if (event_query(&properties))
                {
                    long event_id = event_wrapper.process("system:cache:async_task_io:decompression: hash mismatch, verification failed");
                    if (properties.category_index == -1)
                    {
                        event_store_category(event_id, &x_event_category_index);
                    }
                }
            }
        }
        m_hash_failed = true;
    }

    if (expected_hash == NULL)
    {
        static volatile long x_event_category_index = -1;
        s_event_properties properties = { _event_message, 0, x_event_category_index };
        c_event_wrapper event_wrapper(&properties);
        if (event_query(&properties))
        {
            long event_id = event_wrapper.process("system:cache:async_task_io:decompression: skipping hash verification");
            if (properties.category_index == -1)
            {
                event_store_category(event_id, &x_event_category_index);
            }
        }
    }

    return valid;
}

bool c_cache_file_decompression_task::done(void) const
{
    return failed() || m_decompression_finished;
}

void c_cache_file_decompression_task::verify_done(c_cache_file_read_stream * read_stream)
{
    for (unsigned char index = 0; index < m_pipe.total_input_buffers(); index++)
    {
        if (m_pipe.is_buffer_free(index) || m_pipe.is_buffer_read(index))
        {
            continue;
        }
        unsigned long unused_bytes_read;
        bool unused_success;
        assert_tag_debug_untracked_jul_11_2011(276, read_stream->read_finished(index, &unused_bytes_read, &unused_success));
    }
}

void c_cache_file_decompression_task::abort(c_cache_file_read_stream * read_stream)
{
    finish_and_verify_hash(NULL);
    for (unsigned char packet_index = 0; packet_index < m_pipe.total_input_buffers(); packet_index++)
    {
        if (m_pipe.is_buffer_free(packet_index) || m_pipe.is_buffer_read(packet_index))
        {
            continue;
        }
        unsigned long unused_bytes_read;
        bool unused_success;
        while (!read_stream->read_finished(packet_index, &unused_bytes_read, &unused_success))
        {
            read_stream->sync(0);
        }
    }
}

bool c_cache_file_decompression_task::success(void) const
{
    return m_decompression_finished;
}

void c_cache_file_decompression_task::run_decompression_loop(c_cache_file_read_stream * read_stream)
{
    static long profile_index = profiler_add_new_definition("decompression_loop", 0, __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 314);
    c_profile_instance profile(profile_index);
    if (g_profiler_collection_enabled)
    {
        profile.begin();
    }

    if (!failed())
    {
        try_to_read_another_buffer(read_stream);
    }

    if (!failed() && can_run_more_decompression())
    {
        try_to_decompress_another_buffer();
    }

    if (failed())
    {
        abort(read_stream);
    }
}

bool c_cache_file_decompression_task::failed(void) const
{
    return m_failed;
}

c_cache_file_decompressor * c_cache_file_decompression_task::get_decompressor(void)
{
    return m_decompressor;
}

unsigned long c_cache_file_decompression_task::get_total_bytes_processed(void) const
{
    return (m_processed_compressed_size > m_compressed_size) ? m_compressed_size : m_processed_compressed_size;
}

bool c_cache_file_decompression_task::can_run_more_io(void) const
{
    return m_bytes_read < m_compressed_size;
}

void c_cache_file_decompression_task::try_to_read_another_buffer(c_cache_file_read_stream * read_stream)
{
    while (m_pipe.input_available() && can_run_more_io())
    {
        static long profile_index = profiler_add_new_definition("decompression_read_another_buffer", 0, __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 393);
        c_profile_instance profile(profile_index);
        if (g_profiler_collection_enabled)
        {
            profile.begin();
        }

        unsigned long read_id;
        c_basic_buffer<void> buffer = m_pipe.prepare_input(&read_id);
        unsigned long expected_bytes;
        bool started = read_stream->read(buffer, m_bytes_read, &expected_bytes, read_id);
        if (started)
        {
            m_bytes_read += expected_bytes;
        }
        else
        {
            m_pipe.commit_input(read_id, 0);
            m_failed = true;
        }
    }

    if (!failed())
    {
        if (!m_hash_initialized)
        {
            initialize_hash_workspace();
        }
        read_stream->sync(0);
    }
    else
    {
        abort(read_stream);
    }

    for (unsigned char packet_index = 0; packet_index < m_pipe.total_input_buffers(); packet_index++)
    {
        if (m_pipe.is_buffer_free(packet_index) || m_pipe.is_buffer_read(packet_index))
        {
            continue;
        }
        unsigned long bytes_read;
        bool read_actual_success;
        if (read_stream->read_finished(packet_index, &bytes_read, &read_actual_success))
        {
            if (read_actual_success)
            {
                assert_tag_debug_untracked_jul_11_2011(437, m_total_bytes_completed + bytes_read <= m_compressed_size);
                m_total_bytes_completed += bytes_read;
                m_pipe.commit_input(packet_index, bytes_read);
            }
            else
            {
                m_failed = true;
            }
        }
    }
}

bool c_cache_file_decompression_task::can_run_more_decompression(void) const
{
    return !m_decompression_finished;
}

void c_cache_file_decompression_task::try_to_decompress_another_buffer(void)
{
    if (m_pipe.output_available())
    {
        static long profile_index = profiler_add_new_definition("decompression_decompress_buffer", 0, __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 463);
        c_profile_instance profile(profile_index);
        if (g_profiler_collection_enabled)
        {
            profile.begin();
        }

        assert_tag_debug_untracked_jul_11_2011(464, !m_decompression_finished);

        unsigned long output_identifier;
        c_basic_buffer<void const> output_buffer = m_pipe.acquire_output(&output_identifier);
        assert_tag_debug_untracked_jul_11_2011(469, m_processed_compressed_size + output_buffer.size()<=m_compressed_size);

        c_basic_buffer<void const> uncompressed_chunk;
        bool decode_result = m_decompressor->decompress_buffer(output_buffer, &uncompressed_chunk);
        m_processed_compressed_size += output_buffer.size();
        m_pipe.release_output(output_identifier, output_buffer);

        if (!decode_result)
        {
            m_failed = true;
        }
        else if (m_hash_initialized && !uncompressed_chunk.empty())
        {
            security_incremental_hash_update(
                m_hash_workspace,
                k_hash_workspace_size,
                uncompressed_chunk.begin(),
                uncompressed_chunk.size());
        }
    }
    else if (m_processed_compressed_size >= m_compressed_size)
    {
        assert_tag_debug_untracked_jul_11_2011(503, m_processed_compressed_size==m_compressed_size);

        c_basic_buffer<void const> final_chunk;
        bool finish_ok = m_decompressor->finish(&final_chunk);
        if (finish_ok)
        {
            if (m_hash_initialized && !final_chunk.empty())
            {
                security_incremental_hash_update(
                    m_hash_workspace,
                    k_hash_workspace_size,
                    final_chunk.begin(),
                    final_chunk.size());
            }
            m_decompression_finished = true;
        }
        else
        {
            m_failed = true;
        }
    }
}

e_async_completion async_decompress_file_section_callback(void * context)
{
    s_async_decompress_file_section_task * task = static_cast<s_async_decompress_file_section_task *>(context);
    c_cache_file_decompressor * decompressor = task->task.get_decompressor();
    e_async_completion completion = _async_completion_done;

    if (!task->decompression_begun)
    {
        if (decompressor->begin(task->decompressed_buffer))
        {
            task->decompression_begun = true;
            completion = _async_completion_done;
        }
        else
        {
            *task->out_decompression_success = false;
            completion = _async_completion_retry;
        }
    }

    if (task->decompression_begun)
    {
        if (!task->task.done())
        {
            if (task->in_abort_signal == NULL || task->in_abort_signal->peek() == 0)
            {
                task->task.run_decompression_loop(&task->read_stream);
                completion = _async_completion_done;
            }
            else
            {
                task->task.abort(&task->read_stream);
                *task->out_decompression_success = false;
                completion = _async_completion_retry;
            }
        }
        else
        {
            bool succeeded = false;
            if (task->task.success())
            {
                if (!task->verify_hash || task->task.finish_and_verify_hash(&task->expected_hash))
                {
                    succeeded = true;
                }
            }
            *task->out_decompression_success = succeeded;
            completion = _async_completion_retry;
        }

        if (task->out_decompressed_size != NULL && (!task->task.done() || task->task.success()))
        {
            task->out_decompressed_size->set(task->task.get_total_bytes_processed());
        }

        if (completion == _async_completion_retry && !*task->out_decompression_success)
        {
            task->task.verify_done(&task->read_stream);
        }
    }

    return completion;
}

s_async_task_id async_decompress_file_section(
    long priority,
    s_file_handle file_handle,
    unsigned long file_offset,
    unsigned long compressed_size,
    s_network_http_request_hash const * expected_hash,
    c_basic_buffer<void> read_buffer,
    c_cache_file_decompressor * decompressor,
    c_basic_buffer<void> decompressed_buffer,
    bool * out_decompression_success,
    c_synchronized_int32 * in_abort_signal,
    c_synchronized_int32 * out_decompressed_size,
    c_async_completion_flag * completion_flag)
{
    assert_tag_debug_untracked_jul_11_2011(718, out_decompression_success);
    assert_tag_debug_untracked_jul_11_2011(719, !in_abort_signal || in_abort_signal->peek()==0);
    assert_tag_debug_untracked_jul_11_2011(720, file_handle_is_valid(file_handle));

    bool use_hash = expected_hash != NULL;
    s_async_decompress_file_section_task task =
    {
        decompressed_buffer,
        expected_hash != NULL ? *expected_hash : s_network_http_request_hash(),
        in_abort_signal,
        out_decompressed_size,
        out_decompression_success,
        expected_hash != NULL,
        false,
        c_cache_file_async_task_read_stream(file_handle, file_offset, compressed_size),
        c_cache_file_decompression_task(compressed_size, read_buffer, decompressor, use_hash)
    };
    return async_task_add(priority, &task, 15, async_decompress_file_section_callback, completion_flag);
}

c_cache_file_async_task_read_stream::c_cache_file_async_task_read_stream(
    s_file_handle file_handle,
    unsigned long file_offset,
    unsigned long unaligned_read_size) :
    m_file_handle(file_handle),
    m_file_offset(file_offset),
    m_unaligned_read_size(unaligned_read_size)
{
}

bool c_cache_file_async_task_read_stream::read(
    c_basic_buffer<void> buffer,
    unsigned long offset,
    unsigned long * out_bytes_to_read,
    unsigned long read_index)
{
    bool succeeded = false;
    assert_tag_debug_untracked_jul_11_2011(545, offset<=m_unaligned_read_size);
    assert_tag_debug_untracked_jul_11_2011(546, read_index < k_maximum_number_of_decompression_packets);

    *out_bytes_to_read = 0;
    if (offset <= m_unaligned_read_size)
    {
        OVERLAPPED * overlapped = &m_overlapped[read_index];
        initialize_simple_overlapped(
            offset + m_file_offset,
            MIN_READ_CLAMP(buffer.size(), aligned_read_size() - offset),
            overlapped,
            &m_overlapped_results[read_index]);
        BOOL read_result = ReadFileEx(
            reinterpret_cast<HANDLE>(m_file_handle.m_handle),
            buffer.begin(),
            MIN_READ_CLAMP(buffer.size(), aligned_read_size() - offset),
            overlapped,
            simple_read_file_ex_completion_routine);
        if (!read_result)
        {
            unsigned long last_error = GetLastError();
            static volatile long x_event_category_index = -1;
            s_event_properties properties = { _event_warning, 0, x_event_category_index };
            c_event_wrapper err_event(&properties);
            if (event_query(&properties))
            {
                long event_id = err_event.process("system:cache:async_task_io:failure: ReadFileEx FAILED: GetLastError()= %d", last_error);
                if (properties.category_index == -1)
                {
                    event_store_category(event_id, &x_event_category_index);
                }
            }
        }
        else
        {
            *out_bytes_to_read = (buffer.size() > m_unaligned_read_size - offset) ? (m_unaligned_read_size - offset) : buffer.size();
            succeeded = true;
        }
    }

    return succeeded;
}

void c_cache_file_async_task_read_stream::sync(unsigned long timeout_ms)
{
    SleepEx(timeout_ms, TRUE);
}

bool c_cache_file_async_task_read_stream::read_finished(
    unsigned long read_index,
    unsigned long * out_bytes_read,
    bool * out_read_actual_success)
{
    assert_tag_debug_untracked_jul_11_2011(582, out_read_actual_success);
    assert_tag_debug_untracked_jul_11_2011(583, read_index < k_maximum_number_of_decompression_packets);

    bool completed = m_overlapped_results[read_index].m_completed.peek() != 0;
    if (completed)
    {
        if (m_overlapped_results[read_index].m_error_code == 0)
        {
            *out_bytes_read = MIN_READ_CLAMP(
                m_overlapped_results[read_index].m_bytes_transferred,
                m_unaligned_read_size - (m_overlapped[read_index].Offset - m_file_offset));
            *out_read_actual_success = true;
        }
        else
        {
            static volatile long x_event_category_index = -1;
            s_event_properties properties = { _event_error, 0, x_event_category_index };
            c_event_wrapper event_wrapper(&properties);
            if (event_query(&properties))
            {
                long event_id = event_wrapper.process("system:cache:async_task_io:completion_failure: ReadFileEx completion FAILED: %d", m_overlapped_results[read_index].m_error_code);
                if (properties.category_index == -1)
                {
                    event_store_category(event_id, &x_event_category_index);
                }
            }
            *out_read_actual_success = false;
        }
    }

    return completed;
}

unsigned long c_cache_file_async_task_read_stream::aligned_read_size(void) const
{
    return align_up(m_unaligned_read_size, 12);
}
