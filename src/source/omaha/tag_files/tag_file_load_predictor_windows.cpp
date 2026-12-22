/* ---------- headers */

#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\tag_files\\tag_file_load_predictor_windows.cpp"

#include "omaha\tag_files\tag_file_load_predictor_windows.h"

#include <string.h>

/* ---------- constants */

enum
{
    k_prediction_page_size = 4096,
    k_max_read_chunk_size = 0x20000,
    k_max_prediction_batch_size = 0x7FFFFFFF,
    k_max_concurrent_overlapped_reads = 1,
};

/* ---------- definitions */

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

c_rope_buffer::c_rope_buffer(c_basic_buffer<void> * buffers, unsigned long buffer_count) :
    c_wrapped_array<c_basic_buffer<void> >(buffers, buffer_count),
    m_size(0)
{
    for (unsigned long index = 0; index < buffer_count; index++)
    {
        m_size += buffers[index].size();
    }
}

bool c_rope_buffer::copy_to(unsigned long offset, void * buffer, unsigned long size) const
{
    assert_tag_debug_untracked_jul_11_2011(36, buffer || size==0);

    bool success = false;
    if (valid_range(offset, size))
    {
        unsigned long remaining_offset = offset;
        long total_buffers = count();
        long current_index = 0;
        for (; current_index < total_buffers; current_index++)
        {
            unsigned long buffer_size = (*this)[current_index].size();
            if (remaining_offset >= buffer_size)
            {
                remaining_offset -= buffer_size;
            }
            else
            {
                break;
            }
        }

        unsigned long buffer_offset = remaining_offset;
        unsigned long bytes_left = size;
        for (long read_index = current_index; bytes_left > 0 && read_index < total_buffers; read_index++)
        {
            c_basic_buffer<void> const * current_buffer = &(*this)[read_index];
            assert_tag_debug_untracked_jul_11_2011(66, buffer_offset<=current_buffer->size());

            unsigned long copy_bytes = (bytes_left > (current_buffer->size() - buffer_offset)) ? (current_buffer->size() - buffer_offset) : bytes_left;
            memcpy(buffer, current_buffer->get_range(buffer_offset, copy_bytes), copy_bytes);
            bytes_left -= copy_bytes;
            buffer_offset = 0;
        }
        assert_tag_debug_untracked_jul_11_2011(75, bytes_left==0);
        success = true;
    }
    return success;
}

bool c_rope_buffer::setup_buffers(
    unsigned long offset,
    unsigned long size,
    c_basic_buffer<void> * out_buffers,
    unsigned long max_buffer_count,
    unsigned long * out_buffer_count)
{
    assert_tag_debug_untracked_jul_11_2011(90, out_buffers || size==0);
    assert_tag_debug_untracked_jul_11_2011(91, out_buffer_count);

    bool success = false;
    if (valid_range(offset, size))
    {
        unsigned long remaining_offset = offset;
        long total_buffers = count();
        long start_index = 0;
        for (; start_index < total_buffers; start_index++)
        {
            unsigned long buffer_size = (*this)[start_index].size();
            if (remaining_offset >= buffer_size)
            {
                remaining_offset -= buffer_size;
            }
            else
            {
                break;
            }
        }

        if (static_cast<unsigned long>(total_buffers - start_index) <= max_buffer_count)
        {
            unsigned long buffer_offset = remaining_offset;
            unsigned long bytes_left = size;
            *out_buffer_count = 0;
            for (long read_index = start_index, out_index = 0;
                bytes_left > 0 && read_index < total_buffers;
                read_index++, out_index++)
            {
                c_basic_buffer<void> * current_buffer = &(*this)[read_index];
                assert_tag_debug_untracked_jul_11_2011(126, buffer_offset<=current_buffer->size());

                c_basic_buffer<void> * dst = &out_buffers[read_index];
                unsigned long xfer_size = (bytes_left > (current_buffer->size() - buffer_offset)) ? (current_buffer->size() - buffer_offset) : bytes_left;
                dst->set_buffer(current_buffer->get_range(buffer_offset, xfer_size), xfer_size);
                bytes_left -= xfer_size;
                buffer_offset = 0;
                (*out_buffer_count)++;
            }
            assert_tag_debug_untracked_jul_11_2011(138, bytes_left==0);
        }
        success = true;
    }
    return success;
}

