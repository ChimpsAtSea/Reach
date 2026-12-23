/* ---------- headers */

#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include "blamlib\player_rewards.h"
#include "core\corelib\config\version.h"
#include "omaha\cseries\cseries.h"
#include "core\corelib\cseries\cseries_asserts.h"
#include "core\corelib\cseries\cseries_events.h"
#include "core\corelib\cseries\cseries_macros.h"
#include "core\corelib\cseries\cseries_string.h"
#include "foundation\baselib\datatypes\static_string.h"
#include "foundation\baselib\errors\output\output_globals.h"
#include "omaha\cseries\cseries_windows_debug.h"
#include "omaha\game\player_rewards\player_grade_definitions.h"
#include "omaha\main\game_preferences.h"
#include "omaha\main\main_block_detection.h"
#include "omaha\networking\delivery\network_channel_manager.h"
#include "omaha\networking\logic\storage\network_storage_files.h"
#include "omaha\networking\network_configuration.h"
#include "omaha\networking\session\network_session_parameter_types.h"
#include "omaha\networking\transport\transport.h"
#include "omaha\text\unicode.h"

#pragma push_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\networking\\network_configuration.cpp"

/* ---------- globals */

long g_network_configuration_custom_games_enabled_override = NONE;
long g_network_configuration_client_badness_rating_threshold_override = NONE;
long g_network_configuration_disable_bad_client_anticheating_override = NONE;
long g_network_configuration_disable_bad_connectivity_anticheating_override = NONE;
long g_network_configuration_disable_bad_bandwidth_anticheating_override = NONE;
long g_network_configuration_maximum_multiplayer_split_screen_override = NONE;
long g_network_configuration_crash_handling_minidump_type_override = NONE;
long g_network_configuration_crash_handling_ui_display_override = NONE;

char const * host_selection_mode_names[k_host_selection_mode_count] =
{
    "lobby",
    "distributed",
    "synchronous",
};

char const * const k_security_hash_text_section = ".text";

char const * host_selection_factor_names[k_host_selection_factor_count] =
{
    "connectivity",
    "is_existing_host",
    "estimated_bandwidth_meets_good_threshold",
    "estimated_bandwidth_meets_great_threshold",
    "estimated_bandwidth",
    "congesting_below_good_threshold",
    "latency_meets_good_threshold",
    "latency_meets_great_threshold",
    "latency",
    "estimated_latency",
    "latency_variance_below_good_threshold",
    "latency_variance_below_great_threshold",
    "estimated_latency_variance_below_good_threshold",
    "estimated_latency_variance_below_great_threshold",
    "packet_loss",
    "estimated_packet_loss",
    "estimated_congestion_variance",
    "local_user_count",
    "has_gamestate",
    "open_nat",
    "host_badness",
    "client_badness",
    "connectivity_badness",
};

char const * const k_security_hash_rdata_section = ".rdata";

char const * host_selection_factor_short_names[k_host_selection_factor_count] =
{
    "conn",
    "e_host",
    "ebw_good",
    "ebw_great",
    "ebw",
    "cgst_good",
    "lat_good",
    "lat_great",
    "lat_ms",
    "elat",
    "lv_good",
    "lv_great",
    "elv_good",
    "elv_great",
    "pl",
    "epl",
    "ecgst_var",
    "users",
    "gamestate",
    "open_nat",
    "h_bad",
    "c_bad",
    "con_bad",
};

s_network_configuration g_network_configuration;
bool g_network_configuration_initialized = false;

/* ---------- public code */

void s_host_selection_mode_string_resolver::to_string(e_host_selection_mode value, c_static_string<64> * buffer)
{
    assert_tag_debug_untracked_jul_11_2011(170, (long)value >= (long)c_host_selection_mode::k_minimum_value);
    assert_tag_debug_untracked_jul_11_2011(170, (long)value < (long)c_host_selection_mode::k_maximum_value_plus_one);
    value = (e_host_selection_mode)PIN((long)value, 0, k_host_selection_mode_count - 1);
    buffer->set(host_selection_mode_names[value]);
}

void s_host_selection_factor_string_resolver::to_string(e_host_selection_factor value, c_static_string<64> * buffer)
{
    assert_tag_debug_untracked_jul_11_2011(176, (long)value >= (long)c_host_selection_factor::k_minimum_value);
    assert_tag_debug_untracked_jul_11_2011(176, (long)value < (long)c_host_selection_factor::k_maximum_value_plus_one);
    value = (e_host_selection_factor)PIN((long)value, 0, k_host_selection_factor_count - 1);
    buffer->set(host_selection_factor_names[value]);
}

char const * host_selection_factor_get_short_name(e_host_selection_factor factor)
{
    assert_tag_debug_untracked_jul_11_2011(188, VALID_INDEX(factor, k_host_selection_factor_count));
    return host_selection_factor_short_names[factor];
}

void network_configuration_initialize(bool unknown)
{
    network_configuration_initialize_private(unknown);
    network_configuration_sanitize();
    g_network_configuration_initialized = true;
}

void network_configuration_dispose(void)
{
    g_network_configuration_initialized = false;
    memset(&g_network_configuration, 0, sizeof(g_network_configuration));
}

e_network_configuration_state network_configuration_get_state(void)
{
    e_network_configuration_state result = _network_configuration_state_pending;
    s_network_storage_title_files * title_files = network_storage_files_get_title_files();
    if (title_files->network_configuration.failed())
    {
        result = _network_configuration_state_unavailable;
    }
    else if (title_files->network_configuration.ready_with_data())
    {
        result = _network_configuration_state_available;
    }
    return result;
}

void network_build_network_configuration(void)
{
    s_network_configuration_file config_file;
    c_debug_output_path debug_path;
    block_detection_suspend(_block_detection_type_0);
    memset(&config_file, 0, sizeof(config_file));
    memcpy(&config_file.configuration, &g_network_configuration, sizeof(g_network_configuration));
    config_file.start_of_file.initialize();
    config_file.author.initialize();
    csstrnzcpy(config_file.start_of_file.file_type, "reach net config", sizeof(config_file.start_of_file.file_type));
    csstrnzcpy(config_file.author.build_name, version_get_build_name(), sizeof(config_file.author.build_name));
    config_file.author.build_identifier = version_get_build_identifier();
    csstrnzcpy(config_file.author.build_string, version_get_build_string(), sizeof(config_file.author.build_string));
    memset(config_file.author.padding, 0, sizeof(config_file.author.padding));
    config_file.configuration_header.setup(
        'netc',
        (long)(reinterpret_cast<unsigned char *>(&config_file.end_of_file) - reinterpret_cast<unsigned char *>(&config_file.configuration) + sizeof(config_file.configuration_header)),
        241,
        1);
    long auth_data_size = (long)(reinterpret_cast<unsigned char *>(&config_file.end_of_file) - reinterpret_cast<unsigned char *>(&config_file));
    config_file.end_of_file.header.setup('_eof', sizeof(s_blf_chunk_end_of_file), 1, 1);
    config_file.end_of_file.header.chunk_size = sizeof(s_blf_chunk_end_of_file);
    config_file.end_of_file.authentication_data_size = auth_data_size;
    config_file.end_of_file.authentication_type = _blf_file_authentication_type_none;

    char filename[256];
    sprintf_s(filename, sizeof(filename), "%snetwork_configuration_%03u.bin", debug_path.get_root(), 241);
    if (!create_configuration_file(filename, &config_file, sizeof(config_file)))
    {
        generate_event(_event_critical, "creation of network configuration file failed. Do you have it checked out?");
    }
    else
    {
        generate_event(_event_message, "net_build_network_config: succeeded in writing %s", filename);
        output_message("net_build_network_config: succeeded in writing %s", filename);
    }
    block_detection_resume(_block_detection_type_0);
}

s_network_configuration_file::s_network_configuration_file(void)
{
}

e_player_grade operator++(e_player_grade & value, int)
{
    e_player_grade previous = value;
    value = (e_player_grade)(value + 1);
    return previous;
}

e_player_sub_grade operator++(e_player_sub_grade & value, int)
{
    e_player_sub_grade previous = value;
    value = (e_player_sub_grade)(value + 1);
    return previous;
}

e_simulation_event_type operator++(e_simulation_event_type & value, int)
{
    e_simulation_event_type previous = value;
    value = (e_simulation_event_type)(value + 1);
    return previous;
}

