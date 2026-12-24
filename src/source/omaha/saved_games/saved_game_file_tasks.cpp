/* ---------- headers */

#include "omaha\saved_games\saved_game_file_tasks.h"

#include "core\corelib\cseries\cseries_asserts.h"
#include "core\corelib\cseries\cseries_events.h"
#include "core\corelib\cseries\cseries_macros.h"
#include "baselib\synchronized_value_windows.h"
#include "foundation\baselib\datatypes\static_string.h"
#include "omaha\cseries\cseries.h"
#include "omaha\networking\session\network_session_parameter_types.h"
#include "omaha\networking\tools\network_blf.h"
#include "omaha\networking\tools\network_blf_compress.h"
#include "omaha\saved_games\content\content.h"
#include "omaha\saved_games\content\content_item_metadata.h"
#include "omaha\saved_games\content\content_item_mini_metadata.h"
#include "omaha\saved_games\saved_game_files.h"
#include "omaha\tag_files\files.h"
#include "omaha\tag_files\files_windows.h"

#pragma push_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\saved_games\\saved_game_file_tasks.cpp"

/* ---------- public code */

c_saved_game_file_create_or_open_async::c_saved_game_file_create_or_open_async(bool create_new) :
    m_state(create_new ? _state_stat : _state_open)
{
}

e_async_pending_bool c_saved_game_file_create_or_open_async::operator()(
    s_file_reference * file_reference,
    unsigned long open_flags,
    unsigned long * out_error_code,
    c_synchronized_int32 * cancel)
{
    assert_tag_debug_untracked_jul_11_2011(33, file_reference);

    e_async_pending_bool result = _async_pending_bool_pending;
    switch (m_state)
    {
        case _state_stat:
            result = stat(file_reference, cancel);
            break;
        case _state_create:
            result = create(file_reference, cancel);
            break;
        case _state_open:
            result = open(file_reference, open_flags, out_error_code, cancel);
            break;
    }
    return result;
}

e_async_pending_bool c_saved_game_file_create_or_open_async::stat(
    s_file_reference * file_reference,
    c_synchronized_int32 * cancel)
{
    e_async_pending_bool result = _async_pending_bool_pending;
    if (!is_canceled(cancel))
    {
        switch_state(file_exists(file_reference) ? _state_open : _state_create);
    }
    else
    {
        result = _async_pending_bool_false;
    }
    return result;
}

void c_saved_game_file_create_or_open_async::switch_state(e_state state)
{
    m_state = state;
}

e_async_pending_bool c_saved_game_file_create_or_open_async::create(
    s_file_reference * file_reference,
    c_synchronized_int32 * cancel)
{
    e_async_pending_bool result = _async_pending_bool_pending;
    if (!is_canceled(cancel) && file_create(file_reference))
    {
        switch_state(_state_open);
    }
    else
    {
        result = _async_pending_bool_false;
    }
    return result;
}

e_async_pending_bool c_saved_game_file_create_or_open_async::open(
    s_file_reference * file_reference,
    unsigned long open_flags,
    unsigned long * out_error_code,
    c_synchronized_int32 * cancel)
{
    e_async_pending_bool result = _async_pending_bool_false;
    unsigned long local_error = 0;
    if (!is_canceled(cancel) && file_open(file_reference, open_flags, out_error_code ? out_error_code : &local_error))
    {
        result = _async_pending_bool_true;
    }
    return result;
}

c_saved_game_file_read_buffer_async::c_saved_game_file_read_buffer_async(
    void * buffer,
    unsigned int buffer_size,
    unsigned int block_size) :
    m_buffer(buffer),
    m_buffer_size(buffer_size),
    m_block_size(block_size),
    m_current_position(static_cast<unsigned char *>(m_buffer))
{
    assert_tag_debug_untracked_jul_11_2011(119, m_buffer);
    assert_tag_debug_untracked_jul_11_2011(120, m_buffer_size);
    assert_tag_debug_untracked_jul_11_2011(121, m_block_size);
}

e_async_pending_bool c_saved_game_file_read_buffer_async::operator()(
    s_file_reference * file_reference,
    c_synchronized_int32 * cancel)
{
    assert_tag_debug_untracked_jul_11_2011(128, file_reference);

    unsigned int remaining_size = static_cast<unsigned char *>(m_buffer) + m_buffer_size - m_current_position;
    unsigned int read_size = int_min<unsigned int>(remaining_size, m_block_size);
    e_async_pending_bool result = _async_pending_bool_pending;
    assert_tag_debug_untracked_jul_11_2011(134, remaining_size);
    if (!is_canceled(cancel) && file_read(file_reference, read_size, false, m_current_position))
    {
        m_current_position += read_size;
        remaining_size -= read_size;
        if (remaining_size == 0)
        {
            result = _async_pending_bool_true;
        }
    }
    else
    {
        result = _async_pending_bool_false;
    }
    return result;
}

