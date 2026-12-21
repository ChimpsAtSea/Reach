/* ---------- headers */

#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\foundation\\baselib\\memory\\debug_memory\\debug_memory_reporting.cpp"

#include <stddef.h>
#include <xtl.h>

#include "foundation\baselib\memory\debug_memory\debug_memory_reporting.h"
#include "foundation\baselib\memory\debug_memory\debug_memory_globals.h"
#include "foundation\baselib\memory\debug_memory\debug_memory_allocators.h"
#include "foundation\baselib\datatypes\static_array.h"
#include "foundation\baselib\datatypes\static_stack.h"
#include "foundation\baselib\datatypes\static_string.h"
#include "foundation\baselib\datatypes\hash_table.h"
#include "foundation\baselib\files\debug_paths.h"
#include "foundation\baselib\files\simple_file.h"
#include "foundation\baselib\files\file_synchronous_utilities_windows.h"
#include "foundation\baselib\algorithms\qsort.h"
#include "core\corelib\cseries\cseries_asserts.h"
#include "core\corelib\cseries\cseries_events.h"
#include "core\corelib\cseries\cseries_string.h"
#include "baselib\system_time_windows.h"
#include "omaha\cseries\cseries.h"
#include "omaha\cseries\cseries_windows_debug.h"

#ifndef __CSERIES_MEMORY_H__
extern void const * offset_pointer(void const * pointer, long offset);
extern unsigned long address_from_pointer(void const * pointer);
#endif

template<typename t_type>
t_type int_max(t_type const & a, t_type const & b)
{
    return a > b ? a : b;
}

/* ---------- constants */

enum
{
    k_debug_memory_maximum_reporters = 8,
};

char const * k_dump_filename = "heap_dump.txt";
char const * k_dump_filename_csv = "heap_dump.csv";
char const * k_dump_by_file_filename = "heap_by_file_dump.txt";
char const * k_checkpoint_filename = "memusage.txt";

/* ---------- definitions */

struct s_debug_memory_reporting_state
{
    s_static_array<c_debug_memory_reporter *, k_debug_memory_maximum_reporters> reporters;
    bool leak_dump_to_debug;
    bool out_of_memory_reported;
    bool unused_22;
    bool unused_23;
    bool unused_24;
    bool unused_25;
    bool unused_26;
    bool checkpoint_initialized;
    c_simple_file checkpoint_file;
    __int64 last_checkpoint_time;
};

/* ---------- prototypes */

void debug_dump_memory_erase_files(void);
void platform_report_out_of_memory(void);
void platform_report_dump_memory(void);

/* ---------- globals */

static s_debug_memory_reporting_state g_reporting_state;

/* ---------- public code */

void debug_memory_register_reporter(class c_debug_memory_reporter * reporter)
{
    bool registered = false;
    assert_tag_debug_untracked_jul_11_2011(105, reporter);
    assert_tag_debug_untracked_jul_11_2011(106, thread_can_use_debug_memory());

    for (long index = 0; index < g_reporting_state.reporters.get_count(); index++)
    {
        if (g_reporting_state.reporters[index] == NULL)
        {
            g_reporting_state.reporters[index] = reporter;
            registered = true;
            break;
        }
    }

    vassert_tag_debug_untracked_jul_11_2011(118, registered, "failed to add reporter, increase k_debug_memory_maximum_reporters");
}

void debug_memory_unregister_reporter(class c_debug_memory_reporter const * reporter)
{
    assert_tag_debug_untracked_jul_11_2011(124, thread_can_use_debug_memory());

    for (long index = 0; index < g_reporting_state.reporters.get_count(); index++)
    {
        if (g_reporting_state.reporters[index] == reporter)
        {
            g_reporting_state.reporters[index] = NULL;
            break;
        }
    }
}

void debug_memory_reporters_report_usage(void)
{
    assert_tag_debug_untracked_jul_11_2011(139, thread_can_use_debug_memory());

    for (long index = 0; index < g_reporting_state.reporters.get_count(); index++)
    {
        if (g_reporting_state.reporters[index] != NULL)
        {
            c_debug_memory_reporter * reporter = g_reporting_state.reporters[index];
            reporter->report_usage();
        }
    }
}

