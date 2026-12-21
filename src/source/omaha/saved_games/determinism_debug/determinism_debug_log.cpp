/* ---------- headers */

#include "omaha\saved_games\determinism_debug\determinism_debug_log.h"

#include <stdarg.h>
#include <string.h>

#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\saved_games\\determinism_debug\\determinism_debug_log.cpp"

/* ---------- constants */

char const * k_determinism_log_results_file_path = "saved_films\\compare_results.txt";
char const * k_determinism_log_status_level_error_string = "###";
char const * k_determinism_debug_log_section_extension = ".sdm";

/* ---------- definitions */

/* ---------- prototypes */

extern long cvsnzprintf(char * buffer, unsigned int size, char const * format, va_list list);

/* ---------- globals */

s_determinism_debug_log_async_globals determinism_debug_log_async_globals;
s_determinism_debug_log_globals determinism_debug_log_globals = { false };

/* ---------- public code */

void determinism_log_status(e_determinism_log_status_level level, char const * format, ...)
{
    va_list list;
    char message[2048];
    if (!format)
    {
        csstrnzcpy(message, "", NUMBEROF(message));
    }
    else
    {
        va_start(list, format);
        cvsnzprintf(message, NUMBEROF(message), format, list);
        va_end(list);
    }

    {
        static long event_category = -1;
        s_event_properties properties = { _event_warning, 0, event_category };
        c_event_wrapper event_wrapper(&properties);
        if (event_query(&properties))
        {
            long category = event_wrapper.process("%s", message);
            if (properties.category_index == -1)
            {
                event_store_category(category, &event_category);
            }
        }
    }

    csstrnzcat(message, "\r\n", NUMBEROF(message));
    if (level == _determinism_log_status_level_error)
    {
        determinism_debug_log_globals.error_stack_present = true;
        csstrnzcat(determinism_debug_log_globals.error_stack, message, NUMBEROF(determinism_debug_log_globals.error_stack));
    }
    if (determinism_debug_log_globals.results_file_open)
    {
        if (level == _determinism_log_status_level_error)
        {
            file_write(&determinism_debug_log_globals.results_file, strlen(k_determinism_log_status_level_error_string), k_determinism_log_status_level_error_string);
        }
        file_write(&determinism_debug_log_globals.results_file, strlen(message), message);
    }
}

void determinism_log_compare_log_files(char const * file_path_1, char const * file_path_2)
{
    c_debug_output_path output_path;
    determinism_log_compare_log_files_with_result(file_path_1, file_path_2, output_path.get_path(k_determinism_log_results_file_path));
}

void determinism_log_compare_log_files_with_result(char const * file_path_1, char const * file_path_2, char const * results_file_path)
{
    csstrnzcpy(determinism_debug_log_globals.error_stack, "", NUMBEROF(determinism_debug_log_globals.error_stack));
    if (!determinism_log_open_results_file_for_writing(results_file_path))
    {
        static long event_category = -1;
        s_event_properties properties = { _event_warning, 0, event_category };
        c_event_wrapper event_wrapper(&properties);
        if (event_query(&properties))
        {
            long category = event_wrapper.process("failed to open results file '%s' to compare files", results_file_path);
            if (properties.category_index == -1)
            {
                event_store_category(category, &event_category);
            }
        }
    }
    else
    {
        determinism_log_compare_log_files_internal(file_path_1, file_path_2);
        determinism_log_close_results_file();
    }
}

bool determinism_log_open_results_file_for_writing(char const * file_path)
{
    determinism_debug_log_globals.error_stack_present = false;
    determinism_debug_log_globals.results_file_open = false;
    determinism_debug_log_globals.random_use_cache.clear();
    if (!file_reference_create_from_path(&determinism_debug_log_globals.results_file, file_path, false))
    {
        c_debug_output_path debug_path;
        static long event_category = -1;
        s_event_properties properties = { _event_warning, 0, event_category };
        c_event_wrapper event_wrapper(&properties);
        if (event_query(&properties))
        {
            long category = event_wrapper.process("failed to create file reference %s for determinism log file comparison", debug_path.get_path(k_determinism_log_results_file_path));
            if (properties.category_index == -1)
            {
                event_store_category(category, &event_category);
            }
        }
    }
    else
    {
        unsigned long error_code = 0;
        if (!file_create(&determinism_debug_log_globals.results_file) ||
            !file_open(&determinism_debug_log_globals.results_file, 2, &error_code))
        {
            c_debug_output_path debug_path;
            static long event_category = -1;
            s_event_properties properties = { _event_warning, 0, event_category };
            c_event_wrapper event_wrapper(&properties);
            if (event_query(&properties))
            {
                long category = event_wrapper.process("failed to open %s for determinism log file comparison", debug_path.get_path(k_determinism_log_results_file_path));
                if (properties.category_index == -1)
                {
                    event_store_category(category, &event_category);
                }
            }
        }
        else
        {
            determinism_debug_log_globals.results_file_open = true;
        }
    }

    return determinism_debug_log_globals.results_file_open;
}

void determinism_log_close_results_file(void)
{
    if (determinism_debug_log_globals.results_file_open)
    {
        file_close(&determinism_debug_log_globals.results_file);
    }
    determinism_debug_log_globals.results_file_open = false;
}