bool c_rope_buffer::valid_range(unsigned long offset, unsigned long size) const
{
    bool start_valid = valid_buffer_offset(offset);
    bool end_valid = valid_buffer_offset(offset + size);
    return start_valid && end_valid;
}

bool c_rope_buffer::valid_buffer_offset(unsigned long offset) const
{
    bool valid = offset <= m_size;
    return valid;
}

bool c_tag_file_load_predictor::s_tag_file_predicted_block::operator<(
    s_tag_file_predicted_block const & other) const
{
    __int64 other_key = make_int64(other.partition_block.offset, other.partition_block.file_index);
    __int64 this_key = make_int64(partition_block.offset, partition_block.file_index);
    return this_key < other_key;
}

c_tag_file_load_predictor::c_tag_file_load_predictor(
    c_monolithic_tag_file_index const * monolithic_index,
    c_wrapped_array<s_file_reference const *> const & tag_partition_files,
    long const * index_handles,
    unsigned long index_handle_count,
    unsigned long unused_parameter) :
    m_predicted_blocks(),
    m_prediction_storage(),
    m_visited_bytes(0),
    m_async_io_enabled(false)
{
    assert_tag_debug_untracked_jul_11_2011(188, monolithic_index);
    assert_tag_debug_untracked_jul_11_2011(189, index_handles);
    assert_tag_debug_untracked_jul_11_2011(190, tag_partition_files.count()<=m_partition_handles.get_count());

    m_partition_handles.set_all(INVALID_HANDLE_VALUE);

    c_big_flags<32> used_partition_flags;
    unsigned long predicted_bytes = 0;
    unsigned long aligned_size = 0;
    unsigned long maximum_block_size = 0;
    unsigned long page_size = k_prediction_page_size;
    unsigned long storage_size;

    for (unsigned long handle_index = 0;
        handle_index < index_handle_count && !m_predicted_blocks.full();
        handle_index++)
    {
        long transient_entry_index = index_handles[handle_index];
        __int64 partition_block_index = monolithic_index->get_tag_file_block_index_from_transient_entry_index(transient_entry_index);
        if (partition_block_index != NONE)
        {
            s_tag_file_partition_block partition_block;
            if (monolithic_index->get_tag_partition_block(partition_block_index, &partition_block) &&
                tag_partition_files.valid_index(partition_block.file_index) &&
                tag_partition_files[partition_block.file_index] != NULL)
            {
                s_tag_file_predicted_block & block = m_predicted_blocks.add_element();
                block.transient_entry_index = transient_entry_index;
                block.data = NULL;
                block.partition_block = partition_block;
                block.priority = m_priority_prefix | handle_index;

                used_partition_flags.set(partition_block.file_index, true);
                predicted_bytes += partition_block.size;
                aligned_size += ((partition_block.size + page_size - 1) / page_size) * page_size;
                maximum_block_size = MAX(maximum_block_size, partition_block.size);
            }
        }
    }

    m_priority_prefix -= 1;

    storage_size = predicted_bytes;
    assert_tag_debug_untracked_jul_11_2011(252, m_prediction_storage.size()==0);

    {
        c_stop_watch_template<c_default_stop_watch_traits> init_timer;
        void * prediction_storage = VirtualAlloc(NULL, storage_size, MEM_COMMIT, PAGE_READWRITE);
        assert_tag_debug_untracked_jul_11_2011(257, prediction_storage || storage_size==0);

        m_prediction_storage.set_buffer(prediction_storage, storage_size);
        m_next_prediction_storage_offset = 0;

        m_io_completion_port = CreateIoCompletionPort(INVALID_HANDLE_VALUE, NULL, 0, k_max_concurrent_overlapped_reads);

        long partition_index = 0;
        long partition_handle_count = tag_partition_files.count();
        for (; partition_index < partition_handle_count; partition_index++)
        {
            if (used_partition_flags.test(partition_index))
            {
                char full_path[256];
                file_reference_get_fullpath(tag_partition_files[partition_index], full_path);
                unsigned long file_flags = m_async_io_enabled ? FILE_FLAG_OVERLAPPED : 0;
                m_partition_handles[partition_index] = CreateFileA(full_path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, file_flags, NULL);

                if (m_async_io_enabled && m_partition_handles[partition_index] != INVALID_HANDLE_VALUE)
                {
                    HANDLE new_io_port = CreateIoCompletionPort(
                        m_partition_handles[partition_index],
                        m_io_completion_port,
                        partition_index,
                        k_max_concurrent_overlapped_reads);
                    assert_tag_debug_untracked_jul_11_2011(290, new_io_port==m_io_completion_port);
                }
            }
        }

        {
            static long category_index = -1;
            s_event_properties properties = { _event_warning, 0, category_index };
            c_event_wrapper event_wrap(&properties);
            if (event_query(&properties))
            {
                long stored_category = event_wrap.process("scatter excess: %d", aligned_size - predicted_bytes);
                if (properties.category_index == -1)
                {
                    event_store_category(stored_category, &category_index);
                }
            }
        }

        {
            static long category_index = -1;
            s_event_properties properties = { _event_warning, 0, category_index };
            c_event_wrapper event_wrap(&properties);
            if (event_query(&properties))
            {
                long stored_category = event_wrap.process("prediction init: %.2f seconds", init_timer.total_elapsed_time_in_seconds());
                if (properties.category_index == -1)
                {
                    event_store_category(stored_category, &category_index);
                }
            }
        }

        {
            static long category_index = -1;
            s_event_properties properties = { _event_warning, 0, category_index };
            c_event_wrapper event_wrap(&properties);
            if (event_query(&properties))
            {
                long stored_category = event_wrap.process("total prediction size: %d", predicted_bytes);
                if (properties.category_index == -1)
                {
                    event_store_category(stored_category, &category_index);
                }
            }
        }
    }
}

