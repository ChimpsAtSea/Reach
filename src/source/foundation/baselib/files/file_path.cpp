/* ---------- headers */

#include "omaha\cseries\cseries.h"
#include "core\corelib\cseries\cseries_asserts.h"
#include "core\corelib\cseries\cseries_macros.h"
#include "core\corelib\cseries\cseries_memory.h"
#include "core\corelib\cseries\cseries_string.h"
#include "foundation\baselib\datatypes\flags.h"
#include "foundation\baselib\datatypes\static_string.h"
#include "foundation\baselib\files\file_location_manager.h"
#include "foundation\baselib\files\file_path.h"

#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\foundation\\baselib\\files\\file_path.cpp"

/* ---------- globals */

extern char const * k_file_extension_string = ".";
extern char const * k_file_directory_string = "\\";
extern char const * k_file_current_directory_string = ".";
extern char const * k_file_parent_directory_string = "..";

/* ---------- public code */

void c_file_path::clear(void)
{
    initialize(k_file_location_invalid);
}

void c_file_path::set_root(e_file_location location)
{
    assert_tag_debug_untracked_jul_11_2011(30, VALID_INDEX(location, k_file_location_count));
    initialize(location);
}

void c_file_path::set_file_path(e_file_location location, char const * path)
{
    assert_tag_debug_untracked_jul_11_2011(38, VALID_INDEX(location, k_file_location_count));
    assert_tag_debug_untracked_jul_11_2011(39, path);
    initialize(location);
    set_filename(path);
}

void c_file_path::set_directory_path(e_file_location location, char const * path)
{
    assert_tag_debug_untracked_jul_11_2011(48, VALID_INDEX(location, k_file_location_count));
    assert_tag_debug_untracked_jul_11_2011(49, path);
    initialize(location);
    add_directory(path);
}

void c_file_path::copy(c_file_path const * source)
{
    assert_tag_debug_untracked_jul_11_2011(57, source);
    csmemcpy(this, source, sizeof(c_file_path));
}

bool c_file_path::is_directory(void) const
{
    return !m_flags.test(_file_path_has_filename_bit);
}

bool c_file_path::is_equal(c_file_path const * path) const
{
    assert_tag_debug_untracked_jul_11_2011(70, path);
    bool equal = path->get_location() == m_location && strncmp_debug(path->get_filename_direct(), m_name, k_maximum_filename_length) == 0;
    return equal;
}

e_file_location c_file_path::get_location(void) const
{
    return m_location;
}

char const * c_file_path::get_filename_direct(void) const
{
    return m_name.get_string();
}

void c_file_path::add_directory(char const * directory)
{
    assert_tag_debug_untracked_jul_11_2011(92, directory);
    assert_tag_debug_untracked_jul_11_2011(95, !m_flags.test(_file_path_has_filename_bit));
    path_add_name(m_name.get_buffer(), s_static_string<k_maximum_filename_length>::max_length(), directory);
}

void c_file_path::remove_directory(void)
{
    assert_tag_debug_untracked_jul_11_2011(103, !m_flags.test(_file_path_has_filename_bit));
    path_remove_name(m_name.get_buffer());
}

void c_file_path::set_filename(char const * name)
{
    assert_tag_debug_untracked_jul_11_2011(110, name);
    remove_filename();
    path_add_name(m_name.get_buffer(), s_static_string<k_maximum_filename_length>::max_length(), name);
    m_flags.set(_file_path_has_filename_bit, true);
}

void c_file_path::remove_filename(void)
{
    if (m_flags.test(_file_path_has_filename_bit))
    {
        path_remove_name(m_name.get_buffer());
        m_flags.set(_file_path_has_filename_bit, false);
    }
}

char * c_file_path::get_full_path(char * out_name, long name_length) const
{
    assert_tag_debug_untracked_jul_11_2011(135, out_name);
    assert_tag_debug_untracked_jul_11_2011(136, m_location==k_file_location_invalid || VALID_INDEX(m_location, k_file_location_count));
    char const * root_path = file_location_get_root_absolute_path(m_location);
    csstrnzcpy(out_name, root_path, name_length);
    csstrnzcat(out_name, m_name, name_length);
    return out_name;
}

char * c_file_path::get(unsigned long path_flags, char * out_name, long name_length) const
{
    assert_tag_debug_untracked_jul_11_2011(156, path_flags!=0);
    assert_tag_debug_untracked_jul_11_2011(158, !((TEST_BIT(path_flags, _file_path_get_extension_bit) && !TEST_BIT(path_flags, _file_path_get_filename_bit)) && (TEST_BIT(path_flags, _file_path_get_directory_bit) || TEST_BIT(path_flags, _file_path_get_parent_directory_bit))));
    assert_tag_debug_untracked_jul_11_2011(159, !(TEST_BIT(path_flags, _file_path_get_directory_bit) && TEST_BIT(path_flags, _file_path_get_parent_directory_bit)));
    assert_tag_debug_untracked_jul_11_2011(161, !(TEST_BIT(path_flags, _file_path_get_location_relative_bit) && !TEST_BIT(path_flags, _file_path_get_directory_bit) && !TEST_BIT(path_flags, _file_path_get_parent_directory_bit)));
    assert_tag_debug_untracked_jul_11_2011(163, out_name);
    assert_tag_debug_untracked_jul_11_2011(164, name_length>=k_maximum_filename_length);
    assert_tag_debug_untracked_jul_11_2011(166, m_flags.valid());

    s_static_string<k_maximum_filename_length> full_path;
    char * filename;
    char * directory;
    char * parent_directory;
    char * extension;

    if (TEST_BIT(path_flags, _file_path_get_location_relative_bit))
    {
        full_path.set(m_name.get_string());
    }
    else
    {
        get_full_path(&full_path);
    }

    path_split(full_path.get_buffer(), &directory, &parent_directory, &filename, &extension, m_flags.test(_file_path_has_filename_bit));
    csstrnzcpy(out_name, "", name_length);

    if (TEST_BIT(path_flags, _file_path_get_directory_bit))
    {
        path_add_name(out_name, name_length, directory);
    }
    if (TEST_BIT(path_flags, _file_path_get_parent_directory_bit))
    {
        path_add_name(out_name, name_length, parent_directory);
    }
    if (TEST_BIT(path_flags, _file_path_get_filename_bit))
    {
        path_add_name(out_name, name_length, filename);
    }
    if (TEST_BIT(path_flags, _file_path_get_extension_bit))
    {
        path_add_extension(out_name, name_length, extension);
    }

    return out_name;
}