bool c_saved_game_file_load_buffer_async::submit(
    c_saved_game_file_load_buffer_async * task,
    s_file_reference * file_reference,
    c_synchronized_int32 * cancel,
    c_async_task<e_async_pending_bool> * out_task)
{
    if (cancel)
    {
        cancel->set(0);
    }
    return async_function_submit(async_function_make(task, file_reference, cancel), 6, 4, out_task);
}

c_saved_game_file_load_buffer_async::c_saved_game_file_load_buffer_async(
    void * buffer,
    unsigned int buffer_size,
    unsigned int block_size) :
    c_saved_game_file_read_buffer_async(buffer, buffer_size, block_size),
    m_state(_state_open)
{
}

e_async_pending_bool c_saved_game_file_load_buffer_async::operator()(
    s_file_reference * file_reference,
    c_synchronized_int32 * cancel)
{
    assert_tag_debug_untracked_jul_11_2011(185, file_reference);

    e_async_pending_bool result = _async_pending_bool_pending;
    switch (m_state)
    {
        case _state_open:
            result = open(file_reference, cancel);
            break;
        case _state_read:
            result = read(file_reference, cancel);
            break;
        case _state_close_failure:
        case _state_close_success:
            result = close(file_reference);
            break;
    }
    return result;
}

e_async_pending_bool c_saved_game_file_load_buffer_async::open(
    s_file_reference * file_reference,
    c_synchronized_int32 * cancel)
{
    unsigned long error_code = 0;
    e_async_pending_bool result = _async_pending_bool_pending;
    if (!is_canceled(cancel) && file_open(file_reference, _permission_read_bit, &error_code))
    {
        switch_state(_state_read);
    }
    else
    {
        result = _async_pending_bool_false;
    }
    return result;
}

void c_saved_game_file_load_buffer_async::switch_state(e_state state)
{
    m_state = state;
}

e_async_pending_bool c_saved_game_file_load_buffer_async::read(
    s_file_reference * file_reference,
    c_synchronized_int32 * cancel)
{
    e_async_pending_bool result = c_saved_game_file_read_buffer_async::operator()(file_reference, cancel);
    if (result != _async_pending_bool_pending)
    {
        switch_state(result ? _state_close_success : _state_close_failure);
        result = _async_pending_bool_pending;
    }
    return result;
}

e_async_pending_bool c_saved_game_file_load_buffer_async::close(s_file_reference * file_reference)
{
    file_close(file_reference);
    return (m_state == _state_close_success) ? _async_pending_bool_true : _async_pending_bool_false;
}

c_saved_game_file_write_buffer_async::c_saved_game_file_write_buffer_async(
    void const * buffer,
    unsigned int buffer_size,
    unsigned int block_size) :
    m_buffer(buffer),
    m_buffer_size(buffer_size),
    m_block_size(block_size),
    m_current_position(static_cast<unsigned char const *>(m_buffer))
{
    assert_tag_debug_untracked_jul_11_2011(259, m_buffer);
    assert_tag_debug_untracked_jul_11_2011(260, m_buffer_size);
    assert_tag_debug_untracked_jul_11_2011(261, m_block_size);
}

e_async_pending_bool c_saved_game_file_write_buffer_async::operator()(
    s_file_reference * file_reference,
    c_synchronized_int32 * cancel)
{
    assert_tag_debug_untracked_jul_11_2011(268, file_reference);

    unsigned int remaining_size = static_cast<unsigned char const *>(m_buffer) + m_buffer_size - m_current_position;
    unsigned int write_size = int_min<unsigned int>(remaining_size, m_block_size);
    e_async_pending_bool result = _async_pending_bool_pending;
    assert_tag_debug_untracked_jul_11_2011(274, remaining_size);
    if (!is_canceled(cancel) && file_write(file_reference, write_size, m_current_position))
    {
        m_current_position += write_size;
        remaining_size -= write_size;
        if (remaining_size == 0)
        {
            result = _async_pending_bool_true;
        }
    }
    else
    {
        result = _async_pending_bool_false;
    }
    return result;
}

c_saved_game_file_save_buffer_async::c_saved_game_file_save_buffer_async(
    void const * buffer,
    unsigned int buffer_size,
    unsigned int block_size) :
    c_saved_game_file_create_or_open_async(true),
    m_writer(buffer, buffer_size, block_size),
    m_state(_state_open)
{
}

e_async_pending_bool c_saved_game_file_save_buffer_async::operator()(
    s_file_reference * file_reference,
    c_synchronized_int32 * cancel)
{
    assert_tag_debug_untracked_jul_11_2011(311, file_reference);

    e_async_pending_bool result = _async_pending_bool_pending;
    switch (m_state)
    {
        case _state_open:
            result = open(file_reference, cancel);
            break;
        case _state_write:
            result = write(file_reference, cancel);
            break;
        case _state_close_failure:
        case _state_close_success:
            result = close(file_reference);
            break;
    }
    return result;
}

