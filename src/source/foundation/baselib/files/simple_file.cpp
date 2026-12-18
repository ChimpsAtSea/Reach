#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\foundation\\baselib\\files\\simple_file.cpp"

/* ---------- headers */

#include "foundation\baselib\files\simple_file.h"
#include "foundation\baselib\files\debug_paths.h"
#include "foundation\baselib\files\file_synchronous_utilities.h"
#include "core\corelib\cseries\cseries_asserts.h"

/* ---------- constants */

/* ---------- definitions */

/* ---------- prototypes */

static FILE * platform_fopen(char const * filename, char const * mode);
static unsigned int platform_fseek(FILE * file_handle, unsigned int offset, long origin);
static __int64 platform_ftell(FILE * file_handle);

/* ---------- globals */

/* ---------- public code */

c_simple_file::c_simple_file(void)
{
    m_flags = 0;
    m_file_handle = NULL;
    m_file_path.clear();
}

c_simple_file::c_simple_file(char const * filename)
{
    m_flags = 0;
    m_file_handle = NULL;
    set_debug_filename(filename);
}

c_simple_file::c_simple_file(c_file_path const * path)
{
    m_flags = 0;
    m_file_handle = NULL;
    set_path(path);
}

c_simple_file::~c_simple_file(void)
{
    close();
}

e_file_error_mode c_simple_file::get_error_mode(void) const
{
    return is_silent() ? _file_error_silent : _file_error_normal;
}

bool c_simple_file::is_silent(void) const
{
    return TEST_BIT(m_flags, _simple_file_silent_bit) != 0;
}

void c_simple_file::set_debug_filename(char const * filename)
{
    assert_tag_debug_untracked_jul_11_2011(72, filename);
    assert_tag_debug_untracked_jul_11_2011(73, m_file_handle==NULL);

    c_debug_path debug_path;
    debug_path.get_path(filename, &m_file_path);
}

void c_simple_file::set_path(c_file_path const * path)
{
    assert_tag_debug_untracked_jul_11_2011(87, path);
    assert_tag_debug_untracked_jul_11_2011(88, m_file_handle==NULL);

    m_file_path.copy(path);
}

bool c_simple_file::open(long flags)
{
    bool success = false;

    assert_tag_debug_untracked_jul_11_2011(100, m_file_handle==NULL);
    assert_tag_debug_untracked_jul_11_2011(101, TEST_BIT(flags, _simple_file_open_read_bit) || TEST_BIT(flags, _simple_file_open_write_bit));
    assert_tag_debug_untracked_jul_11_2011(102, !(TEST_BIT(flags, _simple_file_open_read_bit) && TEST_BIT(flags, _simple_file_open_write_bit)));
    assert_tag_debug_untracked_jul_11_2011(104, TEST_BIT(flags, _simple_file_open_write_bit) || !(TEST_BIT(flags, _simple_file_open_write_append_bit) || TEST_BIT(flags, _simple_file_open_write_allow_read_bit)));

    s_static_string<16> mode;
    mode.clear();

    if (TEST_BIT(flags, _simple_file_open_read_bit))
    {
        mode.append("r");
    }
    else
    {
        assert_tag_debug_untracked_jul_11_2011(113, TEST_BIT(flags, _simple_file_open_write_bit));
        mode.append(TEST_BIT(flags, _simple_file_open_write_append_bit) ? "a" : "w");
        if (TEST_BIT(flags, _simple_file_open_write_allow_read_bit) || (TEST_BIT(flags, _simple_file_open_write_append_bit) && !TEST_BIT(flags, _simple_file_open_binary_bit)))
        {
            mode.append("+");
        }
    }

    mode.append(TEST_BIT(flags, _simple_file_open_binary_bit) ? "b" : "t");

    s_static_string<256> path;
    m_file_path.get_full_path(&path);
    FILE * handle = platform_fopen(path, mode);
    if (handle != NULL)
    {
        SET_FLAG(m_flags, _simple_file_silent_bit, TEST_BIT(flags, _simple_file_open_silent_bit));
        SET_FLAG(m_flags, _simple_file_delete_on_close_bit, TEST_BIT(flags, _simple_file_open_delete_on_close_bit));
        SET_FLAG(m_flags, _simple_file_reading_bit, TEST_BIT(flags, _simple_file_open_read_bit) || TEST_BIT(flags, _simple_file_open_write_allow_read_bit));
        SET_FLAG(m_flags, _simple_file_writing_bit, TEST_BIT(flags, _simple_file_open_write_bit));
        m_file_handle = handle;
        success = true;
    }
    else
    {
        file_utility_error("c_simple_file::open", get_error_mode(), &m_file_path, NULL);
    }

    return success;
}

