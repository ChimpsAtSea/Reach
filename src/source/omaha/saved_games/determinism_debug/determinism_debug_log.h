#pragma once
#ifndef __DETERMINISM_DEBUG_LOG_H__
#define __DETERMINISM_DEBUG_LOG_H__

/* ---------- headers */

#include "core\corelib\cseries\cseries_asserts.h"
#include "core\corelib\cseries\cseries_events.h"
#include "core\corelib\cseries\cseries_macros.h"
#include "core\corelib\cseries\cseries_string.h"
#include "core\corelib\config\version.h"
#include "foundation\baselib\datatypes\static_string.h"
#include "foundation\baselib\memory\allocation_interface.h"
#include "omaha\cseries\async_buffer.h"
#include "omaha\cseries\cseries.h"
#include "omaha\cseries\cseries_windows_debug.h"
#include "omaha\game\game_time.h"
#include "omaha\memory\ring_buffer.h"
#include "omaha\saved_games\determinism_debug\determinism_debug_manager.h"
#include "omaha\tag_files\files.h"

/* ---------- constants */

enum e_determinism_log_status_level
{
    _determinism_log_status_level_message = 0,
    _determinism_log_status_level_error = 1,
    k_determinism_log_status_level_count = 2,
};

enum e_determinism_debug_log
{
    _determinism_debug_log_file_1 = 0,
    _determinism_debug_log_file_2 = 1,
    k_determinism_debug_log_count = 2,
};

enum e_determinism_sample_type
{
    _determinism_sample_type_checkpoint = 0,
    _determinism_sample_type_random_usage = 1,
    _determinism_sample_type_trace = 2,
    _determinism_sample_type_game_end = 3,
    _determinism_sample_type_havok_memory = 4,
    _determinism_sample_type_zone_state = 5,
    _determinism_sample_type_cheats = 6,
    k_determinism_sample_type_count = 7,
};

enum e_determinism_checkpoint_sample_level
{
    _determinism_checkpoint_sample_level_consumer_checksum = 0,
    _determinism_checkpoint_sample_level_item_checksum = 1,
    _determinism_checkpoint_sample_level_full = 2,
    k_determinism_checkpoint_sample_level_count = 3,
};

enum e_consumer_header_comparison_result
{
    _consumer_header_comparison_match = 0,
    _consumer_header_comparison_checksum_mismatch = 1,
    _consumer_header_comparison_item_change_count_mismatch = 2,
    _consumer_header_comparison_fatal_mismatch = 3,
};

/* ---------- definitions */

class c_heap_allocation : public c_allocation_interface
{
};

struct s_determinism_log_sample_header
{
    long game_time;
    unsigned long random_seed;
    long sample_type;
};

struct s_determinism_consumer_header
{
    short consumer_index;
    short item_change_count;
    long sample_level;
    unsigned long checksum;
};

struct s_consumer_item
{
    long item_index;
    unsigned long checksum;
    long size;
    unsigned char data[65536];
};

struct s_random_seed_use
{
    long seed;
    char type[32];
    char purpose[32];
    char source_file[32];
    long line;
};

struct s_random_seed_use_cache_element
{
    long game_time;
    s_random_seed_use use;
};

struct s_determinism_trace_sample
{
    char description[32];
    long size;
};

struct s_scenario_zone_state
{
    bool valid;
    long data[7];
};

struct s_determinism_havok_memory_sample
{
    long state;
    long values[3];
    bool usage_flag;
    unsigned char pad[3];
};

struct s_determinism_debug_log_async_globals
{
    c_async_double_buffer<14, 6> files[2];
};

struct s_determinism_debug_log_globals
{
    bool results_file_open;
    s_file_reference results_file;
    bool error_stack_present;
    char error_stack[5120];
    t_static_ring_buffer<s_random_seed_use_cache_element, 32> random_use_cache;
};

/* ---------- prototypes */

extern void determinism_log_status(e_determinism_log_status_level level, char const * format, ...);
extern void determinism_log_compare_log_files(char const * file_path_1, char const * file_path_2);
extern void determinism_log_compare_log_files_with_result(char const * file_path_1, char const * file_path_2, char const * results_file_path);
extern bool determinism_log_open_results_file_for_writing(char const * file_path);
extern void determinism_log_close_results_file(void);
extern void determinism_log_compare_log_files_internal(char const * file_path_1, char const * file_path_2);
extern bool determinism_log_open_dump_file_for_reading(e_determinism_debug_log log, char const * file_path);
extern long determinism_log_get_position(e_determinism_debug_log log);
extern bool determinism_log_read_dump_file_data(e_determinism_debug_log log, long size, void * destination);
extern void determinism_log_close_dump_file(e_determinism_debug_log log);
extern bool determinism_log_verify_file_headers(char const * file_path_1, char const * file_path_2);
extern bool determinism_log_compare_sample_headers(s_determinism_log_sample_header const * sample_header_1, s_determinism_log_sample_header const * sample_header_2);
extern s_determinism_log_sample_header const * determinism_log_fast_forward_to_game_time(e_determinism_debug_log log, s_determinism_log_sample_header const * current_sample, s_determinism_log_sample_header const * target_sample);
extern bool determinism_log_read_checkpoint(char const * file_path_1, char const * file_path_2, s_determinism_log_sample_header const * sample_header);
extern void determinism_log_find_mismatched_item_and_display_instructions(char const * file_path_1, char const * file_path_2, s_determinism_consumer_header const * consumer_header_1, s_determinism_consumer_header const * consumer_header_2);
extern void determinism_log_dump_random_use_cache(void);
extern void determinism_log_display_random_usage(s_random_seed_use const * random_use, long game_time);
extern bool determinism_log_read_random_usage(char const * file_path_1, char const * file_path_2, s_determinism_log_sample_header const * sample_header);
extern void determinism_log_cache_random_usage(s_random_seed_use const * random_use, long game_time);
extern bool determinism_log_read_trace(char const * file_path_1, char const * file_path_2, s_determinism_log_sample_header const * sample_header);
extern bool determinism_log_read_zone_state(char const * file_path_1, char const * file_path_2, s_determinism_log_sample_header const * sample_header);
extern bool determinism_log_read_havok_memory(char const * file_path_1, char const * file_path_2, s_determinism_log_sample_header const * sample_header);
extern bool determinism_log_read_cheats(char const * file_path_1, char const * file_path_2, s_determinism_log_sample_header const * sample_header);
extern bool determinism_log_compare_zone_state(s_scenario_zone_state * sample_1, s_scenario_zone_state * sample_2);
extern bool determinism_log_compare_havok_memory(s_determinism_havok_memory_sample * sample_1, s_determinism_havok_memory_sample * sample_2);
extern bool determinism_log_read_checkpoint_consumer_item(char const * file_path, e_determinism_debug_log log, s_determinism_consumer_header const * consumer_header, s_consumer_item * item);
extern bool determinism_log_compare_checkpoint_consumer_items(s_determinism_consumer_header const * consumer_header_1, s_determinism_consumer_header const * consumer_header_2, s_consumer_item const * item_1, s_consumer_item const * item_2);
extern e_consumer_header_comparison_result determinism_log_compare_consumer_headers(s_determinism_consumer_header const * consumer_header_1, s_determinism_consumer_header const * consumer_header_2);
extern void determinism_log_write_comparison_file(char const * file_path, e_determinism_debug_log log, long file_position);

/* ---------- globals */

extern c_heap_allocation * g_heap_allocation;
extern char const * k_determinism_debug_log_section_extension;

/* ---------- public code */

#endif // __DETERMINISM_DEBUG_LOG_H__