e_async_pending_bool c_saved_game_file_save_buffer_async::open(
    s_file_reference * file_reference,
    c_synchronized_int32 * cancel)
{
    e_async_pending_bool result = c_saved_game_file_create_or_open_async::operator()(file_reference, _permission_write_bit, NULL, cancel);
    if (result == _async_pending_bool_true)
    {
        switch_state(_state_write);
        result = _async_pending_bool_pending;
    }
    return result;
}

void c_saved_game_file_save_buffer_async::switch_state(e_state state)
{
    m_state = state;
}

e_async_pending_bool c_saved_game_file_save_buffer_async::write(
    s_file_reference * file_reference,
    c_synchronized_int32 * cancel)
{
    e_async_pending_bool result = m_writer(file_reference, cancel);
    if (result != _async_pending_bool_pending)
    {
        switch_state(result == _async_pending_bool_true ? _state_close_success : _state_close_failure);
        result = _async_pending_bool_pending;
    }
    return result;
}

e_async_pending_bool c_saved_game_file_save_buffer_async::close(s_file_reference * file_reference)
{
    file_close(file_reference);
    return (m_state == _state_close_success) ? _async_pending_bool_true : _async_pending_bool_true;
}

c_saved_game_file_seek_blf_chunk_async::c_saved_game_file_seek_blf_chunk_async(bool seek_after_start) :
    m_state(seek_after_start ? _state_verify_start : _state_seek)
{
}

e_async_pending_bool c_saved_game_file_seek_blf_chunk_async::operator()(
    s_file_reference * file_reference,
    s_parameters const & parameters,
    c_synchronized_int32 * cancel)
{
    assert_tag_debug_untracked_jul_11_2011(382, file_reference);

    e_async_pending_bool result = _async_pending_bool_pending;
    if (is_canceled(cancel))
    {
        result = _async_pending_bool_false;
    }
    if (result == _async_pending_bool_pending)
    {
        switch (m_state)
        {
            case _state_verify_start:
                result = verify_start(file_reference, parameters);
                break;
            case _state_seek:
                result = seek(file_reference, parameters);
                break;
        }
    }
    return result;
}

e_async_pending_bool c_saved_game_file_seek_blf_chunk_async::verify_start(
    s_file_reference * file_reference,
    s_parameters const & parameters)
{
    s_blf_chunk_start_of_file start_of_file;
    bool byte_swapped = false;
    long chunk_size = 0;
    e_async_pending_bool result = _async_pending_bool_false;
    if (file_read(file_reference, sizeof(start_of_file), false, &start_of_file) &&
        network_blf_verify_start_of_file(reinterpret_cast<char const *>(&start_of_file), sizeof(start_of_file), &byte_swapped, &chunk_size))
    {
        if (byte_swapped)
        {
            generate_event(_event_critical, "saved_game_files:seek_blf_chunk_async: byte swapping BLFs not supported");
        }
        else if (parameters.chunk_type == '_blf')
        {
            if (start_of_file.header.major_version == parameters.major_version &&
                start_of_file.header.minor_version >= parameters.minor_version)
            {
                if (file_set_position(file_reference, (parameters.chunk_handling != 0) ? sizeof(s_blf_header) : 0, false))
                {
                    result = _async_pending_bool_true;
                }
            }
        }
        else
        {
            unsigned long file_position = file_get_position(file_reference);
            if (file_set_position(file_reference, file_position + chunk_size - sizeof(start_of_file), false))
            {
                switch_state(_state_seek);
                result = _async_pending_bool_pending;
            }
        }
    }
    return result;
}

void c_saved_game_file_seek_blf_chunk_async::switch_state(e_state state)
{
    m_state = state;
}

e_async_pending_bool c_saved_game_file_seek_blf_chunk_async::seek(
    s_file_reference * file_reference,
    s_parameters const & parameters)
{
    e_async_pending_bool result = _async_pending_bool_false;
    s_blf_header header;
    if (file_read(file_reference, sizeof(header), false, &header))
    {
        if (header.chunk_type == parameters.chunk_type &&
            header.major_version == parameters.major_version &&
            header.minor_version >= parameters.minor_version)
        {
            if (parameters.chunk_handling == 1)
            {
                result = _async_pending_bool_true;
            }
            else
            {
                unsigned long current_position = file_get_position(file_reference);
                if (file_set_position(file_reference, current_position - sizeof(header), false))
                {
                    result = _async_pending_bool_true;
                }
            }
        }
        else if (header.chunk_type != '_eof')
        {
            unsigned long current_position = file_get_position(file_reference);
            if (file_set_position(file_reference, current_position + header.chunk_size - sizeof(header), false))
            {
                result = _async_pending_bool_pending;
            }
        }
    }
    return result;
}

c_saved_game_file_write_utility_drive_buffer_async::c_saved_game_file_write_utility_drive_buffer_async(
    void const * buffer,
    unsigned int buffer_size) :
    m_buffer(buffer),
    m_buffer_size(buffer_size),
    m_current_position(static_cast<unsigned char const *>(m_buffer))
{
    assert_tag_debug_untracked_jul_11_2011(505, m_buffer);
    assert_tag_debug_untracked_jul_11_2011(506, m_buffer_size);
}

