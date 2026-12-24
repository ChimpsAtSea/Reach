#ifndef __NETWORK_CONFIGURATION_H__
#define __NETWORK_CONFIGURATION_H__
#pragma once

/* ---------- headers */

#include <wchar.h>
#include "blamlib\player_grades.h"
#include "foundation\baselib\datatypes\static_array.h"
#include "omaha\cseries\minidump_writer.h"
#include "omaha\game\game_options.h"
#include "omaha\memory\static_arrays.h"
#include "omaha\networking\tools\network_blf.h"
#include "omaha\simulation\game_interface\simulation_game_entities.h"
#include "omaha\simulation\game_interface\simulation_game_events.h"

/* ---------- constants */

enum e_network_configuration_state
{
    _network_configuration_state_pending = 0,
    _network_configuration_state_unavailable = 1,
    _network_configuration_state_available = 2,
    k_network_configuration_state_count
};

enum e_host_selection_mode
{
    _host_selection_mode_lobby = 0,
    _host_selection_mode_distributed = 1,
    _host_selection_mode_synchronous = 2,
    k_host_selection_mode_count = 3
};

enum e_host_selection_factor
{
    _host_selection_factor_connectivity = 0,
    _host_selection_factor_is_existing_host = 1,
    _host_selection_factor_estimated_bandwidth_meets_good_threshold = 2,
    _host_selection_factor_estimated_bandwidth_meets_great_threshold = 3,
    _host_selection_factor_estimated_bandwidth = 4,
    _host_selection_factor_congesting_below_good_threshold = 5,
    _host_selection_factor_latency_meets_good_threshold = 6,
    _host_selection_factor_latency_meets_great_threshold = 7,
    _host_selection_factor_latency = 8,
    _host_selection_factor_estimated_latency = 9,
    _host_selection_factor_latency_variance_below_good_threshold = 10,
    _host_selection_factor_latency_variance_below_great_threshold = 11,
    _host_selection_factor_estimated_latency_variance_below_good_threshold = 12,
    _host_selection_factor_estimated_latency_variance_below_great_threshold = 13,
    _host_selection_factor_packet_loss = 14,
    _host_selection_factor_estimated_packet_loss = 15,
    _host_selection_factor_estimated_congestion_variance = 16,
    _host_selection_factor_local_user_count = 17,
    _host_selection_factor_has_gamestate = 18,
    _host_selection_factor_open_nat = 19,
    _host_selection_factor_host_badness = 20,
    _host_selection_factor_client_badness = 21,
    _host_selection_factor_connectivity_badness = 22,
    k_host_selection_factor_count = 23
};

enum e_network_banhammer_upload_failure_type
{
    _network_banhammer_upload_failure_type_0 = 0,
    _network_banhammer_upload_failure_type_1 = 1,
    _network_banhammer_upload_failure_type_2 = 2,
    _network_banhammer_upload_failure_type_3 = 3,
    k_network_banhammer_upload_failure_type_count = 4
};

enum e_online_lsp_service_type
{
    _online_lsp_service_type_5 = 5,
    k_online_lsp_service_type_count = 8
};

enum
{
    k_simulation_replication_family_count = 10,
    k_network_configuration_map_count = 64,
};

/* ---------- definitions */

template<long k_maximum_count>
class c_static_string;

struct s_host_selection_mode_string_resolver
{
    static void to_string(e_host_selection_mode value, c_static_string<64> * buffer);
};

struct s_host_selection_factor_string_resolver
{
    static void to_string(e_host_selection_factor value, c_static_string<64> * buffer);
};

typedef c_enum_no_init<e_host_selection_mode, unsigned char, 0, k_host_selection_mode_count, s_host_selection_mode_string_resolver> c_host_selection_mode;
typedef c_enum_no_init<e_host_selection_factor, unsigned char, 0, k_host_selection_factor_count, s_host_selection_factor_string_resolver> c_host_selection_factor;

struct s_host_selection_mode_configuration
{
    long m_u32_005C; // 0x005C (rel +0x0000)
    long m_u32_0060; // 0x0060 (rel +0x0004)
    long m_u32_0064; // 0x0064 (rel +0x0008)
    long m_u32_0068; // 0x0068 (rel +0x000C)
    long m_u32_006C; // 0x006C (rel +0x0010)
    long m_u32_0070; // 0x0070 (rel +0x0014)
    unsigned char m_pad_0074[0x8];
    float m_f32_007C; // 0x007C (rel +0x0020)
    unsigned char m_pad_0080[0x24];
    float m_f32_00A4; // 0x00A4 (rel +0x0048)
    unsigned char m_pad_00A8[0x28];
    long sort_order[k_host_selection_factor_count]; // 0x74..0xCF
    float weights[k_host_selection_factor_count]; // 0xD0..0x12B
}; // 0x12C

struct s_host_selection_configuration
{
    long m_u32_000C; // 0x000C (rel +0x0000)
    long m_u32_0010; // 0x0010 (rel +0x0004)
    float m_f32_0014; // 0x0014 (rel +0x0008)
    long m_u32_0018; // 0x0018 (rel +0x000C)
    float m_f32_001C; // 0x001C (rel +0x0010)
    float m_f32_0020; // 0x0020 (rel +0x0014)
    float m_f32_0024; // 0x0024 (rel +0x0018)
    long m_u32_0028; // 0x0028 (rel +0x001C)
    long m_u32_002C; // 0x002C (rel +0x0020)
    long m_u32_0030; // 0x0030 (rel +0x0024)
    long m_u32_0034; // 0x0034 (rel +0x0028)
    long m_u32_0038; // 0x0038 (rel +0x002C)
    long m_u32_003C; // 0x003C (rel +0x0030)
    long m_u32_0040; // 0x0040 (rel +0x0034)
    long m_u32_0044; // 0x0044 (rel +0x0038)
    float m_f32_0048; // 0x0048 (rel +0x003C)
    float m_f32_004C; // 0x004C (rel +0x0040)
    float m_f32_0050; // 0x0050 (rel +0x0044)
    float m_f32_0054; // 0x0054 (rel +0x0048)
    bool m_u8_0058; // 0x0058 (rel +0x004C)
    unsigned char m_pad_0059[0x3];
    s_host_selection_mode_configuration modes[k_host_selection_mode_count];
    float m_f32_03E0; // 0x03E0 (rel +0x0000)
    float m_f32_03E4; // 0x03E4 (rel +0x0004)
    long minimum_bandwidth_bps; // 0x03E8 (rel +0x0008)
    long voice_bandwidth_bps; // 0x03EC (rel +0x000C)
    long m_u32_03F0; // 0x03F0 (rel +0x0010)
    float m_f32_03F4; // 0x03F4 (rel +0x0014)
    float m_f32_03F8; // 0x03F8 (rel +0x0018)
    float m_f32_03FC; // 0x03FC (rel +0x001C)
    float m_f32_0400; // 0x0400 (rel +0x0020)
    float m_f32_0404; // 0x0404 (rel +0x0024)
    float m_f32_0408; // 0x0408 (rel +0x0028)
    long m_u32_040C; // 0x040C (rel +0x002C)
    long m_u32_0410; // 0x0410 (rel +0x0030)
    float m_f32_0414; // 0x0414 (rel +0x0034)
    float m_f32_0418; // 0x0418 (rel +0x0038)
    float m_f32_041C; // 0x041C (rel +0x003C)
    long m_u32_0420; // 0x0420 (rel +0x0040)
    long m_u32_0424; // 0x0424 (rel +0x0044)
    float m_f32_0428; // 0x0428 (rel +0x0048)
    float m_f32_042C; // 0x042C (rel +0x004C)
    long m_u32_0430; // 0x0430 (rel +0x0050)
    long m_u32_0434; // 0x0434 (rel +0x0054)
    float m_f32_0438; // 0x0438 (rel +0x0058)
    float m_f32_043C; // 0x043C (rel +0x005C)
    long m_u32_0440; // 0x0440 (rel +0x0060)
    long m_u32_0444; // 0x0444 (rel +0x0064)
    float m_f32_0448; // 0x0448 (rel +0x0068)
    float m_f32_044C; // 0x044C (rel +0x006C)
    long m_u32_0450; // 0x0450 (rel +0x0070)
    long m_u32_0454; // 0x0454 (rel +0x0074)
    float m_f32_0458; // 0x0458 (rel +0x0078)
    float m_f32_045C; // 0x045C (rel +0x007C)
    long m_u32_0460; // 0x0460 (rel +0x0080)
    long m_u32_0464; // 0x0464 (rel +0x0084)
    float m_f32_0468; // 0x0468 (rel +0x0088)
    float m_f32_046C; // 0x046C (rel +0x008C)
}; // 0x464

struct s_simulation_event_configuration
{
    float weight; // 0x0
    long max_interval_ms; // 0x4
    float max_distance; // 0x8
    float min_relevance; // 0xC
    float max_relevance; // 0x10
    long replication_family_index; // 0x14
}; // 0x18