long debug_memory_reporters_upload_usage(long maximum_file_count, class c_file_path * out_files)
{
    long file_count = 0;
    assert_tag_debug_untracked_jul_11_2011(156, thread_can_use_debug_memory());

    for (long index = 0; index < g_reporting_state.reporters.get_count(); index++)
    {
        if (g_reporting_state.reporters[index] != NULL)
        {
            file_count += g_reporting_state.reporters[index]->upload_usage(maximum_file_count - file_count, &out_files[file_count]);
            assert_tag_debug_untracked_jul_11_2011(163, file_count<=maximum_file_count);
        }
    }

    return file_count;
}

void debug_dump_memory(void)
{
    platform_report_dump_memory();
    debug_memory_free_emergency_reserve();
    debug_dump_memory_erase_files();
    debug_dump_memory_by_file();
    debug_dump_memory_for_file(NULL);
    debug_memory_reporters_report_usage();
}

void debug_dump_memory_by_file(void)
{
    c_static_stack<s_debug_source_file_data, 512> files;
    long total_count = 0;
    unsigned int total_size = 0;
    long heap_count = 0;
    unsigned int heap_size = 0;
    long nonheap_count = 0;
    unsigned int nonheap_size = 0;
    s_pointer_header const * header = get_heap_queue();

    debug_verify_memory(__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 197);

    while (header != NULL)
    {
        long file_index;
        for (file_index = 0; file_index < files.count(); file_index++)
        {
            if (header->tracking_info->file == files[file_index].file)
            {
                break;
            }
        }

        if (file_index == files.count())
        {
            s_debug_source_file_data * file_data = files.get(files.push());
            csmemset(file_data, 0, sizeof(s_debug_source_file_data));
            file_data->file = header->tracking_info->file;
            file_data->min_size = 0xFFFFFFFF;
            file_data->max_size = 0;
        }

        assert_tag_debug_untracked_jul_11_2011(220, files.valid(file_index));
        total_count++;
        total_size += header->size;
        files[file_index].total_count++;
        files[file_index].total_size += header->size;

        if (header->nonheap_resource == NULL)
        {
            heap_count++;
            heap_size += header->size;
            files[file_index].heap_count++;
            files[file_index].heap_size += header->size;
        }
        else
        {
            nonheap_count++;
            nonheap_size += header->size;
            files[file_index].nonheap_count++;
            files[file_index].nonheap_size += header->size;
        }

        files[file_index].min_size = int_min(files[file_index].min_size, header->size);
        files[file_index].max_size = int_max(files[file_index].max_size, header->size);
        header = header->previous;
    }

    if (!files.empty())
    {
        long entry_index;
        c_simple_file file(k_dump_by_file_filename);
        if (file.open(4))
        {
            qsort_elements(files.get_elements(), files.count(), sizeof(s_debug_source_file_data), compare_files_by_total_size, NULL);

            s_static_string<256> string;
            string.print(
                "%-65s %12s %12s %6s %12s %6s %12s %12s %11s\n",
                "file",
                "bytes",
                "heap size",
                "blocks",
                "nonheap size",
                "blocks",
                "min",
                "max",
                "avg");
            file.print(string);

            for (entry_index = 0; entry_index < files.count(); entry_index++)
            {
                string.print(
                    "%-65s %12d %12d %6d %12d %6d %12d %12d %11.1f\n",
                    files[entry_index].file,
                    files[entry_index].total_size,
                    files[entry_index].heap_size,
                    files[entry_index].heap_count,
                    files[entry_index].nonheap_size,
                    files[entry_index].nonheap_count,
                    files[entry_index].min_size,
                    files[entry_index].max_size,
                    static_cast<float>(files[entry_index].total_size) / static_cast<float>(files[entry_index].total_count));
                file.print(string);
            }

            s_base_memory_information base_mem;
            base_memory_information_get(&base_mem);

            s_debug_memory_information information;
            debug_memory_get_memory_information(&information);

            if (heap_size != information.current_heap_size)
            {
                static volatile long category_index = -1;
                s_event_properties properties = { _event_error, 0, category_index };
                if (event_query(&properties))
                {
                    long event_id = event_process(
                        &properties,
                        "memory:debug_memory: heap size mismatch actual=%d != tracked=%d",
                        heap_size,
                        information.current_heap_size);
                    if (properties.category_index == -1)
                    {
                        event_store_category(event_id, &category_index);
                    }
                }
            }

            if (nonheap_size + information.pretracked_nonheap_size != information.current_nonheap_size)
            {
                static volatile long category_index = -1;
                s_event_properties properties = { _event_error, 0, category_index };
                if (event_query(&properties))
                {
                    long event_id = event_process(
                        &properties,
                        "memory:debug_memory: heap size mismatch actual=%d pretracked=%d sum=%d != tracked=%d",
                        nonheap_size,
                        information.pretracked_nonheap_size,
                        nonheap_size + information.pretracked_nonheap_size,
                        information.current_nonheap_size);
                    if (properties.category_index == -1)
                    {
                        event_store_category(event_id, &category_index);
                    }
                }
            }

            total_size += information.pretracked_nonheap_size;
            assert_tag_debug_untracked_jul_11_2011(294, total_size==information.current_heap_size+information.current_nonheap_size);

            file.printf("\n");
            file.printf("largest sizes: heap %d bytes, nonheap %d bytes\n", information.largest_heap_size, information.largest_nonheap_size);
            file.printf(
                "current sizes: %d bytes (heap %d in %d blocks, nonheap %d in %d blocks + %d pretracked)\n",
                total_size,
                heap_size,
                heap_count,
                nonheap_size,
                nonheap_count,
                information.pretracked_nonheap_size);
            file.printf(
                "physical usage: %d bytes (%d bytes free, %d bytes total)\n",
                base_mem.unknown_04 - base_mem.free_bytes,
                base_mem.free_bytes,
                base_mem.unknown_04);
            file.printf("\n");
            file.close();
        }
    }
}

