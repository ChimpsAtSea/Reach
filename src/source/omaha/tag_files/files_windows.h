#pragma once
#ifndef __FILES_WINDOWS_H__
#define __FILES_WINDOWS_H__

/* ---------- headers */

/* ---------- constants */

enum
{
    _permission_read_bit = 1 << 0,
    _permission_write_bit = 1 << 1,
};

/* ---------- definitions */

struct s_file_reference;

struct s_file_handle
{
    unsigned long m_handle;
};

template<long k_buffer_size_val>
class c_aligned_stored_buffered_file_writer
{
public:
    c_aligned_stored_buffered_file_writer(void);
    void initialize(s_file_reference * file);
    bool write(char const * buffer, long size);
    bool flush(void);
    unsigned long get_position(void);
    bool set_position(unsigned long position);

private:
    unsigned char m_data[k_buffer_size_val + 32];
};

/* ---------- prototypes */

extern bool file_handle_is_valid(s_file_handle file_handle);
extern void invalidate_file_handle(s_file_handle * file_handle);
extern bool file_reference_get_file_handle(s_file_reference const * reference, s_file_handle * handle);
template<long k_maximum_length> extern char * file_reference_get_fullpath(s_file_reference const * reference, char (&path)[k_maximum_length]);
extern unsigned long file_get_position(s_file_reference const * reference);
extern bool file_set_position(s_file_reference * reference, unsigned long position, bool suppress_errors);
extern unsigned long file_get_eof(s_file_reference const * reference);

/* ---------- globals */

extern bool g_force_aligned_utility_drive;

/* ---------- public code */

#endif // __FILES_WINDOWS_H__