void determinism_log_compare_log_files_internal(char const * file_path_1, char const * file_path_2)
{
    long sample_count = 0;
    long last_game_time = 0;
    if (!determinism_log_open_dump_file_for_reading(_determinism_debug_log_file_1, file_path_1))
    {
        determinism_log_status(_determinism_log_status_level_error, "failed to open determinism log file %s...", file_path_1);
    }
    else if (!determinism_log_open_dump_file_for_reading(_determinism_debug_log_file_2, file_path_2))
    {
        determinism_log_status(_determinism_log_status_level_error, "failed to open determinism log file %s...", file_path_2);
    }
    else
    {
        bool verified = determinism_log_verify_file_headers(file_path_1, file_path_2);
        if (!verified)
        {
            determinism_log_status(_determinism_log_status_level_error, "failed to verify file headers...");
            goto done_comparing;
        }
        else
        {
            bool done = false;
            determinism_log_status(_determinism_log_status_level_message, "comparing %s and %s...", file_path_1, file_path_2);
            while (!done)
            {
                s_determinism_log_sample_header header_1 = { 0 };
                s_determinism_log_sample_header header_2 = { 0 };
                long offset_1 = determinism_log_get_position(_determinism_debug_log_file_1);
                long offset_2 = determinism_log_get_position(_determinism_debug_log_file_2);
                if (!determinism_log_read_dump_file_data(_determinism_debug_log_file_1, sizeof(s_determinism_log_sample_header), &header_1))
                {
                    determinism_log_status(_determinism_log_status_level_error, "failed to read sample header from %s", file_path_1);
                    goto done_comparing;
                }
                else if (!determinism_log_read_dump_file_data(_determinism_debug_log_file_2, sizeof(s_determinism_log_sample_header), &header_2))
                {
                    determinism_log_status(_determinism_log_status_level_error, "failed to read sample header from %s", file_path_2);
                    goto done_comparing;
                }
                else
                {
                    if (!determinism_log_compare_sample_headers(&header_1, &header_2))
                    {
                        determinism_log_status(_determinism_log_status_level_error, "sample headers mismatch...");
                        if (header_1.sample_type == _determinism_sample_type_random_usage ||
                            header_2.sample_type == _determinism_sample_type_random_usage)
                        {
                            determinism_log_status(_determinism_log_status_level_error, "attempting resynch of randoms...");
                            while (header_1.sample_type == _determinism_sample_type_random_usage)
                            {
                                s_random_seed_use random_use = { 0 };
                                if (!determinism_log_read_dump_file_data(_determinism_debug_log_file_1, sizeof(s_random_seed_use), &random_use))
                                {
                                    determinism_log_status(_determinism_log_status_level_error, "failed to read random use data for file 1 during random resynch");
                                }
                                else if (!determinism_log_read_dump_file_data(_determinism_debug_log_file_1, sizeof(s_determinism_log_sample_header), &header_1))
                                {
                                    determinism_log_status(_determinism_log_status_level_error, "failed to read sample header data for file 1 during random resynch");
                                }
                            }
                            while (header_2.sample_type == _determinism_sample_type_random_usage)
                            {
                                s_random_seed_use random_use = { 0 };
                                if (!determinism_log_read_dump_file_data(_determinism_debug_log_file_2, sizeof(s_random_seed_use), &random_use))
                                {
                                    determinism_log_status(_determinism_log_status_level_error, "failed to read random use data for file 2 during random resynch");
                                }
                                else if (!determinism_log_read_dump_file_data(_determinism_debug_log_file_2, sizeof(s_determinism_log_sample_header), &header_2))
                                {
                                    determinism_log_status(_determinism_log_status_level_error, "failed to read sample header data for file 2 during random resynch");
                                }
                            }
                            determinism_log_status(_determinism_log_status_level_error, "random resynch done");
                            if (!determinism_log_compare_sample_headers(&header_1, &header_2))
                            {
                                determinism_log_write_comparison_file(file_path_1, _determinism_debug_log_file_1, offset_1);
                                determinism_log_write_comparison_file(file_path_2, _determinism_debug_log_file_2, offset_2);
                                goto done_comparing;
                            }
                        }
                        else
                        {
                            determinism_log_write_comparison_file(file_path_1, _determinism_debug_log_file_1, offset_1);
                            determinism_log_write_comparison_file(file_path_2, _determinism_debug_log_file_2, offset_2);
                            goto done_comparing;
                        }
                    }

                    if (header_1.sample_type == _determinism_sample_type_game_end)
                    {
                        determinism_log_status(_determinism_log_status_level_message, "determinism log %s ended (GAME END)", file_path_1);
                        goto done_comparing;
                    }
                    else if (header_2.sample_type == _determinism_sample_type_game_end)
                    {
                        determinism_log_status(_determinism_log_status_level_message, "determinism log %s ended (GAME END)", file_path_2);
                        goto done_comparing;
                    }

                    {
                        bool match = false;
                        switch (header_1.sample_type)
                        {
                        case _determinism_sample_type_checkpoint:
                            match = determinism_log_read_checkpoint(file_path_1, file_path_2, &header_1);
                            break;
                        case _determinism_sample_type_random_usage:
                            match = determinism_log_read_random_usage(file_path_1, file_path_2, &header_1);
                            break;
                        case _determinism_sample_type_trace:
                            match = determinism_log_read_trace(file_path_1, file_path_2, &header_1);
                            break;
                        case _determinism_sample_type_havok_memory:
                            match = determinism_log_read_havok_memory(file_path_1, file_path_2, &header_1);
                            break;
                        case _determinism_sample_type_zone_state:
                            match = determinism_log_read_zone_state(file_path_1, file_path_2, &header_1);
                            break;
                        case _determinism_sample_type_cheats:
                            match = determinism_log_read_cheats(file_path_1, file_path_2, &header_1);
                            break;
                        default:
                            halt_tag_debug_untracked_jul_11_2011(372, "unreachable");
                            break;
                        }

                        if (!match)
                        {
                            determinism_log_write_comparison_file(file_path_1, _determinism_debug_log_file_1, offset_1);
                            determinism_log_write_comparison_file(file_path_2, _determinism_debug_log_file_2, offset_2);
                            goto done_comparing;
                        }
                        else
                        {
                            sample_count++;
                            last_game_time = header_1.game_time;
                        }
                    }
                }
            }
        }
    }

done_comparing:
    determinism_log_close_dump_file(_determinism_debug_log_file_1);
    determinism_log_close_dump_file(_determinism_debug_log_file_2);
    determinism_log_status(
        _determinism_log_status_level_message,
        "finished comparing %s and %s with %d samples compared (last game time %d [%f seconds])",
        file_path_1,
        file_path_2,
        sample_count,
        last_game_time,
        game_ticks_to_seconds((float)last_game_time));
    if (determinism_debug_log_globals.error_stack_present)
    {
        determinism_log_status(_determinism_log_status_level_message, "\r\n");
        determinism_log_status(_determinism_log_status_level_message, "### COMPARISION ERROR STACK BEGIN");
        determinism_log_status(_determinism_log_status_level_message, "%s", determinism_debug_log_globals.error_stack);
        determinism_log_status(_determinism_log_status_level_message, "### COMPARISION ERROR STACK END");
        determinism_log_dump_random_use_cache();
    }
}

bool determinism_log_open_dump_file_for_reading(e_determinism_debug_log log, char const * file_path)
{
    bool success = false;
    assert_tag_debug_untracked_jul_11_2011(423, file_path);
    determinism_debug_log_async_globals.files[log].allocate_storage(g_heap_allocation, 0x8000);
    success = determinism_debug_log_async_globals.files[log].open_file(file_path, _async_buffer_file_access_read, _async_buffer_disposition_open_existing);
    return success;
}

long determinism_log_get_position(e_determinism_debug_log log)
{
    long position = NONE;
    position = determinism_debug_log_async_globals.files[log].get_position();
    return position;
}

bool determinism_log_read_dump_file_data(e_determinism_debug_log log, long size, void * destination)
{
    long bytes_read = 0;
    bool success = false;
    assert_tag_debug_untracked_jul_11_2011(449, destination!=NULL);
    if (size > 0)
    {
        determinism_debug_log_async_globals.files[log].read(destination, size, &bytes_read);
        success = (size == bytes_read);
    }
    return success;
}

void determinism_log_close_dump_file(e_determinism_debug_log log)
{
    determinism_debug_log_async_globals.files[log].close_file();
    determinism_debug_log_async_globals.files[log].release_storage(g_heap_allocation);
}

bool determinism_log_verify_file_headers(char const * file_path_1, char const * file_path_2)
{
    bool success = false;
    char file_header_1[32] = { 0 };
    char file_header_2[32] = { 0 };
    assert_tag_debug_untracked_jul_11_2011(476, file_path_1);
    assert_tag_debug_untracked_jul_11_2011(477, file_path_2);

    if (!determinism_log_read_dump_file_data(_determinism_debug_log_file_1, 32, file_header_1))
    {
        determinism_log_status(_determinism_log_status_level_error, "failed to read file header from %s", file_path_1);
    }
    else if (!determinism_log_read_dump_file_data(_determinism_debug_log_file_2, 32, file_header_2))
    {
        determinism_log_status(_determinism_log_status_level_error, "failed to read file header from %s", file_path_2);
    }
    else if (strncmp(file_header_1, file_header_2, 32) != 0)
    {
        determinism_log_status(_determinism_log_status_level_error, "version mismatch (%s)!=(%s)", file_header_1, file_header_2);
    }
    else if (version_is_tracked_build() && strncmp(file_header_1, version_get_build_string(), 32) != 0)
    {
        determinism_log_status(_determinism_log_status_level_error, "file versions do not match tool (%s)!=(%s)", file_header_1, version_get_build_string());
    }
    else
    {
        success = true;
    }
    return success;
}

