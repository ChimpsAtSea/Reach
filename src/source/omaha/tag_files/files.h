#pragma once
#ifndef __FILES_H__
#define __FILES_H__

/* ---------- definitions */

struct s_find_file_data;
struct s_file_last_modification_date;

#pragma pack(push, 1)
struct s_file_reference
{
    unsigned long m_signature;
    unsigned short m_flags;
    short m_location;
    char m_path[256];
    long m_extra[2];
};
#pragma pack(pop)

/* ---------- prototypes */

extern s_file_reference * file_reference_create_from_path(s_file_reference * reference, char const * path, bool is_directory);
extern bool file_create(s_file_reference * reference);
extern bool file_open(s_file_reference * reference, unsigned long open_flags, unsigned long * error_code);
extern bool file_close(s_file_reference * reference);
extern bool file_exists(s_file_reference const * reference);
extern bool file_read(s_file_reference * reference, unsigned long size, bool print_error, void * buffer);
extern bool file_write(s_file_reference * reference, unsigned long size, void const * buffer);
extern bool file_get_size(s_file_reference const * reference, unsigned long * out_file_size);
extern void file_printf(s_file_reference * reference, char const * format, ...);
extern bool file_delete(s_file_reference * reference);
extern bool file_create_parent_directories_if_not_present(s_file_reference const * reference);
extern void find_files_start(s_find_file_data * data, unsigned long flags, s_file_reference const * directory);
extern void find_files_end(s_find_file_data * data);
extern bool find_files_next(s_find_file_data * data, s_file_reference * out_reference, s_file_last_modification_date * out_date);

extern char * file_reference_get_path(s_file_reference const * reference, char * path, long maximum_length);

template<long k_maximum_length>
char * file_reference_get_path(s_file_reference const * reference, char (&path)[k_maximum_length])
{
    return file_reference_get_path(reference, path, k_maximum_length);
}

#endif // __FILES_H__
