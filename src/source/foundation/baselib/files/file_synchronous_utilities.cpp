#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\foundation\\baselib\\files\\file_synchronous_utilities.cpp"

/* ---------- headers */

#include "foundation\baselib\files\file_synchronous_utilities.h"

/* ---------- constants */

/* ---------- definitions */

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

bool file_is_readable(c_file_path const * path)
{
    s_file_accessor file;
    c_flags_zero_init<e_file_open_flags, unsigned long, 8> flags;
    bool succeeded = false;
    flags.set(_file_open_read_bit, true);
    if (file_open(path, flags, _file_error_silent, &file))
    {
        file_close(&file);
        succeeded = true;
    }
    return succeeded;
}

bool file_create_parent_directories(c_file_path const * path)
{
    s_static_string<256> raw_path;
    c_file_path directory;
    bool return_code = true;
    path->get_name(17, &raw_path);
    char * separator = raw_path.get_buffer();
    while (return_code)
    {
        bool skip_directory = false;
        char const * cursor = separator;
        while (*cursor == '\\')
        {
            cursor++;
        }
        if (cursor == separator + 2 && cursor[-2] == '\\' && cursor[-1] == '\\')
        {
            skip_directory = true;
        }
        while (*cursor != '\0' && *cursor != '\\')
        {
            cursor++;
        }
        while (*cursor == '\\')
        {
            cursor++;
        }
        if (cursor == separator)
        {
            break;
        }
        separator = const_cast<char *>(cursor);
        if (!skip_directory)
        {
            s_static_string<256> directory_path;
            long sub_length = separator - raw_path.get_buffer();
            directory_path.set_bounded(raw_path, sub_length);
            if (directory_path[sub_length - 1] != '\\')
            {
                directory_path.append(k_file_directory_string);
            }
            directory.set_directory_path(path->get_location(), directory_path);
            if (!directory_exists(&directory))
            {
                return_code = directory_create(&directory);
            }
        }
    }
    return return_code;
}

bool file_read_into_memory(
    c_file_path const * path,
    c_allocation_interface * allocator,
    unsigned int extra_padding_size,
    void ** out_buffer,
    unsigned int * out_total_size,
    unsigned int * out_buffer_size)
{
    s_file_accessor file;
    c_flags_zero_init<e_file_open_flags, unsigned long, 8> flags;
    unsigned int total_size = 0;
    unsigned int buffer_size = 0;
    void * buffer = NULL;
    bool succeeded = false;

    assert_tag_debug_untracked_jul_11_2011(136, path);
    assert_tag_debug_untracked_jul_11_2011(137, allocator);
    assert_tag_debug_untracked_jul_11_2011(138, extra_padding_size>=0);
    assert_tag_debug_untracked_jul_11_2011(139, out_buffer);

    flags.set(_file_open_read_bit, true);
    if (file_open(path, flags, _file_error_normal, &file) == _file_open_succeeded)
    {
        unsigned int file_size = file_get_eof(&file);
        buffer_size = file_size + extra_padding_size;
        if (buffer_size == 0)
        {
            succeeded = true;
        }
        else
        {
            buffer = allocator->allocate(buffer_size, __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 154, "file_read_into_memory", NULL, NULL);
            if (buffer != NULL)
            {
                if (file_read(&file, file_size, _file_error_normal, buffer))
                {
                    if (extra_padding_size > 0)
                    {
                        csmemset(offset_pointer(buffer, file_size), 0, extra_padding_size);
                    }
                    total_size = buffer_size;
                    succeeded = true;
                }
                else
                {
                    allocator->deallocate(buffer, __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 170);
                    buffer = NULL;
                    total_size = 0;
                    buffer_size = 0;
                }
            }
        }
        file_close(&file);
    }

    *out_buffer = buffer;
    if (out_total_size)
    {
        *out_total_size = total_size;
    }
    if (out_buffer_size)
    {
        *out_buffer_size = buffer_size;
    }
    return succeeded;
}

bool file_read_into_buffer(
    c_file_path const * path,
    void * buffer,
    unsigned int buffer_size,
    unsigned int * out_bytes_read,
    unsigned int * out_file_size)
{
    s_file_accessor file;
    c_flags_zero_init<e_file_open_flags, unsigned long, 8> flags;
    unsigned int bytes_read = 0;
    unsigned int size = 0;
    bool succeeded = false;

    assert_tag_debug_untracked_jul_11_2011(205, path);
    assert_tag_debug_untracked_jul_11_2011(206, buffer);
    assert_tag_debug_untracked_jul_11_2011(207, buffer_size>0);

    flags.set(_file_open_read_bit, true);
    if (file_open(path, flags, _file_error_normal, &file) == _file_open_succeeded)
    {
        size = file_get_eof(&file);
        if (buffer_size >= size)
        {
            if (file_read(&file, size, _file_error_normal, buffer))
            {
                bytes_read = size;
                succeeded = true;
            }
            else
            {
                size = 0;
            }
        }
        file_close(&file);
    }

    if (out_bytes_read)
    {
        *out_bytes_read = bytes_read;
    }
    if (out_file_size)
    {
        *out_file_size = size;
    }
    return succeeded;
}