struct s_simulation_entity_creation_configuration
{
    float weight; // 0x0
    float max_distance; // 0x4
    float min_relevance; // 0x8
    float max_relevance; // 0xC
}; // 0x10

struct s_simulation_entity_update_configuration
{
    float unknown_00; // 0x0 (entity + 0x10)
    float max_distance; // 0x4 (entity + 0x14)
    float min_relevance; // 0x8 (entity + 0x18)
    float max_relevance; // 0xC (entity + 0x1C)
    long min_interval_ms; // 0x10 (entity + 0x20)
    long max_interval_ms; // 0x14 (entity + 0x24)
    float low_velocity_weight; // 0x18 (entity + 0x28)
    float high_velocity_weight; // 0x1C (entity + 0x2C)
    float low_angle_weight; // 0x20 (entity + 0x30)
    float high_angle_weight; // 0x24 (entity + 0x34)
    long update_interval_ms; // 0x28 (entity + 0x38)
    float priority; // 0x2C (entity + 0x3C)
    float extra_40; // 0x30 (entity + 0x40)
    float extra_44; // 0x34 (entity + 0x44)
    float extra_48; // 0x38 (entity + 0x48)
    float extra_4C; // 0x3C (entity + 0x4C)
    float extra_50; // 0x40 (entity + 0x50)
    float extra_54; // 0x44 (entity + 0x54)
}; // 0x48

struct s_simulation_entity_configuration
{
    s_simulation_entity_creation_configuration creation_configuration; // 0x0
    s_simulation_entity_update_configuration update_configuration; // 0x10
}; // 0x58

struct s_banhammer_upload_failure_configuration
{
    bool enabled; // 0x0
    unsigned char pad[3]; // 0x1
    long max_retries; // 0x4
}; // 0x8

struct s_banhammer_configuration
{
    long m_u32_05D4; // 0x05D4 (rel +0x0000)
    long m_u32_05D8; // 0x05D8 (rel +0x0004)
    short m_u16_05DC; // 0x05DC (rel +0x0008)
    short m_u16_05DE; // 0x05DE (rel +0x000A)
    long m_u32_05E0; // 0x05E0 (rel +0x000C)
    s_static_array<s_banhammer_upload_failure_configuration, k_network_banhammer_upload_failure_type_count> upload_failures;
    long m_u32_0604; // 0x0604 (rel +0x0000)
    bool m_u8_0608; // 0x0608 (rel +0x0004)
    bool m_u8_0609; // 0x0609 (rel +0x0005)
    unsigned char m_pad_060A[0x2];
    long m_u32_060C; // 0x060C (rel +0x0008)
    long m_u32_0610; // 0x0610 (rel +0x000C)
    long m_u32_0614; // 0x0614 (rel +0x0010)
    long m_u32_0618; // 0x0618 (rel +0x0014)
    long m_u32_061C; // 0x061C (rel +0x0018)
    long m_u32_0620; // 0x0620 (rel +0x001C)
    bool m_u8_0624; // 0x0624 (rel +0x0020)
    unsigned char m_pad_0625[0x3];
    long m_u32_0628; // 0x0628 (rel +0x0024)
    bool m_u8_062C; // 0x062C (rel +0x0028)
    unsigned char m_pad_062D[0x3];
    long m_u32_0630; // 0x0630 (rel +0x002C)
    bool m_u8_0634; // 0x0634 (rel +0x0030)
    unsigned char m_pad_0635[0x3];
    long m_u32_0638; // 0x0638 (rel +0x0034)
    bool m_u8_063C; // 0x063C (rel +0x0038)
    unsigned char m_pad_063D[0x3];
    long m_u32_0640; // 0x0640 (rel +0x003C)
    bool m_u8_0644; // 0x0644 (rel +0x0040)
    unsigned char m_pad_0645[0x3];
    long m_u32_0648; // 0x0648 (rel +0x0044)
}; // 0x78