bool determinism_log_compare_sample_headers(s_determinism_log_sample_header const * sample_header_1, s_determinism_log_sample_header const * sample_header_2)
{
    bool match = false;
    assert_tag_debug_untracked_jul_11_2011(681, sample_header_1);
    assert_tag_debug_untracked_jul_11_2011(682, sample_header_2);

    long header_time_1 = sample_header_1->game_time;
    long header_time_2 = sample_header_2->game_time;
    if (header_time_1 != header_time_2)
    {
        determinism_log_status(_determinism_log_status_level_message, "Sample time mismatch [%d != %d]... Attempting to resynch files", header_time_1, header_time_2);
        if (header_time_1 > header_time_2)
        {
            sample_header_2 = determinism_log_fast_forward_to_game_time(_determinism_debug_log_file_2, sample_header_2, sample_header_1);
        }
        else
        {
            sample_header_1 = determinism_log_fast_forward_to_game_time(_determinism_debug_log_file_1, sample_header_1, sample_header_2);
        }
        if (sample_header_1 && sample_header_2)
        {
            header_time_1 = sample_header_1->game_time;
            header_time_2 = sample_header_2->game_time;
            if (header_time_1 != header_time_2)
            {
                determinism_log_status(_determinism_log_status_level_error, "Sample time mismatch could not be resolved... Are you comparing relevant log files?");
            }
            else
            {
                determinism_log_status(_determinism_log_status_level_message, "SUCCESS! Continuing comparison from sample time [%d]...", header_time_1);
            }
        }
        else
        {
            return false;
        }
    }

    match = (memcmp(sample_header_1, sample_header_2, sizeof(s_determinism_log_sample_header)) == 0);
    if (!match)
    {
        if (sample_header_1->sample_type != sample_header_2->sample_type)
        {
            determinism_log_status(_determinism_log_status_level_error, "sample type differs [%d != %d]", sample_header_1->sample_type, sample_header_2->sample_type);
        }
        if (sample_header_1->game_time != sample_header_2->game_time)
        {
            determinism_log_status(_determinism_log_status_level_error, "game time differs [%d != %d]", sample_header_1->game_time, sample_header_2->game_time);
        }
        if (sample_header_1->random_seed != sample_header_2->random_seed)
        {
            determinism_log_status(_determinism_log_status_level_error, "random seed differs [0x%8X != 0x%8X]", sample_header_1->random_seed, sample_header_2->random_seed);
            match = true;
        }
    }
    return match;
}

s_determinism_log_sample_header const * determinism_log_fast_forward_to_game_time(e_determinism_debug_log log, s_determinism_log_sample_header const * current_sample, s_determinism_log_sample_header const * target_sample)
{
    s_determinism_log_sample_header * sample = const_cast<s_determinism_log_sample_header *>(current_sample);
    while (sample->game_time <= target_sample->game_time)
    {
        if (sample->sample_type == target_sample->sample_type && sample->game_time == target_sample->game_time)
        {
            break;
        }

        switch (sample->sample_type)
        {
        case _determinism_sample_type_checkpoint:
            {
                long consumer_count = 0;
                if (!determinism_log_read_dump_file_data(log, sizeof(consumer_count), &consumer_count))
                {
                    determinism_log_status(_determinism_log_status_level_error, "failed to read consumer count while fast forwarding- ran out of file?");
                }
                else if (consumer_count < 0 || consumer_count > k_game_state_consumer_registration_list_count)
                {
                    determinism_log_status(_determinism_log_status_level_error, "consumer count read is invalid while fast forwarding- ran out of file?");
                }
                else
                {
                    for (long consumer_index = 0; consumer_index < consumer_count; consumer_index++)
                    {
                        s_determinism_consumer_header consumer_header = { 0 };
                        if (!determinism_log_read_dump_file_data(log, sizeof(s_determinism_consumer_header), &consumer_header))
                        {
                            determinism_log_status(_determinism_log_status_level_error, "could read consumer header while fast forwarding- ran out of file?");
                        }
                        else if (!determinism_debug_manager_consumer_index_valid(consumer_header.consumer_index))
                        {
                            determinism_log_status(_determinism_log_status_level_error, "consumer header has invalid consumer index while fast forwarding- ran out of file?");
                        }
                        else
                        {
                            switch (consumer_header.sample_level)
                            {
                            case _determinism_checkpoint_sample_level_consumer_checksum:
                                break;
                            case _determinism_checkpoint_sample_level_item_checksum:
                            case _determinism_checkpoint_sample_level_full:
                                {
                                    s_consumer_item item;
                                    for (long item_index = 0; item_index < consumer_header.item_change_count; item_index++)
                                    {
                                        if (!determinism_log_read_dump_file_data(log, 12, &item))
                                        {
                                            determinism_log_status(_determinism_log_status_level_error, "bad consumer item header while fast forwarding- ran out of file?");
                                        }
                                        else if (consumer_header.sample_level == _determinism_checkpoint_sample_level_full)
                                        {
                                            if (!determinism_log_read_dump_file_data(log, item.size, item.data))
                                            {
                                                determinism_log_status(_determinism_log_status_level_error, "bad consumer item data while fast forwarding- ran out of file?");
                                            }
                                        }
                                    }
                                }
                                break;
                            default:
                                break;
                            }
                        }
                    }
                }
            }
            break;
        case _determinism_sample_type_random_usage:
            {
                s_random_seed_use random_use = { 0 };
                if (!determinism_log_read_dump_file_data(log, sizeof(s_random_seed_use), &random_use))
                {
                    determinism_log_status(_determinism_log_status_level_error, "failed to read random use while fast forwarding - ran out of file?");
                }
            }
            break;
        case _determinism_sample_type_trace:
            {
                s_determinism_trace_sample trace = { 0 };
                unsigned char payload[10240];
                if (!determinism_log_read_dump_file_data(log, sizeof(s_determinism_trace_sample), &trace))
                {
                    determinism_log_status(_determinism_log_status_level_error, "failed to read trace header while fast forwarding - ran out of file?");
                }
                else if (!determinism_log_read_dump_file_data(log, trace.size, payload))
                {
                    determinism_log_status(_determinism_log_status_level_error, "failed to read payload for trace %s while fast forwarding- ran out of file?", trace.description);
                }
            }
            break;
        case _determinism_sample_type_havok_memory:
            {
                s_determinism_havok_memory_sample havok_memory = { 0 };
                if (!determinism_log_read_dump_file_data(log, sizeof(s_determinism_havok_memory_sample), &havok_memory))
                {
                    determinism_log_status(_determinism_log_status_level_error, "failed to read havok memory chunk while fast forwarding - ran out of file?");
                }
            }
            break;
        case _determinism_sample_type_zone_state:
            {
                s_scenario_zone_state zone_state = { 0 };
                if (!determinism_log_read_dump_file_data(log, sizeof(s_scenario_zone_state), &zone_state))
                {
                    determinism_log_status(_determinism_log_status_level_error, "failed to read zone state chunk while fast forwarding - ran out of file?");
                }
            }
            break;
        case _determinism_sample_type_cheats:
            {
                long cheats = 0;
                if (!determinism_log_read_dump_file_data(log, sizeof(cheats), &cheats))
                {
                    determinism_log_status(_determinism_log_status_level_error, "failed to read cheats while fast forwarding - ran out of file?");
                }
            }
            break;
        case _determinism_sample_type_game_end:
            determinism_log_status(_determinism_log_status_level_error, "found end of game chunk while fast forwarding - ran out of file? Last sample read [%d]", sample->game_time);
            break;
        default:
            determinism_log_status(_determinism_log_status_level_error, "found unknown sample type - probably not reading some sample type properly?");
            assert_tag_debug_untracked_jul_11_2011(653, 0);
            break;
        }

        if (!determinism_log_read_dump_file_data(log, sizeof(s_determinism_log_sample_header), sample))
        {
            determinism_log_status(_determinism_log_status_level_error, "cannot read the next header while fast forwarding - ran out of file?");
            break;
        }
    }

    if (sample->game_time != target_sample->game_time || sample->sample_type != target_sample->sample_type)
    {
        determinism_log_status(_determinism_log_status_level_error, "could not match game time in two submitted comparison files!!!!");
        sample = NULL;
    }
    return sample;
}

