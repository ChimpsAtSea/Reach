#pragma once
#ifndef __CACHE_FILE_CODEC_WORK_H__
#define __CACHE_FILE_CODEC_WORK_H__

/* ---------- headers */

#include <xtl.h>
#include "foundation\baselib\datatypes\static_array.h"
#include "foundation\threadlib\async\async.h"
#include "baselib\synchronized_value_windows.h"
#include "blamlib\async_io_file_overlapped_windows.h"
#include "omaha\memory\static_arrays.h"
#include "omaha\memory\wrapped_arrays.h"
#include "omaha\tag_files\files_windows.h"
#include "omaha\cache\cache_file_runtime_codecs.h"
#include "omaha\cache\security_functions.h"

/* ---------- constants */

enum
{
    k_sequence_id_bits = 15,
    k_first_sequence_id = 0,
    k_maximum_number_of_decompression_packets = 2,
    k_recommended_read_buffer_size = 65536,
    k_hash_workspace_size = 88,
};

/* ---------- definitions */

class c_cache_file_read_stream
{
public:
    c_cache_file_read_stream(void);
    virtual bool read(c_basic_buffer<void> buffer, unsigned long offset, unsigned long * out_bytes_to_read, unsigned long read_index) = 0;
    virtual void sync(unsigned long timeout_ms) = 0;
    virtual bool read_finished(unsigned long read_index, unsigned long * out_bytes_read, bool * out_read_actual_success) = 0;
};

class c_simple_io_pipe
{
public:
    struct s_pipe_packet
    {
        unsigned long sequence_id : k_sequence_id_bits;
        unsigned long used_size : 17;
        c_basic_buffer<void> buffer;

        s_pipe_packet(void)
        {
        }
    };

    c_simple_io_pipe(c_basic_buffer<void> buffer, unsigned long alignment_bits, unsigned long expected_total_io_size);
    bool input_available(void) const;
    c_basic_buffer<void> prepare_input(unsigned long * out_input_identifier);
    void commit_input(unsigned long input_identifier, unsigned long actual_size);
    bool output_available(void) const;
    c_basic_buffer<void const> acquire_output(unsigned long * out_output_identifier);
    void release_output(unsigned long output_identifier, c_basic_buffer<void const> output_buffer);
    unsigned char number_of_reads_outstanding(void) const;
    unsigned char total_input_buffers(void) const;
    bool is_buffer_free(unsigned char index) const;
    bool is_buffer_read(unsigned char index) const;

private:
    long find_next_output_packet_index(void) const;
    void advance_read_identifier(void);
    void advance_write_identifier(void);

    unsigned long m_next_read_id : k_sequence_id_bits;
    unsigned long m_next_write_id : k_sequence_id_bits;
    unsigned char m_used_packets;
    c_flags<unsigned long, unsigned char, k_maximum_number_of_decompression_packets> m_free_packets;
    c_flags<unsigned long, unsigned char, k_maximum_number_of_decompression_packets> m_valid_packets;
    s_static_array<s_pipe_packet, k_maximum_number_of_decompression_packets> m_packets;
};

class c_cache_file_decompression_task
{
public:
    c_cache_file_decompression_task(unsigned long compressed_size, c_basic_buffer<void> read_buffer, c_cache_file_decompressor * decompressor, bool verify_hash);
    bool finish_and_verify_hash(s_network_http_request_hash const * expected_hash);
    bool done(void) const;
    void verify_done(c_cache_file_read_stream * read_stream);
    void abort(c_cache_file_read_stream * read_stream);
    bool success(void) const;
    void run_decompression_loop(c_cache_file_read_stream * read_stream);
    c_cache_file_decompressor * get_decompressor(void);
    unsigned long get_total_bytes_processed(void) const;

private:
    void initialize_hash_workspace(void);
    bool failed(void) const;
    bool can_run_more_io(void) const;
    void try_to_read_another_buffer(c_cache_file_read_stream * read_stream);
    bool can_run_more_decompression(void) const;
    void try_to_decompress_another_buffer(void);

    unsigned char m_hash_workspace[k_hash_workspace_size];
    c_simple_io_pipe m_pipe;
    unsigned long m_bytes_read;
    unsigned long m_total_bytes_completed;
    unsigned long m_processed_compressed_size;
    unsigned long m_compressed_size;
    c_cache_file_decompressor * m_decompressor;
    bool m_decompression_finished;
    bool m_failed;
    bool m_hash_initialized;
    bool m_hash_failed;
    bool m_verify_hash;
};

class c_cache_file_async_task_read_stream :
    public c_cache_file_read_stream
{
public:
    c_cache_file_async_task_read_stream(s_file_handle file_handle, unsigned long file_offset, unsigned long unaligned_read_size);

    virtual bool read(c_basic_buffer<void> buffer, unsigned long offset, unsigned long * out_bytes_to_read, unsigned long read_index);
    virtual void sync(unsigned long timeout_ms);
    virtual bool read_finished(unsigned long read_index, unsigned long * out_bytes_read, bool * out_read_actual_success);

private:
    unsigned long aligned_read_size(void) const;

    s_file_handle m_file_handle;
    unsigned long m_file_offset;
    unsigned long m_unaligned_read_size;
    s_static_array<OVERLAPPED, k_maximum_number_of_decompression_packets> m_overlapped;
    s_static_array<s_simple_read_file_ex_overlapped_result, k_maximum_number_of_decompression_packets> m_overlapped_results;
};

struct s_async_decompress_file_section_task
{
    c_basic_buffer<void> decompressed_buffer;
    s_network_http_request_hash expected_hash;
    c_synchronized_int32 * in_abort_signal;
    c_synchronized_int32 * out_decompressed_size;
    bool * out_decompression_success;
    bool verify_hash;
    bool decompression_begun;
    c_cache_file_async_task_read_stream read_stream;
    c_cache_file_decompression_task task;
};

/* ---------- prototypes */

extern s_async_task_id async_decompress_file_section(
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
    c_async_completion_flag * completion_flag);

/* ---------- globals */

/* ---------- public code */

#endif // __CACHE_FILE_CODEC_WORK_H__
