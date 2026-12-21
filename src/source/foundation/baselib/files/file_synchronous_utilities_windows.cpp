/* ---------- headers */

#include "foundation\baselib\files\file_synchronous_utilities_windows.h"

#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\foundation\\baselib\\files\\file_synchronous_utilities_windows.cpp"

/* ---------- constants */

/* ---------- definitions */

struct s_find_files_data_internal
{
    s_flags<e_find_files_flags, unsigned long, 3> flags;
    long depth;
    c_file_path current_directory;
    s_static_string<256> search_spec;
    s_static_array<void *, 16> handles;
    WIN32_FIND_DATAA find_data;
};

/* ---------- prototypes */

/* ---------- globals */

char const * const k_find_files_default_search_spec = "*.*";

/* ---------- public code */

bool file_exists(c_file_path const * path)
{
    bool result = false;
    s_static_string<256> full_path;
    path->get_full_path(&full_path);
    if (GetFileAttributesA(full_path) != ((unsigned long)-1))
    {
        result = true;
    }
    else
    {
        unsigned long error = GetLastError();
        if (error == ERROR_ACCESS_DENIED)
        {
            result = true;
        }
        if (!result && error != ERROR_FILE_NOT_FOUND && error != ERROR_PATH_NOT_FOUND)
        {
            file_utility_error("file_exists", _file_error_normal, path, NULL);
        }
    }
    return result;
}

bool file_is_read_only(c_file_path const * path)
{
    bool result = false;
    s_static_string<256> full_path;
    path->get_full_path(&full_path);
    unsigned long attributes = GetFileAttributesA(full_path);
    if (attributes != ((unsigned long)-1))
    {
        result = (attributes & FILE_ATTRIBUTE_READONLY) != 0;
    }
    else
    {
        file_utility_error("file_is_read_only", _file_error_normal, path, NULL);
    }
    return result;
}

bool file_set_read_only(c_file_path const * path, bool read_only)
{
    bool result = false;
    if (path->is_directory())
    {
        result = true;
    }
    else
    {
        unsigned long attributes = 0;
        s_static_string<256> full_path;
        path->get_full_path(&full_path);
        attributes = GetFileAttributesA(full_path);
        if (attributes != ((unsigned long)-1))
        {
            unsigned long desired_attributes = attributes;
            (read_only ? (desired_attributes |= FILE_ATTRIBUTE_READONLY) : (desired_attributes &= ~FILE_ATTRIBUTE_READONLY));
            if (desired_attributes == attributes)
            {
                result = true;
            }
            else if (SetFileAttributesA(full_path, attributes))
            {
                result = true;
            }
        }
    }
    if (!result)
    {
        file_utility_error("file_set_read_only", _file_error_normal, path, NULL);
    }
    return result;
}