struct s_sim_sub_064C
{
    float m_f32_064C; // 0x064C (rel +0x0000)
    float m_f32_0650; // 0x0650 (rel +0x0004)
}; // 0x8
struct s_sim_sub_0654
{
    float m_f32_0654; // 0x0654 (rel +0x0000)
    float m_f32_0658; // 0x0658 (rel +0x0004)
    float m_f32_065C; // 0x065C (rel +0x0008)
    float m_f32_0660; // 0x0660 (rel +0x000C)
}; // 0x10
struct s_sim_sub_0664
{
    float m_f32_0664; // 0x0664 (rel +0x0000)
    float m_f32_0668; // 0x0668 (rel +0x0004)
    float m_f32_066C; // 0x066C (rel +0x0008)
    float m_f32_0670; // 0x0670 (rel +0x000C)
}; // 0x10
struct s_sim_sub_0674
{
    float m_f32_0674; // 0x0674 (rel +0x0000)
    float m_f32_0678; // 0x0678 (rel +0x0004)
    float m_f32_067C; // 0x067C (rel +0x0008)
    float m_f32_0680; // 0x0680 (rel +0x000C)
    float m_f32_0684; // 0x0684 (rel +0x0010)
    float m_f32_0688; // 0x0688 (rel +0x0014)
}; // 0x18
struct s_sim_sub_068C
{
    float m_f32_068C; // 0x068C (rel +0x0000)
    float m_f32_0690; // 0x0690 (rel +0x0004)
    float m_f32_0694; // 0x0694 (rel +0x0008)
    float m_f32_0698; // 0x0698 (rel +0x000C)
}; // 0x10
struct s_sim_sub_069C
{
    float m_f32_069C; // 0x069C (rel +0x0000)
    float m_f32_06A0; // 0x06A0 (rel +0x0004)
    float m_f32_06A4; // 0x06A4 (rel +0x0008)
    long m_u32_06A8; // 0x06A8 (rel +0x000C)
    long m_u32_06AC; // 0x06AC (rel +0x0010)
}; // 0x14
struct s_sim_sub_06B0
{
    float m_f32_06B0; // 0x06B0 (rel +0x0000)
    float m_f32_06B4; // 0x06B4 (rel +0x0004)
    float m_f32_06B8; // 0x06B8 (rel +0x0008)
    float m_f32_06BC; // 0x06BC (rel +0x000C)
}; // 0x10
struct s_sim_sub_06C4
{
    long m_u32_06C4; // 0x06C4 (rel +0x0000)
    long m_u32_06C8; // 0x06C8 (rel +0x0004)
    long m_u32_06CC; // 0x06CC (rel +0x0008)
    long m_u32_06D0; // 0x06D0 (rel +0x000C)
    long m_u32_06D4; // 0x06D4 (rel +0x0010)
    long m_u32_06D8; // 0x06D8 (rel +0x0014)
    long m_u32_06DC; // 0x06DC (rel +0x0018)
    long m_u32_06E0; // 0x06E0 (rel +0x001C)
    long m_u32_06E4; // 0x06E4 (rel +0x0020)
    long m_u32_06E8; // 0x06E8 (rel +0x0024)
}; // 0x28
struct s_sim_sub_06EC
{
    long m_u32_06EC; // 0x06EC (rel +0x0000)
    long m_u32_06F0; // 0x06F0 (rel +0x0004)
    long m_u32_06F4; // 0x06F4 (rel +0x0008)
    long m_u32_06F8; // 0x06F8 (rel +0x000C)
    long m_u32_06FC; // 0x06FC (rel +0x0010)
    long m_u32_0700; // 0x0700 (rel +0x0014)
    long m_u32_0704; // 0x0704 (rel +0x0018)
    long m_u32_0708; // 0x0708 (rel +0x001C)
    long m_u32_070C; // 0x070C (rel +0x0020)
    long m_u32_0710; // 0x0710 (rel +0x0024)
}; // 0x28
struct s_sim_sub_0714
{
    long m_u32_0714; // 0x0714 (rel +0x0000)
}; // 0x4
struct s_sim_sub_0718
{
    float simulation_player_action_timeout_seconds; // 0x0718 (rel +0x0000)
    long m_u32_071C; // 0x071C (rel +0x0004)
    long m_u32_0720; // 0x0720 (rel +0x0008)
    long m_u32_0724; // 0x0724 (rel +0x000C)
    long m_u32_0728; // 0x0728 (rel +0x0010)
    long m_u32_072C; // 0x072C (rel +0x0014)
    long m_u32_0730; // 0x0730 (rel +0x0018)
    float m_f32_0734; // 0x0734 (rel +0x001C)
    float m_f32_0738; // 0x0738 (rel +0x0020)
    float m_f32_073C; // 0x073C (rel +0x0024)
    float m_f32_0740; // 0x0740 (rel +0x0028)
    long m_u32_0744; // 0x0744 (rel +0x002C)
    float m_f32_0748; // 0x0748 (rel +0x0030)
    float m_f32_074C; // 0x074C (rel +0x0034)
    float m_f32_0750; // 0x0750 (rel +0x0038)
}; // 0x3C
struct s_sim_sub_0788
{
    long m_u32_0788; // 0x0788 (rel +0x0000)
    long m_u32_078C; // 0x078C (rel +0x0004)
    long m_u32_0790; // 0x0790 (rel +0x0008)
    long m_u32_0794; // 0x0794 (rel +0x000C)
    long m_u32_0798; // 0x0798 (rel +0x0010)
    float m_f32_079C; // 0x079C (rel +0x0014)
}; // 0x18
struct s_sim_sub_07A0
{
    long m_u32_07A0; // 0x07A0 (rel +0x0000)
    long m_u32_07A4; // 0x07A4 (rel +0x0004)
    long m_u32_07A8; // 0x07A8 (rel +0x0008)
    long m_u32_07AC; // 0x07AC (rel +0x000C)
    long m_u32_07B0; // 0x07B0 (rel +0x0010)
    float m_f32_07B4; // 0x07B4 (rel +0x0014)
}; // 0x18
struct s_sim_sub_07B8
{
    long m_u32_07B8; // 0x07B8 (rel +0x0000)
    long m_u32_07BC; // 0x07BC (rel +0x0004)
    long m_u32_07C0; // 0x07C0 (rel +0x0008)
    long m_u32_07C4; // 0x07C4 (rel +0x000C)
    long m_u32_07C8; // 0x07C8 (rel +0x0010)
    float m_f32_07CC; // 0x07CC (rel +0x0014)
}; // 0x18
struct s_sim_sub_07D0
{
    long m_u32_07D0; // 0x07D0 (rel +0x0000)
    long m_u32_07D4; // 0x07D4 (rel +0x0004)
    long m_u32_07D8; // 0x07D8 (rel +0x0008)
    long m_u32_07DC; // 0x07DC (rel +0x000C)
    long m_u32_07E0; // 0x07E0 (rel +0x0010)
    float m_f32_07E4; // 0x07E4 (rel +0x0014)
}; // 0x18
struct s_sim_sub_07E8
{
    long m_u32_07E8; // 0x07E8 (rel +0x0000)
    long m_u32_07EC; // 0x07EC (rel +0x0004)
    long m_u32_07F0; // 0x07F0 (rel +0x0008)
    long m_u32_07F4; // 0x07F4 (rel +0x000C)
    long m_u32_07F8; // 0x07F8 (rel +0x0010)
    float m_f32_07FC; // 0x07FC (rel +0x0014)
}; // 0x18
struct s_sim_sub_0800
{
    long m_u32_0800; // 0x0800 (rel +0x0000)
    long m_u32_0804; // 0x0804 (rel +0x0004)
    long m_u32_0808; // 0x0808 (rel +0x0008)
    long m_u32_080C; // 0x080C (rel +0x000C)
    long m_u32_0810; // 0x0810 (rel +0x0010)
    float m_f32_0814; // 0x0814 (rel +0x0014)
}; // 0x18
struct s_sim_sub_0818
{
    long m_u32_0818; // 0x0818 (rel +0x0000)
    long m_u32_081C; // 0x081C (rel +0x0004)
    long m_u32_0820; // 0x0820 (rel +0x0008)
    long m_u32_0824; // 0x0824 (rel +0x000C)
    long m_u32_0828; // 0x0828 (rel +0x0010)
    float m_f32_082C; // 0x082C (rel +0x0014)
}; // 0x18
struct s_sim_sub_0830
{
    long m_u32_0830; // 0x0830 (rel +0x0000)
    long m_u32_0834; // 0x0834 (rel +0x0004)
    long m_u32_0838; // 0x0838 (rel +0x0008)
    long m_u32_083C; // 0x083C (rel +0x000C)
    long m_u32_0840; // 0x0840 (rel +0x0010)
    float m_f32_0844; // 0x0844 (rel +0x0014)
}; // 0x18
struct s_sim_sub_12C8
{
    float m_f32_12C8; // 0x12C8 (rel +0x0000)
    float m_f32_12CC; // 0x12CC (rel +0x0004)
}; // 0x8
struct s_sim_sub_12D0
{
    float m_f32_12D0; // 0x12D0 (rel +0x0000)
    float m_f32_12D4; // 0x12D4 (rel +0x0004)
    float m_f32_12D8; // 0x12D8 (rel +0x0008)
    float m_f32_12DC; // 0x12DC (rel +0x000C)
    float m_f32_12E0; // 0x12E0 (rel +0x0010)
    float m_f32_12E4; // 0x12E4 (rel +0x0014)
    bool m_u8_12E8; // 0x12E8 (rel +0x0018)
    bool m_u8_12E9; // 0x12E9 (rel +0x0019)
    unsigned char m_pad_12EA[0x2];
    float m_f32_12EC; // 0x12EC (rel +0x001C)
}; // 0x20
struct s_sim_sub_12F0
{
    float m_f32_12F0; // 0x12F0 (rel +0x0000)
}; // 0x4
struct s_sim_sub_06C0
{
    long m_u32_06C0; // 0x06C0 (rel +0x0000)
    s_sim_sub_06C4 sub_06C4;
    s_sim_sub_06EC sub_06EC;
};
struct s_sim_sub_0754
{
    long m_u32_0754; // 0x0754 (rel +0x0000)
    long m_u32_0758; // 0x0758 (rel +0x0004)
    long m_u32_075C; // 0x075C (rel +0x0008)
    long m_u32_0760; // 0x0760 (rel +0x000C)
    long m_u32_0764; // 0x0764 (rel +0x0010)
    float m_f32_0768; // 0x0768 (rel +0x0014)
    float m_f32_076C; // 0x076C (rel +0x0018)
    long m_u32_0770; // 0x0770 (rel +0x001C)
    long m_u32_0774; // 0x0774 (rel +0x0020)
    long m_u32_0778; // 0x0778 (rel +0x0024)
    long m_u32_077C; // 0x077C (rel +0x0028)
    float m_f32_0780; // 0x0780 (rel +0x002C)
    float m_f32_0784; // 0x0784 (rel +0x0030)
    s_sim_sub_0788 sub_0788;
    s_sim_sub_07A0 sub_07A0;
    s_sim_sub_07B8 sub_07B8;
    s_sim_sub_07D0 sub_07D0;
    s_sim_sub_07E8 sub_07E8;
    s_sim_sub_0800 sub_0800;
    s_sim_sub_0818 sub_0818;
    s_sim_sub_0830 sub_0830;
    long m_u32_0848; // 0x0848 (rel +0x0000)
    float m_f32_084C; // 0x084C (rel +0x0004)
    float m_f32_0850; // 0x0850 (rel +0x0008)
    long m_u32_0854; // 0x0854 (rel +0x000C)
};

struct s_simulation_configuration
{
    s_sim_sub_064C sub_064C;
    s_sim_sub_0654 sub_0654;
    s_sim_sub_0664 sub_0664;
    s_sim_sub_0674 sub_0674;
    s_sim_sub_068C sub_068C;
    s_sim_sub_069C sub_069C;
    s_sim_sub_06B0 sub_06B0;
    s_sim_sub_06C0 sub_06C0;
    s_sim_sub_0714 sub_0714;
    s_sim_sub_0718 sub_0718;
    s_sim_sub_0754 sub_0754;
    s_simulation_event_configuration events[k_simulation_event_type_count]; // 0x0858..0x0D37
    s_simulation_entity_configuration entities[k_simulation_entity_type_count]; // 0x0D38..0x12B7
    float entity_extra_pad; // 0x12B8
    float entity_default_max_distance; // 0x12BC
    float entity_default_min_relevance; // 0x12C0
    float entity_default_max_relevance; // 0x12C4
    s_sim_sub_12C8 sub_12C8;
    s_sim_sub_12D0 sub_12D0;
    s_sim_sub_12F0 sub_12F0;
}; // 0xCA8

struct s_replication_family_configuration
{
    bool specialized_per_player; // 0x0
}; // 0x1

struct s_replication_header
{
    long unknown_00; // 0x12F4
};

struct s_replication_scalars
{
    float m_f32_12F8; // 0x12F8 (rel +0x0000)
    long m_u32_12FC; // 0x12FC (rel +0x0004)
    float m_f32_1300; // 0x1300 (rel +0x0008)
    float m_f32_1304; // 0x1304 (rel +0x000C)
    float m_f32_1308; // 0x1308 (rel +0x0010)
    float m_f32_130C; // 0x130C (rel +0x0014)
    float m_f32_1310; // 0x1310 (rel +0x0018)
}; // 0x1C

struct s_replication_configuration
{
    s_replication_header header; // 0x12F4
    s_replication_scalars scalars; // 0x12F8..0x1313
    long m_u32_1314; // 0x1314
    s_static_array<s_replication_family_configuration, k_simulation_replication_family_count> families; // 0x1318..0x1323
}; // 0x30

