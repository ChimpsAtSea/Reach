#pragma once
#ifndef __SCATTER_READ_STREAM_H__
#define __SCATTER_READ_STREAM_H__

/* ---------- headers */

#include "foundation\threadlib\async\async.h"
#include "omaha\cseries\async_io_windows.h"
#include "omaha\memory\static_arrays.h"
#include "omaha\memory\wrapped_arrays.h"
#include "omaha\toolbox\simple_packet_pipe.h"

/* ---------- constants */

/* ---------- definitions */

struct s_scatter_read_entry
{
    unsigned long file_index;
    unsigned long file_offset;
    unsigned long size;
};

struct s_scatter_entry_packet
{
    unsigned long file_group_index;
    unsigned long file_index;
    unsigned long file_offset;
    unsigned long valid_size;
    c_basic_buffer<void> buffer;
};

class c_scatter_read_entry_iterator
{
public:
    virtual bool next(s_scatter_read_entry * out_entry) = 0;
};

class c_scatter_entry_reader
{
public:
    c_scatter_entry_reader(void);

    virtual bool start_read(s_scatter_entry_packet * packet, unsigned long size) = 0;
    virtual bool try_to_get_completed_packet(s_scatter_entry_packet ** out_packet, bool * out_error) = 0;
};

class c_scatter_entry_pipe :
    public c_simple_packet_pipe<s_scatter_entry_packet, 8>
{
public:
    c_scatter_entry_pipe(c_basic_buffer<void> buffer);
};

class c_scatter_entry_input
{
public:
    c_scatter_entry_input(c_scatter_read_entry_iterator * iterator, c_scatter_entry_reader * reader, c_scatter_entry_pipe * pipe);

    void set_position(unsigned long file_index, unsigned long offset);
    void do_work(void);
    bool epic_failure(void) const;

private:
    void try_to_advance_to_next_read_entry(void);

    bool m_entry_iteration_done;
    bool m_epic_failure;
    s_scatter_read_entry m_current_entry;
    unsigned long m_read_position;
    c_scatter_read_entry_iterator * m_iterator;
    c_scatter_entry_pipe * m_pipe;
    c_scatter_entry_reader * m_reader;
    unsigned long m_file_group_index;
    unsigned long m_last_explicit_file_index;
    unsigned long m_last_explicit_file_offset;
};

class c_scatter_entry_output
{
public:
    c_scatter_entry_output(c_scatter_entry_pipe * pipe);

    bool ensure_up_to(unsigned long file_index, unsigned long offset);
    bool valid_position(unsigned long file_index, unsigned long offset) const;
    c_basic_buffer<void> get_current_scatter_buffer(unsigned long file_index, unsigned long offset) const;
    bool try_to_read(unsigned long file_index, unsigned long offset, c_basic_buffer<void> buffer, unsigned long * out_bytes_read);
    void purge_up_to(unsigned long file_index, unsigned long offset);

private:
    bool position_in_current_packet(unsigned long file_index, unsigned long offset) const;
    void release_current_packet(void);
    void try_to_get_new_packet(void);
    void verify_position_monotonically_increasing(unsigned long file_index, unsigned long offset);
    static bool position_in_packet(s_scatter_entry_packet const * packet, unsigned long file_index, unsigned long offset);

    c_scatter_entry_pipe * m_pipe;
    s_scatter_entry_packet const * m_current_packet;
    unsigned long m_last_file_index;
    unsigned long m_last_file_offset;
};

class c_scatter_read_stream
{
public:
    c_scatter_read_stream(c_basic_buffer<void> buffer, c_scatter_read_entry_iterator * iterator, c_scatter_entry_reader * reader);

    float get_blocking_time(void) const;
    float get_read_time(void) const;
    void ensure_up_to(unsigned long file_index, unsigned long offset);
    bool epic_failure(void) const;
    bool read(unsigned long file_index, unsigned long offset, c_basic_buffer<void> buffer, unsigned long * out_bytes_read);
    bool try_to_read(unsigned long file_index, unsigned long offset, c_basic_buffer<void> buffer, unsigned long * out_bytes_read);
    void purge_up_to(unsigned long file_index, unsigned long offset);

private:
    c_scatter_entry_pipe m_pipe;
    c_scatter_entry_input m_input;
    c_scatter_entry_output m_output;
    __int64 m_blocking_time;
    __int64 m_read_time;
};

class c_scatter_entry_read_stream
{
public:
    c_scatter_entry_read_stream(c_basic_buffer<void> buffer, c_scatter_read_entry_iterator * iterator, c_scatter_entry_reader * reader);
    ~c_scatter_entry_read_stream(void);

    c_string_builder report_blocking_time(void) const;
    bool read(unsigned long file_index, unsigned long offset, c_basic_buffer<void> buffer);

private:
    __int64 m_total_time;
    long m_read_count;
    c_typed_opaque_data<c_scatter_read_stream, 384, 4> m_stream_storage;
    c_scatter_read_stream * m_stream;
};

class c_async_scatter_entry_reader :
    public c_scatter_entry_reader
{
public:
    struct s_async_read_entry
    {
        s_async_read_entry(void);
        ~s_async_read_entry(void);

        c_async_completion_flag done;
        c_synchronized_int32 bytes_read;
        unsigned long expected_size;
        s_scatter_entry_packet * packet;
    };

    c_async_scatter_entry_reader(c_wrapped_array<s_file_reference const *> file_references);
    ~c_async_scatter_entry_reader(void);

    virtual bool start_read(s_scatter_entry_packet * packet, unsigned long size);
    virtual bool try_to_get_completed_packet(s_scatter_entry_packet ** out_packet, bool * out_error);

private:
    c_static_sized_dynamic_array<s_file_handle, 32> m_file_handles;
    c_flags<unsigned long, unsigned char, 8> m_free_entries;
    s_static_array<s_async_read_entry, 8> m_tracking_entries;
};

/* ---------- prototypes */

extern unsigned __int64 make_uint64(unsigned long low, unsigned long high);

/* ---------- globals */

/* ---------- public code */

#endif // __SCATTER_READ_STREAM_H__