void network_configuration_initialize_private(bool unknown)
{
    memset(&g_network_configuration, 0, sizeof(g_network_configuration));
    {
        s_network_configuration & config = g_network_configuration;
        config.header.m_u32_0000 = 3600000;
        config.header.m_u32_0004 = 5000;
        config.header.m_u32_0008 = 5000;
    }
    {
        s_host_selection_configuration & host_selection = g_network_configuration.host_selection;
        host_selection.m_u32_000C = 384;
        host_selection.m_u32_0010 = 1024;
        host_selection.m_f32_0014 = 0.0f;
        host_selection.m_u32_0018 = 150;
        host_selection.m_f32_001C = 5.0f;
        host_selection.m_f32_0020 = 5.0f;
        host_selection.m_f32_0024 = 5.0f;
        host_selection.m_u32_0028 = 5;
        host_selection.m_u32_002C = 300000;
        host_selection.m_u32_0030 = 7;
        host_selection.m_u32_0034 = 10000;
        host_selection.m_u32_0038 = 1000;
        host_selection.m_u32_003C = 1000;
        host_selection.m_u32_0040 = 30000;
        host_selection.m_u32_0044 = 5000;
        host_selection.m_f32_0048 = 75.0f;
        host_selection.m_f32_004C = 75.0f;
        host_selection.m_f32_0050 = 100.0f;
        host_selection.m_f32_0054 = 0.3f;
        host_selection.m_u8_0058 = true;
        {
            s_host_selection_mode_configuration & mode0 = host_selection.modes[_host_selection_mode_lobby];
            mode0.m_u32_005C = 20;
            mode0.m_u32_0060 = 45;
            mode0.m_u32_0064 = 200;
            mode0.m_u32_0068 = 100;
            mode0.m_u32_006C = 20;
            mode0.m_u32_0070 = 10;
        for (long factor_index = 0; factor_index < k_host_selection_factor_count; factor_index++)
        {
            mode0.sort_order[factor_index] = NONE;
        }
            mode0.sort_order[0] = 0;
            mode0.weights[0] = 0.0f;
            mode0.weights[1] = 5.0f;
            mode0.weights[2] = 50.0f;
            mode0.weights[3] = 10.0f;
            mode0.weights[4] = 5.0f;
            mode0.weights[5] = -80.0f;
            mode0.weights[6] = 50.0f;
            mode0.weights[7] = 10.0f;
            mode0.weights[8] = -0.05f;
            mode0.weights[9] = -0.05f;
            mode0.weights[10] = 5.0f;
            mode0.weights[11] = 5.0f;
            mode0.weights[12] = 10.0f;
            mode0.weights[13] = 5.0f;
            mode0.weights[14] = -20.0f;
            mode0.weights[15] = -20.0f;
            mode0.weights[16] = -100.0f;
            mode0.weights[17] = 0.0f;
            mode0.weights[18] = 0.0f;
            mode0.weights[19] = 100.0f;
            mode0.weights[20] = -500.0f;
            mode0.weights[21] = -100.0f;
            mode0.weights[22] = -1000.0f;
        }
        {
            s_host_selection_mode_configuration & mode1 = host_selection.modes[_host_selection_mode_distributed];
            mode1.m_u32_005C = 18;
            mode1.m_u32_0060 = 40;
            mode1.m_u32_0064 = 200;
            mode1.m_u32_0068 = 100;
            mode1.m_u32_006C = 20;
            mode1.m_u32_0070 = 10;
            mode1.m_f32_007C = 1.0f;
        for (long factor_index = 0; factor_index < k_host_selection_factor_count; factor_index++)
        {
            mode1.sort_order[factor_index] = NONE;
        }
            mode1.sort_order[0] = 0;
            mode1.sort_order[18] = 1;
            mode1.weights[0] = 0.0f;
            mode1.weights[1] = 5.0f;
            mode1.weights[2] = 100.0f;
            mode1.weights[3] = 50.0f;
            mode1.weights[4] = 20.0f;
            mode1.weights[5] = -250.0f;
            mode1.weights[6] = 50.0f;
            mode1.weights[7] = 25.0f;
            mode1.weights[8] = -0.25f;
            mode1.weights[9] = -0.1f;
            mode1.weights[10] = 60.0f;
            mode1.weights[11] = 5.0f;
            mode1.weights[12] = 35.0f;
            mode1.weights[13] = 5.0f;
            mode1.weights[14] = -10.0f;
            mode1.weights[15] = -20.0f;
            mode1.weights[16] = -100.0f;
            mode1.weights[17] = -10.0f;
            mode1.weights[18] = 500.0f;
            mode1.weights[19] = 0.0f;
            mode1.weights[20] = -1000.0f;
            mode1.weights[21] = -500.0f;
            mode1.weights[22] = -100.0f;
        }
        {
            s_host_selection_mode_configuration & mode2 = host_selection.modes[_host_selection_mode_synchronous];
            mode2.m_u32_005C = 60;
            mode2.m_u32_0060 = 120;
            mode2.m_u32_0064 = 100;
            mode2.m_u32_0068 = 50;
            mode2.m_u32_006C = 30;
            mode2.m_u32_0070 = 10;
            mode2.m_f32_007C = 1.0f;
            mode2.m_f32_00A4 = 1.0f;
        for (long factor_index = 0; factor_index < k_host_selection_factor_count; factor_index++)
        {
            mode2.sort_order[factor_index] = NONE;
        }
            mode2.sort_order[0] = 0;
            mode2.sort_order[5] = 1;
            mode2.sort_order[2] = 2;
            mode2.weights[0] = 0.0f;
            mode2.weights[1] = 5.0f;
            mode2.weights[2] = 0.0f;
            mode2.weights[3] = 100.0f;
            mode2.weights[4] = 20.0f;
            mode2.weights[5] = -250.0f;
            mode2.weights[6] = 200.0f;
            mode2.weights[7] = 100.0f;
            mode2.weights[8] = -1.0f;
            mode2.weights[9] = -0.5f;
            mode2.weights[10] = 100.0f;
            mode2.weights[11] = 50.0f;
            mode2.weights[12] = 100.0f;
            mode2.weights[13] = 50.0f;
            mode2.weights[14] = -50.0f;
            mode2.weights[15] = -50.0f;
            mode2.weights[16] = -100.0f;
            mode2.weights[17] = -10.0f;
            mode2.weights[18] = 0.0f;
            mode2.weights[19] = 0.0f;
            mode2.weights[20] = -1000.0f;
            mode2.weights[21] = -500.0f;
            mode2.weights[22] = 0.0f;
        }
        for (long mode_index = 0; mode_index < k_host_selection_mode_count; mode_index++)
        {
            for (long factor_index = 0; factor_index < k_host_selection_factor_count; factor_index++)
            {
                long sort_index = host_selection.modes[mode_index].sort_order[factor_index];
                assert_tag_debug_untracked_jul_11_2011(548, VALID_INDEX(sort_index, k_host_selection_factor_count) || sort_index == NONE);
            }
        }
        host_selection.m_f32_03E0 = 0.8f;
        host_selection.m_f32_03E4 = 1.0f;
        host_selection.minimum_bandwidth_bps = 5238;
        host_selection.voice_bandwidth_bps = 3350;
        host_selection.m_u32_03F0 = 204800;
        host_selection.m_f32_03F4 = 0.2f;
        host_selection.m_f32_03F8 = 0.1f;
        host_selection.m_f32_03FC = 1.0f;
        host_selection.m_f32_0400 = 0.5f;
        host_selection.m_f32_0404 = 1.0f;
        host_selection.m_f32_0408 = 0.75f;
        host_selection.m_u32_040C = 102400;
        host_selection.m_u32_0410 = 102400;
        host_selection.m_f32_0414 = 5.0f;
        host_selection.m_f32_0418 = 5.0f;
        host_selection.m_f32_041C = 5.0f;
        host_selection.m_u32_0420 = 0;
        host_selection.m_u32_0424 = 30;
        host_selection.m_f32_0428 = 1.0f;
        host_selection.m_f32_042C = 0.01f;
        host_selection.m_u32_0430 = 0;
        host_selection.m_u32_0434 = 60;
        host_selection.m_f32_0438 = 1.0f;
        host_selection.m_f32_043C = 0.01f;
        host_selection.m_u32_0440 = 0;
        host_selection.m_u32_0444 = 60;
        host_selection.m_f32_0448 = 1.0f;
        host_selection.m_f32_044C = 0.01f;
        host_selection.m_u32_0450 = 0;
        host_selection.m_u32_0454 = 90;
        host_selection.m_f32_0458 = 10.0f;
        host_selection.m_f32_045C = 0.01f;
        host_selection.m_u32_0460 = 0;
        host_selection.m_u32_0464 = 180;
        host_selection.m_f32_0468 = 5.0f;
        host_selection.m_f32_046C = 0.01f;
    }
    {
        s_network_configuration_sub_0470_group & sub_0470_group = g_network_configuration.sub_0470_group;
        {
            s_network_configuration_sub_0470 & sub_0470 = sub_0470_group.sub_0470;
            sub_0470.m_u32_0474 = 10000;
            sub_0470.m_u32_0470 = 30000;
            sub_0470.m_u32_0478 = 30000;
            sub_0470.m_u32_047C = 100;
            sub_0470.m_u32_0480 = 100;
            sub_0470.m_u32_0484 = 65536;
            sub_0470.m_u32_0488 = 10000;
            sub_0470.m_u32_048C = 180;
            sub_0470.m_u32_0490 = 20000;
        }
        {
            s_network_configuration_sub_0494 & sub_0494 = sub_0470_group.sub_0494;
            sub_0494.m_u8_0494 = false;
            sub_0494.m_f32_0498 = 0.25f;
            sub_0494.m_u32_049C = 20000;
            sub_0494.m_u32_04A0 = 5000;
            sub_0494.m_u32_04A4 = 20000;
            sub_0494.m_u32_04A8 = 5000;
            sub_0494.m_u32_04AC = 20000;
            sub_0494.m_u32_04B0 = 20000;
            sub_0494.m_u32_04B4 = 5000;
            sub_0494.m_u32_04B8 = 5;
            sub_0494.m_u32_04BC = 5;
            sub_0494.m_u8_04C0 = true;
            sub_0494.m_u32_04C4 = 30;
            sub_0494.m_u32_04C8 = 60;
            sub_0494.m_u32_04CC = 30;
            sub_0494.m_u32_04D0 = 70;
            sub_0494.m_u8_04D4 = false;
            sub_0494.m_u32_04D8 = 5;
            sub_0494.m_u32_04DC = 14400;
            sub_0494.m_u32_04E0 = 90;
        }
        {
            s_network_configuration_sub_04E4 & sub_04E4 = sub_0470_group.sub_04E4;
            sub_04E4.m_u32_04E4 = 4;
            sub_04E4.m_u32_04E8 = 4000;
            sub_04E4.m_u32_04F0 = 600;
            sub_04E4.m_u32_04EC = 25000;
            sub_04E4.m_u32_04F4 = 3000;
            sub_04E4.m_u32_04F8 = 15000;
            sub_04E4.m_u32_04FC = 15000;
            sub_04E4.m_u8_0500 = true;
        }
        {
            s_network_configuration_sub_0504 & sub_0504 = sub_0470_group.sub_0504;
            sub_0504.m_u32_0504 = 4000;
            sub_0504.m_u32_0508 = 8000;
        }
    }
    {
        s_network_configuration_sub_050C_group & sub_050C_group = g_network_configuration.sub_050C_group;
        {
            s_network_configuration_sub_050C & sub_050C = sub_050C_group.sub_050C;
            sub_050C.m_u32_050C = 250;
            sub_050C.m_u32_0510 = 65536;
            sub_050C.m_u32_0514 = 5000;
            sub_050C.m_u32_0518 = 1;
            sub_050C.m_u32_051C = 5;
            sub_050C.m_u32_0520 = 2;
            sub_050C.m_f32_0524 = 0.5f;
            sub_050C.m_u32_0528 = 4;
        }
        {
            s_network_configuration_sub_054C & sub_054C = sub_050C_group.sub_054C;
            sub_054C.m_f32_054C = 8000.0f;
            sub_054C.m_f32_0550 = 8000.0f;
            sub_054C.m_f32_0554 = 8000.0f;
            sub_054C.m_u32_0558 = 131072;
            sub_054C.m_u32_055C = 131072;
            sub_054C.m_u32_0560 = (long)((float)g_network_configuration.host_selection.m_u32_000C * 0.75f * 1024.0f);
            sub_054C.m_u32_0564 = (long)((float)g_network_configuration.host_selection.m_u32_0010 * 0.75f * 1024.0f);
        }
        {
            s_network_configuration_sub_052C & sub_052C = sub_050C_group.sub_052C;
            sub_052C.m_u32_052C = 5000;
            sub_052C.m_u32_0530 = 20000;
            sub_052C.m_u32_0534 = 10000;
            sub_052C.m_u32_0538 = 100;
            sub_052C.m_f32_053C = 0.1f;
            sub_052C.m_f32_0540 = 0.1f;
            sub_052C.m_f32_0544 = 0.1f;
            sub_052C.m_f32_0548 = 0.1f;
        }
        {
            s_network_configuration_sub_0568 & sub_0568 = sub_050C_group.sub_0568;
            sub_0568.m_u32_0568 = 3;
            sub_0568.m_u32_056C = 5000;
            sub_0568.m_u32_0570 = 300000;
            sub_0568.m_u32_0574 = 5000;
        }
    }
    {
        s_network_configuration_sub_0578 & sub_0578 = g_network_configuration.sub_0578;
        sub_0578.m_u32_0578 = 1000;
        sub_0578.m_u32_057C = 1000;
        sub_0578.m_u32_0580 = 15000;
        sub_0578.m_u32_0584 = 5000;
        sub_0578.m_u32_0588 = 2000;
        sub_0578.m_u32_058C = 5000;
        sub_0578.m_u32_0590 = 0;
        sub_0578.m_u32_0594 = 1000;
        sub_0578.m_u32_0598 = 5000;
        sub_0578.m_u32_059C = 0;
        sub_0578.m_u32_05A0 = 1000;
        sub_0578.m_u32_05A4 = 5000;
    }
    {
        s_network_configuration_sub_05A8 & sub_05A8 = g_network_configuration.sub_05A8;
        sub_05A8.m_u32_05A8 = 100;
        sub_05A8.m_u32_05AC = 16384;
        sub_05A8.qos_maximum_simultaneous_responses = 32;
    }
    {
        s_network_configuration_sub_05B4 & sub_05B4 = g_network_configuration.sub_05B4;
        sub_05B4.m_u32_05B4 = 32768;
        sub_05B4.m_u32_05B8 = 16384;
    }
    {
        s_network_configuration_sub_05BC & sub_05BC = g_network_configuration.sub_05BC;
        sub_05BC.m_u32_05BC = 65536;
        sub_05BC.m_u32_05C0 = 16384;
    }
    {
        s_network_configuration_sub_05C4 & sub_05C4 = g_network_configuration.sub_05C4;
        sub_05C4.m_u8_05C4 = true;
        sub_05C4.m_u32_05C8 = 300000;
    }
    g_network_configuration.m_u32_05CC = 4;
    g_network_configuration.m_u32_05D0 = 8;
    {
        s_banhammer_configuration & banhammer = g_network_configuration.banhammer;
        banhammer.m_u32_05D4 = 50;
        banhammer.m_u32_05D8 = 480;
        banhammer.m_u16_05DC = 8191;
        banhammer.m_u16_05DE = 4095;
        banhammer.m_u32_05E0 = 900;
        banhammer.upload_failures[(e_network_banhammer_upload_failure_type)0].enabled = true;
        banhammer.upload_failures[(e_network_banhammer_upload_failure_type)0].max_retries = 2;
        banhammer.upload_failures[(e_network_banhammer_upload_failure_type)2].enabled = true;
        banhammer.upload_failures[(e_network_banhammer_upload_failure_type)2].max_retries = 2;
        banhammer.upload_failures[(e_network_banhammer_upload_failure_type)1].enabled = true;
        banhammer.upload_failures[(e_network_banhammer_upload_failure_type)1].max_retries = 2;
        banhammer.upload_failures[(e_network_banhammer_upload_failure_type)3].enabled = true;
        banhammer.upload_failures[(e_network_banhammer_upload_failure_type)3].max_retries = 2;
        banhammer.m_u32_0604 = 5000;
        banhammer.m_u8_0608 = true;
        banhammer.m_u8_0609 = false;
        banhammer.m_u32_060C = 0;
        banhammer.m_u32_0610 = 1000;
        banhammer.m_u32_0614 = 2000;
        banhammer.m_u32_0618 = 2000;
        banhammer.m_u32_061C = 10000;
        banhammer.m_u32_0620 = 1000;
        banhammer.m_u8_0624 = true;
        banhammer.m_u32_0628 = 3;
        banhammer.m_u8_062C = false;
        banhammer.m_u32_0630 = 0;
        banhammer.m_u8_0634 = false;
        banhammer.m_u32_0638 = 0;
        banhammer.m_u8_063C = true;
        banhammer.m_u32_0640 = 1;
        banhammer.m_u8_0644 = false;
        banhammer.m_u32_0648 = 0;
    }
    network_configuration_initialize_simulation_constants();
    {
        s_replication_configuration & replication = g_network_configuration.replication;
        {
            s_replication_header & rep_header = replication.header;
            rep_header.unknown_00 = 20000;
        }
        {
            s_replication_scalars & rep_scalars = replication.scalars;
            rep_scalars.m_f32_12F8 = 0.5f;
            rep_scalars.m_u32_12FC = 1000;
            rep_scalars.m_f32_1300 = 0.84f;
            rep_scalars.m_f32_1304 = 0.62f;
            rep_scalars.m_f32_1308 = 0.25f;
            rep_scalars.m_f32_130C = 0.32f;
            rep_scalars.m_f32_1310 = 0.3f;
        }
        replication.m_u32_1314 = 0;
        replication.families[0].specialized_per_player = false;
        replication.families[1].specialized_per_player = true;
    }
    network_configuration_initialize_channel_manager_constants();
    {
        s_network_configuration_sub_1324 & sub_1324 = g_network_configuration.sub_1324;
        sub_1324.m_u32_1324 = 15000;
        sub_1324.m_u32_1328 = 1000;
        sub_1324.m_u32_132C = 8000;
        sub_1324.m_u32_1330 = 15000;
        sub_1324.m_f32_1334 = 0.25f;
        sub_1324.m_u32_1338 = 16000;
        sub_1324.m_u32_133C = 60000;
        sub_1324.m_u32_1340 = 2000;
        sub_1324.m_u32_1344 = 200;
        sub_1324.m_u32_1348 = 1000;
        sub_1324.m_u32_134C = 6000;
        sub_1324.m_u32_1350 = 1500;
        sub_1324.m_u32_1354 = 5000;
        sub_1324.m_u32_1358 = 500;
        sub_1324.m_u32_135C = 10000;
        sub_1324.m_u32_1360 = 30000;
        sub_1324.m_u32_1364 = 60000;
        sub_1324.m_u32_1368 = 10000;
        sub_1324.m_u32_136C = 15000;
        sub_1324.m_u32_1370 = 10000;
        sub_1324.m_u32_1374 = 45000;
        sub_1324.m_u32_1378 = 4000;
        sub_1324.m_u32_137C = 6000;
        sub_1324.m_u32_1380 = 1000;
        sub_1324.m_u32_1384 = 120000;
        sub_1324.m_u32_1388 = 5000;
        sub_1324.m_u32_138C = 500;
        sub_1324.m_u32_1390 = 1;
    }
    {
        s_network_configuration_sub_1750_group & sub_1750_group = g_network_configuration.sub_1750_group;
        {
            s_network_configuration_sub_1750 & sub_1750 = sub_1750_group.sub_1750;
            sub_1750.m_u32_1750 = 500;
            sub_1750.m_u32_1754 = 3;
            sub_1750.m_u32_1758 = 2000;
            sub_1750.m_u32_175C = 6000;
            sub_1750.m_u32_1760 = 5000;
            sub_1750.m_f32_1764 = 0.25f;
            sub_1750.m_f32_1768 = 0.11f;
        }
        {
            s_network_configuration_sub_176C & sub_176C = sub_1750_group.sub_176C;
            sub_176C.m_u32_176C = 20;
            sub_176C.m_u32_1770 = 64;
            sub_176C.m_u32_1774 = 10;
            sub_176C.m_u32_1778 = 5000;
            sub_176C.m_f32_177C = 0.25f;
            sub_176C.m_u32_1780 = 10;
            sub_176C.m_u32_1784 = 10;
            sub_176C.m_u32_1788 = 100;
            sub_176C.m_u32_178C = 3;
            sub_176C.m_u32_1790 = 10;
            sub_176C.m_u32_1794 = 50;
            sub_176C.m_u32_1798 = 9999;
            sub_176C.m_u32_179C = 150;
            sub_176C.m_u32_17A0 = 0;
            sub_176C.m_u32_17A4 = 200;
        }
    }
    {
        s_network_configuration_sub_17A8 & sub_17A8 = g_network_configuration.sub_17A8;
        sub_17A8.m_u32_17A8 = 10000;
        sub_17A8.m_u32_17B0 = 4;
        sub_17A8.m_u32_17AC = 0;
        sub_17A8.m_u32_17B8 = 16384;
        sub_17A8.m_u32_17B4 = 4096;
        sub_17A8.m_u8_17BC = true;
        sub_17A8.m_u32_17C0 = 75;
        sub_17A8.m_u32_17C4 = 4;
    }
    {
        s_network_configuration_sub_17C8 & sub_17C8 = g_network_configuration.sub_17C8;
        sub_17C8.m_f32_17C8 = 1.0f;
        sub_17C8.m_f32_17CC = 10.0f;
        sub_17C8.m_u8_17D0 = false;
        sub_17C8.m_u32_17D4 = 16;
        sub_17C8.m_f32_17D8 = 10.0f;
        sub_17C8.m_f32_17DC = 1.0f;
        sub_17C8.m_f32_17E0 = 1.0f;
        sub_17C8.m_f32_17E4 = 1.25f;
        sub_17C8.m_f32_17E8 = 1.5f;
        sub_17C8.m_f32_17EC = 2.0f;
    }
    {
        s_network_configuration_sub_17F0 & sub_17F0 = g_network_configuration.sub_17F0;
        sub_17F0.m_u32_17F0 = 350;
        sub_17F0.m_u32_17F4 = 600000;
        sub_17F0.m_u8_17F8 = false;
        sub_17F0.m_u32_17FC = 5;
        sub_17F0.m_u32_1800 = 30;
    }
    {
        s_network_configuration_sub_1804 & sub_1804 = g_network_configuration.sub_1804;
        sub_1804.m_f32_1804 = 1.0f;
        sub_1804.m_f32_1808 = 0.8f;
        sub_1804.m_f32_180C = 0.5f;
        sub_1804.m_f32_1810 = 0.1f;
        sub_1804.m_f32_1814 = 0.9f;
        sub_1804.m_f32_1818 = 0.1f;
        sub_1804.m_f32_181C = 0.5f;
        sub_1804.m_f32_1820 = 0.1f;
        sub_1804.m_f32_1824 = 0.5f;
        sub_1804.m_f32_1828 = 1.0f;
        sub_1804.m_f32_182C = 1.0f;
        sub_1804.m_f32_1830 = 1.0f;
        sub_1804.m_f32_1834 = 1.0f;
        sub_1804.m_f32_1838 = 1.0f;
        sub_1804.m_f32_183C = 600.0f;
        sub_1804.m_f32_1840 = 3600.0f;
        sub_1804.m_f32_1844 = 3.0f - k_real_epsilon;
        sub_1804.m_f32_1848 = 2.0f;
    }
    {
        s_network_configuration_sub_184C & sub_184C = g_network_configuration.sub_184C;
        sub_184C.m_u32_184C = 1572864;
        sub_184C.m_u32_1850 = 1572864;
    }
    {
        s_network_configuration_sub_1854 & sub_1854 = g_network_configuration.sub_1854;
        sub_1854.m_u32_1854 = 60000;
        sub_1854.m_u32_1858 = 4;
        sub_1854.m_u32_185C = 10;
        sub_1854.m_u32_1860 = 5;
        sub_1854.m_u32_1864 = 30000;
        sub_1854.m_u32_1868 = 2000;
    }
    {
        s_network_configuration_sub_186C & sub_186C = g_network_configuration.sub_186C;
        sub_186C.m_u8_186C = false;
        sub_186C.custom_games_enabled = false;
        sub_186C.maximum_multiplayer_split_screen = 4;
        sub_186C.m_u32_1870 = 1;
        sub_186C.m_f32_1878 = 0.0f;
        sub_186C.m_u8_187C = false;
    }
    {
        s_network_configuration_crash_handling & crash_handling = g_network_configuration.crash_handling;
        crash_handling.crash_on_dirty_disc_error = true;
        crash_handling.display_crash_handling_ui = false;
        crash_handling.minidump_generation_type = 2;
    }
    {
        s_network_configuration_sub_1888 & sub_1888 = g_network_configuration.sub_1888;
        sub_1888.m_u32_1888 = 1234;
        sub_1888.m_u32_188C = 16;
        sub_1888.m_u32_1890 = 300000;
        for (long service_index = 0; service_index < (unsigned long)k_online_lsp_service_type_count; service_index++)
        {
            s_lsp_service_configuration & service = sub_1888.lsp_services[service_index];
            service.flag0 = true;
            service.flag1 = true;
            service.flag2 = true;
            service.count = 1;
            service.timeout_ms = 60000;
        }
        sub_1888.lsp_services[_online_lsp_service_type_5].timeout_ms = 300000;
    }
    {
        s_static_array<s_map_information, k_network_configuration_map_count> & map_information = g_network_configuration.map_information;
        for (long map_index = 0; map_index < (unsigned long)k_network_configuration_map_count; map_index++)
        {
            map_information[map_index].map_id = k_map_id_none;
            map_information[map_index].flags = 0;
        }
        long map_count = 0;
        map_information[map_count++].map_id = (e_map_id)1040;
        map_information[map_count++].map_id = (e_map_id)1070;
        map_information[map_count++].map_id = (e_map_id)1080;
        map_information[map_count++].map_id = (e_map_id)1055;
        map_information[map_count++].map_id = (e_map_id)1035;
        map_information[map_count++].map_id = (e_map_id)1020;
        map_information[map_count++].map_id = (e_map_id)340;
        map_information[map_count++].map_id = (e_map_id)1060;
        map_information[map_count++].map_id = (e_map_id)1000;
        map_information[map_count++].map_id = (e_map_id)999;
        map_information[map_count++].map_id = (e_map_id)1046;
        map_information[map_count++].map_id = (e_map_id)1150;
        map_information[map_count++].map_id = (e_map_id)3006;
        map_information[map_count++].map_id = (e_map_id)7000;
        map_information[map_count++].map_id = (e_map_id)7010;
        map_information[map_count++].map_id = (e_map_id)7020;
        map_information[map_count++].map_id = (e_map_id)7030;
        map_information[map_count++].map_id = (e_map_id)7040;
        map_information[map_count++].map_id = (e_map_id)7050;
        map_information[map_count++].map_id = (e_map_id)7060;
        map_information[map_count++].map_id = (e_map_id)7070;
        map_information[map_count++].map_id = (e_map_id)7080;
        map_information[map_count++].map_id = (e_map_id)7090;
        map_information[map_count++].map_id = (e_map_id)7100;
        map_information[map_count++].map_id = (e_map_id)7110;
        map_information[map_count++].map_id = (e_map_id)7120;
        map_information[map_count++].map_id = (e_map_id)7130;
        map_information[map_count++].map_id = (e_map_id)5005;
        map_information[map_count++].map_id = (e_map_id)5010;
        map_information[map_count++].map_id = (e_map_id)5020;
        map_information[map_count++].map_id = (e_map_id)5030;
        map_information[map_count++].map_id = (e_map_id)5035;
        map_information[map_count++].map_id = (e_map_id)5045;
        map_information[map_count++].map_id = (e_map_id)5050;
        map_information[map_count++].map_id = (e_map_id)5052;
        map_information[map_count++].map_id = (e_map_id)5060;
        map_information[map_count++].map_id = (e_map_id)5070;
        map_information[map_count++].map_id = (e_map_id)5080;
        map_information[map_count++].map_id = (e_map_id)1200;
        map_information[map_count++].map_id = (e_map_id)2002;
        map_information[map_count++].map_id = (e_map_id)2001;
        map_information[map_count++].map_id = (e_map_id)2004;
    }
    {
        s_network_configuration_sub_1AF4 & sub_1AF4 = g_network_configuration.sub_1AF4;
        sub_1AF4.m_u8_1AF4 = false;
        sub_1AF4.m_u8_1AF5 = false;
        sub_1AF4.m_u8_1AF6 = false;
        sub_1AF4.m_u32_1AF8 = -1;
        sub_1AF4.m_u8_1AFC = false;
        sub_1AF4.m_u8_1AFD = false;
        sub_1AF4.m_u8_1AFE = true;
        sub_1AF4.m_u8_1AFF = false;
        sub_1AF4.m_u8_1B00 = false;
        sub_1AF4.m_u8_1B01 = false;
        sub_1AF4.m_u8_1B02 = false;
        sub_1AF4.m_u8_1B03 = false;
        sub_1AF4.m_u8_1B04 = false;
    }
    {
        s_network_configuration_sub_1B08 & sub_1B08 = g_network_configuration.sub_1B08;
        sub_1B08.m_u32_1B08 = 3600000;
        sub_1B08.m_u32_1B0C = 30000;
        sub_1B08.m_u32_1B10 = 16;
        sub_1B08.m_u32_1B14 = 2000;
        sub_1B08.m_u32_1B18 = 30000;
        sub_1B08.m_u32_1B1C = 30000;
        sub_1B08.m_u32_1B20 = 10;
        sub_1B08.m_u32_1B28 = 5000;
        sub_1B08.m_u32_1B24 = 2000;
        sub_1B08.m_u32_1B2C = 15000;
        sub_1B08.m_u32_1B30 = 0;
        sub_1B08.m_u32_1B34 = 3;
        sub_1B08.m_u32_1B38 = 1000;
        sub_1B08.m_u32_1B3C = 15000;
        sub_1B08.m_u32_1B40 = 10000;
        sub_1B08.m_u32_1B44 = 6;
        sub_1B08.m_u32_1B48 = 10000;
        sub_1B08.m_u32_1B4C = 5000;
        sub_1B08.m_u32_1B50 = 5;
        sub_1B08.m_u32_1B54 = 3000;
        sub_1B08.m_u8_1B58 = false;
        sub_1B08.m_u32_1B5C = 35000;
        sub_1B08.m_u32_1B60 = 65000;
        sub_1B08.m_u32_1B64 = 5;
        sub_1B08.m_u32_1B68 = 30000;
        sub_1B08.m_u32_1B6C = 500;
    }
    {
        s_network_configuration_sub_1B70 & sub_1B70 = g_network_configuration.sub_1B70;
        sub_1B70.m_u32_1B70 = 60000;
        sub_1B70.m_u32_1B74 = 5000;
        sub_1B70.m_u32_1B78 = 30000;
        sub_1B70.m_u32_1B7C = 5000;
    }
    {
        s_network_configuration_sub_1B80 & sub_1B80 = g_network_configuration.sub_1B80;
        sub_1B80.m_u32_1B80 = 5;
        sub_1B80.m_u32_1B84 = 15;
        sub_1B80.m_u32_1B88 = 900;
    }
    {
        long unknown_flag_a = 1;
        long unknown_flag_b = 1;
    }
    {
        s_network_configuration_sub_1B8C & sub_1B8C = g_network_configuration.sub_1B8C;
        sub_1B8C.m_u32_1B8C = 1;
        sub_1B8C.m_u32_1B90 = 1;
    }
    {
        s_network_configuration_sub_1B98 & sub_1B98 = g_network_configuration.sub_1B98;
        sub_1B98.m_u32_1BA8 = 900;
        sub_1B98.m_u32_1BAC = 30;
        sub_1B98.m_u32_1BB0 = 900;
        sub_1B98.m_u32_1BB4 = 30;
        sub_1B98.m_u32_1BA0 = 900;
        sub_1B98.m_u32_1BA4 = 30;
        sub_1B98.m_u32_1B98 = 900;
        sub_1B98.m_u32_1B9C = 30;
        sub_1B98.m_u32_1BB8 = 900;
        sub_1B98.m_u32_1BBC = 0;
    }
    {
        s_network_configuration_sub_1BC0 & sub_1BC0 = g_network_configuration.sub_1BC0;
        sub_1BC0.m_f32_1BC0 = 0.5f;
        sub_1BC0.m_f32_1BC4 = 8.0f;
        sub_1BC0.m_f32_1BC8 = 0.33f;
        sub_1BC0.m_f32_1BCC = 2.0f;
        sub_1BC0.m_f32_1BD0 = 20.0f;
        sub_1BC0.m_f32_1BD4 = 0.33f;
        sub_1BC0.m_f32_1BD8 = 2.0f;
        sub_1BC0.m_f32_1BDC = 20.0f;
        sub_1BC0.m_f32_1BE0 = 0.33f;
        sub_1BC0.m_f32_1BE4 = 0.66f;
        sub_1BC0.m_f32_1BE8 = 0.33f;
        sub_1BC0.m_f32_1BEC = 393216.0f;
        sub_1BC0.m_f32_1BF0 = 524288.0f;
        sub_1BC0.m_f32_1BF4 = 0.5f;
        ustrncpy(sub_1BC0.m_string_1BF8, L"", 128);
    }
    {
        s_network_configuration_sub_1B94 & sub_1B94 = g_network_configuration.sub_1B94;
        sub_1B94.m_u8_1B94 = true;
        sub_1B94.m_u8_1B95 = true;
    }
    {
        s_player_grade_configuration & player_grades = g_network_configuration.player_grades;
        player_grades.m_u32_1CF8 = 20;
        player_grades.m_u32_1CFC = 4;
        player_grades.m_u32_1D04 = 100000;
        player_grades.m_u32_1D00 = 1000;
        for (e_player_grade grade = (e_player_grade)0; grade < k_player_grade_count; grade++)
        {
            for (e_player_sub_grade sub_grade = (e_player_sub_grade)0; sub_grade < k_player_sub_grade_count; sub_grade++)
            {
                player_grades.indices[grade][sub_grade] = NONE;
                player_grades.values[grade][sub_grade] = 1.0f;
            }
        }
        player_grades.values[(e_player_grade)0][(e_player_sub_grade)0] = 1.0f;
        player_grades.values[(e_player_grade)0][(e_player_sub_grade)1] = 1.0f;
        player_grades.values[(e_player_grade)1][(e_player_sub_grade)0] = 1.0f;
        player_grades.values[(e_player_grade)1][(e_player_sub_grade)1] = 1.0f;
        player_grades.values[(e_player_grade)2][(e_player_sub_grade)0] = 1.0f;
        player_grades.values[(e_player_grade)2][(e_player_sub_grade)1] = 1.0f;
        player_grades.values[(e_player_grade)2][(e_player_sub_grade)2] = 1.0f;
        player_grades.values[(e_player_grade)3][(e_player_sub_grade)0] = 1.2f;
        player_grades.values[(e_player_grade)3][(e_player_sub_grade)1] = 1.2f;
        player_grades.values[(e_player_grade)3][(e_player_sub_grade)2] = 1.2f;
        player_grades.values[(e_player_grade)3][(e_player_sub_grade)3] = 1.2f;
        player_grades.values[(e_player_grade)4][(e_player_sub_grade)0] = 1.4f;
        player_grades.values[(e_player_grade)4][(e_player_sub_grade)1] = 1.4f;
        player_grades.values[(e_player_grade)4][(e_player_sub_grade)2] = 1.4f;
        player_grades.values[(e_player_grade)4][(e_player_sub_grade)3] = 1.4f;
        player_grades.values[(e_player_grade)5][(e_player_sub_grade)0] = 1.6f;
        player_grades.values[(e_player_grade)5][(e_player_sub_grade)1] = 1.6f;
        player_grades.values[(e_player_grade)5][(e_player_sub_grade)2] = 1.6f;
        player_grades.values[(e_player_grade)5][(e_player_sub_grade)3] = 1.6f;
        player_grades.values[(e_player_grade)6][(e_player_sub_grade)0] = 1.85f;
        player_grades.values[(e_player_grade)6][(e_player_sub_grade)1] = 1.85f;
        player_grades.values[(e_player_grade)6][(e_player_sub_grade)2] = 1.85f;
        player_grades.values[(e_player_grade)6][(e_player_sub_grade)3] = 2.0f;
        player_grades.values[(e_player_grade)7][(e_player_sub_grade)0] = 3.0f;
        player_grades.values[(e_player_grade)7][(e_player_sub_grade)1] = 3.1f;
        player_grades.values[(e_player_grade)7][(e_player_sub_grade)2] = 3.2f;
        player_grades.values[(e_player_grade)7][(e_player_sub_grade)3] = 3.3f;
        player_grades.values[(e_player_grade)8][(e_player_sub_grade)0] = 3.3f;
        player_grades.values[(e_player_grade)8][(e_player_sub_grade)1] = 3.4f;
        player_grades.values[(e_player_grade)8][(e_player_sub_grade)2] = 3.4f;
        player_grades.values[(e_player_grade)8][(e_player_sub_grade)3] = 3.5f;
        player_grades.values[(e_player_grade)9][(e_player_sub_grade)0] = 4.0f;
        player_grades.values[(e_player_grade)9][(e_player_sub_grade)1] = 4.1f;
        player_grades.values[(e_player_grade)9][(e_player_sub_grade)2] = 4.2f;
        player_grades.values[(e_player_grade)9][(e_player_sub_grade)3] = 4.4f;
        player_grades.values[(e_player_grade)10][(e_player_sub_grade)0] = 4.5f;
        player_grades.values[(e_player_grade)10][(e_player_sub_grade)1] = 4.6f;
        player_grades.values[(e_player_grade)10][(e_player_sub_grade)2] = 4.6f;
        player_grades.values[(e_player_grade)10][(e_player_sub_grade)3] = 4.6f;
        player_grades.values[(e_player_grade)10][(e_player_sub_grade)4] = 4.7f;
        player_grades.values[(e_player_grade)11][(e_player_sub_grade)0] = 5.17f;
        player_grades.values[(e_player_grade)12][(e_player_sub_grade)0] = 5.687f;
        player_grades.values[(e_player_grade)13][(e_player_sub_grade)0] = 6.2557f;
        player_grades.values[(e_player_grade)14][(e_player_sub_grade)0] = 6.88127f;
        player_grades.values[(e_player_grade)15][(e_player_sub_grade)0] = 7.569397f;
        player_grades.values[(e_player_grade)16][(e_player_sub_grade)0] = 8.326337f;
        player_grades.values[(e_player_grade)17][(e_player_sub_grade)0] = 9.158971f;
        player_grades.values[(e_player_grade)18][(e_player_sub_grade)0] = 10.074867f;
        player_grades.values[(e_player_grade)19][(e_player_sub_grade)0] = 11.082355f;
        player_grades.values[(e_player_grade)20][(e_player_sub_grade)0] = 12.19059f;
    }
    {
        s_network_configuration_strings & strings = g_network_configuration.strings;
        strings.strings_enabled = false;
        ustrncpy(strings.strings[0], L"", 64);
        ustrncpy(strings.strings[1], L"", 64);
        ustrncpy(strings.strings[2], L"", 64);
        ustrncpy(strings.strings[3], L"", 64);
    }
}