bool determinism_log_read_checkpoint(char const * file_path_1, char const * file_path_2, s_determinism_log_sample_header const * sample_header)
{
    bool success = false;
    bool mismatch = false;
    long num_1 = 0;
    long num_2 = 0;

    if (!determinism_log_read_dump_file_data(_determinism_debug_log_file_1, sizeof(long), &num_1))
    {
        determinism_log_status(_determinism_log_status_level_error, "failed to read consumer count from %s", file_path_1);
        goto done;
    }
    else if (!determinism_log_read_dump_file_data(_determinism_debug_log_file_2, sizeof(long), &num_2))
    {
        determinism_log_status(_determinism_log_status_level_error, "failed to read consumer count from %s", file_path_2);
        goto done;
    }
    else if (num_1 < 0 || num_1 > k_game_state_consumer_registration_list_count)
    {
        determinism_log_status(_determinism_log_status_level_error, "bad consumer count from %s [%d]", file_path_1, num_1);
        goto done;
    }
    else if (num_2 < 0 || num_2 > k_game_state_consumer_registration_list_count)
    {
        determinism_log_status(_determinism_log_status_level_error, "bad consumer count from %s [%d]", file_path_2, num_2);
        goto done;
    }
    else if (num_1 != num_2)
    {
        determinism_log_status(_determinism_log_status_level_error, "consumer count mismatch [%d != %d]", num_1, num_2);
        goto done;
    }
    else
    {
        for (long consumer_index = 0; consumer_index < num_1; consumer_index++)
        {
            s_determinism_consumer_header consumer_header_1 = { 0 };
            s_determinism_consumer_header consumer_header_2 = { 0 };
            if (!determinism_log_read_dump_file_data(_determinism_debug_log_file_1, sizeof(s_determinism_consumer_header), &consumer_header_1))
            {
                determinism_log_status(_determinism_log_status_level_error, "failed to read consumer header from %s", file_path_1);
                goto done;
            }
            else if (!determinism_log_read_dump_file_data(_determinism_debug_log_file_2, sizeof(s_determinism_consumer_header), &consumer_header_2))
            {
                determinism_log_status(_determinism_log_status_level_error, "failed to read consumer header from %s", file_path_2);
                goto done;
            }
            else if (!determinism_debug_manager_consumer_index_valid(consumer_header_1.consumer_index))
            {
                determinism_log_status(_determinism_log_status_level_error, "consumer header from %s has bad consumer index %d", file_path_1, consumer_header_1.consumer_index);
                goto done;
            }
            else if (!determinism_debug_manager_consumer_index_valid(consumer_header_2.consumer_index))
            {
                determinism_log_status(_determinism_log_status_level_error, "consumer header from %s has bad consumer index %d", file_path_2, consumer_header_2.consumer_index);
                goto done;
            }
            else
            {
                e_consumer_header_comparison_result result = determinism_log_compare_consumer_headers(&consumer_header_1, &consumer_header_2);
                if (result == _consumer_header_comparison_fatal_mismatch)
                {
                    determinism_log_status(_determinism_log_status_level_error, "fatal consumer header mismatch, can't continue...");
                    goto done;
                }
                if (result == _consumer_header_comparison_item_change_count_mismatch)
                {
                    if (get_determinism_debug_manager()->mismatched_item_index != NONE)
                    {
                        switch (consumer_header_1.sample_level)
                        {
                        case _determinism_checkpoint_sample_level_item_checksum:
                        case _determinism_checkpoint_sample_level_full:
                            {
                                s_consumer_item item_1;
                                s_consumer_item item_2;
                                for (long i = 0; i < consumer_header_1.item_change_count; i++)
                                {
                                    if (!determinism_log_read_checkpoint_consumer_item(file_path_1, _determinism_debug_log_file_1, &consumer_header_1, &item_1))
                                    {
                                        determinism_log_status(_determinism_log_status_level_error, "failed to read consumer item from %s", file_path_1);
                                        goto done;
                                    }
                                    if (!determinism_log_read_checkpoint_consumer_item(file_path_2, _determinism_debug_log_file_2, &consumer_header_2, &item_2))
                                    {
                                        determinism_log_status(_determinism_log_status_level_error, "failed to read consumer item from %s", file_path_2);
                                        goto done;
                                    }
                                    if (item_1.item_index == get_determinism_debug_manager()->mismatched_item_index)
                                    {
                                        c_game_state_consumer_interface * consumer = determinism_debug_manager_get_consumer_interface(consumer_header_1.consumer_index);
                                        if (!consumer)
                                        {
                                            determinism_log_status(_determinism_log_status_level_error, "failed to get consumer interface for consumer index %d", consumer_header_1.consumer_index);
                                            goto done;
                                        }
                                        if (get_determinism_debug_manager()->mismatched_item_size == 0 ||
                                            get_determinism_debug_manager()->mismatched_item_size != item_1.size)
                                        {
                                            determinism_log_status(_determinism_log_status_level_error, "Unable to determine cause of item mismatch. Please include ALL DDM's in bug report, so we can debug this further.");
                                            goto done;
                                        }
                                        consumer->compare_items(item_1.item_index, item_1.size, item_1.data, get_determinism_debug_manager()->mismatched_item_index, get_determinism_debug_manager()->mismatched_item_size, get_determinism_debug_manager()->mismatched_item_data);
                                        break;
                                    }
                                    else if (item_2.item_index == get_determinism_debug_manager()->mismatched_item_index)
                                    {
                                        c_game_state_consumer_interface * consumer = determinism_debug_manager_get_consumer_interface(consumer_header_2.consumer_index);
                                        if (!consumer)
                                        {
                                            determinism_log_status(_determinism_log_status_level_error, "failed to get consumer interface for consumer index %d", consumer_header_2.consumer_index);
                                            goto done;
                                        }
                                        if (get_determinism_debug_manager()->mismatched_item_size == 0 ||
                                            get_determinism_debug_manager()->mismatched_item_size != item_2.size)
                                        {
                                            determinism_log_status(_determinism_log_status_level_error, "Unable to determine cause of item mismatch. Please include ALL DDM's in bug report, so we can debug this further.");
                                            goto done;
                                        }
                                        consumer->compare_items(item_2.item_index, item_2.size, item_2.data, get_determinism_debug_manager()->mismatched_item_index, get_determinism_debug_manager()->mismatched_item_size, get_determinism_debug_manager()->mismatched_item_data);
                                        break;
                                    }
                                    else
                                    {
                                        determinism_log_compare_checkpoint_consumer_items(&consumer_header_1, &consumer_header_1, &item_1, &item_1);
                                    }
                                }
                            }
                            break;
                        }
                    }
                    else
                    {
                        determinism_log_find_mismatched_item_and_display_instructions(file_path_1, file_path_2, &consumer_header_1, &consumer_header_2);
                    }
                    goto done;
                }
                else
                {
                    switch (consumer_header_1.sample_level)
                    {
                    case _determinism_checkpoint_sample_level_consumer_checksum:
                        if (result != _consumer_header_comparison_match)
                        {
                            mismatch = true;
                        }
                        break;
                    case _determinism_checkpoint_sample_level_item_checksum:
                    case _determinism_checkpoint_sample_level_full:
                        {
                            s_consumer_item item_1;
                            s_consumer_item item_2;
                            for (long i = 0; i < consumer_header_1.item_change_count; i++)
                            {
                                if (!determinism_log_read_checkpoint_consumer_item(file_path_1, _determinism_debug_log_file_1, &consumer_header_1, &item_1))
                                {
                                    determinism_log_status(_determinism_log_status_level_error, "failed to read consumer item from %s", file_path_1);
                                    goto done;
                                }
                                if (!determinism_log_read_checkpoint_consumer_item(file_path_2, _determinism_debug_log_file_2, &consumer_header_2, &item_2))
                                {
                                    determinism_log_status(_determinism_log_status_level_error, "failed to read consumer item from %s", file_path_2);
                                    goto done;
                                }
                                if (!determinism_log_compare_checkpoint_consumer_items(&consumer_header_1, &consumer_header_2, &item_1, &item_2))
                                {
                                    mismatch = true;
                                }
                            }
                        }
                        break;
                    }
                }
            }
        }
    }
    success = !mismatch;
done:
    return success;
}