e_async_pending_bool c_saved_game_file_write_utility_drive_buffer_async::operator()(
    c_aligned_stored_buffered_file_writer<4096> * writer,
    c_synchronized_int32 * cancel)
{
    assert_tag_debug_untracked_jul_11_2011(513, writer);

    unsigned int remaining_size = static_cast<unsigned char const *>(m_buffer) + m_buffer_size - m_current_position;
    unsigned int write_size = (remaining_size > 4096) ? 4096 : remaining_size;
    e_async_pending_bool result = _async_pending_bool_pending;
    assert_tag_debug_untracked_jul_11_2011(519, remaining_size);
    if (!is_canceled(cancel) && writer->write(reinterpret_cast<char const *>(m_current_position), write_size))
    {
        m_current_position += write_size;
        remaining_size -= write_size;
        if (remaining_size == 0)
        {
            result = _async_pending_bool_true;
        }
    }
    else
    {
        result = _async_pending_bool_false;
    }
    return result;
}

bool c_saved_game_file_save_utility_drive_buffer_async::submit(
    c_saved_game_file_save_utility_drive_buffer_async * task,
    s_file_reference * file_reference,
    c_synchronized_int32 * cancel,
    c_async_task<e_async_pending_bool> * out_task)
{
    if (cancel)
    {
        cancel->set(0);
    }
    return async_function_submit(async_function_make(task, file_reference, cancel), 6, 4, out_task);
}

c_saved_game_file_save_utility_drive_buffer_async::c_saved_game_file_save_utility_drive_buffer_async(
    void const * buffer,
    unsigned int buffer_size) :
    c_saved_game_file_create_or_open_async(true),
    m_writer(buffer, buffer_size),
    m_state(_state_open)
{
}

e_async_pending_bool c_saved_game_file_save_utility_drive_buffer_async::operator()(
    s_file_reference * file_reference,
    c_synchronized_int32 * cancel)
{
    assert_tag_debug_untracked_jul_11_2011(568, file_reference);

    e_async_pending_bool result = _async_pending_bool_pending;
    switch (m_state)
    {
        case _state_open:
            result = open(file_reference, cancel);
            break;
        case _state_write:
            result = write(cancel);
            break;
        case _state_close_failure:
        case _state_close_success:
            result = close(file_reference);
            break;
    }
    return result;
}

e_async_pending_bool c_saved_game_file_save_utility_drive_buffer_async::open(
    s_file_reference * file_reference,
    c_synchronized_int32 * cancel)
{
    e_async_pending_bool result = c_saved_game_file_create_or_open_async::operator()(file_reference, _permission_write_bit, NULL, cancel);
    if (result == _async_pending_bool_true)
    {
        m_file_writer.initialize(file_reference);
        switch_state(_state_write);
        result = _async_pending_bool_pending;
    }
    return result;
}

void c_saved_game_file_save_utility_drive_buffer_async::switch_state(e_state state)
{
    m_state = state;
}

e_async_pending_bool c_saved_game_file_save_utility_drive_buffer_async::write(c_synchronized_int32 * cancel)
{
    e_async_pending_bool result = m_writer(&m_file_writer, cancel);
    if (result != _async_pending_bool_pending)
    {
        m_file_writer.flush();
        switch_state(result == _async_pending_bool_true ? _state_close_success : _state_close_failure);
        result = _async_pending_bool_pending;
    }
    return result;
}

e_async_pending_bool c_saved_game_file_save_utility_drive_buffer_async::close(s_file_reference * file_reference)
{
    file_close(file_reference);
    return (m_state == _state_close_success) ? _async_pending_bool_true : _async_pending_bool_true;
}

c_saved_game_file_copy_async::c_saved_game_file_copy_async(
    void * block_buffer,
    unsigned int block_buffer_size) :
    c_saved_game_file_create_or_open_async(true),
    m_block_buffer(block_buffer),
    m_block_buffer_size(block_buffer_size),
    m_state(_state_open_target),
    m_remaining_bytes(0)
{
    assert_tag_debug_untracked_jul_11_2011(638, m_block_buffer);
    assert_tag_debug_untracked_jul_11_2011(639, m_block_buffer_size);
}