void network_configuration_sanitize(void)
{
    if (g_network_configuration.channel_manager.desired_payload_bytes_simulation < c_network_channel_manager::get_packet_minimum_game_data_bytes())
    {
        generate_event(
            _event_error,
            "network:channel_manager: new configuration applied that has desired_payload_bytes_simulation<c_network_channel_manager::get_packet_minimum_game_data_bytes() (%d<%d), very bad for network perf!",
            g_network_configuration.channel_manager.desired_payload_bytes_simulation,
            c_network_channel_manager::get_packet_minimum_game_data_bytes());
    }
    {
        long packet_rate = 1000 / g_network_configuration.channel_manager.channel_update_interval_ms;
        if (g_network_configuration.channel_manager.packets_per_second > (float)packet_rate)
        {
            long required_bps = (long)(((g_network_configuration.channel_manager.packets_per_second - (float)packet_rate) * (float)transport_get_packet_overhead(_transport_type_udp, _with_voice_none)) * 8.0f);
            long bandwidth_available = g_network_configuration.host_selection.minimum_bandwidth_bps - g_network_configuration.host_selection.voice_bandwidth_bps;
            if (bandwidth_available < required_bps)
            {
                generate_event(
                    _event_error,
                    "network:configuration: new configuration applied that has too low of a value for loaded_stream_voice_channel_bandwidth_bps (%d, minimum %d). daldridge wants to know!",
                    g_network_configuration.host_selection.minimum_bandwidth_bps,
                    g_network_configuration.host_selection.voice_bandwidth_bps + required_bps);
            }
        }
    }
    {
        long packet_overhead = transport_get_packet_overhead(_transport_type_udp, _with_voice_none);
        long total_packet_bytes = packet_overhead + g_network_configuration.channel_manager.desired_payload_bytes_simulation;
        long required_10pps_bps = (total_packet_bytes * 10) * 8;
        if (required_10pps_bps > 12288)
        {
            generate_event(
                _event_error,
                "network:configuration: new configuration applied that requires over 12kbps to maintain 10pps. This is bad, daldridge wants to know!");
        }
    }
    {
        s_simulation_event_configuration * event_configurations = g_network_configuration.simulation.events;
        for (e_simulation_event_type event_index = (e_simulation_event_type)0; event_index < k_simulation_event_type_count; event_index++)
        {
            if (event_configurations[event_index].replication_family_index == NONE ||
                VALID_INDEX(event_configurations[event_index].replication_family_index, k_simulation_replication_family_count))
            {
            }
            else
            {
                generate_event(
                    _event_error,
                    "network:configuration: new configuration applied where event %d references invalid family %d. This is bad, daldridge wants to know!",
                    event_index,
                    event_configurations[event_index].replication_family_index);
                event_configurations[event_index].replication_family_index = NONE;
            }
        }
    }
}