struct s_lsp_service_configuration
{
    bool flag0; // 0x0
    bool flag1; // 0x1
    bool flag2; // 0x2
    unsigned char pad; // 0x3
    long count; // 0x4
    long timeout_ms; // 0x8
}; // 0xC

struct s_map_information
{
    e_map_id map_id; // 0x0
    long flags; // 0x4
}; // 0x8

struct s_player_grade_configuration
{
    long m_u32_1CF8; // 0x1CF8 (rel +0x0000)
    long m_u32_1CFC; // 0x1CFC (rel +0x0004)
    long m_u32_1D00; // 0x1D00 (rel +0x0008)
    long m_u32_1D04; // 0x1D04 (rel +0x000C)
    s_static_array<s_static_array<float, k_player_sub_grade_count>, k_player_grade_count> values; // 0x1D08
    s_static_array<s_static_array<long, k_player_sub_grade_count>, k_player_grade_count> indices; // 0x1EAC
}; // 0x358

struct s_network_configuration_header
{
    long m_u32_0000; // 0x0000 (rel +0x0000)
    long m_u32_0004; // 0x0004 (rel +0x0004)
    long m_u32_0008; // 0x0008 (rel +0x0008)
}; // 0xC
struct s_network_configuration_sub_0470
{
    long m_u32_0470; // 0x0470 (rel +0x0000)
    long m_u32_0474; // 0x0474 (rel +0x0004)
    long m_u32_0478; // 0x0478 (rel +0x0008)
    long m_u32_047C; // 0x047C (rel +0x000C)
    long m_u32_0480; // 0x0480 (rel +0x0010)
    long m_u32_0484; // 0x0484 (rel +0x0014)
    long m_u32_0488; // 0x0488 (rel +0x0018)
    long m_u32_048C; // 0x048C (rel +0x001C)
    long m_u32_0490; // 0x0490 (rel +0x0020)
}; // 0x24
struct s_network_configuration_sub_0494
{
    bool m_u8_0494; // 0x0494 (rel +0x0000)
    unsigned char m_pad_0495[0x3];
    float m_f32_0498; // 0x0498 (rel +0x0004)
    long m_u32_049C; // 0x049C (rel +0x0008)
    long m_u32_04A0; // 0x04A0 (rel +0x000C)
    long m_u32_04A4; // 0x04A4 (rel +0x0010)
    long m_u32_04A8; // 0x04A8 (rel +0x0014)
    long m_u32_04AC; // 0x04AC (rel +0x0018)
    long m_u32_04B0; // 0x04B0 (rel +0x001C)
    long m_u32_04B4; // 0x04B4 (rel +0x0020)
    long m_u32_04B8; // 0x04B8 (rel +0x0024)
    long m_u32_04BC; // 0x04BC (rel +0x0028)
    bool m_u8_04C0; // 0x04C0 (rel +0x002C)
    unsigned char m_pad_04C1[0x3];
    long m_u32_04C4; // 0x04C4 (rel +0x0030)
    long m_u32_04C8; // 0x04C8 (rel +0x0034)
    long m_u32_04CC; // 0x04CC (rel +0x0038)
    long m_u32_04D0; // 0x04D0 (rel +0x003C)
    bool m_u8_04D4; // 0x04D4 (rel +0x0040)
    unsigned char m_pad_04D5[0x3];
    long m_u32_04D8; // 0x04D8 (rel +0x0044)
    long m_u32_04DC; // 0x04DC (rel +0x0048)
    long m_u32_04E0; // 0x04E0 (rel +0x004C)
}; // 0x50
struct s_network_configuration_sub_04E4
{
    long m_u32_04E4; // 0x04E4 (rel +0x0000)
    long m_u32_04E8; // 0x04E8 (rel +0x0004)
    long m_u32_04EC; // 0x04EC (rel +0x0008)
    long m_u32_04F0; // 0x04F0 (rel +0x000C)
    long m_u32_04F4; // 0x04F4 (rel +0x0010)
    long m_u32_04F8; // 0x04F8 (rel +0x0014)
    long m_u32_04FC; // 0x04FC (rel +0x0018)
    bool m_u8_0500; // 0x0500 (rel +0x001C)
    unsigned char m_pad_0501[0x3];
}; // 0x20
struct s_network_configuration_sub_0504
{
    long m_u32_0504; // 0x0504 (rel +0x0000)
    long m_u32_0508; // 0x0508 (rel +0x0004)
}; // 0x8
struct s_network_configuration_sub_050C
{
    long m_u32_050C; // 0x050C (rel +0x0000)
    long m_u32_0510; // 0x0510 (rel +0x0004)
    long m_u32_0514; // 0x0514 (rel +0x0008)
    long m_u32_0518; // 0x0518 (rel +0x000C)
    long m_u32_051C; // 0x051C (rel +0x0010)
    long m_u32_0520; // 0x0520 (rel +0x0014)
    float m_f32_0524; // 0x0524 (rel +0x0018)
    long m_u32_0528; // 0x0528 (rel +0x001C)
}; // 0x20
struct s_network_configuration_sub_052C
{
    long m_u32_052C; // 0x052C (rel +0x0000)
    long m_u32_0530; // 0x0530 (rel +0x0004)
    long m_u32_0534; // 0x0534 (rel +0x0008)
    long m_u32_0538; // 0x0538 (rel +0x000C)
    float m_f32_053C; // 0x053C (rel +0x0010)
    float m_f32_0540; // 0x0540 (rel +0x0014)
    float m_f32_0544; // 0x0544 (rel +0x0018)
    float m_f32_0548; // 0x0548 (rel +0x001C)
}; // 0x20
struct s_network_configuration_sub_054C
{
    float m_f32_054C; // 0x054C (rel +0x0000)
    float m_f32_0550; // 0x0550 (rel +0x0004)
    float m_f32_0554; // 0x0554 (rel +0x0008)
    long m_u32_0558; // 0x0558 (rel +0x000C)
    long m_u32_055C; // 0x055C (rel +0x0010)
    long m_u32_0560; // 0x0560 (rel +0x0014)
    long m_u32_0564; // 0x0564 (rel +0x0018)
}; // 0x1C
struct s_network_configuration_sub_0568
{
    long m_u32_0568; // 0x0568 (rel +0x0000)
    long m_u32_056C; // 0x056C (rel +0x0004)
    long m_u32_0570; // 0x0570 (rel +0x0008)
    long m_u32_0574; // 0x0574 (rel +0x000C)
}; // 0x10
struct s_network_configuration_sub_0578
{
    long m_u32_0578; // 0x0578 (rel +0x0000)
    long m_u32_057C; // 0x057C (rel +0x0004)
    long m_u32_0580; // 0x0580 (rel +0x0008)
    long m_u32_0584; // 0x0584 (rel +0x000C)
    long m_u32_0588; // 0x0588 (rel +0x0010)
    long m_u32_058C; // 0x058C (rel +0x0014)
    long m_u32_0590; // 0x0590 (rel +0x0018)
    long m_u32_0594; // 0x0594 (rel +0x001C)
    long m_u32_0598; // 0x0598 (rel +0x0020)
    long m_u32_059C; // 0x059C (rel +0x0024)
    long m_u32_05A0; // 0x05A0 (rel +0x0028)
    long m_u32_05A4; // 0x05A4 (rel +0x002C)
}; // 0x30
struct s_network_configuration_sub_05A8
{
    long m_u32_05A8; // 0x05A8 (rel +0x0000)
    long m_u32_05AC; // 0x05AC (rel +0x0004)
    long qos_maximum_simultaneous_responses; // 0x05B0 (rel +0x0008)
}; // 0xC
struct s_network_configuration_sub_05B4
{
    long m_u32_05B4; // 0x05B4 (rel +0x0000)
    long m_u32_05B8; // 0x05B8 (rel +0x0004)
}; // 0x8
struct s_network_configuration_sub_05BC
{
    long m_u32_05BC; // 0x05BC (rel +0x0000)
    long m_u32_05C0; // 0x05C0 (rel +0x0004)
}; // 0x8
struct s_network_configuration_sub_05C4
{
    bool m_u8_05C4; // 0x05C4 (rel +0x0000)
    unsigned char m_pad_05C5[0x3];
    long m_u32_05C8; // 0x05C8 (rel +0x0004)
}; // 0x8
struct s_network_configuration_sub_1324
{
    long m_u32_1324; // 0x1324 (rel +0x0000)
    long m_u32_1328; // 0x1328 (rel +0x0004)
    long m_u32_132C; // 0x132C (rel +0x0008)
    long m_u32_1330; // 0x1330 (rel +0x000C)
    float m_f32_1334; // 0x1334 (rel +0x0010)
    long m_u32_1338; // 0x1338 (rel +0x0014)
    long m_u32_133C; // 0x133C (rel +0x0018)
    long m_u32_1340; // 0x1340 (rel +0x001C)
    long m_u32_1344; // 0x1344 (rel +0x0020)
    long m_u32_1348; // 0x1348 (rel +0x0024)
    long m_u32_134C; // 0x134C (rel +0x0028)
    long m_u32_1350; // 0x1350 (rel +0x002C)
    long m_u32_1354; // 0x1354 (rel +0x0030)
    long m_u32_1358; // 0x1358 (rel +0x0034)
    long m_u32_135C; // 0x135C (rel +0x0038)
    long m_u32_1360; // 0x1360 (rel +0x003C)
    long m_u32_1364; // 0x1364 (rel +0x0040)
    long m_u32_1368; // 0x1368 (rel +0x0044)
    long m_u32_136C; // 0x136C (rel +0x0048)
    long m_u32_1370; // 0x1370 (rel +0x004C)
    long m_u32_1374; // 0x1374 (rel +0x0050)
    long m_u32_1378; // 0x1378 (rel +0x0054)
    long m_u32_137C; // 0x137C (rel +0x0058)
    long m_u32_1380; // 0x1380 (rel +0x005C)
    long m_u32_1384; // 0x1384 (rel +0x0060)
    long m_u32_1388; // 0x1388 (rel +0x0064)
    long m_u32_138C; // 0x138C (rel +0x0068)
    long m_u32_1390; // 0x1390 (rel +0x006C)
}; // 0x70
struct s_network_channel_manager_configuration
{
    long m_u32_1394; // 0x1394 (rel +0x0000)
    long m_u32_1398; // 0x1398 (rel +0x0004)
    unsigned char m_pad_139C[0x1C];
    long m_u32_13B8; // 0x13B8 (rel +0x0024)
    long m_u32_13BC; // 0x13BC (rel +0x0028)
    long m_u32_13C0; // 0x13C0 (rel +0x002C)
    long m_u32_13C4; // 0x13C4 (rel +0x0030)
    unsigned char m_pad_13C8[0x14];
    long m_u32_13DC; // 0x13DC (rel +0x0048)
    long m_u32_13E0; // 0x13E0 (rel +0x004C)
    long m_u32_13E4; // 0x13E4 (rel +0x0050)
    long m_u32_13E8; // 0x13E8 (rel +0x0054)
    unsigned char m_pad_13EC[0x14];
    long m_u32_1400; // 0x1400 (rel +0x006C)
    long m_u32_1404; // 0x1404 (rel +0x0070)
    long m_u32_1408; // 0x1408 (rel +0x0074)
    long m_u32_140C; // 0x140C (rel +0x0078)
    long m_u32_1410; // 0x1410 (rel +0x007C)
    unsigned char m_pad_1414[0x10];
    long m_u32_1424; // 0x1424 (rel +0x0090)
    long channel_update_interval_ms; // 0x1428 (rel +0x0094)
    long m_u32_142C; // 0x142C (rel +0x0098)
    long m_u32_1430; // 0x1430 (rel +0x009C)
    long m_u32_1434; // 0x1434 (rel +0x00A0)
    long m_u32_1438; // 0x1438 (rel +0x00A4)
    long m_u32_143C; // 0x143C (rel +0x00A8)
    long m_u32_1440; // 0x1440 (rel +0x00AC)
    long m_u32_1444; // 0x1444 (rel +0x00B0)
    long m_u32_1448; // 0x1448 (rel +0x00B4)
    long m_u32_144C; // 0x144C (rel +0x00B8)
    long m_u32_1450; // 0x1450 (rel +0x00BC)
    float m_f32_1454; // 0x1454 (rel +0x00C0)
    float m_f32_1458; // 0x1458 (rel +0x00C4)
    float m_f32_145C; // 0x145C (rel +0x00C8)
    float m_f32_1460; // 0x1460 (rel +0x00CC)
    float m_f32_1464; // 0x1464 (rel +0x00D0)
    long m_u32_1468; // 0x1468 (rel +0x00D4)
    float m_f32_146C; // 0x146C (rel +0x00D8)
    float m_f32_1470; // 0x1470 (rel +0x00DC)
    float m_f32_1474; // 0x1474 (rel +0x00E0)
    float m_f32_1478; // 0x1478 (rel +0x00E4)
    float m_f32_147C; // 0x147C (rel +0x00E8)
    float m_f32_1480; // 0x1480 (rel +0x00EC)
    float m_f32_1484; // 0x1484 (rel +0x00F0)
    unsigned char m_pad_1488[0x24];
    long m_u32_14AC; // 0x14AC (rel +0x0118)
    float packets_per_second; // 0x14B0 (rel +0x011C)
    long m_u32_14B4; // 0x14B4 (rel +0x0120)
    long m_u32_14B8; // 0x14B8 (rel +0x0124)
    long m_u32_14BC; // 0x14BC (rel +0x0128)
    long m_u32_14C0; // 0x14C0 (rel +0x012C)
    long desired_payload_bytes_simulation; // 0x14C4 (rel +0x0130)
    float m_f32_14C8; // 0x14C8 (rel +0x0134)
    long m_u32_14CC; // 0x14CC (rel +0x0138)
    long m_u32_14D0; // 0x14D0 (rel +0x013C)
    long m_u32_14D4; // 0x14D4 (rel +0x0140)
    bool m_u8_14D8; // 0x14D8 (rel +0x0144)
    unsigned char m_pad_14D9[0x3];
    long m_u32_14DC; // 0x14DC (rel +0x0148)
    long m_u32_14E0; // 0x14E0 (rel +0x014C)
    long m_u32_14E4; // 0x14E4 (rel +0x0150)
    long m_u32_14E8; // 0x14E8 (rel +0x0154)
    long m_u32_14EC; // 0x14EC (rel +0x0158)
    long m_u32_14F0; // 0x14F0 (rel +0x015C)
    long m_u32_14F4; // 0x14F4 (rel +0x0160)
    long m_u32_14F8; // 0x14F8 (rel +0x0164)
    long m_u32_14FC; // 0x14FC (rel +0x0168)
    long m_u32_1500; // 0x1500 (rel +0x016C)
    long m_u32_1504; // 0x1504 (rel +0x0170)
    long m_u32_1508; // 0x1508 (rel +0x0174)
    long m_u32_150C; // 0x150C (rel +0x0178)
    long m_u32_1510; // 0x1510 (rel +0x017C)
    long m_u32_1514; // 0x1514 (rel +0x0180)
    long m_u32_1518; // 0x1518 (rel +0x0184)
    long m_u32_151C; // 0x151C (rel +0x0188)
    long m_u32_1520; // 0x1520 (rel +0x018C)
    long m_u32_1524; // 0x1524 (rel +0x0190)
    long m_u32_1528; // 0x1528 (rel +0x0194)
    long m_u32_152C; // 0x152C (rel +0x0198)
    long m_u32_1530; // 0x1530 (rel +0x019C)
    float m_f32_1534; // 0x1534 (rel +0x01A0)
    long m_u32_1538; // 0x1538 (rel +0x01A4)
    long m_u32_153C; // 0x153C (rel +0x01A8)
    long m_u32_1540; // 0x1540 (rel +0x01AC)
    long m_u32_1544; // 0x1544 (rel +0x01B0)
    long m_u32_1548; // 0x1548 (rel +0x01B4)
    long m_u32_154C; // 0x154C (rel +0x01B8)
    long m_u32_1550; // 0x1550 (rel +0x01BC)
    long m_u32_1554; // 0x1554 (rel +0x01C0)
    long m_u32_1558; // 0x1558 (rel +0x01C4)
    float m_f32_155C; // 0x155C (rel +0x01C8)
    long m_u32_1560; // 0x1560 (rel +0x01CC)
    long client_badness_rating_threshold; // 0x1564 (rel +0x01D0)
    bool disable_bad_client_anticheating; // 0x1568 (rel +0x01D4)
    bool disable_bad_connectivity_anticheating; // 0x1569 (rel +0x01D5)
    bool disable_bad_bandwidth_anticheating; // 0x156A (rel +0x01D6)
    unsigned char m_pad_156B[0x1];
    long m_u32_156C; // 0x156C (rel +0x01D8)
    long m_u32_1570; // 0x1570 (rel +0x01DC)
    long m_u32_1574; // 0x1574 (rel +0x01E0)
    long m_u32_1578; // 0x1578 (rel +0x01E4)
    long m_u32_157C; // 0x157C (rel +0x01E8)
    long m_u32_1580; // 0x1580 (rel +0x01EC)
    long m_u32_1584; // 0x1584 (rel +0x01F0)
    long m_u32_1588; // 0x1588 (rel +0x01F4)
    long m_u32_158C; // 0x158C (rel +0x01F8)
    long m_u32_1590; // 0x1590 (rel +0x01FC)
    float m_f32_1594; // 0x1594 (rel +0x0200)
    float m_f32_1598; // 0x1598 (rel +0x0204)
    long m_u32_159C; // 0x159C (rel +0x0208)
    long m_u32_15A0; // 0x15A0 (rel +0x020C)
    long m_u32_15A4; // 0x15A4 (rel +0x0210)
    long m_u32_15A8; // 0x15A8 (rel +0x0214)
    long m_u32_15AC; // 0x15AC (rel +0x0218)
    long m_u32_15B0; // 0x15B0 (rel +0x021C)
    long m_u32_15B4; // 0x15B4 (rel +0x0220)
    long m_u32_15B8; // 0x15B8 (rel +0x0224)
    long m_u32_15BC; // 0x15BC (rel +0x0228)
    long m_u32_15C0; // 0x15C0 (rel +0x022C)
    long m_u32_15C4; // 0x15C4 (rel +0x0230)
    long m_u32_15C8; // 0x15C8 (rel +0x0234)
    long m_u32_15CC; // 0x15CC (rel +0x0238)
    long m_u32_15D0; // 0x15D0 (rel +0x023C)
    long m_u32_15D4; // 0x15D4 (rel +0x0240)
    long m_u32_15D8; // 0x15D8 (rel +0x0244)
    long m_u32_15DC; // 0x15DC (rel +0x0248)
    long m_u32_15E0; // 0x15E0 (rel +0x024C)
    long m_u32_15E4; // 0x15E4 (rel +0x0250)
    long m_u32_15E8; // 0x15E8 (rel +0x0254)
    long m_u32_15EC; // 0x15EC (rel +0x0258)
    long m_u32_15F0; // 0x15F0 (rel +0x025C)
    long m_u32_15F4; // 0x15F4 (rel +0x0260)
    long m_u32_15F8; // 0x15F8 (rel +0x0264)
    long m_u32_15FC; // 0x15FC (rel +0x0268)
    long m_u32_1600; // 0x1600 (rel +0x026C)
    long m_u32_1604; // 0x1604 (rel +0x0270)
    long m_u32_1608; // 0x1608 (rel +0x0274)
    long m_u32_160C; // 0x160C (rel +0x0278)
    long m_u32_1610; // 0x1610 (rel +0x027C)
    long m_u32_1614; // 0x1614 (rel +0x0280)
    long m_u32_1618; // 0x1618 (rel +0x0284)
    long m_u32_161C; // 0x161C (rel +0x0288)
    long m_u32_1620; // 0x1620 (rel +0x028C)
    bool m_u8_1624; // 0x1624 (rel +0x0290)
    bool m_u8_1625; // 0x1625 (rel +0x0291)
    unsigned char m_pad_1626[0x2];
    long m_u32_1628; // 0x1628 (rel +0x0294)
    bool m_u8_162C; // 0x162C (rel +0x0298)
    bool m_u8_162D; // 0x162D (rel +0x0299)
    bool m_u8_162E; // 0x162E (rel +0x029A)
    bool m_u8_162F; // 0x162F (rel +0x029B)
    bool m_u8_1630; // 0x1630 (rel +0x029C)
    unsigned char m_pad_1631[0x3];
    long m_u32_1634; // 0x1634 (rel +0x02A0)
    long m_u32_1638; // 0x1638 (rel +0x02A4)
    long m_u32_163C; // 0x163C (rel +0x02A8)
    long m_u32_1640; // 0x1640 (rel +0x02AC)
    long m_u32_1644; // 0x1644 (rel +0x02B0)
    long m_u32_1648; // 0x1648 (rel +0x02B4)
    long m_u32_164C; // 0x164C (rel +0x02B8)
    long m_u32_1650; // 0x1650 (rel +0x02BC)
    long m_u32_1654; // 0x1654 (rel +0x02C0)
    float m_f32_1658; // 0x1658 (rel +0x02C4)
    long m_u32_165C; // 0x165C (rel +0x02C8)
    long m_u32_1660; // 0x1660 (rel +0x02CC)
    long m_u32_1664; // 0x1664 (rel +0x02D0)
    long m_u32_1668; // 0x1668 (rel +0x02D4)
    long m_u32_166C; // 0x166C (rel +0x02D8)
    long m_u32_1670; // 0x1670 (rel +0x02DC)
    long m_u32_1674; // 0x1674 (rel +0x02E0)
    long m_u32_1678; // 0x1678 (rel +0x02E4)
    long m_u32_167C; // 0x167C (rel +0x02E8)
    long m_u32_1680; // 0x1680 (rel +0x02EC)
    long m_u32_1684; // 0x1684 (rel +0x02F0)
    float m_f32_1688; // 0x1688 (rel +0x02F4)
    long m_u32_168C; // 0x168C (rel +0x02F8)
    long m_u32_1690; // 0x1690 (rel +0x02FC)
    long m_u32_1694; // 0x1694 (rel +0x0300)
    long m_u32_1698; // 0x1698 (rel +0x0304)
    long m_u32_169C; // 0x169C (rel +0x0308)
    long m_u32_16A0; // 0x16A0 (rel +0x030C)
    long m_u32_16A4; // 0x16A4 (rel +0x0310)
    long m_u32_16A8; // 0x16A8 (rel +0x0314)
    long m_u32_16AC; // 0x16AC (rel +0x0318)
    long m_u32_16B0; // 0x16B0 (rel +0x031C)
    long m_u32_16B4; // 0x16B4 (rel +0x0320)
    float m_f32_16B8; // 0x16B8 (rel +0x0324)
    long m_u32_16BC; // 0x16BC (rel +0x0328)
    long m_u32_16C0; // 0x16C0 (rel +0x032C)
    long m_u32_16C4; // 0x16C4 (rel +0x0330)
    long m_u32_16C8; // 0x16C8 (rel +0x0334)
    long m_u32_16CC; // 0x16CC (rel +0x0338)
    long m_u32_16D0; // 0x16D0 (rel +0x033C)
    long m_u32_16D4; // 0x16D4 (rel +0x0340)
    long m_u32_16D8; // 0x16D8 (rel +0x0344)
    long m_u32_16DC; // 0x16DC (rel +0x0348)
    long m_u32_16E0; // 0x16E0 (rel +0x034C)
    long m_u32_16E4; // 0x16E4 (rel +0x0350)
    float m_f32_16E8; // 0x16E8 (rel +0x0354)
    long m_u32_16EC; // 0x16EC (rel +0x0358)
    long m_u32_16F0; // 0x16F0 (rel +0x035C)
    long m_u32_16F4; // 0x16F4 (rel +0x0360)
    long m_u32_16F8; // 0x16F8 (rel +0x0364)
    long m_u32_16FC; // 0x16FC (rel +0x0368)
    long m_u32_1700; // 0x1700 (rel +0x036C)
    long m_u32_1704; // 0x1704 (rel +0x0370)
    long m_u32_1708; // 0x1708 (rel +0x0374)
    long m_u32_170C; // 0x170C (rel +0x0378)
    long m_u32_1710; // 0x1710 (rel +0x037C)
    float m_f32_1714; // 0x1714 (rel +0x0380)
    long m_u32_1718; // 0x1718 (rel +0x0384)
    long m_u32_171C; // 0x171C (rel +0x0388)
    long m_u32_1720; // 0x1720 (rel +0x038C)
    long m_u32_1724; // 0x1724 (rel +0x0390)
    long m_u32_1728; // 0x1728 (rel +0x0394)
    long m_u32_172C; // 0x172C (rel +0x0398)
    float m_f32_1730; // 0x1730 (rel +0x039C)
    float m_f32_1734; // 0x1734 (rel +0x03A0)
    float m_f32_1738; // 0x1738 (rel +0x03A4)
    float m_f32_173C; // 0x173C (rel +0x03A8)
    float m_f32_1740; // 0x1740 (rel +0x03AC)
    float m_f32_1744; // 0x1744 (rel +0x03B0)
    float m_f32_1748; // 0x1748 (rel +0x03B4)
    float m_f32_174C; // 0x174C (rel +0x03B8)
}; // 0x3BC
struct s_network_configuration_sub_1750
{
    long m_u32_1750; // 0x1750 (rel +0x0000)
    long m_u32_1754; // 0x1754 (rel +0x0004)
    long m_u32_1758; // 0x1758 (rel +0x0008)
    long m_u32_175C; // 0x175C (rel +0x000C)
    long m_u32_1760; // 0x1760 (rel +0x0010)
    float m_f32_1764; // 0x1764 (rel +0x0014)
    float m_f32_1768; // 0x1768 (rel +0x0018)
}; // 0x1C
struct s_network_configuration_sub_176C
{
    long m_u32_176C; // 0x176C (rel +0x0000)
    long m_u32_1770; // 0x1770 (rel +0x0004)
    long m_u32_1774; // 0x1774 (rel +0x0008)
    long m_u32_1778; // 0x1778 (rel +0x000C)
    float m_f32_177C; // 0x177C (rel +0x0010)
    long m_u32_1780; // 0x1780 (rel +0x0014)
    long m_u32_1784; // 0x1784 (rel +0x0018)
    long m_u32_1788; // 0x1788 (rel +0x001C)
    long m_u32_178C; // 0x178C (rel +0x0020)
    long m_u32_1790; // 0x1790 (rel +0x0024)
    long m_u32_1794; // 0x1794 (rel +0x0028)
    long m_u32_1798; // 0x1798 (rel +0x002C)
    long m_u32_179C; // 0x179C (rel +0x0030)
    long m_u32_17A0; // 0x17A0 (rel +0x0034)
    long m_u32_17A4; // 0x17A4 (rel +0x0038)
}; // 0x3C
struct s_network_configuration_sub_17A8
{
    long m_u32_17A8; // 0x17A8 (rel +0x0000)
    long m_u32_17AC; // 0x17AC (rel +0x0004)
    long m_u32_17B0; // 0x17B0 (rel +0x0008)
    long m_u32_17B4; // 0x17B4 (rel +0x000C)
    long m_u32_17B8; // 0x17B8 (rel +0x0010)
    bool m_u8_17BC; // 0x17BC (rel +0x0014)
    unsigned char m_pad_17BD[0x3];
    long m_u32_17C0; // 0x17C0 (rel +0x0018)
    long m_u32_17C4; // 0x17C4 (rel +0x001C)
}; // 0x20
struct s_network_configuration_sub_17C8
{
    float m_f32_17C8; // 0x17C8 (rel +0x0000)
    float m_f32_17CC; // 0x17CC (rel +0x0004)
    bool m_u8_17D0; // 0x17D0 (rel +0x0008)
    unsigned char m_pad_17D1[0x3];
    long m_u32_17D4; // 0x17D4 (rel +0x000C)
    float m_f32_17D8; // 0x17D8 (rel +0x0010)
    float m_f32_17DC; // 0x17DC (rel +0x0014)
    float m_f32_17E0; // 0x17E0 (rel +0x0018)
    float m_f32_17E4; // 0x17E4 (rel +0x001C)
    float m_f32_17E8; // 0x17E8 (rel +0x0020)
    float m_f32_17EC; // 0x17EC (rel +0x0024)
}; // 0x28
struct s_network_configuration_sub_17F0
{
    long m_u32_17F0; // 0x17F0 (rel +0x0000)
    long m_u32_17F4; // 0x17F4 (rel +0x0004)
    bool m_u8_17F8; // 0x17F8 (rel +0x0008)
    unsigned char m_pad_17F9[0x3];
    long m_u32_17FC; // 0x17FC (rel +0x000C)
    long m_u32_1800; // 0x1800 (rel +0x0010)
}; // 0x14
struct s_network_configuration_sub_1804
{
    float m_f32_1804; // 0x1804 (rel +0x0000)
    float m_f32_1808; // 0x1808 (rel +0x0004)
    float m_f32_180C; // 0x180C (rel +0x0008)
    float m_f32_1810; // 0x1810 (rel +0x000C)
    float m_f32_1814; // 0x1814 (rel +0x0010)
    float m_f32_1818; // 0x1818 (rel +0x0014)
    float m_f32_181C; // 0x181C (rel +0x0018)
    float m_f32_1820; // 0x1820 (rel +0x001C)
    float m_f32_1824; // 0x1824 (rel +0x0020)
    float m_f32_1828; // 0x1828 (rel +0x0024)
    float m_f32_182C; // 0x182C (rel +0x0028)
    float m_f32_1830; // 0x1830 (rel +0x002C)
    float m_f32_1834; // 0x1834 (rel +0x0030)
    float m_f32_1838; // 0x1838 (rel +0x0034)
    float m_f32_183C; // 0x183C (rel +0x0038)
    float m_f32_1840; // 0x1840 (rel +0x003C)
    float m_f32_1844; // 0x1844 (rel +0x0040)
    float m_f32_1848; // 0x1848 (rel +0x0044)
}; // 0x48
struct s_network_configuration_sub_184C
{
    long m_u32_184C; // 0x184C (rel +0x0000)
    long m_u32_1850; // 0x1850 (rel +0x0004)
}; // 0x8
struct s_network_configuration_sub_1854
{
    long m_u32_1854; // 0x1854 (rel +0x0000)
    long m_u32_1858; // 0x1858 (rel +0x0004)
    long m_u32_185C; // 0x185C (rel +0x0008)
    long m_u32_1860; // 0x1860 (rel +0x000C)
    long m_u32_1864; // 0x1864 (rel +0x0010)
    long m_u32_1868; // 0x1868 (rel +0x0014)
}; // 0x18
struct s_network_configuration_sub_186C
{
    bool m_u8_186C; // 0x186C (rel +0x0000)
    bool custom_games_enabled; // 0x186D (rel +0x0001)
    unsigned char m_pad_186E[0x2];
    long m_u32_1870; // 0x1870 (rel +0x0004)
    long maximum_multiplayer_split_screen; // 0x1874 (rel +0x0008)
    float m_f32_1878; // 0x1878 (rel +0x000C)
    bool m_u8_187C; // 0x187C (rel +0x0010)
    unsigned char m_pad_187D[0x3];
}; // 0x14
struct s_network_configuration_crash_handling
{
    bool crash_on_dirty_disc_error; // 0x1880 (rel +0x0000)
    bool display_crash_handling_ui; // 0x1881 (rel +0x0001)
    unsigned char m_pad_1882[0x2];
    long minidump_generation_type; // 0x1884 (rel +0x0004)
}; // 0x8
struct s_network_configuration_sub_1AF4
{
    bool m_u8_1AF4; // 0x1AF4 (rel +0x0000)
    bool m_u8_1AF5; // 0x1AF5 (rel +0x0001)
    bool m_u8_1AF6; // 0x1AF6 (rel +0x0002)
    unsigned char m_pad_1AF7[0x1];
    long m_u32_1AF8; // 0x1AF8 (rel +0x0004)
    bool m_u8_1AFC; // 0x1AFC (rel +0x0008)
    bool m_u8_1AFD; // 0x1AFD (rel +0x0009)
    bool m_u8_1AFE; // 0x1AFE (rel +0x000A)
    bool m_u8_1AFF; // 0x1AFF (rel +0x000B)
    bool m_u8_1B00; // 0x1B00 (rel +0x000C)
    bool m_u8_1B01; // 0x1B01 (rel +0x000D)
    bool m_u8_1B02; // 0x1B02 (rel +0x000E)
    bool m_u8_1B03; // 0x1B03 (rel +0x000F)
    bool m_u8_1B04; // 0x1B04 (rel +0x0010)
    unsigned char m_pad_1B05[0x3];
}; // 0x14
struct s_network_configuration_sub_1B08
{
    long m_u32_1B08; // 0x1B08 (rel +0x0000)
    long m_u32_1B0C; // 0x1B0C (rel +0x0004)
    long m_u32_1B10; // 0x1B10 (rel +0x0008)
    long m_u32_1B14; // 0x1B14 (rel +0x000C)
    long m_u32_1B18; // 0x1B18 (rel +0x0010)
    long m_u32_1B1C; // 0x1B1C (rel +0x0014)
    long m_u32_1B20; // 0x1B20 (rel +0x0018)
    long m_u32_1B24; // 0x1B24 (rel +0x001C)
    long m_u32_1B28; // 0x1B28 (rel +0x0020)
    long m_u32_1B2C; // 0x1B2C (rel +0x0024)
    long m_u32_1B30; // 0x1B30 (rel +0x0028)
    long m_u32_1B34; // 0x1B34 (rel +0x002C)
    long m_u32_1B38; // 0x1B38 (rel +0x0030)
    long m_u32_1B3C; // 0x1B3C (rel +0x0034)
    long m_u32_1B40; // 0x1B40 (rel +0x0038)
    long m_u32_1B44; // 0x1B44 (rel +0x003C)
    long m_u32_1B48; // 0x1B48 (rel +0x0040)
    long m_u32_1B4C; // 0x1B4C (rel +0x0044)
    long m_u32_1B50; // 0x1B50 (rel +0x0048)
    long m_u32_1B54; // 0x1B54 (rel +0x004C)
    bool m_u8_1B58; // 0x1B58 (rel +0x0050)
    unsigned char m_pad_1B59[0x3];
    long m_u32_1B5C; // 0x1B5C (rel +0x0054)
    long m_u32_1B60; // 0x1B60 (rel +0x0058)
    long m_u32_1B64; // 0x1B64 (rel +0x005C)
    long m_u32_1B68; // 0x1B68 (rel +0x0060)
    long m_u32_1B6C; // 0x1B6C (rel +0x0064)
}; // 0x68
struct s_network_configuration_sub_1B70
{
    long m_u32_1B70; // 0x1B70 (rel +0x0000)
    long m_u32_1B74; // 0x1B74 (rel +0x0004)
    long m_u32_1B78; // 0x1B78 (rel +0x0008)
    long m_u32_1B7C; // 0x1B7C (rel +0x000C)
}; // 0x10
struct s_network_configuration_sub_1B80
{
    long m_u32_1B80; // 0x1B80 (rel +0x0000)
    long m_u32_1B84; // 0x1B84 (rel +0x0004)
    long m_u32_1B88; // 0x1B88 (rel +0x0008)
}; // 0xC
struct s_network_configuration_sub_1B8C
{
    long m_u32_1B8C; // 0x1B8C (rel +0x0000)
    long m_u32_1B90; // 0x1B90 (rel +0x0004)
}; // 0x8
struct s_network_configuration_sub_1B94
{
    bool m_u8_1B94; // 0x1B94 (rel +0x0000)
    bool m_u8_1B95; // 0x1B95 (rel +0x0001)
    unsigned char m_pad_1B96[0x2];
}; // 0x4
struct s_network_configuration_sub_1B98
{
    long m_u32_1B98; // 0x1B98 (rel +0x0000)
    long m_u32_1B9C; // 0x1B9C (rel +0x0004)
    long m_u32_1BA0; // 0x1BA0 (rel +0x0008)
    long m_u32_1BA4; // 0x1BA4 (rel +0x000C)
    long m_u32_1BA8; // 0x1BA8 (rel +0x0010)
    long m_u32_1BAC; // 0x1BAC (rel +0x0014)
    long m_u32_1BB0; // 0x1BB0 (rel +0x0018)
    long m_u32_1BB4; // 0x1BB4 (rel +0x001C)
    long m_u32_1BB8; // 0x1BB8 (rel +0x0020)
    long m_u32_1BBC; // 0x1BBC (rel +0x0024)
}; // 0x28
struct s_network_configuration_sub_1BC0
{
    float m_f32_1BC0; // 0x1BC0 (rel +0x0000)
    float m_f32_1BC4; // 0x1BC4 (rel +0x0004)
    float m_f32_1BC8; // 0x1BC8 (rel +0x0008)
    float m_f32_1BCC; // 0x1BCC (rel +0x000C)
    float m_f32_1BD0; // 0x1BD0 (rel +0x0010)
    float m_f32_1BD4; // 0x1BD4 (rel +0x0014)
    float m_f32_1BD8; // 0x1BD8 (rel +0x0018)
    float m_f32_1BDC; // 0x1BDC (rel +0x001C)
    float m_f32_1BE0; // 0x1BE0 (rel +0x0020)
    float m_f32_1BE4; // 0x1BE4 (rel +0x0024)
    float m_f32_1BE8; // 0x1BE8 (rel +0x0028)
    float m_f32_1BEC; // 0x1BEC (rel +0x002C)
    float m_f32_1BF0; // 0x1BF0 (rel +0x0030)
    float m_f32_1BF4; // 0x1BF4 (rel +0x0034)
    wchar_t m_string_1BF8[128]; // 0x1BF8..0x1CF7
}; // 0x138