c_tag_file_load_predictor::~c_tag_file_load_predictor(void)
{
    VirtualFree(m_prediction_storage.begin(), 0, MEM_RELEASE);
    m_prediction_storage.clear();

    long index = 0;
    long count = m_partition_handles.get_count();
    for (; index < count; index++)
    {
        if (m_partition_handles[index] != INVALID_HANDLE_VALUE)
        {
            CloseHandle(m_partition_handles[index]);
            m_partition_handles[index] = INVALID_HANDLE_VALUE;
        }
    }

    CloseHandle(m_io_completion_port);
}

bool c_tag_file_load_predictor::predict_more_tags(void)
{
    c_stop_watch_template<c_default_stop_watch_traits> total_timer;
    bool success = true;
    unsigned long max_blocks = m_predicted_blocks.count();
    long starting_prediction_index = 0;
    unsigned long total_loaded_bytes = 0;

    while (starting_prediction_index < max_blocks)
    {
        unsigned long const max_batch_bytes = k_max_prediction_batch_size;
        unsigned long accumulated_bytes = 0;
        long end_prediction_index = starting_prediction_index;
        c_stop_watch_template<c_default_stop_watch_traits> load_timer;

        while (end_prediction_index < max_blocks)
        {
            unsigned long block_size = m_predicted_blocks[end_prediction_index].partition_block.size;
            if (accumulated_bytes + block_size > max_batch_bytes)
            {
                break;
            }
            accumulated_bytes += block_size;
            end_prediction_index++;
        }

        assert_tag_debug_untracked_jul_11_2011(399, end_prediction_index!=starting_prediction_index);
        load_timer.hold();

        {
            static long category_index = -1;
            s_event_properties properties = { _event_warning, 0, category_index };
            c_event_wrapper event_wrap(&properties);
            if (event_query(&properties))
            {
                long stored_category = event_wrap.process("    prediction accum: %.2f seconds", load_timer.total_elapsed_time_in_seconds());
                if (properties.category_index == -1)
                {
                    event_store_category(stored_category, &category_index);
                }
            }
        }

        predict_block_range(starting_prediction_index, end_prediction_index);
        starting_prediction_index = end_prediction_index;
        total_loaded_bytes = m_next_prediction_storage_offset;
    }

    assert_tag_debug_untracked_jul_11_2011(420, m_next_prediction_storage_offset==m_prediction_storage.size());
    total_timer.hold();

    {
        static long category_index = -1;
        s_event_properties properties = { _event_warning, 0, category_index };
        c_event_wrapper event_wrap(&properties);
        if (event_query(&properties))
        {
            long stored_category = event_wrap.process("total prediction load: %.2f seconds", total_timer.total_elapsed_time_in_seconds());
            if (properties.category_index == -1)
            {
                event_store_category(stored_category, &category_index);
            }
        }
    }

    {
        static long category_index = -1;
        s_event_properties properties = { _event_warning, 0, category_index };
        c_event_wrapper event_wrap(&properties);
        if (event_query(&properties))
        {
            long stored_category = event_wrap.process(
                "total prediction bandwidth: %.2f kB/sec",
                static_cast<float>(total_loaded_bytes) / total_timer.total_elapsed_time_in_seconds() / 1024.0f);
            if (properties.category_index == -1)
            {
                event_store_category(stored_category, &category_index);
            }
        }
    }

    return success;
}