void debug_dump_memory_for_file(char const * filename)
{
    c_simple_file dump_file(k_dump_filename);
    c_simple_file csv_dump_file(k_dump_filename_csv);
    unsigned int total_allocated = 0;
    unsigned int real_size = 0;
    unsigned int tracked_virtual = 0;
    unsigned int used_bytes = 0;

    assert_tag_debug_untracked_jul_11_2011(322, thread_can_use_debug_memory());
    debug_verify_memory(__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 324);

    for (long dump_index = 0; dump_index < 2; dump_index++)
    {
        s_pointer_header const * header = (dump_index == 0) ? get_heap_queue() : get_free_queue();
        if (header != NULL)
        {
            while (header != NULL && header->previous != NULL)
            {
                header = header->previous;
            }

            while (header != NULL)
            {
                if (filename == NULL || (header->tracking_info->file != NULL && strstr_debug(header->tracking_info->file, filename) != NULL))
                {
                    void const * base_pointer = (header->nonheap_resource != NULL) ? header->nonheap_resource : get_base_pointer_from_header_const(header);

                    if (!dump_file.is_open())
                    {
                        output_debug_string("\n### MEMORY LEAKS DETECTED ###. Check root folder for heap_dump.txt!\n");
                        if (!dump_file.open(4))
                        {
                            break;
                        }
                        dump_file.printf(
                            "%-65s %5s %10s       %10s   %-80s %75s %10s %10s %10s %10s %10s %10s %18s\n",
                            "file",
                            "line",
                            "size",
                            "real-size",
                            "type/subtype",
                            "name",
                            "heap?",
                            "id",
                            "total-free",
                            "address",
                            "hex-addr",
                            "sum-alloc",
                            "actual-sum-alloc");
                    }

                    if (!csv_dump_file.is_open())
                    {
                        if (!csv_dump_file.open(4))
                        {
                            break;
                        }
                        csv_dump_file.printf(
                            "%s\n",
                            "file,line,size,real-size,type,subtype,name,heap?,id,total-free,address,hex-addr,sum-alloc,actual-sum-alloc");
                    }

                    char type_and_subtype[256];
                    if (header->tracking_info->a7 == NULL)
                    {
                        csstrnzcpy(type_and_subtype, "", 256);
                    }
                    else if (header->tracking_info->a8 == NULL)
                    {
                        csstrnzcpy(type_and_subtype, header->tracking_info->a7, 256);
                    }
                    else
                    {
                        csnzprintf(type_and_subtype, 256, "%s/%s", header->tracking_info->a7, header->tracking_info->a8);
                    }

                    if (dump_index == 0)
                    {
                        total_allocated += header->size;
                        real_size += header_get_actual_size(header);
                        if (memory_is_physical_address(base_pointer))
                        {
                            used_bytes += header_get_actual_size(header);
                        }
                        else
                        {
                            tracked_virtual += header_get_actual_size(header);
                        }
                    }

                    dump_file.printf(
                        "%-65s %5d %10d %s %10d   %-80s %75s %10c %10d %10d %10u %10p %10d %18d\n",
                        safe_printable_string(header->tracking_info->file),
                        header->tracking_info->line,
                        header->size,
                        (dump_index == 0) ? "bytes" : "freed",
                        header_get_actual_size(header),
                        type_and_subtype,
                        safe_printable_string(header->tracking_info->a9),
                        header->nonheap_resource != NULL ? 'n' : 'h',
                        header->allocation_index,
                        header->timestamp,
                        base_pointer,
                        base_pointer,
                        total_allocated,
                        real_size);

                    if (dump_index == 0)
                    {
                        csv_dump_file.printf(
                            "%s,%d,%d,%d,%s,%s,%s,%c,%d,%d,%u,%p,%d,%d\n",
                            safe_printable_string(header->tracking_info->file),
                            header->tracking_info->line,
                            header->size,
                            header_get_actual_size(header),
                            safe_printable_string(header->tracking_info->a7),
                            safe_printable_string(header->tracking_info->a8),
                            safe_printable_string(header->tracking_info->a9),
                            header->nonheap_resource != NULL ? 'n' : 'h',
                            header->allocation_index,
                            header->timestamp,
                            base_pointer,
                            base_pointer,
                            total_allocated,
                            real_size);
                    }

                    if (filename != NULL || g_reporting_state.leak_dump_to_debug)
                    {
                        char summary[2048];
                        csnzprintf(
                            summary,
                            2048,
                            "%s(%d): %d %s %s %s(%d) %c%d %d\n",
                            safe_printable_string(header->tracking_info->file),
                            header->tracking_info->line,
                            header->size,
                            (dump_index == 0) ? "bytes" : "freed",
                            type_and_subtype,
                            safe_printable_string(header->tracking_info->a9),
                            header->call_id,
                            header->nonheap_resource != NULL ? 'n' : 'h',
                            header->allocation_index,
                            header->timestamp);
                        output_debug_string(summary);
                    }
                }

                header = header->next;
            }
        }
    }

    if (dump_file.is_open())
    {
        s_base_memory_information base_info;
        base_memory_information_get(&base_info);

        char total_bytes_buf[2048];
        csnzprintf(
            total_bytes_buf,
            2048,
            "\nTotal Base Memory: %d (%.2fM)\nTotal Base Free: %d (%.2fM)\nTotal Allocated: %d bytes (%.2fM)\nTotal Actually Allocated: %d bytes (%.2fM)\nTotal Virtual Tracked: %d (%.2fM)\nTotal Physical Tracked: %d (%.2fM)\n",
            base_info.unknown_04,
            static_cast<float>(base_info.unknown_04) / 1048576.0f,
            base_info.free_bytes,
            static_cast<float>(base_info.free_bytes) / 1048576.0f,
            total_allocated,
            static_cast<float>(total_allocated) / 1048576.0f,
            real_size,
            static_cast<float>(real_size) / 1048576.0f,
            tracked_virtual,
            static_cast<float>(tracked_virtual) / 1048576.0f,
            used_bytes,
            static_cast<float>(used_bytes) / 1048576.0f);
        output_debug_string(total_bytes_buf);
        dump_file.print(total_bytes_buf);
    }

    dump_file.close();
    csv_dump_file.close();
}