struct s_network_configuration_sub_0470_group
{
    s_network_configuration_sub_0470 sub_0470;
    s_network_configuration_sub_0494 sub_0494;
    s_network_configuration_sub_04E4 sub_04E4;
    s_network_configuration_sub_0504 sub_0504;
};

struct s_network_configuration_sub_050C_group
{
    s_network_configuration_sub_050C sub_050C;
    s_network_configuration_sub_052C sub_052C;
    s_network_configuration_sub_054C sub_054C;
    s_network_configuration_sub_0568 sub_0568;
};

struct s_network_configuration_sub_1750_group
{
    s_network_configuration_sub_1750 sub_1750;
    s_network_configuration_sub_176C sub_176C;
};

struct s_network_configuration_sub_1888
{
    long m_u32_1888; // 0x1888 (rel +0x0000)
    long m_u32_188C; // 0x188C (rel +0x0004)
    long m_u32_1890; // 0x1890 (rel +0x0008)
    s_static_array<s_lsp_service_configuration, k_online_lsp_service_type_count> lsp_services; // 0x1894
};

struct s_network_configuration_strings
{
    bool strings_enabled; // 0x2050
    wchar_t strings[4][64]; // 0x2052..0x2251
    unsigned char end_pad[2]; // 0x2252..0x2253
}; // 0x204