void network_configuration_initialize_simulation_constants(void)
{
    s_simulation_configuration & simulation = g_network_configuration.simulation;
    {
        s_sim_sub_064C & sub_064C = simulation.sub_064C;
        sub_064C.m_f32_064C = 0.05f;
        sub_064C.m_f32_0650 = 0.025f;
    }
    {
        s_sim_sub_0654 & sub_0654 = simulation.sub_0654;
        sub_0654.m_f32_0654 = 0.994f;
        sub_0654.m_f32_065C = 0.3f;
        sub_0654.m_f32_0658 = 0.999f;
        sub_0654.m_f32_0660 = 0.7f;
    }
    {
        s_sim_sub_0664 & sub_0664 = simulation.sub_0664;
        sub_0664.m_f32_0664 = -0.3f;
        sub_0664.m_f32_0668 = 1.0f;
        sub_0664.m_f32_066C = 0.5f;
        sub_0664.m_f32_0670 = 0.0f;
    }
    {
        s_sim_sub_0674 & sub_0674 = simulation.sub_0674;
        sub_0674.m_f32_0674 = 0.4f;
        sub_0674.m_f32_0678 = 0.0f;
        sub_0674.m_f32_067C = 3.0f;
        sub_0674.m_f32_0680 = 0.2f;
        sub_0674.m_f32_0684 = 0.0f;
        sub_0674.m_f32_0688 = 1.0f;
    }
    {
        s_sim_sub_068C & sub_068C = simulation.sub_068C;
        sub_068C.m_f32_068C = 0.766f;
        sub_068C.m_f32_0690 = 0.1f;
        sub_068C.m_f32_0694 = 0.998f;
        sub_068C.m_f32_0698 = 0.3f;
    }
    {
        s_sim_sub_069C & sub_069C = simulation.sub_069C;
        sub_069C.m_f32_069C = 100.0f;
        sub_069C.m_f32_06A0 = 1.0f;
        sub_069C.m_f32_06A4 = 0.6f;
        sub_069C.m_u32_06A8 = 0;
        sub_069C.m_u32_06AC = 1000;
    }
    {
        s_sim_sub_06B0 & sub_06B0 = simulation.sub_06B0;
        sub_06B0.m_f32_06B0 = 1.0f;
        sub_06B0.m_f32_06B4 = 0.99f;
        sub_06B0.m_f32_06B8 = 0.5f;
        sub_06B0.m_f32_06BC = 5.0f;
    }
    {
        s_sim_sub_06C0 & sub_06C0 = simulation.sub_06C0;
        sub_06C0.m_u32_06C0 = 6;
        {
            s_sim_sub_06C4 & sub_06C4 = sub_06C0.sub_06C4;
            sub_06C4.m_u32_06C4 = 150;
            sub_06C4.m_u32_06C8 = 600;
            sub_06C4.m_u32_06CC = 10;
            sub_06C4.m_u32_06D0 = 2;
            sub_06C4.m_u32_06D4 = 20;
            sub_06C4.m_u32_06D8 = 10;
            sub_06C4.m_u32_06DC = 0;
            sub_06C4.m_u32_06E0 = 20;
            sub_06C4.m_u32_06E4 = 50;
            sub_06C4.m_u32_06E8 = 100;
        }
        {
            s_sim_sub_06EC & sub_06EC = sub_06C0.sub_06EC;
            sub_06EC.m_u32_06EC = 100;
            sub_06EC.m_u32_06F0 = 200;
            sub_06EC.m_u32_06F4 = 29;
            sub_06EC.m_u32_06F8 = 15;
            sub_06EC.m_u32_06FC = 999999;
            sub_06EC.m_u32_0700 = 1000000;
            sub_06EC.m_u32_0704 = 0;
            sub_06EC.m_u32_0708 = 6;
            sub_06EC.m_u32_070C = 10;
            sub_06EC.m_u32_0710 = 20;
        }
    }
    {
        s_sim_sub_0714 & sub_0714 = simulation.sub_0714;
        sub_0714.m_u32_0714 = 10000;
    }
    {
        s_sim_sub_0718 & sub_0718 = simulation.sub_0718;
        sub_0718.simulation_player_action_timeout_seconds = 2.0f;
        sub_0718.m_u32_071C = 8;
        sub_0718.m_u32_0720 = 8;
        sub_0718.m_u32_0724 = 12;
        sub_0718.m_u32_0728 = 16;
        sub_0718.m_u32_072C = 20;
        sub_0718.m_u32_0730 = 24;
        sub_0718.m_f32_0734 = 0.05f;
        sub_0718.m_f32_0738 = 0.35f;
        sub_0718.m_f32_073C = 0.03f;
        sub_0718.m_f32_0740 = 0.06f;
        sub_0718.m_u32_0744 = 6;
        sub_0718.m_f32_0748 = 0.5f;
        sub_0718.m_f32_074C = 0.95f;
        sub_0718.m_f32_0750 = 0.75f;
    }
    {
        s_sim_sub_0754 & sub_0754 = simulation.sub_0754;
        sub_0754.m_u32_0754 = 8;
        sub_0754.m_u32_0758 = 45000;
        sub_0754.m_u32_075C = 30000;
        sub_0754.m_u32_0760 = 135000;
        sub_0754.m_u32_0764 = 150000;
        sub_0754.m_f32_0768 = 0.25f;
        sub_0754.m_f32_076C = 0.5f;
        sub_0754.m_u32_0770 = 3;
        sub_0754.m_u32_0774 = 2000;
        sub_0754.m_u32_0778 = 5;
        sub_0754.m_u32_077C = 180000;
        sub_0754.m_f32_0780 = 0.9f;
        sub_0754.m_f32_0784 = 0.9f;
        {
            s_sim_sub_0788 & sub_0788 = sub_0754.sub_0788;
            sub_0788.m_u32_0788 = 1000;
            sub_0788.m_u32_078C = 20000;
            sub_0788.m_u32_0790 = 30000;
            sub_0788.m_u32_0794 = 10;
            sub_0788.m_u32_0798 = 10;
            sub_0788.m_f32_079C = 0.016666668f;
        }
        {
            s_sim_sub_07A0 & sub_07A0 = sub_0754.sub_07A0;
            sub_07A0.m_u32_07A0 = 1000;
            sub_07A0.m_u32_07A4 = 30000;
            sub_07A0.m_u32_07A8 = 60000;
            sub_07A0.m_u32_07AC = 1000;
            sub_07A0.m_u32_07B0 = 100;
            sub_07A0.m_f32_07B4 = 0.16666667f;
        }
        {
            s_sim_sub_07B8 & sub_07B8 = sub_0754.sub_07B8;
            sub_07B8.m_u32_07B8 = 500;
            sub_07B8.m_u32_07BC = 10000;
            sub_07B8.m_u32_07C0 = 20000;
            sub_07B8.m_u32_07C4 = 10;
            sub_07B8.m_u32_07C8 = 10;
            sub_07B8.m_f32_07CC = 0.016666668f;
        }
        {
            s_sim_sub_07D0 & sub_07D0 = sub_0754.sub_07D0;
            sub_07D0.m_u32_07D0 = 500;
            sub_07D0.m_u32_07D4 = 30000;
            sub_07D0.m_u32_07D8 = 60000;
            sub_07D0.m_u32_07DC = 1000;
            sub_07D0.m_u32_07E0 = 100;
            sub_07D0.m_f32_07E4 = 0.16666667f;
        }
        {
            s_sim_sub_07E8 & sub_07E8 = sub_0754.sub_07E8;
            sub_07E8.m_u32_07E8 = 1000;
            sub_07E8.m_u32_07EC = 20000;
            sub_07E8.m_u32_07F0 = 30000;
            sub_07E8.m_u32_07F4 = 10;
            sub_07E8.m_u32_07F8 = 10;
            sub_07E8.m_f32_07FC = 0.016666668f;
        }
        {
            s_sim_sub_0800 & sub_0800 = sub_0754.sub_0800;
            sub_0800.m_u32_0800 = 1000;
            sub_0800.m_u32_0804 = 30000;
            sub_0800.m_u32_0808 = 60000;
            sub_0800.m_u32_080C = 1000;
            sub_0800.m_u32_0810 = 100;
            sub_0800.m_f32_0814 = 0.16666667f;
        }
        {
            s_sim_sub_0818 & sub_0818 = sub_0754.sub_0818;
            sub_0818.m_u32_0818 = 500;
            sub_0818.m_u32_081C = 10000;
            sub_0818.m_u32_0820 = 30000;
            sub_0818.m_u32_0824 = 15;
            sub_0818.m_u32_0828 = 15;
            sub_0818.m_f32_082C = 0.025f;
        }
        {
            s_sim_sub_0830 & sub_0830 = sub_0754.sub_0830;
            sub_0830.m_u32_0830 = 500;
            sub_0830.m_u32_0834 = 30000;
            sub_0830.m_u32_0838 = 60000;
            sub_0830.m_u32_083C = 1000;
            sub_0830.m_u32_0840 = 100;
            sub_0830.m_f32_0844 = 0.16666667f;
        }
        sub_0754.m_u32_0848 = 1000;
        sub_0754.m_f32_084C = 2.5f;
        sub_0754.m_f32_0850 = 1.25f;
        sub_0754.m_u32_0854 = -1;
    }
    network_configuration_initialize_simulation_event_constants();
    network_configuration_initialize_simulation_entity_constants();
    {
        s_sim_sub_12C8 & sub_12C8 = simulation.sub_12C8;
        sub_12C8.m_f32_12C8 = 5.0f;
        sub_12C8.m_f32_12CC = 0.25f;
    }
    {
        s_sim_sub_12D0 & sub_12D0 = simulation.sub_12D0;
        sub_12D0.m_f32_12D0 = 0.1f;
        sub_12D0.m_f32_12D4 = 1.0f;
        sub_12D0.m_f32_12D8 = 0.66f;
        sub_12D0.m_f32_12DC = 0.1f;
        sub_12D0.m_f32_12E0 = 0.3f;
        sub_12D0.m_f32_12E4 = 1.0f;
        sub_12D0.m_u8_12E8 = true;
        sub_12D0.m_u8_12E9 = true;
        sub_12D0.m_f32_12EC = 0.3f;
    }
    {
        s_sim_sub_12F0 & sub_12F0 = simulation.sub_12F0;
        sub_12F0.m_f32_12F0 = 1.0f;
    }
}