void const * get_base_pointer_from_header_const(struct s_pointer_header const * header)
{
    return offset_pointer(header, -header->alignment_offset);
}

bool memory_is_physical_address(void const * address)
{
    unsigned long const addr_mask = 0x80000000;
    unsigned long phys_addr = address_from_pointer(address);
    return (phys_addr & 0x80000000) == addr_mask;
}

void debug_dump_out_of_memory(char const * description, long line)
{
    assert_tag_debug_untracked_jul_11_2011(503, thread_can_use_debug_memory());

    s_debug_memory_information information;
    debug_memory_get_memory_information(&information);

    {
        static volatile long category_index = -1;
        s_event_properties properties = { _event_critical, 0, category_index };
        if (event_query(&properties))
        {
            long event_id = event_process(
                &properties,
                "dumping heap usage (currently %d bytes) to %s...",
                information.current_heap_size + information.current_nonheap_size,
                k_dump_filename);
            if (properties.category_index == -1)
            {
                event_store_category(event_id, &category_index);
            }
        }
    }

    g_reporting_state.out_of_memory_reported = true;
    debug_dump_memory();
}

void debug_dump_memory_brief(long length, char * buffer)
{
    vassert_tag_debug_untracked_jul_11_2011(524, length > 0, "buffer_length>0");
    vassert_tag_debug_untracked_jul_11_2011(525, buffer != NULL, "out_buffer");
    assert_tag_debug_untracked_jul_11_2011(526, thread_can_use_debug_memory());

    csstrnzcpy(buffer, "", length);
    for (long index = 0; index < g_reporting_state.reporters.get_count(); index++)
    {
        if (g_reporting_state.reporters[index] != NULL)
        {
            g_reporting_state.reporters[index]->report_brief(length, buffer);
        }
    }
}