bool file_trim(c_file_path const * path, unsigned int trim_size)
{
    unsigned char buffer[1024];
    unsigned int const buffer_size = sizeof(buffer);
    return file_trim_fast(path, trim_size, buffer, buffer_size);
}

bool file_trim_fast(
    c_file_path const * path,
    unsigned int trim_size,
    void * working_buffer,
    unsigned int working_buffer_size)
{
    s_file_accessor file;
    c_flags_zero_init<e_file_open_flags, unsigned long, 8> flags;
    bool succeeded = false;

    assert_tag_debug_untracked_jul_11_2011(269, working_buffer);
    assert_tag_debug_untracked_jul_11_2011(270, working_buffer_size>0);

    flags.set(_file_open_read_bit, true);
    flags.set(_file_open_write_bit, true);
    if (file_open(path, flags, _file_error_normal, &file) == _file_open_succeeded)
    {
        unsigned int file_size = file_get_eof(&file);
        succeeded = true;
        if (file_size > trim_size)
        {
            unsigned int remaining_size = trim_size;
            unsigned int read_offset = file_size - trim_size;
            unsigned int write_offset = 0;
            while (succeeded && remaining_size > 0)
            {
                unsigned int chunk_size = int_min(remaining_size, working_buffer_size);
                succeeded = succeeded && file_read_from_position(&file, read_offset, chunk_size, _file_error_normal, working_buffer);
                succeeded = succeeded && file_write_to_position(&file, write_offset, chunk_size, _file_error_normal, working_buffer);
                if (succeeded)
                {
                    read_offset += chunk_size;
                    write_offset += chunk_size;
                    remaining_size -= chunk_size;
                }
            }
            if (succeeded)
            {
                file_set_eof(&file, trim_size);
            }
        }
        file_close(&file);
    }
    return succeeded;
}

bool directory_create_and_delete_contents(c_file_path const * path)
{
    bool succeeded = false;
    if (directory_exists(path))
    {
        s_find_files_data find_files_data;
        s_flags<e_find_files_flags, unsigned long, 3> directory_flags;
        c_file_path entry_path;
        directory_flags.clear();
        find_files_start(directory_flags, path, NULL, &find_files_data);
        while (find_files_next(&find_files_data, &entry_path, NULL))
        {
            file_delete(&entry_path);
        }
        find_files_end(&find_files_data);
        succeeded = true;
    }
    else
    {
        succeeded = directory_create_recursive(path);
    }
    return succeeded;
}

bool directory_create_recursive(c_file_path const * path)
{
    return file_create_parent_directories(path);
}

bool directory_copy_recursive(
    c_file_path const * source_path,
    c_file_path const * destination_path,
    e_file_overwrite_mode overwrite_mode)
{
    bool result = true;
    assert_tag_debug_untracked_jul_11_2011(362, source_path->is_directory());
    assert_tag_debug_untracked_jul_11_2011(363, destination_path->is_directory());

    file_create_parent_directories(destination_path);
    s_flags<e_find_files_flags, unsigned long, 3> directory_flags;
    s_find_files_data finder;
    c_file_path dst;
    c_file_path in_path;
    directory_flags.clear();
    directory_flags.set(_find_files_directories_bit, true);
    find_files_start(directory_flags, source_path, NULL, &finder);
    while (find_files_next(&finder, &in_path, NULL))
    {
        s_static_string<256> name;
        dst.copy(destination_path);
        if (in_path.is_directory())
        {
            in_path.get_parent_directory(&name);
            dst.add_directory(name);
            if (!directory_copy_recursive(&in_path, &dst, overwrite_mode))
            {
                result = false;
                break;
            }
        }
        else
        {
            in_path.get_filename(&name);
            dst.set_filename(name);
            if (!file_copy(&in_path, &dst, overwrite_mode))
            {
                result = false;
                break;
            }
            else
            {
                file_set_read_only(&dst, false);
            }
        }
    }
    find_files_end(&finder);
    if (result && !directory_exists(destination_path))
    {
        result = directory_create(destination_path);
    }
    return result;
}

long find_files(
    s_flags<e_find_files_flags, unsigned long, 3> flags,
    c_file_path const * path,
    char const * extension,
    long maximum_result_count,
    c_file_path * out_results)
{
    long result_count = 0;
    assert_tag_debug_untracked_jul_11_2011(436, maximum_result_count>0);
    assert_tag_debug_untracked_jul_11_2011(437, out_results);

    s_find_files_data find;
    find_files_start(flags, path, extension, &find);
    while (result_count < maximum_result_count && find_files_next(&find, &out_results[result_count], NULL))
    {
        result_count++;
    }
    find_files_end(&find);
    assert_tag_debug_untracked_jul_11_2011(446, result_count<=maximum_result_count);
    return result_count;
}

/* ---------- private code */