void network_configuration_initialize_simulation_event_constants(void)
{
    s_simulation_event_configuration * simulation_event_configuration = g_network_configuration.simulation.events;
    for (e_simulation_event_type event_index = (e_simulation_event_type)0; event_index < k_simulation_event_type_count; event_index++)
    {
        simulation_event_configuration[event_index].replication_family_index = NONE;
    }
    simulation_event_configuration[39].weight = 0.9f;
    simulation_event_configuration[39].max_interval_ms = 10000;
    simulation_event_configuration[31].weight = 0.75f;
    simulation_event_configuration[31].max_interval_ms = 5000;
    simulation_event_configuration[31].replication_family_index = 1;
    simulation_event_configuration[41].weight = 0.75f;
    simulation_event_configuration[41].max_interval_ms = 5000;
    simulation_event_configuration[41].replication_family_index = 1;
    simulation_event_configuration[45].weight = 0.75f;
    simulation_event_configuration[45].max_interval_ms = 5000;
    simulation_event_configuration[45].replication_family_index = 1;
    simulation_event_configuration[46].weight = 0.75f;
    simulation_event_configuration[46].max_interval_ms = 5000;
    simulation_event_configuration[48].weight = 0.7f;
    simulation_event_configuration[48].max_interval_ms = 5000;
    simulation_event_configuration[49].weight = 0.7f;
    simulation_event_configuration[49].max_interval_ms = 5000;
    simulation_event_configuration[51].weight = 0.75f;
    simulation_event_configuration[51].max_interval_ms = 5000;
    simulation_event_configuration[17].weight = 0.75f;
    simulation_event_configuration[17].max_interval_ms = 3000;
    simulation_event_configuration[50].weight = 0.7f;
    simulation_event_configuration[50].max_interval_ms = 5000;
    simulation_event_configuration[38].weight = 0.75f;
    simulation_event_configuration[38].max_interval_ms = 5000;
    simulation_event_configuration[38].replication_family_index = 1;
    simulation_event_configuration[20].weight = 0.75f;
    simulation_event_configuration[20].max_interval_ms = 2000;
    simulation_event_configuration[20].replication_family_index = 1;
    simulation_event_configuration[44].weight = 0.7f;
    simulation_event_configuration[44].max_interval_ms = -1;
    simulation_event_configuration[44].replication_family_index = 1;
    simulation_event_configuration[32].weight = 0.7f;
    simulation_event_configuration[32].max_interval_ms = -1;
    simulation_event_configuration[32].replication_family_index = 1;
    simulation_event_configuration[33].weight = 0.7f;
    simulation_event_configuration[33].max_interval_ms = -1;
    simulation_event_configuration[33].replication_family_index = 1;
    simulation_event_configuration[36].weight = 0.68f;
    simulation_event_configuration[36].max_interval_ms = 5000;
    simulation_event_configuration[36].replication_family_index = 1;
    simulation_event_configuration[42].weight = 0.65f;
    simulation_event_configuration[42].max_interval_ms = 5000;
    simulation_event_configuration[34].weight = 0.65f;
    simulation_event_configuration[34].max_interval_ms = -1;
    simulation_event_configuration[34].replication_family_index = 1;
    simulation_event_configuration[37].weight = 0.6f;
    simulation_event_configuration[37].max_interval_ms = 5000;
    simulation_event_configuration[37].replication_family_index = 1;
    simulation_event_configuration[35].weight = 0.6f;
    simulation_event_configuration[35].max_interval_ms = 5000;
    simulation_event_configuration[35].replication_family_index = 1;
    simulation_event_configuration[43].weight = 0.3f;
    simulation_event_configuration[43].max_interval_ms = 5000;
    simulation_event_configuration[47].weight = 0.6f;
    simulation_event_configuration[47].max_interval_ms = 5000;
    simulation_event_configuration[23].weight = 0.68f;
    simulation_event_configuration[23].max_interval_ms = 5000;
    simulation_event_configuration[23].replication_family_index = 1;
    simulation_event_configuration[21].weight = 0.9f;
    simulation_event_configuration[21].max_interval_ms = -1;
    simulation_event_configuration[15].weight = 0.9f;
    simulation_event_configuration[15].max_interval_ms = -1;
    simulation_event_configuration[24].max_distance = 100.0f;
    simulation_event_configuration[24].min_relevance = 0.51f;
    simulation_event_configuration[24].max_relevance = 0.75f;
    simulation_event_configuration[24].max_interval_ms = 1500;
    simulation_event_configuration[24].replication_family_index = 1;
    simulation_event_configuration[40].weight = 0.65f;
    simulation_event_configuration[40].max_interval_ms = 1000;
    simulation_event_configuration[25].max_distance = 100.0f;
    simulation_event_configuration[25].min_relevance = 0.51f;
    simulation_event_configuration[25].max_relevance = 0.75f;
    simulation_event_configuration[25].max_interval_ms = 1500;
    simulation_event_configuration[25].replication_family_index = 1;
    simulation_event_configuration[28].max_distance = 100.0f;
    simulation_event_configuration[28].min_relevance = 0.5f;
    simulation_event_configuration[28].max_relevance = 0.8f;
    simulation_event_configuration[28].max_interval_ms = 5000;
    simulation_event_configuration[28].replication_family_index = 1;
    simulation_event_configuration[30].max_distance = 100.0f;
    simulation_event_configuration[30].min_relevance = 0.5f;
    simulation_event_configuration[30].max_relevance = 0.8f;
    simulation_event_configuration[30].max_interval_ms = 1000;
    simulation_event_configuration[30].replication_family_index = 1;
    simulation_event_configuration[19].max_distance = 100.0f;
    simulation_event_configuration[19].min_relevance = 0.5f;
    simulation_event_configuration[19].max_relevance = 0.75f;
    simulation_event_configuration[19].max_interval_ms = 5000;
    simulation_event_configuration[19].replication_family_index = 1;
    simulation_event_configuration[27].max_distance = 100.0f;
    simulation_event_configuration[27].min_relevance = 0.5f;
    simulation_event_configuration[27].max_relevance = 0.75f;
    simulation_event_configuration[27].max_interval_ms = 5000;
    simulation_event_configuration[27].replication_family_index = 1;
    simulation_event_configuration[14].weight = 0.7f;
    simulation_event_configuration[14].max_interval_ms = 5000;
    simulation_event_configuration[26].max_distance = 100.0f;
    simulation_event_configuration[26].min_relevance = 0.3f;
    simulation_event_configuration[26].max_relevance = 0.7f;
    simulation_event_configuration[26].max_interval_ms = 5000;
    simulation_event_configuration[26].replication_family_index = 1;
    simulation_event_configuration[4].max_distance = 100.0f;
    simulation_event_configuration[4].min_relevance = 0.27f;
    simulation_event_configuration[4].max_relevance = 0.73f;
    simulation_event_configuration[4].max_interval_ms = 5000;
    simulation_event_configuration[0].max_distance = 100.0f;
    simulation_event_configuration[0].min_relevance = 0.25f;
    simulation_event_configuration[0].max_relevance = 0.73f;
    simulation_event_configuration[0].max_interval_ms = 3000;
    simulation_event_configuration[10].max_distance = 100.0f;
    simulation_event_configuration[10].min_relevance = 0.2f;
    simulation_event_configuration[10].max_relevance = 0.7f;
    simulation_event_configuration[10].max_interval_ms = 1000;
    simulation_event_configuration[8].max_distance = 100.0f;
    simulation_event_configuration[8].min_relevance = 0.2f;
    simulation_event_configuration[8].max_relevance = 0.73f;
    simulation_event_configuration[8].max_interval_ms = 5000;
    simulation_event_configuration[8].replication_family_index = 1;
    simulation_event_configuration[22].max_distance = 100.0f;
    simulation_event_configuration[22].min_relevance = 0.2f;
    simulation_event_configuration[22].max_relevance = 0.73f;
    simulation_event_configuration[22].max_interval_ms = 5000;
    simulation_event_configuration[22].replication_family_index = 1;
    simulation_event_configuration[29].max_distance = 100.0f;
    simulation_event_configuration[29].min_relevance = 0.2f;
    simulation_event_configuration[29].max_relevance = 0.73f;
    simulation_event_configuration[29].max_interval_ms = 5000;
    simulation_event_configuration[29].replication_family_index = 1;
    simulation_event_configuration[13].max_distance = 100.0f;
    simulation_event_configuration[13].min_relevance = 0.17f;
    simulation_event_configuration[13].max_relevance = 0.73f;
    simulation_event_configuration[13].max_interval_ms = 3000;
    simulation_event_configuration[18].weight = 0.7f;
    simulation_event_configuration[18].max_interval_ms = 3000;
    simulation_event_configuration[11].max_distance = 100.0f;
    simulation_event_configuration[11].min_relevance = 0.15f;
    simulation_event_configuration[11].max_relevance = 0.73f;
    simulation_event_configuration[11].max_interval_ms = 5000;
    simulation_event_configuration[9].max_distance = 100.0f;
    simulation_event_configuration[9].min_relevance = 0.15f;
    simulation_event_configuration[9].max_relevance = 0.73f;
    simulation_event_configuration[9].max_interval_ms = 5000;
    simulation_event_configuration[9].replication_family_index = 1;
    simulation_event_configuration[1].max_distance = 100.0f;
    simulation_event_configuration[1].min_relevance = 0.1f;
    simulation_event_configuration[1].max_relevance = 0.73f;
    simulation_event_configuration[1].max_interval_ms = 3000;
    simulation_event_configuration[2].max_distance = 100.0f;
    simulation_event_configuration[2].min_relevance = 0.1f;
    simulation_event_configuration[2].max_relevance = 0.73f;
    simulation_event_configuration[2].max_interval_ms = 2000;
    simulation_event_configuration[3].max_distance = 100.0f;
    simulation_event_configuration[3].min_relevance = 0.1f;
    simulation_event_configuration[3].max_relevance = 0.73f;
    simulation_event_configuration[3].max_interval_ms = 2000;
    simulation_event_configuration[12].max_distance = 100.0f;
    simulation_event_configuration[12].min_relevance = 0.1f;
    simulation_event_configuration[12].max_relevance = 0.73f;
    simulation_event_configuration[12].max_interval_ms = 5000;
    simulation_event_configuration[12].replication_family_index = 1;
    simulation_event_configuration[5].max_distance = 100.0f;
    simulation_event_configuration[5].min_relevance = 0.1f;
    simulation_event_configuration[5].max_relevance = 0.73f;
    simulation_event_configuration[5].max_interval_ms = 5000;
    simulation_event_configuration[6].max_distance = 100.0f;
    simulation_event_configuration[6].min_relevance = 0.1f;
    simulation_event_configuration[6].max_relevance = 0.73f;
    simulation_event_configuration[6].max_interval_ms = 5000;
    simulation_event_configuration[7].max_distance = 100.0f;
    simulation_event_configuration[7].min_relevance = 0.1f;
    simulation_event_configuration[7].max_relevance = 0.73f;
    simulation_event_configuration[7].max_interval_ms = 5000;
    simulation_event_configuration[16].max_distance = 20.0f;
    simulation_event_configuration[16].min_relevance = 0.15f;
    simulation_event_configuration[16].max_relevance = 0.73f;
    simulation_event_configuration[16].max_interval_ms = 5000;
    {
        s_simulation_event_configuration zero_simulation_event_configuration = { 0.0f };
        for (long event_index = 0; event_index < k_simulation_event_type_count; event_index++)
        {
            assert_tag_debug_untracked_jul_11_2011(2046, memcmp(&simulation_event_configuration[event_index], &zero_simulation_event_configuration, sizeof(zero_simulation_event_configuration)) != 0);
        }
    }
}