void debug_report_memory_checkpoint(
    char const * file,
    char const * name,
    long line,
    __int64 elapsed_ms,
    struct s_base_memory_information const * before_base,
    __int64 after_seconds,
    struct s_base_memory_information const * after_base)
{
    assert_tag_debug_untracked_jul_11_2011(549, thread_can_use_debug_memory());

    if (!g_reporting_state.checkpoint_initialized)
    {
        if (false)
        {
            g_reporting_state.checkpoint_file.set_debug_filename(k_checkpoint_filename);
            g_reporting_state.checkpoint_file.open(4);
        }
        g_reporting_state.last_checkpoint_time = elapsed_ms;
        g_reporting_state.checkpoint_initialized = true;
    }

    float free_megabytes = static_cast<float>(after_base->free_bytes) / 1048576.0f;
    __int64 timer_frequency = system_performance_timer_frequency();
    __int64 dt_ms = after_seconds - elapsed_ms;
    float elapsed_milliseconds = static_cast<float>(dt_ms) * 1000.0f / static_cast<float>(timer_frequency);

    s_static_string<256> checkpoint_string;
    checkpoint_string.print("%7.3fM %8.2fms %s\n", free_megabytes, elapsed_milliseconds, file);
    output_debug_string(checkpoint_string);

    if (g_reporting_state.checkpoint_file.is_open())
    {
        g_reporting_state.checkpoint_file.print(checkpoint_string);
        g_reporting_state.checkpoint_file.flush();
    }
}