bool file_get_size(c_file_path const * path, unsigned int * out_size)
{
    bool result = false;
    assert_tag_debug_untracked_jul_11_2011(170, out_size);

    s_static_string<256> full_path;
    path->get_full_path(&full_path);

    WIN32_FILE_ATTRIBUTE_DATA attribute_data;
    if (GetFileAttributesExA(full_path, GetFileExInfoStandard, &attribute_data))
    {
        if ((attribute_data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0)
        {
            *out_size = 0;
            result = true;
        }
        else
        {
            if (sizeof(*out_size) == 4)
            {
                *out_size = attribute_data.nFileSizeLow;
            }
            else if (sizeof(*out_size) == 8)
            {
                *out_size = (unsigned int)(((unsigned __int64)attribute_data.nFileSizeHigh << 32) | attribute_data.nFileSizeLow);
            }
            else
            {
                halt_tag_debug_untracked_jul_11_2011(192, "unreachable");
            }
            result = true;
        }
    }
    else
    {
        file_utility_error("file_get_size", _file_error_normal, path, NULL);
    }
    return result;
}

bool file_create(c_file_path const * path, e_file_overwrite_mode overwrite_mode)
{
    bool result = false;
    s_static_string<256> full_path;
    path->get_full_path(&full_path);
    if (path->is_directory())
    {
        if (CreateDirectoryA(full_path, NULL))
        {
            result = true;
        }
    }
    else
    {
        unsigned long disposition = (overwrite_mode == _file_overwrite_always) ? CREATE_ALWAYS : CREATE_NEW;
        void * file_handle = CreateFileA(
            full_path,
            GENERIC_WRITE,
            0,
            NULL,
            disposition,
            FILE_ATTRIBUTE_NORMAL,
            NULL);
        if (file_handle != NULL && file_handle != INVALID_HANDLE_VALUE)
        {
            CloseHandle(file_handle);
            result = true;
        }
    }
    if (result)
    {
    }
    else
    {
        file_utility_error("file_create", _file_error_normal, path, NULL);
    }
    return result;
}

bool file_delete(c_file_path const * path)
{
    bool result = false;
    s_static_string<256> full_path;
    path->get_full_path(&full_path);
    if (path->is_directory())
    {
        if (RemoveDirectoryA(full_path))
        {
            result = true;
        }
    }
    else
    {
        if (SetFileAttributesA(full_path, FILE_ATTRIBUTE_NORMAL))
        {
            if (DeleteFileA(full_path))
            {
                result = true;
            }
        }
    }
    if (result)
    {
    }
    else
    {
        file_utility_error("file_delete", _file_error_normal, path, NULL);
    }
    return result;
}

bool file_rename(c_file_path const * path, char const * new_name)
{
    bool updated = false;
    s_static_string<256> old_dir_name;
    path->get_full_path(&old_dir_name);
    c_file_path new_file_path;
    new_file_path.copy(path);
    if (new_file_path.is_directory())
    {
        new_file_path.remove_directory();
        new_file_path.add_directory(new_name);
    }
    else
    {
        new_file_path.remove_filename();
        new_file_path.set_filename(new_name);
    }
    s_static_string<256> final_path;
    new_file_path.get_full_path(&final_path);
    if (MoveFileA(old_dir_name, final_path))
    {
        updated = true;
    }
    else
    {
        file_utility_error("file_rename", _file_error_normal, path, &new_file_path);
    }
    return updated;
}

bool file_copy(c_file_path const * source_path, c_file_path const * destination_path, e_file_overwrite_mode overwrite_mode)
{
    bool was_copied = false;
    assert_tag_debug_untracked_jul_11_2011(362, !source_path->is_directory());
    assert_tag_debug_untracked_jul_11_2011(363, !destination_path->is_directory());
    file_create_parent_directories(destination_path);
    s_static_string<256> source_full_path;
    source_path->get_full_path(&source_full_path);
    s_static_string<256> dest_buffer;
    destination_path->get_full_path(&dest_buffer);
    if (CopyFileA(source_full_path, dest_buffer, overwrite_mode == _file_overwrite_never))
    {
        was_copied = true;
    }
    else
    {
        file_utility_error("file_copy", _file_error_normal, source_path, destination_path);
    }
    return was_copied;
}

bool file_move(c_file_path const * source_path, c_file_path const * destination_path, e_file_overwrite_mode overwrite_mode)
{
    unsigned long flag_bits = (overwrite_mode == _file_overwrite_always) ? MOVEFILE_REPLACE_EXISTING : 0;
    bool was_moved = false;
    assert_tag_debug_untracked_jul_11_2011(405, source_path->is_directory()==destination_path->is_directory());
    file_create_parent_directories(destination_path);
    s_static_string<256> source_full_path;
    source_path->get_full_path(&source_full_path);
    s_static_string<256> dest_buffer;
    destination_path->get_full_path(&dest_buffer);
    if (MoveFileExA(source_full_path, dest_buffer, flag_bits))
    {
        was_moved = true;
    }
    else
    {
        file_utility_error("file_move", _file_error_normal, source_path, destination_path);
    }
    return was_moved;
}

bool file_build_temporary_path(char const * prefix, c_file_path * out_path)
{
    bool result = false;
    return result;
}

bool directory_exists(c_file_path const * path)
{
    return file_exists(path);
}

bool directory_create(c_file_path const * path)
{
    return file_create(path, _file_overwrite_never);
}

bool directory_delete_recursive(c_file_path const * path)
{
    return file_delete(path);
}

bool directory_rename(c_file_path const * path, char const * new_name)
{
    return file_rename(path, new_name);
}

bool directory_move(c_file_path const * source_path, c_file_path const * destination_path, e_file_overwrite_mode overwrite_mode)
{
    return file_move(source_path, destination_path, overwrite_mode);
}

void find_files_start(
    s_flags<e_find_files_flags, unsigned long, 3> flags,
    c_file_path const * directory,
    char const * search_spec,
    s_find_files_data * state)
{
    s_find_files_data_internal * search_state = (s_find_files_data_internal *)state;
    vassert_tag_debug_untracked_jul_11_2011(538, search_state, "state");
    assert_tag_debug_untracked_jul_11_2011(539, flags.valid());
    assert_tag_debug_untracked_jul_11_2011(540, directory->is_directory());
    csmemset(search_state, 0, sizeof(s_find_files_data_internal));
    search_state->flags = flags;
    search_state->current_directory.copy(directory);
    search_state->depth = 0;
    void * const null_handle = INVALID_HANDLE_VALUE;
    search_state->handles.set_all(null_handle);
    if (search_spec == NULL)
    {
        search_state->search_spec.set(k_find_files_default_search_spec);
    }
    else
    {
        search_state->search_spec.set(search_spec);
    }
}

void find_files_end(s_find_files_data * state)
{
    s_find_files_data_internal * internal_state = (s_find_files_data_internal *)state;
    for (long depth = internal_state->depth; depth >= 0; depth--)
    {
        if (internal_state->handles[depth] != NULL && internal_state->handles[depth] != INVALID_HANDLE_VALUE)
        {
            CloseHandle(internal_state->handles[depth]);
            internal_state->handles[depth] = INVALID_HANDLE_VALUE;
        }
    }
    internal_state->depth = 0;
}

bool find_files_next(
    s_find_files_data * state,
    c_file_path * out_path,
    s_file_time * out_modification_time)
{
    s_find_files_data_internal * state_internal = (s_find_files_data_internal *)state;
    long depth_index = state_internal->depth;
    WIN32_FIND_DATAA * entry_data = &state_internal->find_data;
    bool found = false;

    assert_tag_debug_untracked_jul_11_2011(583, out_path);

    while (depth_index >= 0 && !found)
    {
        if (state_internal->handles[depth_index] == NULL || state_internal->handles[depth_index] == INVALID_HANDLE_VALUE)
        {
            c_file_path search_path;
            search_path.copy(&state_internal->current_directory);
            search_path.set_filename(state_internal->search_spec);
            s_static_string<256> full_path;
            search_path.get_full_path(&full_path);
            state_internal->handles[depth_index] = FindFirstFileA(full_path, entry_data);
        }
        else
        {
            if (!FindNextFileA(state_internal->handles[depth_index], entry_data))
            {
                CloseHandle(state_internal->handles[depth_index]);
                state_internal->handles[depth_index] = INVALID_HANDLE_VALUE;
            }
        }

        if (state_internal->handles[depth_index] != NULL && state_internal->handles[depth_index] != INVALID_HANDLE_VALUE)
        {
            if ((entry_data->dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0)
            {
                if (strcmp_debug(entry_data->cFileName, k_file_current_directory_string) != 0 &&
                    strcmp_debug(entry_data->cFileName, k_file_parent_directory_string) != 0)
                {
                    bool directory_pushed = false;
                    if (state_internal->flags.test(_find_files_recursive_bit))
                    {
                        if (depth_index < 15)
                        {
                            state_internal->current_directory.add_directory(entry_data->cFileName);
                            directory_pushed = true;
                            depth_index++;
                        }
                        else
                        {
                            s_static_string<256> directory_path;
                            static volatile long category_index = -1;
                            s_event_properties event_properties = { _event_error, 0, category_index };
                            if (event_query(&event_properties))
                            {
                                long category = event_process(
                                    &event_properties,
                                    "files: exceeded k_find_files_maximum_search_depth (%d) searching '%s'",
                                    16,
                                    state_internal->current_directory.get_full_path(&directory_path));
                                if (event_properties.category_index == -1)
                                {
                                    event_store_category(category, &category_index);
                                }
                            }
                        }
                    }

                    if (state_internal->flags.test(_find_files_files_bit) ||
                        state_internal->flags.test(_find_files_directories_bit))
                    {
                        out_path->copy(&state_internal->current_directory);
                        if (!directory_pushed)
                        {
                            out_path->add_directory(entry_data->cFileName);
                        }
                        if (out_modification_time != NULL)
                        {
                            if (sizeof(*out_modification_time) != sizeof(entry_data->ftLastWriteTime))
                            {
                                if (assert_is_debugger_present()) { __debugbreak(); } else { assert_halt(); }
                            }
                            csmemcpy(out_modification_time, &entry_data->ftLastWriteTime, sizeof(s_file_time));
                        }
                        found = true;
                    }
                }
            }
            else
            {
                if (state_internal->flags.test(_find_files_directories_bit) ||
                    !state_internal->flags.test(_find_files_files_bit))
                {
                    out_path->copy(&state_internal->current_directory);
                    out_path->set_filename(entry_data->cFileName);
                    if (out_modification_time != NULL)
                    {
                        if (sizeof(*out_modification_time) != sizeof(entry_data->ftLastWriteTime))
                        {
                            if (assert_is_debugger_present()) { __debugbreak(); } else { assert_halt(); }
                        }
                        csmemcpy(out_modification_time, &entry_data->ftLastWriteTime, sizeof(s_file_time));
                    }
                    found = true;
                }
            }
        }
        else
        {
            if (depth_index > 0)
            {
                state_internal->current_directory.remove_directory();
            }
            depth_index--;
        }
    }

    state_internal->depth = depth_index;
    return found;
}