void determinism_log_find_mismatched_item_and_display_instructions(char const * file_path_1, char const * file_path_2, s_determinism_consumer_header const * consumer_header_1, s_determinism_consumer_header const * consumer_header_2)
{
    char const * consumer_name = determinism_debug_manager_consumer_get_name(consumer_header_1->consumer_index);
    long mismatched_index = NONE;
    if (consumer_header_1->sample_level == consumer_header_2->sample_level)
    {
        switch (consumer_header_1->sample_level)
        {
        case _determinism_checkpoint_sample_level_item_checksum:
        case _determinism_checkpoint_sample_level_full:
            {
                long prev_item_1 = NONE;
                long prev_item_2 = NONE;
                {
                    s_consumer_item item_1;
                    s_consumer_item item_2;
                    for (long item_index = 0; item_index < consumer_header_1->item_change_count; item_index++)
                    {
                        if (!determinism_log_read_checkpoint_consumer_item(file_path_1, _determinism_debug_log_file_1, consumer_header_1, &item_1))
                        {
                            determinism_log_status(_determinism_log_status_level_error, "failed to read consumer item from %s", file_path_1);
                            break;
                        }
                        if (!determinism_log_read_checkpoint_consumer_item(file_path_2, _determinism_debug_log_file_2, consumer_header_2, &item_2))
                        {
                            determinism_log_status(_determinism_log_status_level_error, "failed to read consumer item from %s", file_path_2);
                            break;
                        }
                        if (item_1.item_index != item_2.item_index)
                        {
                            if (prev_item_1 == NONE)
                            {
                                prev_item_1 = item_1.item_index;
                                prev_item_2 = item_2.item_index;
                            }
                            else
                            {
                                if (item_1.item_index == prev_item_1 || item_2.item_index == prev_item_1)
                                {
                                    mismatched_index = prev_item_2;
                                }
                                else
                                {
                                    mismatched_index = prev_item_1;
                                }
                                break;
                            }
                        }
                    }
                }
            }
            break;
        }
    }

    if (mismatched_index != NONE)
    {
        if (consumer_header_1->sample_level == consumer_header_2->sample_level)
        {
            determinism_log_status(_determinism_log_status_level_error, "consumer header %s: item index %d is a mismatched object. Please re-run the comparison so we can generate more info about this object", consumer_name, mismatched_index);
            get_determinism_debug_manager()->mismatched_item_index = mismatched_index;
        }
        else
        {
            determinism_log_status(_determinism_log_status_level_error, "Sample type mismatch [%d!=%d]. Make sure the same determinism commands are enabled for both live and film, or client and host.", consumer_name, mismatched_index);
        }
    }
}

void determinism_log_dump_random_use_cache(void)
{
    determinism_log_status(_determinism_log_status_level_message, "### RANDOM USE DUMP");
    for (long element_index = determinism_debug_log_globals.random_use_cache.first_element();
        element_index != NONE;
        element_index = determinism_debug_log_globals.random_use_cache.next_element(element_index))
    {
        s_random_seed_use_cache_element & element = determinism_debug_log_globals.random_use_cache.get_element(element_index);
        determinism_log_display_random_usage(&element.use, element.game_time);
    }
}

void determinism_log_display_random_usage(s_random_seed_use const * random_use, long game_time)
{
    determinism_log_status(
        _determinism_log_status_level_error,
        "[%d] random usage: seed %d type %s purpose %s file %s line %d",
        game_time,
        random_use->seed,
        random_use->type,
        random_use->purpose,
        random_use->source_file,
        random_use->line);
}