void c_tag_file_load_predictor::predict_block_range(long start_block_index, long end_block_index)
{
    unsigned long start_storage_offset = m_next_prediction_storage_offset;
    unsigned long cur_storage_offset = m_next_prediction_storage_offset;

    c_stop_watch_template<c_default_stop_watch_traits> prediction_sort_timer;
    std::sort(
        m_predicted_blocks.begin() + start_block_index,
        m_predicted_blocks.begin() + end_block_index);
    prediction_sort_timer.hold();

    {
        static long category_index = -1;
        s_event_properties properties = { _event_warning, 0, category_index };
        c_event_wrapper event_wrap(&properties);
        if (event_query(&properties))
        {
            long stored_category = event_wrap.process("    prediction sort: %.2f seconds", prediction_sort_timer.total_elapsed_time_in_seconds());
            if (properties.category_index == -1)
            {
                event_store_category(stored_category, &category_index);
            }
        }
    }

    {
        c_stop_watch_template<c_default_stop_watch_traits> load_timer;
        c_useful_flags<long, unsigned long, k_max_concurrent_overlapped_reads> used_overlapped_flags;
        long next_block_index = start_block_index;
        unsigned long current_block_offset = 0;
        OVERLAPPED async_overlapped_pool[2];

        while (next_block_index < end_block_index || !used_overlapped_flags.is_clear())
        {
            if (!used_overlapped_flags.is_clear())
            {
                DWORD bytes_transferred;
                ULONG_PTR completion_key;
                LPOVERLAPPED completed_overlapped;
                DWORD timeout = used_overlapped_flags.is_full() ? INFINITE : 0;
                BOOL get_queued_success = GetQueuedCompletionStatus(
                    m_io_completion_port,
                    &bytes_transferred,
                    &completion_key,
                    &completed_overlapped,
                    timeout);
                if (get_queued_success)
                {
                    assert_tag_debug_untracked_jul_11_2011(466, get_queued_success);
                    long overlapped_index = static_cast<long>(completed_overlapped - async_overlapped_pool);
                    assert_tag_debug_untracked_jul_11_2011(469, used_overlapped_flags.test(overlapped_index));
                    used_overlapped_flags.set(overlapped_index, false);
                }
            }

            while (!used_overlapped_flags.is_full() && next_block_index < end_block_index)
            {
                if (next_block_index < end_block_index && current_block_offset == 0)
                {
                    m_predicted_blocks[next_block_index].data = m_prediction_storage.get_range(
                        cur_storage_offset,
                        m_predicted_blocks[next_block_index].partition_block.size);
                }

                long new_overlapped_index = lowest_bit_set((~used_overlapped_flags).get_unsafe());
                assert_tag_debug_untracked_jul_11_2011(486, !used_overlapped_flags.test(new_overlapped_index));

                OVERLAPPED * active_overlapped = &async_overlapped_pool[new_overlapped_index];
                active_overlapped->hEvent = NULL;
                active_overlapped->OffsetHigh = 0;
                active_overlapped->InternalHigh = 0;
                active_overlapped->Internal = 0;

                s_tag_file_partition_block * tag_partition_block = &m_predicted_blocks[next_block_index].partition_block;
                active_overlapped->Offset = tag_partition_block->offset + current_block_offset;
                long part_file_index = tag_partition_block->file_index;
                unsigned long chunk_bytes = MIN(tag_partition_block->size - current_block_offset, static_cast<unsigned long>(k_max_read_chunk_size));

                current_block_offset += chunk_bytes;
                if (current_block_offset == tag_partition_block->size)
                {
                    next_block_index++;
                    current_block_offset = 0;
                }

                void * dest_ptr = m_prediction_storage.get_range(cur_storage_offset, chunk_bytes);
                BOOL read_file_success = ReadFile(
                    m_partition_handles[part_file_index],
                    dest_ptr,
                    chunk_bytes,
                    NULL,
                    active_overlapped);
                assert_tag_debug_untracked_jul_11_2011(550, read_file_success || GetLastError()==ERROR_IO_PENDING);

                if (m_async_io_enabled)
                {
                    used_overlapped_flags.set(new_overlapped_index, true);
                }
                cur_storage_offset += chunk_bytes;
            }
        }

        load_timer.hold();

        {
            static long category_index = -1;
            s_event_properties properties = { _event_warning, 0, category_index };
            c_event_wrapper event_wrap(&properties);
            if (event_query(&properties))
            {
                long stored_category = event_wrap.process(
                    "    prediction size: %.2f kB",
                    static_cast<float>(cur_storage_offset) / 1024.0f);
                if (properties.category_index == -1)
                {
                    event_store_category(stored_category, &category_index);
                }
            }
        }

        {
            static long category_index = -1;
            s_event_properties properties = { _event_warning, 0, category_index };
            c_event_wrapper event_wrap(&properties);
            if (event_query(&properties))
            {
                long stored_category = event_wrap.process(
                    "    prediction load: %.2f seconds",
                    load_timer.total_elapsed_time_in_seconds());
                if (properties.category_index == -1)
                {
                    event_store_category(stored_category, &category_index);
                }
            }
        }

        {
            static long category_index = -1;
            s_event_properties properties = { _event_warning, 0, category_index };
            c_event_wrapper event_wrap(&properties);
            if (event_query(&properties))
            {
                long stored_category = event_wrap.process(
                    "    prediction bandwidth: %.2f kB/sec",
                    static_cast<float>(cur_storage_offset - start_storage_offset) / load_timer.total_elapsed_time_in_seconds() / 1024.0f);
                if (properties.category_index == -1)
                {
                    event_store_category(stored_category, &category_index);
                }
            }
        }
    }

    m_next_prediction_storage_offset = cur_storage_offset;
}

bool c_tag_file_load_predictor::get_predicted_tag_buffer(
    long transient_entry_index,
    c_basic_buffer<void> * out_tag_buffer)
{
    assert_tag_debug_untracked_jul_11_2011(576, out_tag_buffer);

    bool result = false;
    s_tag_file_predicted_block * predicted_block = std::find_if(
        m_predicted_blocks.begin(),
        m_predicted_blocks.end(),
        member_compare_val(&s_tag_file_predicted_block::transient_entry_index, transient_entry_index));
    if (predicted_block != m_predicted_blocks.end() && predicted_block->data != NULL)
    {
        out_tag_buffer->set_buffer(predicted_block->data, predicted_block->partition_block.size);
        result = true;
    }
    return result;
}

void c_tag_file_load_predictor::mark_as_visited(long transient_entry_index)
{
    s_tag_file_predicted_block * match = std::find_if(
        m_predicted_blocks.begin(),
        m_predicted_blocks.end(),
        member_compare_val(&s_tag_file_predicted_block::transient_entry_index, transient_entry_index));
    if (match != m_predicted_blocks.end() && match->priority != 0)
    {
        match->priority = 0;
        m_visited_bytes += match->partition_block.size;
    }
}
