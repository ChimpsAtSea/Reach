#ifndef __SAVED_GAME_FILE_TASKS_H__
#define __SAVED_GAME_FILE_TASKS_H__
#pragma once

/* ---------- headers */

#include "omaha\interface\async\async_helpers.h"
#include "omaha\tag_files\files.h"
#include "omaha\tag_files\files_windows.h"

/* ---------- constants */

enum e_async_pending_bool
{
    _async_pending_bool_false = 0,
    _async_pending_bool_true = 1,
    _async_pending_bool_pending = 2,
};

/* ---------- definitions */

class c_synchronized_int32;
struct s_content_item_metadata;
struct s_content_item_mini_metadata;
struct s_opened_content_item;

class c_saved_game_file_create_or_open_async
{
public:
    enum e_state
    {
        _state_stat = 0,
        _state_create = 1,
        _state_open = 2,
        k_state_count = 3,
    };

    c_saved_game_file_create_or_open_async(bool create_new);
    e_async_pending_bool operator()(s_file_reference * file_reference, unsigned long open_flags, unsigned long * out_error_code, c_synchronized_int32 * cancel);

private:
    e_async_pending_bool stat(s_file_reference * file_reference, c_synchronized_int32 * cancel);
    void switch_state(e_state state);
    e_async_pending_bool create(s_file_reference * file_reference, c_synchronized_int32 * cancel);
    e_async_pending_bool open(s_file_reference * file_reference, unsigned long open_flags, unsigned long * out_error_code, c_synchronized_int32 * cancel);

    e_state m_state;
};

class c_saved_game_file_read_buffer_async
{
public:
    c_saved_game_file_read_buffer_async(void * buffer, unsigned int buffer_size, unsigned int block_size);
    e_async_pending_bool operator()(s_file_reference * file_reference, c_synchronized_int32 * cancel);

private:
    void * m_buffer;
    unsigned int m_buffer_size;
    unsigned int m_block_size;
    unsigned char * m_current_position;
};

class c_saved_game_file_load_buffer_async : public c_saved_game_file_read_buffer_async
{
public:
    enum e_state
    {
        _state_open = 0,
        _state_read = 1,
        _state_close_failure = 2,
        _state_close_success = 3,
        k_state_count = 4,
    };

    static bool submit(c_saved_game_file_load_buffer_async * task, s_file_reference * file_reference, c_synchronized_int32 * cancel, c_async_task<e_async_pending_bool> * out_task);
    c_saved_game_file_load_buffer_async(void * buffer, unsigned int buffer_size, unsigned int block_size);
    e_async_pending_bool operator()(s_file_reference * file_reference, c_synchronized_int32 * cancel);

private:
    e_async_pending_bool open(s_file_reference * file_reference, c_synchronized_int32 * cancel);
    void switch_state(e_state state);
    e_async_pending_bool read(s_file_reference * file_reference, c_synchronized_int32 * cancel);
    e_async_pending_bool close(s_file_reference * file_reference);

    e_state m_state;
};

class c_saved_game_file_write_buffer_async
{
public:
    c_saved_game_file_write_buffer_async(void const * buffer, unsigned int buffer_size, unsigned int block_size);
    e_async_pending_bool operator()(s_file_reference * file_reference, c_synchronized_int32 * cancel);

private:
    void const * m_buffer;
    unsigned int m_buffer_size;
    unsigned int m_block_size;
    unsigned char const * m_current_position;
};

class c_saved_game_file_save_buffer_async : public c_saved_game_file_create_or_open_async
{
public:
    enum e_state
    {
        _state_open = 0,
        _state_write = 1,
        _state_close_failure = 2,
        _state_close_success = 3,
        k_state_count = 4,
    };

    c_saved_game_file_save_buffer_async(void const * buffer, unsigned int buffer_size, unsigned int block_size);
    e_async_pending_bool operator()(s_file_reference * file_reference, c_synchronized_int32 * cancel);

private:
    e_async_pending_bool open(s_file_reference * file_reference, c_synchronized_int32 * cancel);
    void switch_state(e_state state);
    e_async_pending_bool write(s_file_reference * file_reference, c_synchronized_int32 * cancel);
    e_async_pending_bool close(s_file_reference * file_reference);

    c_saved_game_file_write_buffer_async m_writer;
    e_state m_state;
};

class c_saved_game_file_seek_blf_chunk_async
{
public:
    enum e_state
    {
        _state_verify_start = 0,
        _state_seek = 1,
        k_state_count = 2,
    };

    struct s_parameters
    {
        long chunk_type;
        short major_version;
        short minor_version;
        long chunk_handling;
    };