bool determinism_log_read_random_usage(char const * file_path_1, char const * file_path_2, s_determinism_log_sample_header const * sample_header)
{
    bool succeeded = false;
    s_random_seed_use sample_1 = { 0 };
    s_random_seed_use sample_2 = { 0 };
    if (!determinism_log_read_dump_file_data(_determinism_debug_log_file_1, sizeof(s_random_seed_use), &sample_1))
    {
        determinism_log_status(_determinism_log_status_level_error, "failed to read random use from %s", file_path_1);
        goto done;
    }
    else if (!determinism_log_read_dump_file_data(_determinism_debug_log_file_2, sizeof(s_random_seed_use), &sample_2))
    {
        determinism_log_status(_determinism_log_status_level_error, "failed to read random use from %s", file_path_2);
        goto done;
    }
    else
    {
        succeeded = (memcmp(&sample_1, &sample_2, sizeof(s_random_seed_use)) == 0);
        if (!succeeded)
        {
            bool seed_differ = (sample_1.seed != sample_2.seed);
            determinism_log_status(_determinism_log_status_level_error, "random usage: seed %s, %d %s %d", seed_differ ? "mismatch" : "match", sample_1.seed, seed_differ ? "!=" : "=", sample_2.seed);

            bool type_mismatch = (strncmp(sample_1.type, sample_2.type, 32) != 0);
            determinism_log_status(_determinism_log_status_level_error, "random usage: type %s, %s %s %s", type_mismatch ? "mismatch" : "match", sample_1.type, type_mismatch ? "!=" : "=", sample_2.type);

            bool purpose_differ = (strncmp(sample_1.purpose, sample_2.purpose, 32) != 0);
            determinism_log_status(_determinism_log_status_level_error, "random usage: purpose %s, %s %s %s", purpose_differ ? "mismatch" : "match", sample_1.purpose, purpose_differ ? "!=" : "=", sample_2.purpose);

            bool file_mismatch = (strncmp(sample_1.source_file, sample_2.source_file, 32) != 0);
            determinism_log_status(_determinism_log_status_level_error, "random usage: source file %s, %s %s %s", file_mismatch ? "mismatch" : "match", sample_1.source_file, file_mismatch ? "!=" : "=", sample_2.source_file);

            bool bad_line = (sample_1.line != sample_2.line);
            determinism_log_status(_determinism_log_status_level_error, "random usage: line %s, %d %s %d", bad_line ? "mismatch" : "match", sample_1.line, bad_line ? "!=" : "=", sample_2.line);

            succeeded = true;
        }
        else
        {
            determinism_log_cache_random_usage(&sample_1, sample_header->game_time);
        }
    }
done:
    return succeeded;
}

void determinism_log_cache_random_usage(s_random_seed_use const * random_use, long game_time)
{
    if (determinism_debug_log_globals.random_use_cache.full())
    {
        determinism_debug_log_globals.random_use_cache.remove_element();
    }
    long element_index = determinism_debug_log_globals.random_use_cache.add_element();
    s_random_seed_use_cache_element * entry = &determinism_debug_log_globals.random_use_cache.get_element(element_index);
    entry->use = *random_use;
    entry->game_time = game_time;
}

bool determinism_log_read_trace(char const * file_path_1, char const * file_path_2, s_determinism_log_sample_header const * sample_header)
{
    bool success = false;
    s_determinism_trace_sample trace_1 = { 0 };
    s_determinism_trace_sample trace_2 = { 0 };
    unsigned char trace_1_payload[10240];
    unsigned char trace_2_payload[10240];

    if (!determinism_log_read_dump_file_data(_determinism_debug_log_file_1, sizeof(s_determinism_trace_sample), &trace_1))
    {
        determinism_log_status(_determinism_log_status_level_error, "failed to read trace use from %s", file_path_1);
        goto done;
    }
    if (!determinism_log_read_dump_file_data(_determinism_debug_log_file_2, sizeof(s_determinism_trace_sample), &trace_2))
    {
        determinism_log_status(_determinism_log_status_level_error, "failed to read trace use from %s", file_path_2);
        goto done;
    }
    if (!determinism_log_read_dump_file_data(_determinism_debug_log_file_1, trace_1.size, trace_1_payload))
    {
        determinism_log_status(_determinism_log_status_level_error, "failed to read trace payload use from %s (%s) (%d bytes)", file_path_1, trace_1.description, trace_1.size);
        goto done;
    }
    if (!determinism_log_read_dump_file_data(_determinism_debug_log_file_2, trace_2.size, trace_2_payload))
    {
        determinism_log_status(_determinism_log_status_level_error, "failed to read trace payload use from %s (%s) (%d bytes)", file_path_2, trace_2.description, trace_2.size);
        goto done;
    }
    else
    {
        success = (memcmp(&trace_1, &trace_2, sizeof(s_determinism_trace_sample)) == 0);
        if (!success)
        {
            if (strncmp(trace_1.description, trace_2.description, 32) != 0)
            {
                determinism_log_status(_determinism_log_status_level_error, "trace: description mismatch %s != %s", trace_1.description, trace_2.description);
                goto done;
            }
            if (trace_1.size != trace_2.size)
            {
                determinism_log_status(_determinism_log_status_level_error, "trace: size mismatch %d != %d (%s)", trace_1.size, trace_2.size, trace_1.description);
                goto done;
            }
        }

        success = (memcmp(trace_1_payload, trace_2_payload, trace_1.size) == 0);
        if (!success)
        {
            assert_tag_debug_untracked_jul_11_2011(1273, VALID_COUNT(trace_1.size, NUMBEROF(trace_1_payload)));
            for (long i = 0; i < trace_1.size; i++)
            {
                if (trace_1_payload[i] != trace_2_payload[i])
                {
                    determinism_log_status(_determinism_log_status_level_error, "trace: payloads differ [byte %d address %p] %s", i, &trace_1_payload[i], trace_1.description);
                }
            }
        }
    }
done:
    return success;
}

bool determinism_log_read_zone_state(char const * file_path_1, char const * file_path_2, s_determinism_log_sample_header const * sample_header)
{
    bool succeeded = false;
    s_scenario_zone_state sample_1 = { 0 };
    s_scenario_zone_state sample_2 = { 0 };
    assert_tag_debug_untracked_jul_11_2011(1301, file_path_1);
    assert_tag_debug_untracked_jul_11_2011(1302, file_path_2);
    assert_tag_debug_untracked_jul_11_2011(1303, sample_header);

    if (!determinism_log_read_dump_file_data(_determinism_debug_log_file_1, sizeof(s_scenario_zone_state), &sample_1))
    {
        determinism_log_status(_determinism_log_status_level_error, "failed to read zone set from %s", file_path_1);
        goto done;
    }
    if (!determinism_log_read_dump_file_data(_determinism_debug_log_file_2, sizeof(s_scenario_zone_state), &sample_2))
    {
        determinism_log_status(_determinism_log_status_level_error, "failed to read zone set from %s", file_path_2);
        goto done;
    }
    succeeded = determinism_log_compare_zone_state(&sample_1, &sample_2);
done:
    return succeeded;
}

bool determinism_log_read_havok_memory(char const * file_path_1, char const * file_path_2, s_determinism_log_sample_header const * sample_header)
{
    bool succeeded = false;
    s_determinism_havok_memory_sample sample_1 = { 0 };
    s_determinism_havok_memory_sample sample_2 = { 0 };
    assert_tag_debug_untracked_jul_11_2011(1332, file_path_1);
    assert_tag_debug_untracked_jul_11_2011(1333, file_path_2);
    assert_tag_debug_untracked_jul_11_2011(1334, sample_header);

    if (!determinism_log_read_dump_file_data(_determinism_debug_log_file_1, sizeof(s_determinism_havok_memory_sample), &sample_1))
    {
        determinism_log_status(_determinism_log_status_level_error, "failed to read havok memory use from %s", file_path_1);
        goto done;
    }
    if (!determinism_log_read_dump_file_data(_determinism_debug_log_file_2, sizeof(s_determinism_havok_memory_sample), &sample_2))
    {
        determinism_log_status(_determinism_log_status_level_error, "failed to read havok memory use from %s", file_path_2);
        goto done;
    }
    succeeded = determinism_log_compare_havok_memory(&sample_1, &sample_2);
done:
    return succeeded;
}