e_async_pending_bool c_saved_game_file_copy_async::operator()(
    s_file_reference * source_file_reference,
    s_file_reference * target_file_reference,
    c_synchronized_int32 * cancel)
{
    assert_tag_debug_untracked_jul_11_2011(647, source_file_reference);
    assert_tag_debug_untracked_jul_11_2011(648, target_file_reference);

    e_async_pending_bool result = _async_pending_bool_pending;
    switch (m_state)
    {
        case _state_open_target:
            result = open_target(target_file_reference, cancel);
            break;
        case _state_open_source:
            result = open_source(source_file_reference, cancel);
            break;
        case _state_stat_source:
            result = stat_source(source_file_reference, cancel);
            break;
        case _state_read_source_block:
            result = read_source_block(source_file_reference, cancel);
            break;
        case _state_write_target_block:
            result = write_target_block(target_file_reference, cancel);
            break;
        case _state_close_source_failure:
        case _state_close_source_success:
            result = close_source(source_file_reference);
            break;
        case _state_close_target_failure:
        case _state_close_target_success:
            result = close_target(target_file_reference);
            break;
    }
    return result;
}

e_async_pending_bool c_saved_game_file_copy_async::open_target(
    s_file_reference * file_reference,
    c_synchronized_int32 * cancel)
{
    e_async_pending_bool result = c_saved_game_file_create_or_open_async::operator()(file_reference, _permission_write_bit, NULL, cancel);
    if (result == _async_pending_bool_true)
    {
        switch_state(_state_open_source);
        result = _async_pending_bool_pending;
    }
    return result;
}

void c_saved_game_file_copy_async::switch_state(e_state state)
{
    m_state = state;
}

e_async_pending_bool c_saved_game_file_copy_async::open_source(
    s_file_reference * file_reference,
    c_synchronized_int32 * cancel)
{
    unsigned long error_code = 0;
    if (!is_canceled(cancel) && file_open(file_reference, _permission_read_bit, &error_code))
    {
        switch_state(_state_stat_source);
    }
    else
    {
        switch_state(_state_close_target_failure);
    }
    return _async_pending_bool_pending;
}

e_async_pending_bool c_saved_game_file_copy_async::stat_source(
    s_file_reference * file_reference,
    c_synchronized_int32 * cancel)
{
    if (!is_canceled(cancel))
    {
        m_remaining_bytes = file_get_eof(file_reference);
        switch_state((m_remaining_bytes > 0) ? _state_read_source_block : _state_close_source_success);
    }
    else
    {
        switch_state(_state_close_source_failure);
    }
    return _async_pending_bool_pending;
}

e_async_pending_bool c_saved_game_file_copy_async::read_source_block(
    s_file_reference * file_reference,
    c_synchronized_int32 * cancel)
{
    unsigned int read_size = (m_remaining_bytes > m_block_buffer_size) ? m_block_buffer_size : m_remaining_bytes;
    assert_tag_debug_untracked_jul_11_2011(739, read_size);
    if (!is_canceled(cancel) && file_read(file_reference, read_size, false, m_block_buffer))
    {
        switch_state(_state_write_target_block);
    }
    else
    {
        switch_state(_state_close_source_failure);
    }
    return _async_pending_bool_pending;
}

e_async_pending_bool c_saved_game_file_copy_async::write_target_block(
    s_file_reference * file_reference,
    c_synchronized_int32 * cancel)
{
    unsigned int write_size = (m_remaining_bytes > m_block_buffer_size) ? m_block_buffer_size : m_remaining_bytes;
    assert_tag_debug_untracked_jul_11_2011(760, write_size);
    if (!is_canceled(cancel) && file_write(file_reference, write_size, m_block_buffer))
    {
        m_remaining_bytes -= write_size;
        switch_state((m_remaining_bytes > 0) ? _state_read_source_block : _state_close_source_success);
    }
    else
    {
        switch_state(_state_close_source_failure);
    }
    return _async_pending_bool_pending;
}

e_async_pending_bool c_saved_game_file_copy_async::close_source(s_file_reference * file_reference)
{
    file_close(file_reference);
    switch_state((m_state == _state_close_source_success) ? _state_close_target_success : _state_close_target_failure);
    return _async_pending_bool_pending;
}

e_async_pending_bool c_saved_game_file_copy_async::close_target(s_file_reference * file_reference)
{
    file_close(file_reference);
    return (m_state == _state_close_target_success) ? _async_pending_bool_true : _async_pending_bool_false;
}

c_saved_game_file_copy_to_utility_drive_async::c_saved_game_file_copy_to_utility_drive_async(void) :
    c_saved_game_file_create_or_open_async(true),
    m_state(_state_open_target),
    m_remaining_bytes(0)
{
}

e_async_pending_bool c_saved_game_file_copy_to_utility_drive_async::operator()(
    s_file_reference * source_file_reference,
    s_file_reference * target_file_reference,
    c_synchronized_int32 * cancel)
{
    assert_tag_debug_untracked_jul_11_2011(805, source_file_reference);
    assert_tag_debug_untracked_jul_11_2011(806, target_file_reference);

    e_async_pending_bool result = _async_pending_bool_pending;
    switch (m_state)
    {
        case _state_open_target:
            result = open_target(target_file_reference, cancel);
            break;
        case _state_open_source:
            result = open_source(source_file_reference, cancel);
            break;
        case _state_stat_source:
            result = stat_source(source_file_reference, cancel);
            break;
        case _state_read_source_block:
            result = read_source_block(source_file_reference, cancel);
            break;
        case _state_write_target_block:
            result = write_target_block(cancel);
            break;
        case _state_close_source_failure:
        case _state_close_source_success:
            result = close_source(source_file_reference);
            break;
        case _state_close_target_failure:
        case _state_close_target_success:
            result = close_target(target_file_reference);
            break;
    }
    return result;
}