void debug_alloc_failed(
    unsigned int size,
    unsigned int alignment,
    enum e_alloc_failed_type type,
    char const * file,
    long line,
    long a6,
    char const * a7,
    char const * a8,
    char const * a9)
{
    assert_tag_debug_untracked_jul_11_2011(590, thread_can_use_debug_memory());
    debug_memory_free_emergency_reserve();

    if (type == _alloc_failed_nonheap)
    {
        static volatile long category_index = -1;
        s_event_properties properties = { _event_critical, 0, category_index };
        if (event_query(&properties))
        {
            long event_id = event_process(
                &properties,
                "### OUT OF MEMORY: %s line %d failed to allocate a nonheap tracking block: type= '%s', subtype= '%s', name= '%s'",
                file,
                line,
                safe_printable_string(a7),
                safe_printable_string(a8),
                safe_printable_string(a9));
            if (properties.category_index == -1)
            {
                event_store_category(event_id, &category_index);
            }
        }
    }
    else if (alignment == 0)
    {
        static volatile long category_index = -1;
        s_event_properties properties = { _event_critical, 0, category_index };
        if (event_query(&properties))
        {
            long event_id = event_process(
                &properties,
                "### OUT OF MEMORY: %s line %d failed to allocate %d bytes: type= '%s'(%d), subtype= '%s', name= '%s'",
                file,
                line,
                size,
                safe_printable_string(a7),
                a6,
                safe_printable_string(a8),
                safe_printable_string(a9));
            if (properties.category_index == -1)
            {
                event_store_category(event_id, &category_index);
            }
        }
    }
    else
    {
        static volatile long category_index = -1;
        s_event_properties properties = { _event_critical, 0, category_index };
        if (event_query(&properties))
        {
            long event_id = event_process(
                &properties,
                "### OUT OF MEMORY: %s line %d failed to reallocate %d -> %d bytes: type= '%s'(%d), subtype= '%s', name= '%s'",
                file,
                line,
                alignment,
                size,
                safe_printable_string(a7),
                a6,
                safe_printable_string(a8),
                safe_printable_string(a9));
            if (properties.category_index == -1)
            {
                event_store_category(event_id, &category_index);
            }
        }
    }

    if (!g_reporting_state.out_of_memory_reported)
    {
        g_reporting_state.out_of_memory_reported = true;
        debug_dump_out_of_memory(file, line);
        platform_report_out_of_memory();
        vassert_tag_debug_untracked_jul_11_2011(620, false, "out of memory: heap_dump.txt created");
    }
}

long debug_memory_get_minidump_block_count(void)
{
    s_pointer_header const * header = get_heap_queue();
    long count = 0;

    while (header != NULL)
    {
        if (header->nonheap_resource == NULL && !header->zero_memory)
        {
            count++;
        }
        header = header->previous;
    }

    return count;
}

void debug_memory_write_minidump_memory_stream(class c_debug_memory_minidump_writer * writer)
{
    s_pointer_header const * header = get_heap_queue();
    vassert_tag_debug_untracked_jul_11_2011(652, writer != NULL, "minidump_stream");

    while (header != NULL)
    {
        if (header->nonheap_resource == NULL && !header->zero_memory)
        {
            unsigned int block_size = header->size + sizeof(s_pointer_header) + sizeof(s_pointer_trailer);
            writer->write(header, block_size);
        }
        header = header->previous;
    }
}

long debug_memory_start_upload_heap_dump(long maximum_file_count, class c_file_path * out_files)
{
    long file_count = 0;
    vassert_tag_debug_untracked_jul_11_2011(676, out_files != NULL, "out_file_list");
    assert_tag_debug_untracked_jul_11_2011(677, maximum_file_count>=3);
    assert_tag_debug_untracked_jul_11_2011(678, thread_can_use_debug_memory());

    if (g_reporting_state.out_of_memory_reported)
    {
        c_debug_path debug_path;
        debug_path.get_path(k_dump_filename, &out_files[file_count++]);
        debug_path.get_path(k_dump_by_file_filename, &out_files[file_count++]);
        debug_path.get_path(k_dump_filename_csv, &out_files[file_count++]);
    }

    assert_tag_debug_untracked_jul_11_2011(688, file_count<maximum_file_count);
    file_count += debug_memory_reporters_upload_usage(maximum_file_count - file_count, &out_files[file_count]);
    return file_count;
}

bool compare_files_by_total_size(void const * a, void const * b, void const * user_data)
{
    s_debug_source_file_data const * first = static_cast<s_debug_source_file_data const *>(a);
    s_debug_source_file_data const * second = static_cast<s_debug_source_file_data const *>(b);
    return first->total_size > second->total_size;
}

void debug_dump_memory_erase_files(void)
{
    char const * filenames[3] =
    {
        k_dump_filename,
        k_dump_by_file_filename,
        k_dump_filename_csv
    };
    c_debug_path debug_path;
    c_file_path file;

    for (unsigned int path_index = 0; path_index < 3; path_index++)
    {
        debug_path.get_path(filenames[path_index], &file);
        if (file_exists(&file))
        {
            file_delete(&file);
        }
    }
}