bool determinism_log_read_cheats(char const * file_path_1, char const * file_path_2, s_determinism_log_sample_header const * sample_header)
{
    bool succeeded = true;
    unsigned long cheats_1 = 0;
    unsigned long cheats_2 = 0;
    assert_tag_debug_untracked_jul_11_2011(1363, file_path_1);
    assert_tag_debug_untracked_jul_11_2011(1364, file_path_2);
    assert_tag_debug_untracked_jul_11_2011(1365, sample_header);

    if (!determinism_log_read_dump_file_data(_determinism_debug_log_file_1, sizeof(cheats_1), &cheats_1))
    {
        determinism_log_status(_determinism_log_status_level_error, "failed to read cheats from %s", file_path_1);
        goto done;
    }
    if (!determinism_log_read_dump_file_data(_determinism_debug_log_file_2, sizeof(cheats_2), &cheats_2))
    {
        determinism_log_status(_determinism_log_status_level_error, "failed to read cheats from %s", file_path_2);
        goto done;
    }
    if (cheats_1 != cheats_2)
    {
        determinism_log_status(_determinism_log_status_level_error, "cheats mismatch [0x%8X != 0x%8X]", cheats_1, cheats_2);
        succeeded = false;
    }
done:
    return succeeded;
}

bool determinism_log_compare_zone_state(s_scenario_zone_state * sample_1, s_scenario_zone_state * sample_2)
{
    bool match = false;
    assert_tag_debug_untracked_jul_11_2011(1395, sample_1);
    assert_tag_debug_untracked_jul_11_2011(1396, sample_2);
    match = (memcmp(sample_1, sample_2, sizeof(s_scenario_zone_state)) == 0);
    if (!match)
    {
        determinism_log_status(_determinism_log_status_level_error, "zone set mismatch");
        for (unsigned long i = 0; i < sizeof(s_scenario_zone_state); i++)
        {
            if (reinterpret_cast<unsigned char const *>(sample_1)[i] != reinterpret_cast<unsigned char const *>(sample_2)[i])
            {
                determinism_log_status(_determinism_log_status_level_error, "zone state offset %p", &reinterpret_cast<unsigned char const *>(sample_1)[i]);
                static long event_category = -1;
                s_event_properties properties = { _event_critical, 0, event_category };
                if (event_query(&properties))
                {
                    long category = event_process(&properties, "vwarn: '%s'", "offset");
                    if (properties.category_index == -1)
                    {
                        event_store_category(category, &event_category);
                    }
                }
                if (assert_is_debugger_present())
                {
                    __debugbreak();
                }
            }
        }
    }
    return match;
}

bool determinism_log_compare_havok_memory(s_determinism_havok_memory_sample * sample_1, s_determinism_havok_memory_sample * sample_2)
{
    bool match = false;
    assert_tag_debug_untracked_jul_11_2011(1422, sample_1);
    assert_tag_debug_untracked_jul_11_2011(1423, sample_2);
    match = (memcmp(sample_1, sample_2, sizeof(s_determinism_havok_memory_sample)) == 0);
    if (!match)
    {
        determinism_log_status(_determinism_log_status_level_error, "havok memory mismatch");
        for (unsigned long i = 0; i < sizeof(s_determinism_havok_memory_sample); i++)
        {
            if (reinterpret_cast<unsigned char const *>(sample_1)[i] != reinterpret_cast<unsigned char const *>(sample_2)[i])
            {
                determinism_log_status(_determinism_log_status_level_error, "havok memory offset %p", &reinterpret_cast<unsigned char const *>(sample_1)[i]);
                static long event_category = -1;
                s_event_properties properties = { _event_critical, 0, event_category };
                if (event_query(&properties))
                {
                    long category = event_process(&properties, "vwarn: '%s'", "offset");
                    if (properties.category_index == -1)
                    {
                        event_store_category(category, &event_category);
                    }
                }
                if (assert_is_debugger_present())
                {
                    __debugbreak();
                }
            }
        }
        if (memcmp(&sample_1->usage_flag, &sample_2->usage_flag, sizeof(sample_1->usage_flag)) != 0)
        {
            determinism_log_status(_determinism_log_status_level_error, "havok memory usage mismatch");
        }
    }
    return match;
}

bool determinism_log_read_checkpoint_consumer_item(char const * file_path, e_determinism_debug_log log, s_determinism_consumer_header const * consumer_header, s_consumer_item * item)
{
    bool success = false;
    assert_tag_debug_untracked_jul_11_2011(1456, file_path);
    assert_tag_debug_untracked_jul_11_2011(1457, consumer_header);
    assert_tag_debug_untracked_jul_11_2011(1458, consumer_header->sample_level != _determinism_checkpoint_sample_level_consumer_checksum);
    assert_tag_debug_untracked_jul_11_2011(1459, item);

    if (!determinism_log_read_dump_file_data(log, 12, item))
    {
        determinism_log_status(_determinism_log_status_level_error, "failed to read item data header from %s", file_path);
        goto done;
    }
    if (consumer_header->sample_level == _determinism_checkpoint_sample_level_full &&
        !determinism_log_read_dump_file_data(log, item->size, item->data))
    {
        determinism_log_status(_determinism_log_status_level_error, "failed to read item data from %s", file_path);
        goto done;
    }
    success = true;
done:
    return success;
}

bool determinism_log_compare_checkpoint_consumer_items(s_determinism_consumer_header const * consumer_header_1, s_determinism_consumer_header const * consumer_header_2, s_consumer_item const * item_1, s_consumer_item const * item_2)
{
    bool match = false;
    assert_tag_debug_untracked_jul_11_2011(1491, consumer_header_1);
    assert_tag_debug_untracked_jul_11_2011(1492, consumer_header_2);
    assert_tag_debug_untracked_jul_11_2011(1493, consumer_header_1->sample_level == consumer_header_2->sample_level);
    assert_tag_debug_untracked_jul_11_2011(1494, consumer_header_1->sample_level != _determinism_checkpoint_sample_level_consumer_checksum);
    assert_tag_debug_untracked_jul_11_2011(1495, consumer_header_1->consumer_index == consumer_header_2->consumer_index);
    assert_tag_debug_untracked_jul_11_2011(1496, item_1);
    assert_tag_debug_untracked_jul_11_2011(1497, item_2);

    if (item_1->item_index != item_2->item_index)
    {
        determinism_log_status(_determinism_log_status_level_error, "item index mismatch 0x%08X != 0x%08X", item_1->item_index, item_2->item_index);
        goto done;
    }
    if (item_1->size != item_2->size)
    {
        determinism_log_status(_determinism_log_status_level_error, "item index 0x%08X size mismatch %d != %d", item_1->item_index, item_1->size, item_2->size);
        goto done;
    }
    if (item_1->checksum != item_2->checksum)
    {
        determinism_log_status(_determinism_log_status_level_error, "item index 0x%08X checksum mismatch 0x%08X != 0x%08X", item_1->item_index, item_1->checksum, item_2->checksum);
        if (consumer_header_1->sample_level == _determinism_checkpoint_sample_level_item_checksum)
        {
            goto done;
        }
    }
    if (get_determinism_debug_manager()->mismatched_item_index != NONE &&
        item_1->item_index == get_determinism_debug_manager()->mismatched_item_index)
    {
        long copy_size = (item_1->size < 10240) ? item_1->size : 10240;
        memcpy(get_determinism_debug_manager()->mismatched_item_data, item_1->data, copy_size);
        get_determinism_debug_manager()->mismatched_item_size = copy_size;
    }
    if (consumer_header_1->sample_level == _determinism_checkpoint_sample_level_full)
    {
        c_game_state_consumer_interface * consumer = determinism_debug_manager_get_consumer_interface(consumer_header_1->consumer_index);
        if (!consumer)
        {
            determinism_log_status(_determinism_log_status_level_error, "failed to get consumer interface for consumer index %d", consumer_header_1->consumer_index);
            goto done;
        }
        match = consumer->compare_items(item_1->item_index, item_1->size, item_1->data, item_2->item_index, item_2->size, item_2->data);
        if (!match)
        {
            determinism_log_status(_determinism_log_status_level_error, "item comparison failed");
            goto done;
        }
    }
    match = true;
done:
    return match;
}