void c_simple_file::close(void)
{
    if (m_file_handle != NULL)
    {
        bool delete_file = TEST_BIT(m_flags, _simple_file_delete_on_close_bit);
        fclose(m_file_handle);
        m_file_handle = NULL;
        m_flags = 0;
        if (delete_file)
        {
            file_delete(&m_file_path);
        }
    }
}

unsigned int c_simple_file::get_position(void)
{
    assert_tag_debug_untracked_jul_11_2011(173, m_file_handle!=NULL);

    __int64 position = platform_ftell(m_file_handle);
    if (position < 0)
    {
        file_utility_error("c_simple_file::get_position", get_error_mode(), &m_file_path, NULL);
        position = 0;
    }

    return static_cast<unsigned int>(position);
}

bool c_simple_file::set_position(unsigned int position)
{
    bool success = false;

    assert_tag_debug_untracked_jul_11_2011(190, m_file_handle!=NULL);

    if (platform_fseek(m_file_handle, position, SEEK_SET) == 0)
    {
        success = true;
    }
    else
    {
        file_utility_error("c_simple_file::set_position", get_error_mode(), &m_file_path, NULL);
    }

    return success;
}

bool c_simple_file::set_position_eof(void)
{
    bool success = false;

    assert_tag_debug_untracked_jul_11_2011(208, m_file_handle!=NULL);

    if (platform_fseek(m_file_handle, 0, SEEK_END) == 0)
    {
        success = true;
    }
    else
    {
        file_utility_error("c_simple_file::set_position_eof", get_error_mode(), &m_file_path, NULL);
    }

    return success;
}

bool c_simple_file::at_eof(void)
{
    assert_tag_debug_untracked_jul_11_2011(224, m_file_handle!=NULL);

    return feof(m_file_handle) != 0;
}

void c_simple_file::flush(void)
{
    assert_tag_debug_untracked_jul_11_2011(231, m_file_handle!=NULL);

    fflush(m_file_handle);
}

void c_simple_file::print(char const * string)
{
    assert_tag_debug_untracked_jul_11_2011(238, string);
    assert_tag_debug_untracked_jul_11_2011(239, m_file_handle!=NULL);
    assert_tag_debug_untracked_jul_11_2011(240, TEST_BIT(m_flags, _simple_file_writing_bit));

    if (fputs(string, m_file_handle) != 0)
    {
        file_utility_error("c_simple_file::print", get_error_mode(), &m_file_path, NULL);
    }
}

void c_simple_file::printf(char const * format, ...)
{
    va_list arglist;
    va_start(arglist, format);
    vprintf(format, arglist);
    va_end(arglist);
}

void c_simple_file::vprintf(char const * format, va_list list)
{
    s_static_string<1024> buffer;
    buffer.print_va(format, list);
    print(buffer.get_string());
}

bool c_simple_file::read(unsigned int size, void * buffer)
{
    bool success = false;

    assert_tag_debug_untracked_jul_11_2011(275, buffer);
    assert_tag_debug_untracked_jul_11_2011(276, m_file_handle!=NULL);
    assert_tag_debug_untracked_jul_11_2011(277, TEST_BIT(m_flags, _simple_file_reading_bit));

    size_t read_bytes = fread(buffer, 1, size, m_file_handle);
    if (read_bytes == size)
    {
        success = true;
    }
    else
    {
        file_utility_error("c_simple_file::read", get_error_mode(), &m_file_path, NULL);
    }

    return success;
}

bool c_simple_file::write(unsigned int size, void const * buffer)
{
    bool success = false;

    assert_tag_debug_untracked_jul_11_2011(299, buffer);
    assert_tag_debug_untracked_jul_11_2011(300, m_file_handle!=NULL);
    assert_tag_debug_untracked_jul_11_2011(301, TEST_BIT(m_flags, _simple_file_writing_bit));

    size_t bytes_written = fwrite(buffer, 1, size, m_file_handle);
    if (bytes_written == size)
    {
        success = true;
    }
    else
    {
        file_utility_error("c_simple_file::write", get_error_mode(), &m_file_path, NULL);
    }

    return success;
}

bool c_simple_file::read_from_position(unsigned int position, unsigned int size, void * buffer)
{
    return set_position(position) && read(size, buffer);
}

bool c_simple_file::write_to_position(unsigned int position, unsigned int size, void const * buffer)
{
    return set_position(position) && write(size, buffer);
}

/* ---------- private code */

static FILE * platform_fopen(char const * filename, char const * mode)
{
    FILE * file_handle = NULL;
    fopen_s(&file_handle, filename, mode);
    return file_handle;
}

static unsigned int platform_fseek(FILE * file_handle, unsigned int offset, long origin)
{
    return _fseeki64(file_handle, offset, origin);
}

static __int64 platform_ftell(FILE * file_handle)
{
    return _ftelli64(file_handle);
}