    c_saved_game_file_seek_blf_chunk_async(bool seek_after_start);
    e_async_pending_bool operator()(s_file_reference * file_reference, s_parameters const & parameters, c_synchronized_int32 * cancel);

private:
    e_async_pending_bool verify_start(s_file_reference * file_reference, s_parameters const & parameters);
    void switch_state(e_state state);
    e_async_pending_bool seek(s_file_reference * file_reference, s_parameters const & parameters);

    e_state m_state;
};

class c_saved_game_file_write_utility_drive_buffer_async
{
public:
    c_saved_game_file_write_utility_drive_buffer_async(void const * buffer, unsigned int buffer_size);
    e_async_pending_bool operator()(c_aligned_stored_buffered_file_writer<4096> * writer, c_synchronized_int32 * cancel);

private:
    void const * m_buffer;
    unsigned int m_buffer_size;
    unsigned char const * m_current_position;
};

class c_saved_game_file_save_utility_drive_buffer_async : public c_saved_game_file_create_or_open_async
{
public:
    enum e_state
    {
        _state_open = 0,
        _state_write = 1,
        _state_close_failure = 2,
        _state_close_success = 3,
        k_state_count = 4,
    };

    static bool submit(c_saved_game_file_save_utility_drive_buffer_async * task, s_file_reference * file_reference, c_synchronized_int32 * cancel, c_async_task<e_async_pending_bool> * out_task);
    c_saved_game_file_save_utility_drive_buffer_async(void const * buffer, unsigned int buffer_size);
    e_async_pending_bool operator()(s_file_reference * file_reference, c_synchronized_int32 * cancel);

private:
    e_async_pending_bool open(s_file_reference * file_reference, c_synchronized_int32 * cancel);
    void switch_state(e_state state);
    e_async_pending_bool write(c_synchronized_int32 * cancel);
    e_async_pending_bool close(s_file_reference * file_reference);

    c_saved_game_file_write_utility_drive_buffer_async m_writer;
    e_state m_state;
    c_aligned_stored_buffered_file_writer<4096> m_file_writer;
};

class c_saved_game_file_copy_async : public c_saved_game_file_create_or_open_async
{
public:
    enum e_state
    {
        _state_open_target = 0,
        _state_open_source = 1,
        _state_stat_source = 2,
        _state_read_source_block = 3,
        _state_write_target_block = 4,
        _state_close_source_failure = 5,
        _state_close_source_success = 6,
        _state_close_target_failure = 7,
        _state_close_target_success = 8,
        k_state_count = 9,
    };

    c_saved_game_file_copy_async(void * block_buffer, unsigned int block_buffer_size);
    e_async_pending_bool operator()(s_file_reference * source_file_reference, s_file_reference * target_file_reference, c_synchronized_int32 * cancel);

private:
    e_async_pending_bool open_target(s_file_reference * file_reference, c_synchronized_int32 * cancel);
    void switch_state(e_state state);
    e_async_pending_bool open_source(s_file_reference * file_reference, c_synchronized_int32 * cancel);
    e_async_pending_bool stat_source(s_file_reference * file_reference, c_synchronized_int32 * cancel);
    e_async_pending_bool read_source_block(s_file_reference * file_reference, c_synchronized_int32 * cancel);
    e_async_pending_bool write_target_block(s_file_reference * file_reference, c_synchronized_int32 * cancel);
    e_async_pending_bool close_source(s_file_reference * file_reference);
    e_async_pending_bool close_target(s_file_reference * file_reference);

    void * m_block_buffer;
    unsigned int m_block_buffer_size;
    e_state m_state;
    unsigned int m_remaining_bytes;
};

class c_saved_game_file_copy_to_utility_drive_async : public c_saved_game_file_create_or_open_async
{
public:
    enum e_state
    {
        _state_open_target = 0,
        _state_open_source = 1,
        _state_stat_source = 2,
        _state_read_source_block = 3,
        _state_write_target_block = 4,
        _state_close_source_failure = 5,
        _state_close_source_success = 6,
        _state_close_target_failure = 7,
        _state_close_target_success = 8,
        k_state_count = 9,
    };

    c_saved_game_file_copy_to_utility_drive_async(void);
    e_async_pending_bool operator()(s_file_reference * source_file_reference, s_file_reference * target_file_reference, c_synchronized_int32 * cancel);

private:
    e_async_pending_bool open_target(s_file_reference * file_reference, c_synchronized_int32 * cancel);
    void switch_state(e_state state);
    e_async_pending_bool open_source(s_file_reference * file_reference, c_synchronized_int32 * cancel);
    e_async_pending_bool stat_source(s_file_reference * file_reference, c_synchronized_int32 * cancel);
    e_async_pending_bool read_source_block(s_file_reference * file_reference, c_synchronized_int32 * cancel);
    e_async_pending_bool write_target_block(c_synchronized_int32 * cancel);
    e_async_pending_bool close_source(s_file_reference * file_reference);
    e_async_pending_bool close_target(s_file_reference * file_reference);