e_consumer_header_comparison_result determinism_log_compare_consumer_headers(s_determinism_consumer_header const * consumer_header_1, s_determinism_consumer_header const * consumer_header_2)
{
    e_consumer_header_comparison_result result = _consumer_header_comparison_match;
    bool headers_equal = false;
    assert_tag_debug_untracked_jul_11_2011(1580, consumer_header_1);
    assert_tag_debug_untracked_jul_11_2011(1581, consumer_header_2);
    assert_tag_debug_untracked_jul_11_2011(1582, determinism_debug_manager_consumer_index_valid(consumer_header_1->consumer_index));
    assert_tag_debug_untracked_jul_11_2011(1583, determinism_debug_manager_consumer_index_valid(consumer_header_2->consumer_index));

    headers_equal = (memcmp(consumer_header_1, consumer_header_2, sizeof(s_determinism_consumer_header)) == 0);
    if (!headers_equal)
    {
        char const * name_1 = determinism_debug_manager_consumer_get_name(consumer_header_1->consumer_index);
        char const * name_2 = determinism_debug_manager_consumer_get_name(consumer_header_2->consumer_index);
        result = _consumer_header_comparison_fatal_mismatch;
        if (consumer_header_1->consumer_index != consumer_header_2->consumer_index)
        {
            determinism_log_status(_determinism_log_status_level_error, "consumer header: consumer mismatch (%s != %s)", name_1, name_2);
        }
        else if (consumer_header_1->item_change_count != consumer_header_2->item_change_count)
        {
            determinism_log_status(_determinism_log_status_level_error, "consumer header %s: item change count mismatch [%d != %d]", name_1, consumer_header_1->item_change_count, consumer_header_2->item_change_count);
            result = _consumer_header_comparison_item_change_count_mismatch;
        }
        else if (consumer_header_1->sample_level != consumer_header_2->sample_level)
        {
            determinism_log_status(_determinism_log_status_level_error, "consumer header %s: sample level mismatch [%d != %d]", name_1, consumer_header_1->sample_level, consumer_header_2->sample_level);
        }
        else if (consumer_header_1->checksum != consumer_header_2->checksum)
        {
            result = _consumer_header_comparison_checksum_mismatch;
            determinism_log_status(_determinism_log_status_level_error, "consumer header %s: checksum mismatch [0x%8X != 0x%8X]", name_1, consumer_header_1->checksum, consumer_header_2->checksum);
        }
    }
    return result;
}

void determinism_log_write_comparison_file(char const * file_path, e_determinism_debug_log log, long file_position)
{
    c_static_string<260> comparison_path;
    unsigned long error_code = 0;
    assert_tag_debug_untracked_jul_11_2011(1655, file_path);
    assert_tag_debug_untracked_jul_11_2011(1656, file_position > 0);

    long extension_index = NONE;
    comparison_path.set(file_path);
    extension_index = comparison_path.index_of(".ddm");
    if (extension_index > 0)
    {
        c_static_string<260> base_path;
        comparison_path.substring(0, extension_index, &base_path);
        comparison_path.set(base_path.get_string());
        comparison_path.append(k_determinism_debug_log_section_extension);
    }
    else
    {
        comparison_path.append(k_determinism_debug_log_section_extension);
    }

    s_file_reference comparison_file;
    if (!file_reference_create_from_path(&comparison_file, comparison_path.get_string(), false))
    {
        static long event_category = -1;
        s_event_properties properties = { _event_warning, 0, event_category };
        c_event_wrapper event_wrapper(&properties);
        if (event_query(&properties))
        {
            long category = event_wrapper.process("failed to create file reference %s for determinism log file comparison", comparison_path.get_string());
            if (properties.category_index == -1)
            {
                event_store_category(category, &event_category);
            }
        }
    }
    else
    {
        if (!file_create(&comparison_file) ||
            !file_open(&comparison_file, 2, &error_code))
        {
            static long event_category = -1;
            s_event_properties properties = { _event_warning, 0, event_category };
            c_event_wrapper event_wrapper(&properties);
            if (event_query(&properties))
            {
                long category = event_wrapper.process("failed to create/open %s for determinism log file comparison", comparison_path.get_string());
                if (properties.category_index == -1)
                {
                    event_store_category(category, &event_category);
                }
            }
        }
        else
        {
            long original_position = determinism_debug_log_async_globals.files[log].get_position();
            long bytes_remaining = original_position - file_position;
            if (bytes_remaining <= 0)
            {
                static long event_category = -1;
                s_event_properties properties = { _event_warning, 0, event_category };
                c_event_wrapper event_wrapper(&properties);
                if (event_query(&properties))
                {
                    long category = event_wrapper.process("invalid byte count %d for comparison file", bytes_remaining);
                    if (properties.category_index == -1)
                    {
                        event_store_category(category, &event_category);
                    }
                }
            }
            else if (!determinism_debug_log_async_globals.files[log].set_position(file_position))
            {
                static long event_category = -1;
                s_event_properties properties = { _event_warning, 0, event_category };
                c_event_wrapper event_wrapper(&properties);
                if (event_query(&properties))
                {
                    long category = event_wrapper.process("failed to set file position %d in log %s for comparison file", file_position, file_path);
                    if (properties.category_index == -1)
                    {
                        event_store_category(category, &event_category);
                    }
                }
            }
            else
            {
                char version_string[32] = { 0 };
                unsigned char copy_buffer[5120];
                csstrnzcpy(version_string, version_get_build_string(), NUMBEROF(version_string));
                file_write(&comparison_file, 32, version_string);

                while (bytes_remaining > 0)
                {
                    long bytes_to_read = (bytes_remaining > NUMBEROF(copy_buffer)) ? NUMBEROF(copy_buffer) : bytes_remaining;
                    long bytes_read = 0;
                    determinism_debug_log_async_globals.files[log].read(copy_buffer, bytes_to_read, &bytes_read);
                    if (bytes_to_read != bytes_read)
                    {
                        static long event_category = -1;
                        s_event_properties properties = { _event_warning, 0, event_category };
                        c_event_wrapper event_wrapper(&properties);
                        if (event_query(&properties))
                        {
                            long category = event_wrapper.process("failed to read data for comparison file");
                            if (properties.category_index == -1)
                            {
                                event_store_category(category, &event_category);
                            }
                        }
                        bytes_remaining = 0;
                    }
                    else
                    {
                        file_write(&comparison_file, bytes_read, copy_buffer);
                        bytes_remaining -= bytes_read;
                    }
                }
            }
            file_close(&comparison_file);
            determinism_debug_log_async_globals.files[log].set_position(original_position);
        }
    }
}