struct s_network_configuration
{
    s_network_configuration_header header; // 0x0000
    s_host_selection_configuration host_selection; // 0x000C
    s_network_configuration_sub_0470_group sub_0470_group;
    s_network_configuration_sub_050C_group sub_050C_group;
    s_network_configuration_sub_0578 sub_0578;
    s_network_configuration_sub_05A8 sub_05A8;
    s_network_configuration_sub_05B4 sub_05B4;
    s_network_configuration_sub_05BC sub_05BC;
    s_network_configuration_sub_05C4 sub_05C4;
    long m_u32_05CC; // 0x05CC (rel +0x0000)
    long m_u32_05D0; // 0x05D0 (rel +0x0004)
    s_banhammer_configuration banhammer; // 0x05D4
    s_simulation_configuration simulation; // 0x064C
    s_replication_configuration replication; // 0x12F4
    s_network_configuration_sub_1324 sub_1324;
    s_network_channel_manager_configuration channel_manager; // 0x1394
    s_network_configuration_sub_1750_group sub_1750_group;
    s_network_configuration_sub_17A8 sub_17A8;
    s_network_configuration_sub_17C8 sub_17C8;
    s_network_configuration_sub_17F0 sub_17F0;
    s_network_configuration_sub_1804 sub_1804;
    s_network_configuration_sub_184C sub_184C;
    s_network_configuration_sub_1854 sub_1854;
    s_network_configuration_sub_186C sub_186C;
    s_network_configuration_crash_handling crash_handling; // 0x1880
    s_network_configuration_sub_1888 sub_1888;
    s_static_array<s_map_information, k_network_configuration_map_count> map_information; // 0x18F4
    s_network_configuration_sub_1AF4 sub_1AF4;
    s_network_configuration_sub_1B08 sub_1B08;
    s_network_configuration_sub_1B70 sub_1B70;
    s_network_configuration_sub_1B80 sub_1B80;
    s_network_configuration_sub_1B8C sub_1B8C;
    s_network_configuration_sub_1B94 sub_1B94;
    s_network_configuration_sub_1B98 sub_1B98;
    s_network_configuration_sub_1BC0 sub_1BC0;
    s_player_grade_configuration player_grades; // 0x1CF8
    s_network_configuration_strings strings; // 0x2050
}; // 0x2254