    e_state m_state;
    unsigned int m_remaining_bytes;
    unsigned char m_block_buffer[4096];
    c_aligned_stored_buffered_file_writer<4096> m_file_writer;
};

class c_saved_game_file_load_metadata_async
{
public:
    enum e_state
    {
        _state_open = 0,
        _state_read = 1,
        _state_close_failure = 2,
        _state_close_success = 3,
        k_state_count = 4,
    };

    c_saved_game_file_load_metadata_async(void);
    e_async_pending_bool operator()(s_file_reference * file_reference, s_content_item_metadata * out_metadata, c_synchronized_int32 * cancel);

private:
    e_async_pending_bool open(s_file_reference * file_reference, c_synchronized_int32 * cancel);
    void switch_state(e_state state);
    e_async_pending_bool read(s_file_reference * file_reference, s_content_item_metadata * out_metadata, c_synchronized_int32 * cancel);
    e_async_pending_bool close(s_file_reference * file_reference);

    e_state m_state;
};

class c_saved_game_file_update_metadata_async
{
public:
    enum e_state
    {
        _state_open = 0,
        _state_read = 1,
        _state_seek = 2,
        _state_write = 3,
        _state_close_failure = 4,
        _state_close_success = 5,
        k_state_count = 6,
    };

    c_saved_game_file_update_metadata_async(void);
    e_async_pending_bool operator()(s_file_reference * file_reference, s_content_item_metadata const * metadata, c_synchronized_int32 * cancel);

private:
    e_async_pending_bool open(s_file_reference * file_reference, c_synchronized_int32 * cancel);
    void switch_state(e_state state);
    e_async_pending_bool read(s_file_reference * file_reference, c_synchronized_int32 * cancel);
    e_async_pending_bool seek(s_file_reference * file_reference, c_synchronized_int32 * cancel);
    e_async_pending_bool write(s_file_reference * file_reference, s_content_item_metadata const * metadata, c_synchronized_int32 * cancel);
    e_async_pending_bool close(s_file_reference * file_reference);

    e_state m_state;
    long m_metadata_offset;
};

class c_saved_game_file_save_buffer_to_content_item_async : public c_saved_game_file_save_buffer_async
{
public:
    c_saved_game_file_save_buffer_to_content_item_async(void * buffer, unsigned int buffer_size, unsigned int block_size);
    c_saved_game_file_save_buffer_to_content_item_async * initialize(s_content_item_mini_metadata const * mini_metadata, s_opened_content_item * opened_content_item);

private:
    s_file_reference m_file_reference;
};

class c_saved_game_file_load_buffer_from_content_item_async : public c_saved_game_file_load_buffer_async
{
public:
    c_saved_game_file_load_buffer_from_content_item_async(void * buffer, unsigned int buffer_size, unsigned int block_size);
    c_saved_game_file_load_buffer_from_content_item_async * initialize(s_content_item_mini_metadata const * mini_metadata, s_opened_content_item * opened_content_item);

private:
    s_file_reference m_file_reference;
};

class c_saved_game_file_load_metadata_from_content_item_async : public c_saved_game_file_load_metadata_async
{
public:
    c_saved_game_file_load_metadata_from_content_item_async(s_content_item_metadata * metadata);
    c_saved_game_file_load_metadata_from_content_item_async * initialize(s_content_item_mini_metadata const * mini_metadata, s_opened_content_item * opened_content_item);

private:
    s_content_item_metadata * m_metadata;
    s_file_reference m_file_reference;
};

class c_saved_game_file_update_metadata_in_content_item_async : public c_saved_game_file_update_metadata_async
{
public:
    c_saved_game_file_update_metadata_in_content_item_async(s_content_item_metadata const * metadata);
    c_saved_game_file_update_metadata_in_content_item_async * initialize(s_content_item_mini_metadata const * mini_metadata, s_opened_content_item * opened_content_item);

private:
    s_content_item_metadata const * m_metadata;
    s_file_reference m_file_reference;
};

class c_saved_game_file_copy_to_content_item_async : public c_saved_game_file_copy_async
{
public:
    c_saved_game_file_copy_to_content_item_async(void * block_buffer, unsigned int block_buffer_size, s_file_reference * source_file_reference);
    c_saved_game_file_copy_to_content_item_async * initialize(s_content_item_mini_metadata const * mini_metadata, s_opened_content_item * opened_content_item);

private:
    s_file_reference * m_source_file_reference;
    s_file_reference m_target_file_reference;
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __SAVED_GAME_FILE_TASKS_H__