e_async_pending_bool c_saved_game_file_copy_to_utility_drive_async::open_target(
    s_file_reference * file_reference,
    c_synchronized_int32 * cancel)
{
    e_async_pending_bool result = c_saved_game_file_create_or_open_async::operator()(file_reference, _permission_write_bit, NULL, cancel);
    if (result == _async_pending_bool_true)
    {
        m_file_writer.initialize(file_reference);
        switch_state(_state_open_source);
        result = _async_pending_bool_pending;
    }
    return result;
}

void c_saved_game_file_copy_to_utility_drive_async::switch_state(e_state state)
{
    m_state = state;
}

e_async_pending_bool c_saved_game_file_copy_to_utility_drive_async::open_source(
    s_file_reference * file_reference,
    c_synchronized_int32 * cancel)
{
    unsigned long error_code = 0;
    if (!is_canceled(cancel) && file_open(file_reference, _permission_read_bit, &error_code))
    {
        switch_state(_state_stat_source);
    }
    else
    {
        switch_state(_state_close_target_failure);
    }
    return _async_pending_bool_pending;
}

e_async_pending_bool c_saved_game_file_copy_to_utility_drive_async::stat_source(
    s_file_reference * file_reference,
    c_synchronized_int32 * cancel)
{
    if (!is_canceled(cancel))
    {
        m_remaining_bytes = file_get_eof(file_reference);
        switch_state((m_remaining_bytes > 0) ? _state_read_source_block : _state_close_source_success);
    }
    else
    {
        switch_state(_state_close_source_failure);
    }
    return _async_pending_bool_pending;
}

e_async_pending_bool c_saved_game_file_copy_to_utility_drive_async::read_source_block(
    s_file_reference * file_reference,
    c_synchronized_int32 * cancel)
{
    unsigned int read_size = (m_remaining_bytes > 4096) ? 4096 : m_remaining_bytes;
    assert_tag_debug_untracked_jul_11_2011(898, read_size);
    if (!is_canceled(cancel) && file_read(file_reference, read_size, false, m_block_buffer))
    {
        switch_state(_state_write_target_block);
    }
    else
    {
        switch_state(_state_close_source_failure);
    }
    return _async_pending_bool_pending;
}

e_async_pending_bool c_saved_game_file_copy_to_utility_drive_async::write_target_block(c_synchronized_int32 * cancel)
{
    unsigned int write_size = (m_remaining_bytes > 4096) ? 4096 : m_remaining_bytes;
    assert_tag_debug_untracked_jul_11_2011(918, write_size);
    if (!is_canceled(cancel) && m_file_writer.write(reinterpret_cast<char const *>(m_block_buffer), write_size))
    {
        m_remaining_bytes -= write_size;
        switch_state((m_remaining_bytes > 0) ? _state_read_source_block : _state_close_source_success);
    }
    else
    {
        switch_state(_state_close_source_failure);
    }
    return _async_pending_bool_pending;
}

e_async_pending_bool c_saved_game_file_copy_to_utility_drive_async::close_source(s_file_reference * file_reference)
{
    file_close(file_reference);
    switch_state((m_state == _state_close_source_success) ? _state_close_target_success : _state_close_target_failure);
    return _async_pending_bool_pending;
}

e_async_pending_bool c_saved_game_file_copy_to_utility_drive_async::close_target(s_file_reference * file_reference)
{
    file_close(file_reference);
    return (m_state == _state_close_target_success) ? _async_pending_bool_true : _async_pending_bool_false;
}

c_saved_game_file_load_metadata_async::c_saved_game_file_load_metadata_async(void) :
    m_state(_state_open)
{
}

e_async_pending_bool c_saved_game_file_load_metadata_async::operator()(
    s_file_reference * file_reference,
    s_content_item_metadata * out_metadata,
    c_synchronized_int32 * cancel)
{
    assert_tag_debug_untracked_jul_11_2011(961, file_reference);
    assert_tag_debug_untracked_jul_11_2011(962, out_metadata);

    e_async_pending_bool result = _async_pending_bool_pending;
    switch (m_state)
    {
        case _state_open:
            result = open(file_reference, cancel);
            break;
        case _state_read:
            result = read(file_reference, out_metadata, cancel);
            break;
        case _state_close_failure:
        case _state_close_success:
            result = close(file_reference);
            break;
    }
    return result;
}

