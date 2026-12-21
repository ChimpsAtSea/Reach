#pragma once
#ifndef __DEBUG_MEMORY_REPORTING_H__
#define __DEBUG_MEMORY_REPORTING_H__

/* ---------- headers */

#include "foundation\baselib\files\file_path.h"
#include "foundation\baselib\memory\debug_memory\debug_memory_globals.h"

/* ---------- constants */

/* ---------- definitions */

struct s_debug_source_file_data
{
    char const * file;
    long total_count;
    long heap_count;
    long nonheap_count;
    unsigned int total_size;
    unsigned int heap_size;
    unsigned int nonheap_size;
    unsigned int min_size;
    unsigned int max_size;
};

class c_debug_memory_reporter
{
public:
    virtual void report_usage(void) = 0;
    virtual void report_brief(long, char *) = 0;
    virtual long upload_usage(long, class c_file_path *) = 0;
};

class c_debug_memory_minidump_writer
{
public:
    virtual void write(void const * address, unsigned int size) = 0;
};

/* ---------- prototypes */

void debug_memory_register_reporter(class c_debug_memory_reporter * reporter);
void debug_memory_unregister_reporter(class c_debug_memory_reporter const * reporter);
void debug_memory_reporters_report_usage(void);
long debug_memory_reporters_upload_usage(long maximum_file_count, class c_file_path * out_files);
void debug_dump_memory(void);
void debug_dump_memory_by_file(void);
void debug_dump_memory_for_file(char const * filename);
void const * get_base_pointer_from_header_const(struct s_pointer_header const * header);
bool memory_is_physical_address(void const * address);
void debug_dump_out_of_memory(char const * description, long line);
void debug_dump_memory_brief(long length, char * buffer);
void debug_report_memory_checkpoint(
    char const * file,
    char const * name,
    long line,
    __int64 elapsed_ms,
    struct s_base_memory_information const * before_base,
    __int64 after_seconds,
    struct s_base_memory_information const * after_base);
long debug_memory_get_minidump_block_count(void);
void debug_memory_write_minidump_memory_stream(class c_debug_memory_minidump_writer * writer);
long debug_memory_start_upload_heap_dump(long maximum_file_count, class c_file_path * out_files);
bool compare_files_by_total_size(void const * a, void const * b, void const * user_data);
void debug_dump_memory_erase_files(void);
void platform_report_out_of_memory(void);
void platform_report_dump_memory(void);

/* ---------- globals */

extern char const * k_dump_filename;
extern char const * k_dump_filename_csv;
extern char const * k_dump_by_file_filename;
extern char const * k_checkpoint_filename;

/* ---------- public code */

#endif // __DEBUG_MEMORY_REPORTING_H__