void network_configuration_initialize_simulation_entity_constants(void)
{
    network_configuration_initialize_simulation_entity_creation_constants();
    network_configuration_initialize_simulation_entity_update_constants();
}

void network_configuration_initialize_simulation_entity_creation_constants(void)
{
    s_simulation_entity_configuration * simulation_entity_configuration = g_network_configuration.simulation.entities;
    long entity_index;
    for (entity_index = 0; entity_index <= _simulation_entity_type_custom_engine; entity_index++)
    {
        simulation_entity_configuration[entity_index].creation_configuration.weight = 0.7f;
    }
    simulation_entity_configuration[4].creation_configuration.weight = 0.7f;
    simulation_entity_configuration[7].creation_configuration.weight = 0.5f;
    simulation_entity_configuration[2].creation_configuration.min_relevance = 0.5f;
    simulation_entity_configuration[2].creation_configuration.max_relevance = 0.8f;
    simulation_entity_configuration[2].creation_configuration.max_distance = 100.0f;
    simulation_entity_configuration[3].creation_configuration.min_relevance = 0.5f;
    simulation_entity_configuration[3].creation_configuration.max_relevance = 0.8f;
    simulation_entity_configuration[3].creation_configuration.max_distance = 100.0f;
    simulation_entity_configuration[8].creation_configuration.min_relevance = 0.85f;
    simulation_entity_configuration[8].creation_configuration.max_relevance = 0.9f;
    simulation_entity_configuration[8].creation_configuration.max_distance = 100.0f;
    simulation_entity_configuration[13].creation_configuration.min_relevance = 0.4f;
    simulation_entity_configuration[13].creation_configuration.max_relevance = 0.8f;
    simulation_entity_configuration[13].creation_configuration.max_distance = 100.0f;
    simulation_entity_configuration[12].creation_configuration.min_relevance = 0.35f;
    simulation_entity_configuration[12].creation_configuration.max_relevance = 0.8f;
    simulation_entity_configuration[12].creation_configuration.max_distance = 100.0f;
    simulation_entity_configuration[14].creation_configuration.min_relevance = 0.1f;
    simulation_entity_configuration[14].creation_configuration.max_relevance = 0.8f;
    simulation_entity_configuration[14].creation_configuration.max_distance = 100.0f;
    simulation_entity_configuration[9].creation_configuration.min_relevance = 0.1f;
    simulation_entity_configuration[9].creation_configuration.max_relevance = 0.7f;
    simulation_entity_configuration[9].creation_configuration.max_distance = 100.0f;
    simulation_entity_configuration[10].creation_configuration.min_relevance = 0.1f;
    simulation_entity_configuration[10].creation_configuration.max_relevance = 0.7f;
    simulation_entity_configuration[10].creation_configuration.max_distance = 100.0f;
    simulation_entity_configuration[15].creation_configuration.min_relevance = 0.1f;
    simulation_entity_configuration[15].creation_configuration.max_relevance = 0.65f;
    simulation_entity_configuration[15].creation_configuration.max_distance = 100.0f;
    simulation_entity_configuration[5].creation_configuration.min_relevance = 0.1f;
    simulation_entity_configuration[5].creation_configuration.max_relevance = 0.65f;
    simulation_entity_configuration[5].creation_configuration.max_distance = 100.0f;
    simulation_entity_configuration[6].creation_configuration.min_relevance = 0.1f;
    simulation_entity_configuration[6].creation_configuration.max_relevance = 0.65f;
    simulation_entity_configuration[6].creation_configuration.max_distance = 100.0f;
    simulation_entity_configuration[11].creation_configuration.min_relevance = 0.1f;
    simulation_entity_configuration[11].creation_configuration.max_relevance = 0.6f;
    simulation_entity_configuration[11].creation_configuration.max_distance = 100.0f;
    {
        s_simulation_entity_creation_configuration zero_simulation_entity_creation_configuration = { 0.0f };
        for (long entity_index = 0; entity_index < k_simulation_entity_type_count; entity_index++)
        {
            assert_tag_debug_untracked_jul_11_2011(2127, memcmp(&simulation_entity_configuration[entity_index].creation_configuration, &zero_simulation_entity_creation_configuration, sizeof(zero_simulation_entity_creation_configuration)) != 0);
        }
    }
    g_network_configuration.simulation.entity_default_min_relevance = 0.5f;
    g_network_configuration.simulation.entity_default_max_relevance = 0.8f;
    g_network_configuration.simulation.entity_default_max_distance = 100.0f;
}