e_async_pending_bool c_saved_game_file_load_metadata_async::open(
    s_file_reference * file_reference,
    c_synchronized_int32 * cancel)
{
    unsigned long error_code = 0;
    e_async_pending_bool result = _async_pending_bool_pending;
    if (!is_canceled(cancel) && file_open(file_reference, _permission_read_bit, &error_code))
    {
        switch_state(_state_read);
    }
    else
    {
        result = _async_pending_bool_false;
    }
    return result;
}

void c_saved_game_file_load_metadata_async::switch_state(e_state state)
{
    m_state = state;
}

e_async_pending_bool c_saved_game_file_load_metadata_async::read(
    s_file_reference * file_reference,
    s_content_item_metadata * out_metadata,
    c_synchronized_int32 * cancel)
{
    s_blffile_saved_game_file file_buffer;
    e_async_pending_bool result = _async_pending_bool_pending;
    if (!is_canceled(cancel) &&
        file_read(file_reference, sizeof(file_buffer), false, &file_buffer) &&
        saved_game_files_read_metadata_from_buffer(&file_buffer, sizeof(file_buffer), out_metadata))
    {
        switch_state(_state_close_success);
    }
    else
    {
        switch_state(_state_close_failure);
    }
    return result;
}

e_async_pending_bool c_saved_game_file_load_metadata_async::close(s_file_reference * file_reference)
{
    file_close(file_reference);
    return (m_state == _state_close_success) ? _async_pending_bool_true : _async_pending_bool_false;
}

c_saved_game_file_update_metadata_async::c_saved_game_file_update_metadata_async(void) :
    m_state(_state_open),
    m_metadata_offset(0)
{
}

e_async_pending_bool c_saved_game_file_update_metadata_async::operator()(
    s_file_reference * file_reference,
    s_content_item_metadata const * metadata,
    c_synchronized_int32 * cancel)
{
    assert_tag_debug_untracked_jul_11_2011(1045, file_reference);
    assert_tag_debug_untracked_jul_11_2011(1046, metadata);

    e_async_pending_bool result = _async_pending_bool_pending;
    switch (m_state)
    {
        case _state_open:
            result = open(file_reference, cancel);
            break;
        case _state_read:
            result = read(file_reference, cancel);
            break;
        case _state_seek:
            result = seek(file_reference, cancel);
            break;
        case _state_write:
            result = write(file_reference, metadata, cancel);
            break;
        case _state_close_failure:
        case _state_close_success:
            result = close(file_reference);
            break;
    }
    return result;
}

e_async_pending_bool c_saved_game_file_update_metadata_async::open(
    s_file_reference * file_reference,
    c_synchronized_int32 * cancel)
{
    unsigned long error_code = 0;
    e_async_pending_bool result = _async_pending_bool_pending;
    if (!is_canceled(cancel) && file_open(file_reference, _permission_read_bit | _permission_write_bit, &error_code))
    {
        switch_state(_state_read);
    }
    else
    {
        result = _async_pending_bool_false;
    }
    return result;
}

void c_saved_game_file_update_metadata_async::switch_state(e_state state)
{
    m_state = state;
}

e_async_pending_bool c_saved_game_file_update_metadata_async::read(
    s_file_reference * file_reference,
    c_synchronized_int32 * cancel)
{
    s_blffile_saved_game_file file_buffer;
    e_async_pending_bool result = _async_pending_bool_pending;
    if (!is_canceled(cancel) && file_read(file_reference, sizeof(file_buffer), false, &file_buffer))
    {
        s_content_item_metadata const * found_metadata = saved_game_files_find_metadata_in_buffer(&file_buffer, sizeof(file_buffer));
        m_metadata_offset = reinterpret_cast<unsigned char const *>(found_metadata) - reinterpret_cast<unsigned char const *>(&file_buffer);
        switch_state(found_metadata ? _state_seek : _state_close_failure);
    }
    else
    {
        switch_state(_state_close_failure);
    }
    return result;
}

e_async_pending_bool c_saved_game_file_update_metadata_async::seek(
    s_file_reference * file_reference,
    c_synchronized_int32 * cancel)
{
    e_async_pending_bool result = _async_pending_bool_pending;
    if (!is_canceled(cancel) && file_set_position(file_reference, m_metadata_offset, false))
    {
        switch_state(_state_write);
    }
    else
    {
        switch_state(_state_close_failure);
    }
    return result;
}

e_async_pending_bool c_saved_game_file_update_metadata_async::write(
    s_file_reference * file_reference,
    s_content_item_metadata const * metadata,
    c_synchronized_int32 * cancel)
{
    e_async_pending_bool result = _async_pending_bool_pending;
    if (!is_canceled(cancel) && file_write(file_reference, sizeof(*metadata), metadata))
    {
        switch_state(_state_close_success);
    }
    else
    {
        switch_state(_state_close_failure);
    }
    return result;
}

e_async_pending_bool c_saved_game_file_update_metadata_async::close(s_file_reference * file_reference)
{
    file_close(file_reference);
    return (m_state == _state_close_success) ? _async_pending_bool_true : _async_pending_bool_false;
}