struct s_network_configuration_file
{
    s_network_configuration_file(void);

    s_blf_chunk_start_of_file start_of_file; // 0x0000..0x002F
    s_blf_chunk_author author; // 0x0030..0x007F
    s_blf_header configuration_header; // 0x0080..0x008B
    s_network_configuration configuration; // 0x008C..0x22DF
    s_blf_chunk_end_of_file_with_crc end_of_file; // 0x22E0..0x22F7
}; // 0x22F8

/* ---------- prototypes */

extern s_network_configuration & get_network_configuration(void);
extern char const * host_selection_factor_get_short_name(e_host_selection_factor factor);
extern void network_configuration_initialize(bool unknown);
extern void network_configuration_dispose(void);
extern e_network_configuration_state network_configuration_get_state(void);
extern void network_build_network_configuration(void);
extern void network_configuration_initialize_private(bool unknown);
extern void network_configuration_sanitize(void);
extern void network_configuration_initialize_simulation_constants(void);
extern void network_configuration_initialize_simulation_event_constants(void);
extern void network_configuration_initialize_simulation_entity_constants(void);
extern void network_configuration_initialize_simulation_entity_creation_constants(void);
extern void network_configuration_initialize_simulation_entity_update_constants(void);
extern void network_configuration_initialize_channel_manager_constants(void);
extern bool network_configuration_custom_games_enabled(void);
extern long network_configuration_client_badness_rating_threshold(void);
extern bool network_configuration_disable_bad_client_anticheating(void);
extern bool network_configuration_disable_bad_connectivity_anticheating(void);
extern bool network_configuration_disable_bad_bandwidth_anticheating(void);
extern long network_configuration_maximum_multiplayer_split_screen(void);
extern long network_configuration_get_map_index_from_map_id(e_map_id map_id);
extern e_map_id network_configuration_get_map_id_from_map_index(long map_index);
extern bool network_configuration_crash_on_dirty_disc_error(void);
extern bool network_configuration_display_crash_handling_ui(void);
extern e_minidump_generation network_configuration_get_minidump_generation_type(void);
extern bool network_configuration_notify_changed(void);
extern long network_configuration_get_specialized_replication_family_index_from_config_family_index(long family_index, long absolute_player_index);
extern long network_configuration_get_specialized_replication_family_index(long event_type, long absolute_player_index);
extern bool network_configuration_event_type_is_in_replication_family(long event_type);

/* ---------- globals */

extern s_network_configuration g_network_configuration;
extern bool g_network_configuration_initialized;

/* ---------- public code */

#endif // __NETWORK_CONFIGURATION_H__