void network_configuration_initialize_simulation_entity_update_constants(void)
{
    s_simulation_entity_configuration * simulation_entity_configuration = g_network_configuration.simulation.entities;
    long entity_index;
    for (entity_index = 0; entity_index <= _simulation_entity_type_custom_engine; entity_index++)
    {
        simulation_entity_configuration[entity_index].update_configuration.max_relevance = 1.0f;
        simulation_entity_configuration[entity_index].update_configuration.min_relevance = 0.6f;
        simulation_entity_configuration[entity_index].update_configuration.min_interval_ms = 0;
        simulation_entity_configuration[entity_index].update_configuration.max_interval_ms = 1000;
        simulation_entity_configuration[entity_index].update_configuration.high_velocity_weight = 0.2f;
        simulation_entity_configuration[entity_index].update_configuration.low_velocity_weight = 0.05f;
        simulation_entity_configuration[entity_index].update_configuration.high_angle_weight = 0.67f;
        simulation_entity_configuration[entity_index].update_configuration.low_angle_weight = 0.2f;
        simulation_entity_configuration[entity_index].update_configuration.update_interval_ms = 1000;
        simulation_entity_configuration[entity_index].update_configuration.priority = 0.8f;
        simulation_entity_configuration[entity_index].update_configuration.max_distance = 100.0f;
    }
    simulation_entity_configuration[4].update_configuration.max_distance = 100.0f;
    simulation_entity_configuration[4].update_configuration.max_relevance = 1.0f;
    simulation_entity_configuration[4].update_configuration.min_relevance = 0.0f;
    simulation_entity_configuration[4].update_configuration.min_interval_ms = 0;
    simulation_entity_configuration[4].update_configuration.max_interval_ms = 1000;
    simulation_entity_configuration[4].update_configuration.high_velocity_weight = 0.2f;
    simulation_entity_configuration[4].update_configuration.low_velocity_weight = 0.1f;
    simulation_entity_configuration[4].update_configuration.high_angle_weight = 0.67f;
    simulation_entity_configuration[4].update_configuration.low_angle_weight = 0.35f;
    simulation_entity_configuration[4].update_configuration.update_interval_ms = 3000;
    simulation_entity_configuration[4].update_configuration.priority = 0.8f;
    simulation_entity_configuration[7].update_configuration.max_relevance = 1.0f;
    simulation_entity_configuration[7].update_configuration.min_relevance = 0.6f;
    simulation_entity_configuration[7].update_configuration.min_interval_ms = 0;
    simulation_entity_configuration[7].update_configuration.max_interval_ms = 1000;
    simulation_entity_configuration[7].update_configuration.high_velocity_weight = 0.2f;
    simulation_entity_configuration[7].update_configuration.low_velocity_weight = 0.1f;
    simulation_entity_configuration[7].update_configuration.high_angle_weight = 0.3f;
    simulation_entity_configuration[7].update_configuration.low_angle_weight = 0.2f;
    simulation_entity_configuration[7].update_configuration.update_interval_ms = 3000;
    simulation_entity_configuration[7].update_configuration.priority = 0.4f;
    simulation_entity_configuration[7].update_configuration.max_distance = 100.0f;
    simulation_entity_configuration[2].update_configuration.max_relevance = 1.0f;
    simulation_entity_configuration[2].update_configuration.min_relevance = 0.6f;
    simulation_entity_configuration[2].update_configuration.min_interval_ms = 0;
    simulation_entity_configuration[2].update_configuration.max_interval_ms = 1000;
    simulation_entity_configuration[2].update_configuration.high_velocity_weight = 0.2f;
    simulation_entity_configuration[2].update_configuration.low_velocity_weight = 0.1f;
    simulation_entity_configuration[2].update_configuration.high_angle_weight = 0.67f;
    simulation_entity_configuration[2].update_configuration.low_angle_weight = 0.35f;
    simulation_entity_configuration[2].update_configuration.update_interval_ms = 1000;
    simulation_entity_configuration[2].update_configuration.priority = 0.8f;
    simulation_entity_configuration[2].update_configuration.max_distance = 100.0f;
    simulation_entity_configuration[3].update_configuration.max_relevance = 1.0f;
    simulation_entity_configuration[3].update_configuration.min_relevance = 0.6f;
    simulation_entity_configuration[3].update_configuration.min_interval_ms = 0;
    simulation_entity_configuration[3].update_configuration.max_interval_ms = 1000;
    simulation_entity_configuration[3].update_configuration.high_velocity_weight = 0.2f;
    simulation_entity_configuration[3].update_configuration.low_velocity_weight = 0.1f;
    simulation_entity_configuration[3].update_configuration.high_angle_weight = 0.67f;
    simulation_entity_configuration[3].update_configuration.low_angle_weight = 0.35f;
    simulation_entity_configuration[3].update_configuration.update_interval_ms = 1000;
    simulation_entity_configuration[3].update_configuration.priority = 0.8f;
    simulation_entity_configuration[3].update_configuration.max_distance = 100.0f;
    simulation_entity_configuration[8].update_configuration.max_relevance = 1.0f;
    simulation_entity_configuration[8].update_configuration.min_relevance = 0.6f;
    simulation_entity_configuration[8].update_configuration.min_interval_ms = 0;
    simulation_entity_configuration[8].update_configuration.max_interval_ms = 800;
    simulation_entity_configuration[8].update_configuration.high_velocity_weight = 0.55f;
    simulation_entity_configuration[8].update_configuration.low_velocity_weight = 0.32f;
    simulation_entity_configuration[8].update_configuration.high_angle_weight = 0.7f;
    simulation_entity_configuration[8].update_configuration.low_angle_weight = 0.55f;
    simulation_entity_configuration[8].update_configuration.update_interval_ms = 1000;
    simulation_entity_configuration[8].update_configuration.priority = 0.83f;
    simulation_entity_configuration[8].update_configuration.max_distance = 100.0f;
    simulation_entity_configuration[8].update_configuration.extra_40 = 0.1f;
    simulation_entity_configuration[8].update_configuration.extra_48 = 0.9f;
    simulation_entity_configuration[8].update_configuration.extra_4C = 0.2f;
    simulation_entity_configuration[8].update_configuration.extra_50 = -0.2f;
    simulation_entity_configuration[12].update_configuration.max_relevance = 1.0f;
    simulation_entity_configuration[12].update_configuration.min_relevance = 0.5f;
    simulation_entity_configuration[12].update_configuration.min_interval_ms = 0;
    simulation_entity_configuration[12].update_configuration.max_interval_ms = 800;
    simulation_entity_configuration[12].update_configuration.high_velocity_weight = 0.55f;
    simulation_entity_configuration[12].update_configuration.low_velocity_weight = 0.25f;
    simulation_entity_configuration[12].update_configuration.high_angle_weight = 0.7f;
    simulation_entity_configuration[12].update_configuration.low_angle_weight = 0.55f;
    simulation_entity_configuration[12].update_configuration.update_interval_ms = 1000;
    simulation_entity_configuration[12].update_configuration.priority = 0.83f;
    simulation_entity_configuration[12].update_configuration.max_distance = 100.0f;
    simulation_entity_configuration[12].update_configuration.extra_40 = 0.1f;
    simulation_entity_configuration[12].update_configuration.extra_54 = 0.1f;
    simulation_entity_configuration[12].update_configuration.extra_48 = 0.9f;
    simulation_entity_configuration[13].update_configuration.max_relevance = 1.0f;
    simulation_entity_configuration[13].update_configuration.min_relevance = 0.0f;
    simulation_entity_configuration[13].update_configuration.min_interval_ms = 0;
    simulation_entity_configuration[13].update_configuration.max_interval_ms = 500;
    simulation_entity_configuration[13].update_configuration.high_velocity_weight = 0.6f;
    simulation_entity_configuration[13].update_configuration.low_velocity_weight = 0.3f;
    simulation_entity_configuration[13].update_configuration.high_angle_weight = 0.73f;
    simulation_entity_configuration[13].update_configuration.low_angle_weight = 0.6f;
    simulation_entity_configuration[13].update_configuration.update_interval_ms = 1000;
    simulation_entity_configuration[13].update_configuration.priority = 0.82f;
    simulation_entity_configuration[13].update_configuration.max_distance = 100.0f;
    simulation_entity_configuration[13].update_configuration.extra_44 = 3.0f;
    simulation_entity_configuration[15].update_configuration.max_relevance = 1.0f;
    simulation_entity_configuration[15].update_configuration.min_relevance = 0.25f;
    simulation_entity_configuration[15].update_configuration.min_interval_ms = 200;
    simulation_entity_configuration[15].update_configuration.max_interval_ms = 1000;
    simulation_entity_configuration[15].update_configuration.high_velocity_weight = 0.23f;
    simulation_entity_configuration[15].update_configuration.low_velocity_weight = 0.13f;
    simulation_entity_configuration[15].update_configuration.high_angle_weight = 0.67f;
    simulation_entity_configuration[15].update_configuration.low_angle_weight = 0.23f;
    simulation_entity_configuration[15].update_configuration.update_interval_ms = 1000;
    simulation_entity_configuration[15].update_configuration.priority = 0.8f;
    simulation_entity_configuration[15].update_configuration.max_distance = 100.0f;
    simulation_entity_configuration[15].update_configuration.extra_40 = 0.1f;
    simulation_entity_configuration[14].update_configuration.max_relevance = 1.0f;
    simulation_entity_configuration[14].update_configuration.min_relevance = 0.25f;
    simulation_entity_configuration[14].update_configuration.min_interval_ms = 100;
    simulation_entity_configuration[14].update_configuration.max_interval_ms = 1000;
    simulation_entity_configuration[14].update_configuration.high_velocity_weight = 0.23f;
    simulation_entity_configuration[14].update_configuration.low_velocity_weight = 0.1f;
    simulation_entity_configuration[14].update_configuration.high_angle_weight = 0.6f;
    simulation_entity_configuration[14].update_configuration.low_angle_weight = 0.2f;
    simulation_entity_configuration[14].update_configuration.update_interval_ms = 1000;
    simulation_entity_configuration[14].update_configuration.priority = 0.82f;
    simulation_entity_configuration[14].update_configuration.max_distance = 100.0f;
    simulation_entity_configuration[14].update_configuration.extra_40 = 0.1f;
    simulation_entity_configuration[9].update_configuration.max_relevance = 1.0f;
    simulation_entity_configuration[9].update_configuration.min_relevance = 0.0f;
    simulation_entity_configuration[9].update_configuration.min_interval_ms = 100;
    simulation_entity_configuration[9].update_configuration.max_interval_ms = 1000;
    simulation_entity_configuration[9].update_configuration.high_velocity_weight = 0.23f;
    simulation_entity_configuration[9].update_configuration.low_velocity_weight = 0.1f;
    simulation_entity_configuration[9].update_configuration.high_angle_weight = 0.67f;
    simulation_entity_configuration[9].update_configuration.low_angle_weight = 0.3f;
    simulation_entity_configuration[9].update_configuration.update_interval_ms = 1000;
    simulation_entity_configuration[9].update_configuration.priority = 0.82f;
    simulation_entity_configuration[9].update_configuration.max_distance = 100.0f;
    simulation_entity_configuration[9].update_configuration.extra_40 = 0.1f;
    simulation_entity_configuration[10].update_configuration.max_relevance = 1.0f;
    simulation_entity_configuration[10].update_configuration.min_relevance = 0.5f;
    simulation_entity_configuration[10].update_configuration.min_interval_ms = 100;
    simulation_entity_configuration[10].update_configuration.max_interval_ms = 1000;
    simulation_entity_configuration[10].update_configuration.high_velocity_weight = 0.23f;
    simulation_entity_configuration[10].update_configuration.low_velocity_weight = 0.1f;
    simulation_entity_configuration[10].update_configuration.high_angle_weight = 0.58f;
    simulation_entity_configuration[10].update_configuration.low_angle_weight = 0.3f;
    simulation_entity_configuration[10].update_configuration.update_interval_ms = 1000;
    simulation_entity_configuration[10].update_configuration.priority = 0.82f;
    simulation_entity_configuration[10].update_configuration.max_distance = 100.0f;
    simulation_entity_configuration[10].update_configuration.extra_40 = 0.1f;
    simulation_entity_configuration[5].update_configuration.max_relevance = 1.0f;
    simulation_entity_configuration[5].update_configuration.min_relevance = 0.25f;
    simulation_entity_configuration[5].update_configuration.min_interval_ms = 200;
    simulation_entity_configuration[5].update_configuration.max_interval_ms = 1000;
    simulation_entity_configuration[5].update_configuration.high_velocity_weight = 0.2f;
    simulation_entity_configuration[5].update_configuration.low_velocity_weight = 0.05f;
    simulation_entity_configuration[5].update_configuration.high_angle_weight = 0.63f;
    simulation_entity_configuration[5].update_configuration.low_angle_weight = 0.2f;
    simulation_entity_configuration[5].update_configuration.update_interval_ms = 1000;
    simulation_entity_configuration[5].update_configuration.priority = 0.8f;
    simulation_entity_configuration[5].update_configuration.max_distance = 100.0f;
    simulation_entity_configuration[6].update_configuration.max_relevance = 1.0f;
    simulation_entity_configuration[6].update_configuration.min_relevance = 0.8f;
    simulation_entity_configuration[6].update_configuration.min_interval_ms = 200;
    simulation_entity_configuration[6].update_configuration.max_interval_ms = 1000;
    simulation_entity_configuration[6].update_configuration.high_velocity_weight = 0.24f;
    simulation_entity_configuration[6].update_configuration.low_velocity_weight = 0.1f;
    simulation_entity_configuration[6].update_configuration.high_angle_weight = 0.67f;
    simulation_entity_configuration[6].update_configuration.low_angle_weight = 0.3f;
    simulation_entity_configuration[6].update_configuration.update_interval_ms = 1000;
    simulation_entity_configuration[6].update_configuration.priority = 0.83f;
    simulation_entity_configuration[6].update_configuration.max_distance = 100.0f;
    simulation_entity_configuration[11].update_configuration.max_relevance = 1.0f;
    simulation_entity_configuration[11].update_configuration.min_relevance = 0.7f;
    simulation_entity_configuration[11].update_configuration.min_interval_ms = 100;
    simulation_entity_configuration[11].update_configuration.max_interval_ms = 1000;
    simulation_entity_configuration[11].update_configuration.high_velocity_weight = 0.19f;
    simulation_entity_configuration[11].update_configuration.low_velocity_weight = 0.04f;
    simulation_entity_configuration[11].update_configuration.high_angle_weight = 0.6f;
    simulation_entity_configuration[11].update_configuration.low_angle_weight = 0.19f;
    simulation_entity_configuration[11].update_configuration.update_interval_ms = 1000;
    simulation_entity_configuration[11].update_configuration.priority = 0.79f;
    simulation_entity_configuration[11].update_configuration.max_distance = 100.0f;
    simulation_entity_configuration[11].update_configuration.extra_40 = 0.1f;
    {
        s_simulation_entity_update_configuration zero_simulation_entity_update_configuration = { 0.0f };
        for (long entity_index = 0; entity_index < k_simulation_entity_type_count; entity_index++)
        {
            assert_tag_debug_untracked_jul_11_2011(2395, memcmp(&simulation_entity_configuration[entity_index].update_configuration, &zero_simulation_entity_update_configuration, sizeof(zero_simulation_entity_update_configuration)) != 0);
        }
    }
}