c_saved_game_file_save_buffer_to_content_item_async::c_saved_game_file_save_buffer_to_content_item_async(
    void * buffer,
    unsigned int buffer_size,
    unsigned int block_size) :
    c_saved_game_file_save_buffer_async(buffer, buffer_size, block_size)
{
}

c_saved_game_file_save_buffer_to_content_item_async * c_saved_game_file_save_buffer_to_content_item_async::initialize(
    s_content_item_mini_metadata const * mini_metadata,
    s_opened_content_item * opened_content_item)
{
    assert_tag_debug_untracked_jul_11_2011(1177, mini_metadata);
    assert_tag_debug_untracked_jul_11_2011(1178, VALID_INDEX(mini_metadata->type, k_content_item_type_count));
    assert_tag_debug_untracked_jul_11_2011(1179, opened_content_item);

    s_static_string<256> filename;
    filename.set(saved_game_files_get_filename_for_type(mini_metadata->type));
    content_build_file_reference(opened_content_item, &filename, &m_file_reference);
    return this;
}

c_saved_game_file_load_buffer_from_content_item_async::c_saved_game_file_load_buffer_from_content_item_async(
    void * buffer,
    unsigned int buffer_size,
    unsigned int block_size) :
    c_saved_game_file_load_buffer_async(buffer, buffer_size, block_size)
{
}

c_saved_game_file_load_buffer_from_content_item_async * c_saved_game_file_load_buffer_from_content_item_async::initialize(
    s_content_item_mini_metadata const * mini_metadata,
    s_opened_content_item * opened_content_item)
{
    assert_tag_debug_untracked_jul_11_2011(1205, mini_metadata);
    assert_tag_debug_untracked_jul_11_2011(1206, VALID_INDEX(mini_metadata->type, k_content_item_type_count));
    assert_tag_debug_untracked_jul_11_2011(1207, opened_content_item);

    s_static_string<256> filename;
    filename.set(saved_game_files_get_filename_for_type(mini_metadata->type));
    content_build_file_reference(opened_content_item, &filename, &m_file_reference);
    return this;
}

c_saved_game_file_load_metadata_from_content_item_async::c_saved_game_file_load_metadata_from_content_item_async(
    s_content_item_metadata * metadata) :
    c_saved_game_file_load_metadata_async(),
    m_metadata(metadata)
{
}

c_saved_game_file_load_metadata_from_content_item_async * c_saved_game_file_load_metadata_from_content_item_async::initialize(
    s_content_item_mini_metadata const * mini_metadata,
    s_opened_content_item * opened_content_item)
{
    assert_tag_debug_untracked_jul_11_2011(1232, mini_metadata);
    assert_tag_debug_untracked_jul_11_2011(1233, VALID_INDEX(mini_metadata->type, k_content_item_type_count));
    assert_tag_debug_untracked_jul_11_2011(1234, opened_content_item);

    s_static_string<256> filename;
    filename.set(saved_game_files_get_filename_for_type(mini_metadata->type));
    content_build_file_reference(opened_content_item, &filename, &m_file_reference);
    return this;
}

c_saved_game_file_update_metadata_in_content_item_async::c_saved_game_file_update_metadata_in_content_item_async(
    s_content_item_metadata const * metadata) :
    c_saved_game_file_update_metadata_async(),
    m_metadata(metadata)
{
}

c_saved_game_file_update_metadata_in_content_item_async * c_saved_game_file_update_metadata_in_content_item_async::initialize(
    s_content_item_mini_metadata const * mini_metadata,
    s_opened_content_item * opened_content_item)
{
    assert_tag_debug_untracked_jul_11_2011(1259, mini_metadata);
    assert_tag_debug_untracked_jul_11_2011(1260, opened_content_item);

    s_static_string<256> filename;
    filename.set(saved_game_files_get_filename_for_type(mini_metadata->type));
    content_build_file_reference(opened_content_item, &filename, &m_file_reference);
    return this;
}

c_saved_game_file_copy_to_content_item_async::c_saved_game_file_copy_to_content_item_async(
    void * block_buffer,
    unsigned int block_buffer_size,
    s_file_reference * source_file_reference) :
    c_saved_game_file_copy_async(block_buffer, block_buffer_size),
    m_source_file_reference(source_file_reference)
{
}

c_saved_game_file_copy_to_content_item_async * c_saved_game_file_copy_to_content_item_async::initialize(
    s_content_item_mini_metadata const * mini_metadata,
    s_opened_content_item * opened_content_item)
{
    assert_tag_debug_untracked_jul_11_2011(1287, mini_metadata);
    assert_tag_debug_untracked_jul_11_2011(1288, VALID_INDEX(mini_metadata->type, k_content_item_type_count));
    assert_tag_debug_untracked_jul_11_2011(1289, opened_content_item);

    s_static_string<256> filename;
    filename.set(saved_game_files_get_filename_for_type(mini_metadata->type));
    content_build_file_reference(opened_content_item, &filename, &m_target_file_reference);
    return this;
}