/* ---------- private code */

void c_file_path::initialize(e_file_location location)
{
    assert_tag_debug_untracked_jul_11_2011(208, location==k_file_location_invalid || VALID_INDEX(location, k_file_location_count));
    m_name.clear();
    m_location = location;
    m_flags.clear();
}

void c_file_path::path_add_name(char * path, long maximum_length, char const * name)
{
    assert_tag_debug_untracked_jul_11_2011(229, path);
    assert_tag_debug_untracked_jul_11_2011(230, name);
    if (*name != '\0')
    {
        s_static_string<k_maximum_filename_length> stripped_name;
        stripped_name.set(name);
        stripped_name.strip_leading('\\');
        stripped_name.strip_trailing('\\');
        stripped_name.replace('/', '\\');
        if (!stripped_name.is_empty())
        {
            unsigned long length = csstrnlen(path, maximum_length);
            if (length > 0 && path[length - 1] != '\\')
            {
                path[length] = '\\';
                length++;
                path[length] = '\0';
            }
            csstrnzcpy(path + length, stripped_name.get_string(), maximum_length - length);
        }
    }
}

void c_file_path::path_add_extension(char * path, long maximum_length, char const * extension)
{
    assert_tag_debug_untracked_jul_11_2011(275, path);
    assert_tag_debug_untracked_jul_11_2011(276, extension);
    if (*extension != '\0')
    {
        unsigned long length = csstrnlen(path, maximum_length);
        if (length > 0)
        {
            path[length] = '.';
            length++;
            path[length] = '\0';
        }
        csstrnzcpy(path + length, extension, maximum_length - length);
    }
}

void c_file_path::path_remove_name(char * path)
{
    assert_tag_debug_untracked_jul_11_2011(300, path);
    if (*path != '\0')
    {
        long index = strlen_debug(path) - 2;
        index = int_max(index, 0);
        while (index > 0 && path[index] != '\\')
        {
            index--;
        }
        path[index] = '\0';
    }
}

void c_file_path::path_split(char * path, char ** out_directory, char ** out_parent_directory, char ** out_filename, char ** out_extension, bool has_filename)
{
    assert_tag_debug_untracked_jul_11_2011(335, path);
    assert_tag_debug_untracked_jul_11_2011(336, out_directory);
    assert_tag_debug_untracked_jul_11_2011(337, out_parent_directory);
    assert_tag_debug_untracked_jul_11_2011(338, out_filename);
    assert_tag_debug_untracked_jul_11_2011(339, out_extension);

    unsigned long index = strlen_debug(path);
    *out_directory = path + index;
    *out_parent_directory = path + index;
    *out_filename = path + index;
    *out_extension = path + index;

    for (; index > 0; index--)
    {
        char ch = path[index];
        if (ch == '.')
        {
            if (has_filename && **out_filename == '\0' && **out_extension == '\0')
            {
                path[index] = '\0';
                *out_extension = path + index + 1;
            }
        }
        else if (ch == '\\')
        {
            if (has_filename && **out_filename == '\0')
            {
                path[index] = '\0';
                *out_filename = path + index + 1;
            }
            else if (**out_parent_directory == '\0')
            {
                *out_parent_directory = path + index + 1;
            }
        }
    }

    if (has_filename && **out_filename == '\0')
    {
        *out_filename = path;
    }
    if (*out_filename != path)
    {
        *out_directory = path;
    }
}

template<long k_maximum_count>
void s_static_string<k_maximum_count>::replace(char find, char replace_char)
{
    for (long index = 0; index < k_maximum_count; index++)
    {
        if (m_string[index] == find)
        {
            m_string[index] = replace_char;
        }
    }
}

template<long k_maximum_count>
void s_static_string<k_maximum_count>::strip_leading(char c)
{
    long len = length();
    long index = 0;
    while (index < len && m_string[index] == c)
    {
        index++;
    }
    if (index > 0)
    {
        csmemmove(m_string, m_string + index, len - index);
        m_string[len - index] = '\0';
    }
}

template<long k_maximum_count>
void s_static_string<k_maximum_count>::strip_trailing(char c)
{
    long len = length();
    while (len > 0 && m_string[len - 1] == c)
    {
        m_string[len - 1] = '\0';
        len--;
    }
}