void network_configuration_initialize_channel_manager_constants(void)
{
    s_network_channel_manager_configuration & channel_manager = g_network_configuration.channel_manager;
    channel_manager.m_u32_1394 = 1;
    channel_manager.m_u32_1398 = 0;
    channel_manager.m_u32_13B8 = 3;
    channel_manager.m_u32_13BC = 0;
    channel_manager.m_u32_13C0 = 500;
    channel_manager.m_u32_13C4 = 500;
    channel_manager.m_u32_13DC = 3;
    channel_manager.m_u32_13E0 = 500;
    channel_manager.m_u32_13E4 = 500;
    channel_manager.m_u32_13E8 = 1000;
    channel_manager.m_u32_1400 = 4;
    channel_manager.m_u32_1404 = 500;
    channel_manager.m_u32_1408 = 500;
    channel_manager.m_u32_140C = 1000;
    channel_manager.m_u32_1410 = 2000;
    channel_manager.m_u32_1424 = 15000;
    channel_manager.channel_update_interval_ms = 1000;
    channel_manager.m_u32_142C = 2000;
    channel_manager.m_u32_1430 = 500;
    channel_manager.m_u32_1434 = 2000;
    channel_manager.m_u32_144C = 1000;
    channel_manager.m_u32_1450 = 5000;
    channel_manager.m_u32_1438 = 4000;
    channel_manager.m_u32_143C = 4000;
    channel_manager.m_u32_1440 = 4000;
    channel_manager.m_u32_1444 = 20000;
    channel_manager.m_u32_1448 = 2;
    channel_manager.m_f32_1454 = 0.5f;
    channel_manager.m_f32_1458 = 1.0f;
    channel_manager.m_f32_145C = 30.0f;
    channel_manager.m_f32_1460 = 30.0f;
    channel_manager.m_f32_1464 = 30.0f;
    channel_manager.m_u32_1468 = 7;
    channel_manager.m_f32_146C = 1.0f;
    channel_manager.m_f32_1470 = 0.6666667f;
    channel_manager.m_f32_1474 = 0.5f;
    channel_manager.m_f32_1478 = 0.33333334f;
    channel_manager.m_f32_147C = 0.25f;
    channel_manager.m_f32_1480 = 0.2f;
    channel_manager.m_f32_1484 = 0.1f;
    channel_manager.m_u32_14AC = 200;
    channel_manager.packets_per_second = 5.0f;
    channel_manager.m_u32_14B4 = 2000;
    channel_manager.m_u32_14B8 = 2000;
    channel_manager.m_u32_14BC = 30;
    channel_manager.m_u32_14C0 = 64;
    channel_manager.desired_payload_bytes_simulation = 88;
    channel_manager.m_f32_14C8 = 0.33333334f;
    channel_manager.m_u32_14CC = 10240;
    channel_manager.m_u32_14D0 = 50;
    channel_manager.m_u32_14D4 = 50;
    channel_manager.m_u8_14D8 = true;
    channel_manager.m_u32_14DC = 1024;
    channel_manager.m_u32_14E0 = 524288;
    channel_manager.m_u32_14E4 = 33840;
    channel_manager.m_u32_14E8 = 393216;
    channel_manager.m_u32_14EC = 524288;
    channel_manager.m_u32_14F0 = 50;
    channel_manager.m_u32_14F4 = 75;
    channel_manager.m_u32_14F8 = 75;
    channel_manager.m_u32_14FC = 46080;
    channel_manager.m_u32_1500 = 23552;
    channel_manager.m_u32_1504 = 35840;
    channel_manager.m_u32_1508 = 46080;
    channel_manager.m_u32_150C = 30720;
    channel_manager.m_u32_1510 = 40960;
    channel_manager.m_u32_1514 = 40960;
    channel_manager.m_u32_1518 = 30720;
    channel_manager.m_u32_151C = 46080;
    channel_manager.m_u32_1520 = channel_manager.m_u32_14E0;
    channel_manager.m_u32_1524 = 12288;
    channel_manager.m_u32_1528 = channel_manager.m_u32_150C;
    channel_manager.m_u32_152C = channel_manager.m_u32_1510;
    channel_manager.m_u32_1530 = 5;
    channel_manager.m_f32_1534 = 0.125f;
    channel_manager.m_u32_1538 = 5000;
    channel_manager.m_u32_153C = channel_manager.m_u32_1530 * 4;
    channel_manager.m_u32_1540 = channel_manager.m_u32_1530 * 2;
    channel_manager.m_u32_1544 = channel_manager.m_u32_1530 * 20;
    channel_manager.m_u32_1548 = channel_manager.m_u32_1530 * 3;
    channel_manager.m_u32_154C = channel_manager.m_u32_1530 * 30;
    channel_manager.m_u32_1550 = channel_manager.m_u32_1530;
    channel_manager.m_u32_1554 = 6;
    channel_manager.m_u32_1558 = 8192;
    channel_manager.m_f32_155C = 0.33333334f;
    channel_manager.m_u32_1560 = 4096;
    channel_manager.client_badness_rating_threshold = 25;
    channel_manager.disable_bad_client_anticheating = false;
    channel_manager.disable_bad_connectivity_anticheating = false;
    channel_manager.disable_bad_bandwidth_anticheating = false;
    if (g_network_configuration_client_badness_rating_threshold_override != NONE)
    {
        channel_manager.client_badness_rating_threshold = g_network_configuration_client_badness_rating_threshold_override;
    }
    if (g_network_configuration_disable_bad_client_anticheating_override != NONE)
    {
        channel_manager.disable_bad_client_anticheating = (g_network_configuration_disable_bad_client_anticheating_override != 0);
    }
    if (g_network_configuration_disable_bad_connectivity_anticheating_override != NONE)
    {
        channel_manager.disable_bad_connectivity_anticheating = (g_network_configuration_disable_bad_connectivity_anticheating_override != 0);
    }
    if (g_network_configuration_disable_bad_bandwidth_anticheating_override != NONE)
    {
        channel_manager.disable_bad_bandwidth_anticheating = (g_network_configuration_disable_bad_bandwidth_anticheating_override != 0);
    }
    channel_manager.m_u32_156C = 9999;
    channel_manager.m_u32_1570 = 1000;
    channel_manager.m_u32_1574 = 5;
    channel_manager.m_u32_1578 = 4096;
    channel_manager.m_u32_157C = 128;
    channel_manager.m_u32_1580 = 4096;
    channel_manager.m_u32_1584 = 128;
    channel_manager.m_u32_1588 = 2;
    channel_manager.m_u32_158C = 30000;
    channel_manager.m_u32_1590 = 30000;
    channel_manager.m_f32_1594 = 0.125f;
    channel_manager.m_f32_1598 = 0.25f;
    channel_manager.m_u32_159C = 2;
    channel_manager.m_u32_15A0 = 10;
    channel_manager.m_u32_15A4 = 4;
    channel_manager.m_u32_15A8 = 2;
    channel_manager.m_u32_15AC = 4096;
    channel_manager.m_u32_15B0 = 4;
    channel_manager.m_u32_15B4 = 25;
    channel_manager.m_u32_15B8 = 200;
    channel_manager.m_u32_15BC = 2;
    channel_manager.m_u32_15C0 = 3;
    channel_manager.m_u32_15C4 = 2;
    channel_manager.m_u32_15C8 = 2;
    channel_manager.m_u32_15CC = 8192;
    channel_manager.m_u32_15D0 = 16384;
    channel_manager.m_u32_15D4 = 4096;
    channel_manager.m_u32_15D8 = 8192;
    channel_manager.m_u32_15DC = 800;
    channel_manager.m_u32_15E0 = 15;
    channel_manager.m_u32_15E4 = 4;
    channel_manager.m_u32_15E8 = 125;
    channel_manager.m_u32_15EC = 50;
    channel_manager.m_u32_15F0 = 100;
    channel_manager.m_u32_15F4 = 131072;
    channel_manager.m_u32_15F8 = 32768;
    channel_manager.m_u32_15FC = 250;
    channel_manager.m_u32_1600 = 100;
    channel_manager.m_u32_1604 = 20;
    channel_manager.m_u32_1608 = 120;
    channel_manager.m_u32_160C = 16;
    channel_manager.m_u32_1610 = 2;
    channel_manager.m_u32_1614 = 1;
    channel_manager.m_u32_1618 = 4;
    channel_manager.m_u32_161C = 5;
    channel_manager.m_u32_1620 = 2000;
    channel_manager.m_u8_1624 = false;
    channel_manager.m_u8_1625 = false;
    channel_manager.m_u32_1628 = 12288;
    channel_manager.m_u8_162C = true;
    channel_manager.m_u8_162D = false;
    channel_manager.m_u8_162E = false;
    channel_manager.m_u8_162F = true;
    channel_manager.m_u8_1630 = true;
    channel_manager.m_u32_1634 = 60;
    channel_manager.m_u32_1638 = 4;
    channel_manager.m_u32_163C = 1;
    channel_manager.m_u32_1640 = 1024;
    channel_manager.m_u32_1644 = 0;
    channel_manager.m_u32_1648 = 2;
    channel_manager.m_u32_164C = 3000;
    channel_manager.m_u32_1650 = 5000;
    channel_manager.m_u32_1654 = 3000;
    channel_manager.m_f32_1658 = 0.8f;
    channel_manager.m_u32_165C = 1024;
    channel_manager.m_u32_1660 = 3000;
    channel_manager.m_u32_1664 = 128;
    channel_manager.m_u32_1668 = 8192;
    channel_manager.m_u32_166C = 2;
    channel_manager.m_u32_1670 = 1024;
    channel_manager.m_u32_1674 = 0;
    channel_manager.m_u32_1678 = 2;
    channel_manager.m_u32_167C = 3000;
    channel_manager.m_u32_1680 = 3000;
    channel_manager.m_u32_1684 = 3000;
    channel_manager.m_f32_1688 = 0.8f;
    channel_manager.m_u32_168C = 1024;
    channel_manager.m_u32_1690 = 3000;
    channel_manager.m_u32_1694 = 0;
    channel_manager.m_u32_1698 = 0;
    channel_manager.m_u32_169C = 0;
    channel_manager.m_u32_16A0 = 1024;
    channel_manager.m_u32_16A4 = 0;
    channel_manager.m_u32_16A8 = 2;
    channel_manager.m_u32_16AC = 3000;
    channel_manager.m_u32_16B0 = 1000;
    channel_manager.m_u32_16B4 = 3000;
    channel_manager.m_f32_16B8 = 0.8f;
    channel_manager.m_u32_16BC = 1024;
    channel_manager.m_u32_16C0 = 3000;
    channel_manager.m_u32_16C4 = 128;
    channel_manager.m_u32_16C8 = 8192;
    channel_manager.m_u32_16CC = 2;
    channel_manager.m_u32_16D0 = 1024;
    channel_manager.m_u32_16D4 = 0;
    channel_manager.m_u32_16D8 = 2;
    channel_manager.m_u32_16DC = 4000;
    channel_manager.m_u32_16E0 = 3000;
    channel_manager.m_u32_16E4 = 4000;
    channel_manager.m_f32_16E8 = 0.8f;
    channel_manager.m_u32_16EC = 1024;
    channel_manager.m_u32_16F0 = 4000;
    channel_manager.m_u32_16F4 = 128;
    channel_manager.m_u32_16F8 = 8192;
    channel_manager.m_u32_16FC = 2;
    channel_manager.m_u32_1700 = 5000;
    channel_manager.m_u32_1704 = 1;
    channel_manager.m_u32_1708 = 5;
    channel_manager.m_u32_170C = 4;
    channel_manager.m_u32_1710 = 40;
    channel_manager.m_f32_1714 = 2.0f;
    channel_manager.m_u32_1718 = 10;
    channel_manager.m_u32_171C = 4;
    channel_manager.m_u32_1720 = 5;
    channel_manager.m_u32_1724 = 4;
    channel_manager.m_u32_1728 = 36864;
    channel_manager.m_u32_172C = 10;
    channel_manager.m_f32_1730 = 0.5f;
    channel_manager.m_f32_1734 = 0.75f;
    channel_manager.m_f32_1738 = 0.1f;
    channel_manager.m_f32_173C = 0.5f;
    channel_manager.m_f32_1740 = 0.15f;
    channel_manager.m_f32_1744 = 0.05f;
    channel_manager.m_f32_1748 = 7.0f;
    channel_manager.m_f32_174C = 5.0f;
}

bool network_configuration_custom_games_enabled(void)
{
    bool result = !g_network_configuration.sub_186C.custom_games_enabled;
    if (g_network_configuration_custom_games_enabled_override != NONE)
    {
        result = (g_network_configuration_custom_games_enabled_override != 0);
    }
    return result;
}

long network_configuration_client_badness_rating_threshold(void)
{
    long result = g_network_configuration.channel_manager.client_badness_rating_threshold;
    if (g_network_configuration_client_badness_rating_threshold_override != NONE)
    {
        result = g_network_configuration_client_badness_rating_threshold_override;
    }
    return result;
}

bool network_configuration_disable_bad_client_anticheating(void)
{
    bool result = g_network_configuration.channel_manager.disable_bad_client_anticheating;
    if (g_network_configuration_disable_bad_client_anticheating_override != NONE)
    {
        result = (g_network_configuration_disable_bad_client_anticheating_override != 0);
    }
    return result;
}

bool network_configuration_disable_bad_connectivity_anticheating(void)
{
    bool result = g_network_configuration.channel_manager.disable_bad_connectivity_anticheating;
    if (g_network_configuration_disable_bad_connectivity_anticheating_override != NONE)
    {
        result = (g_network_configuration_disable_bad_connectivity_anticheating_override != 0);
    }
    return result;
}

bool network_configuration_disable_bad_bandwidth_anticheating(void)
{
    bool result = g_network_configuration.channel_manager.disable_bad_bandwidth_anticheating;
    if (g_network_configuration_disable_bad_bandwidth_anticheating_override != NONE)
    {
        result = (g_network_configuration_disable_bad_bandwidth_anticheating_override != 0);
    }
    return result;
}

long network_configuration_maximum_multiplayer_split_screen(void)
{
    long result = g_network_configuration.sub_186C.maximum_multiplayer_split_screen;
    if (g_network_configuration_maximum_multiplayer_split_screen_override != NONE)
    {
        result = g_network_configuration_maximum_multiplayer_split_screen_override;
    }
    return result;
}

long network_configuration_get_map_index_from_map_id(e_map_id map_id)
{
    long result = NONE;
    for (long index = 0; index < (unsigned long)k_network_configuration_map_count; index++)
    {
        if (g_network_configuration.map_information[index].map_id == map_id)
        {
            result = index;
            break;
        }
    }
    return result;
}

e_map_id network_configuration_get_map_id_from_map_index(long map_index)
{
    e_map_id result = g_network_configuration.map_information[map_index].map_id;
    return result;
}

bool network_configuration_crash_on_dirty_disc_error(void)
{
    return g_network_configuration.crash_handling.crash_on_dirty_disc_error;
}

bool network_configuration_display_crash_handling_ui(void)
{
    bool result = g_network_configuration.crash_handling.display_crash_handling_ui;
    if (g_network_configuration_crash_handling_ui_display_override != NONE)
    {
        result = (g_network_configuration_crash_handling_ui_display_override != 0);
    }
    return result;
}

e_minidump_generation network_configuration_get_minidump_generation_type(void)
{
    e_minidump_generation result = (e_minidump_generation)g_network_configuration.crash_handling.minidump_generation_type;
    if (g_network_configuration_crash_handling_minidump_type_override != NONE &&
        g_network_configuration_crash_handling_minidump_type_override >= 0 &&
        g_network_configuration_crash_handling_minidump_type_override < k_minidump_generation_count)
    {
        result = (e_minidump_generation)g_network_configuration_crash_handling_minidump_type_override;
    }
    return result;
}

bool network_configuration_notify_changed(void)
{
    s_network_storage_title_files * title_files = network_storage_files_get_title_files();
    g_network_configuration = *title_files->network_configuration.get();
    network_configuration_sanitize();
    global_preferences_set_qos_maximum_simultaneous_responses(g_network_configuration.sub_05A8.qos_maximum_simultaneous_responses);
    player_rewards_notify_network_configuration_changed();
    return true;
}

long network_configuration_get_specialized_replication_family_index_from_config_family_index(long family_index, long absolute_player_index)
{
    long result = NONE;
    if (family_index != NONE)
    {
        s_replication_family_configuration & family = get_network_configuration().replication.families[family_index];
        result = 0;
        for (long index = 0; index < family_index; index++)
        {
            s_replication_family_configuration & other_family = get_network_configuration().replication.families[index];
            if (other_family.specialized_per_player)
            {
                result += 17;
            }
            else
            {
                result += 1;
            }
        }
        if (family.specialized_per_player)
        {
            if (absolute_player_index == NONE)
            {
                result += 16;
            }
            else
            {
                assert_tag_debug_untracked_jul_11_2011(3439, VALID_INDEX(absolute_player_index, k_network_maximum_players_per_session));
                result += absolute_player_index;
            }
        }
    }
    return result;
}

long network_configuration_get_specialized_replication_family_index(long event_type, long absolute_player_index)
{
    long specialized_family_index = NONE;
    long family_index = get_network_configuration().simulation.events[event_type].replication_family_index;
    specialized_family_index = network_configuration_get_specialized_replication_family_index_from_config_family_index(family_index, absolute_player_index);
    if (family_index != NONE)
    {
        s_replication_family_configuration & family = get_network_configuration().replication.families[family_index];
        bool specialized = family.specialized_per_player;
        if (specialized && absolute_player_index == NONE)
        {
            generate_event(
                _event_warning,
                "networking:simulation:events: Event %d claims to be in a family that is specialized per player, but failed to give us a valid player index.",
                event_type);
        }
    }
    return specialized_family_index;
}

bool network_configuration_event_type_is_in_replication_family(long event_type)
{
    long family_index = get_network_configuration().simulation.events[event_type].replication_family_index;
    return family_index != NONE;
}

#pragma pop_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