void platform_report_out_of_memory(void)
{
    unsigned int unused = 0;
    unsigned int allocated_bytes = 0;
    unsigned int leaked = 0;
    unsigned int overhead = 0;
    unsigned int total_bytes = 0;

    HANDLE heap = GetProcessHeap();
    PROCESS_HEAP_ENTRY process_entry = {};
    while (HeapWalk(heap, &process_entry))
    {
        if ((process_entry.wFlags & PROCESS_HEAP_REGION) == PROCESS_HEAP_REGION)
        {
            total_bytes += process_entry.cbData;
            overhead += process_entry.cbOverhead;
        }
        else if ((process_entry.wFlags & PROCESS_HEAP_UNCOMMITTED_RANGE) == PROCESS_HEAP_UNCOMMITTED_RANGE)
        {
            static volatile long category_index = -1;
            s_event_properties properties = { _event_warning, 0, category_index };
            if (event_query(&properties))
            {
                long event_id = event_process(
                    &properties,
                    "HEAP uncommit: %p   0x%08x   %12d",
                    process_entry.lpData,
                    process_entry.cbData,
                    process_entry.cbData);
                if (properties.category_index == -1)
                {
                    event_store_category(event_id, &category_index);
                }
            }
            unused += process_entry.cbData;
            overhead += process_entry.cbOverhead;
        }
        else if ((process_entry.wFlags & PROCESS_HEAP_ENTRY_BUSY) == PROCESS_HEAP_ENTRY_BUSY)
        {
            overhead += process_entry.cbOverhead;
            allocated_bytes += process_entry.cbData;
            if (process_entry.cbData >= sizeof(s_pointer_header))
            {
                s_pointer_header const * ptr_header = static_cast<s_pointer_header const *>(process_entry.lpData);
                if (query_possible_header(ptr_header))
                {
                }
                else
                {
                    s_pointer_header * found_header;
                    if (g_nonheap_hash_table.is_created() && g_nonheap_hash_table.find(process_entry.lpData, &found_header) != NULL)
                    {
                    }
                    else
                    {
                        leaked += process_entry.cbData;
                        static volatile long category_index = -1;
                        s_event_properties properties = { _event_warning, 0, category_index };
                        if (event_query(&properties))
                        {
                            long event_id = event_process(
                                &properties,
                                "HEAP untracked?: %p   0x%08x   %12d",
                                process_entry.lpData,
                                process_entry.cbData,
                                process_entry.cbData);
                            if (properties.category_index == -1)
                            {
                                event_store_category(event_id, &category_index);
                            }
                        }
                    }
                }
            }
        }
    }

    {
        static volatile long category_index = -1;
        s_event_properties properties = { _event_warning, 0, category_index };
        if (event_query(&properties))
        {
            long event_id = event_process(&properties, "HEAP OVERHEAD: %d", overhead);
            if (properties.category_index == -1)
            {
                event_store_category(event_id, &category_index);
            }
        }
    }

    {
        static volatile long category_index = -1;
        s_event_properties properties = { _event_warning, 0, category_index };
        if (event_query(&properties))
        {
            long event_id = event_process(&properties, "HEAP TOTAL: %d", total_bytes);
            if (properties.category_index == -1)
            {
                event_store_category(event_id, &category_index);
            }
        }
    }

    {
        static volatile long category_index = -1;
        s_event_properties properties = { _event_warning, 0, category_index };
        if (event_query(&properties))
        {
            long event_id = event_process(&properties, "HEAP UNUSED: %d", unused);
            if (properties.category_index == -1)
            {
                event_store_category(event_id, &category_index);
            }
        }
    }

    {
        static volatile long category_index = -1;
        s_event_properties properties = { _event_warning, 0, category_index };
        if (event_query(&properties))
        {
            long event_id = event_process(&properties, "HEAP USED: %d", allocated_bytes);
            if (properties.category_index == -1)
            {
                event_store_category(event_id, &category_index);
            }
        }
    }

    {
        static volatile long category_index = -1;
        s_event_properties properties = { _event_warning, 0, category_index };
        if (event_query(&properties))
        {
            long event_id = event_process(&properties, "HEAP LEAKED?: %d", leaked);
            if (properties.category_index == -1)
            {
                event_store_category(event_id, &category_index);
            }
        }
    }
}

void platform_report_dump_memory(void)
{
}
