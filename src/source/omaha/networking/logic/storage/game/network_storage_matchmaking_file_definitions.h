#ifndef __NETWORK_STORAGE_MATCHMAKING_FILE_DEFINITIONS_H__
#define __NETWORK_STORAGE_MATCHMAKING_FILE_DEFINITIONS_H__
#pragma once

/* ---------- headers */

#include "omaha\memory\static_arrays.h"
#include "foundation\baselib\datatypes\static_array.h"
#include "omaha\networking\session\network_session_parameter_types.h"

/* ---------- constants */

enum
{
    k_post_match_max_countdown_timer_seconds = 127,
    k_hopper_voice_configuration_count = 4,
    k_live_account_access_count = 3,
    k_hopper_query_configuration_count = 4,
    k_hopper_query_latency_desirability_count = 2,
    k_hopper_jackpot_configuration_count = 3,
    k_hopper_configuration_count = 32,
    k_hopper_category_count = 16,
    k_hopper_description_count = 64,
    k_game_set_entry_count = 256,
};

enum e_hopper_game_type
{
    _hopper_game_type_none = 0,
    _hopper_game_type_1 = 1,
    _hopper_game_type_2 = 2,
    k_hopper_game_type_count = 3,
};

enum e_hopper_voting_configuration_flags
{
    k_hopper_voting_configuration_flags_count = 3,
};

enum e_game_set_replicated_data_flags
{
    k_game_set_replicated_data_flags_count = 1,
};

/* ---------- definitions */

struct utf8
{
    char value;
};

struct s_hopper_query_latency_desirability_configuration
{
    unsigned long unknown0;
    unsigned long unknown4;
    unsigned long unknown8;
};

struct s_hopper_query_configuration
{
    unsigned long unknown0;
    unsigned char unknown4[4];
    unsigned long unknown8;
    unsigned char unknownC[4];
    unsigned long unknown10;
    unsigned char unknown14[4];
    unsigned long unknown18;
    unsigned long unknown1C;
    unsigned long unknown20;
    unsigned char unknown24[4];
    unsigned long unknown28;
    unsigned long unknown2C;
    unsigned long unknown30;
    unsigned char unknown34[4];
    s_static_array<s_hopper_query_latency_desirability_configuration, 2> latency_desirability; // 0x38
    s_static_array<float, 17> weights; // 0x50 (148B total)
};

struct s_hopper_jackpot_configuration
{
    long weight; // 0x0
    long minimum; // 0x4
    long maximum; // 0x8
};

struct s_hopper_universal_configuration
{
    struct s_per_team_data
    {
        unsigned long unknown0;
        unsigned long unknown4;
        unsigned long unknown8;
        unsigned long unknownC;
    };

    unsigned char padding0[0x34];
    unsigned short unknown34;
    unsigned short unknown36;
    unsigned char padding38[4];
    unsigned long unknown3C;
    unsigned long unknown40;
    unsigned char padding44[4];
    unsigned __int64 unknown48;
    unsigned __int64 unknown50;
    unsigned long unknown58;
    unsigned long unknown5C;
    unsigned long unknown60;
    unsigned long unknown64;
    unsigned long unknown68;
    unsigned long unknown6C;
    unsigned long unknown70;
    unsigned long unknown74;
    unsigned long unknown78;
    unsigned long unknown7C;
    long hopper_access_bit; // 0x80
    long account_type_access; // 0x84
    unsigned char padding88[0x10];
    unsigned long unknown98;
    unsigned long unknown9C;
    unsigned long unknownA0;
    unsigned long unknownA4;
    unsigned long unknownA8;
    unsigned long unknownAC;
    unsigned char paddingB0[9];
    bool even_season_parity; // 0xB9?
    unsigned char paddingBA[2];
    long arena_season_start; // 0xBC
    long arena_season_end; // 0xC0
    bool arena_season_override; // 0xC4?
    unsigned char paddingC5[3];
    unsigned long unknownC8;
    long post_match_countdown_time_seconds; // 0xCC
    unsigned char paddingD0[4];
    unsigned long unknownD4;
    unsigned long unknownD8;
    unsigned long unknownDC;
    unsigned char paddingE0[4];
    unsigned long unknownE4;
    unsigned long unknownE8;
    unsigned long unknownEC;
    unsigned char paddingF0[0x14];
    unsigned long unknown104;
    unsigned long unknown108;
    unsigned char padding10C[4];
    unsigned long unknown110;
    unsigned long unknown114;
    unsigned long unknown118;
    unsigned long unknown11C;
    long pre_match_voice_configuration; // 0x120
    long in_match_voice_configuration; // 0x124
    long post_match_voice_configuration; // 0x128
    unsigned char padding12C[4];
    unsigned long unknown130;
    s_static_array<s_hopper_query_configuration, 4> queries; // 0x134 (592B -> 0x384)
    unsigned char padding384[4];
    unsigned long unknown388;
    unsigned long unknown38C;
    unsigned long unknown390;
    unsigned long unknown394;
    unsigned long unknown398;
    s_static_array<s_per_team_data, 8> per_team_data; // 0x39C (128B -> 0x41C)
    unsigned long unknown41C;
    unsigned long unknown420;
    unsigned long unknown424;
    unsigned char padding428[4];
    unsigned long unknown42C;
    unsigned long unknown430;
    s_static_array<s_hopper_jackpot_configuration, 3> jackpots; // 0x434 (36B -> 0x458)
};

class c_hopper_configuration : public s_hopper_universal_configuration
{
public:
    bool uses_arena_lsp_stats(void) const;
    bool is_active_for_current_arena_season(void) const;
    long roll_jackpot(void) const;
};

struct s_hopper_category
{
    unsigned short unknown0;
    unsigned char padding2[0x20];
    unsigned short unknown22;
    unsigned char padding24[0x20];
}; // 68B

struct s_hopper_configuration_table
{
    s_hopper_configuration_table(void);

    unsigned long unknown0;
    unsigned long unknown4;
    s_hopper_category categories[k_hopper_category_count]; // 0x008 (1088B -> 0x448)
    c_hopper_configuration configurations[k_hopper_configuration_count]; // 0x448 (35584B -> 0x8F48)
};

struct s_game_hopper_description
{
    unsigned short identifier; // 0x0
    unsigned char padding2[2];
    long description_type; // 0x4
    utf8 description[256]; // 0x8
}; // 264B

struct s_game_hopper_description_table
{
    long hopper_description_count; // 0x0
    s_game_hopper_description hopper_descriptions[k_hopper_description_count]; // 0x4
}; // 16900B

struct s_game_set_replicated_data
{
    c_flags<e_game_set_replicated_data_flags, unsigned char, 1> flags; // 0x0
    short game_set_entry_index; // 0x2
    long leaderboard_column_index; // 0x4
    float cookie_earn_scaling_factor; // 0x8
    float cookie_winner_bonus_scaling_factor; // 0xC
    float cookie_performance_scaling_factor; // 0x10
}; // 20B

struct s_game_set_entry
{
    unsigned long unknown0;
    unsigned long unknown4;
    unsigned long unknown8;
    unsigned long unknownC;
    unsigned long unknown10;
    unsigned long unknown14;
    unsigned long unknown18;
    unsigned char padding1C[4];
    unsigned long unknown20;
    unsigned char padding24[4];
    unsigned long unknown28;
    unsigned short padding2C;
    unsigned short unknown2E;
    unsigned long unknown30;
    unsigned long unknown34;
    unsigned long unknown38;
    unsigned long unknown3C;
    unsigned char padding40[4];
    unsigned long unknown44;
    unsigned char padding48[212 - 0x48];
}; // 212B

struct s_game_set
{
    s_game_set(void);

    long game_entry_count; // 0x0
    s_game_set_entry entries[k_game_set_entry_count]; // 0x4 (54272B -> 0xD404)
};

struct s_hopper_voting_configuration
{
    long number_of_displayed_voting_categories; // 0x0
    long number_of_votes_per_peer; // 0x4
    long number_of_allowed_voting_rounds; // 0x8
    long number_of_allowed_veto_rounds; // 0xC
    long number_of_allowed_load_failures; // 0x10
    long voting_time_seconds; // 0x14
    c_flags<e_hopper_voting_configuration_flags, unsigned char, 3> flags; // 0x18
};

class c_bitstream;
class c_game_variant;

/* ---------- prototypes */

extern long multiplayer_game_hopper_pack_hopper_file(void * buffer, long buffer_size, s_hopper_configuration_table const * configuration_table);
extern bool multiplayer_game_hopper_unpack_hopper_file(void const * buffer, long bytes_read, s_hopper_configuration_table * configuration_table);
extern long multiplayer_game_hopper_pack_hopper_description(void * buffer, long buffer_size, s_game_hopper_description_table const * description_table);
extern bool multiplayer_game_hopper_unpack_hopper_description(void const * buffer, long bytes_read, s_game_hopper_description_table * description_table);
extern long multiplayer_game_hopper_pack_game_set(void * buffer, long buffer_size, s_game_set const * game_set);
extern bool multiplayer_game_hopper_unpack_game_set(void const * buffer, long bytes_read, s_game_set * game_set);
extern long multiplayer_game_hopper_pack_game_variant(void * buffer, long buffer_size, c_game_variant const * game_variant);
extern bool multiplayer_game_hopper_unpack_game_variant(void const * buffer, long bytes_read, c_game_variant * game_variant);
extern void multiplayer_game_hopper_encode(c_bitstream * packet, s_hopper_configuration_table const * configuration_table);
extern void multiplayer_game_hopper_byte_swap_BE(s_hopper_configuration_table * configuration_table, bool encode);
extern bool multiplayer_game_hopper_decode(c_bitstream * packet, s_hopper_configuration_table * configuration_table);
extern void multiplayer_game_hopper_description_encode(c_bitstream * packet, s_game_hopper_description_table const * description_table);
extern bool multiplayer_game_hopper_description_decode(c_bitstream * packet, s_game_hopper_description_table * description_table);
extern void multiplayer_game_set_replicated_data_encode(c_bitstream * packet, s_game_set_replicated_data const * replicated_data);
extern void multiplayer_game_set_encode(c_bitstream * packet, s_game_set const * game_set);
extern void multiplayer_game_set_byte_swap_BE(s_game_set * game_set);
extern bool multiplayer_game_set_replicated_data_decode(c_bitstream * packet, s_game_set_replicated_data * replicated_data);
extern bool multiplayer_game_set_decode(c_bitstream * packet, s_game_set * game_set);
extern void network_verify_packed_game_variant_file(char const * filename);
extern void network_packed_game_variant_file_juju(char const * filename, bool load);
extern void network_load_and_use_packed_game_variant_file(char const * filename);
extern void network_verify_packed_map_variant_file(char const * filename);
extern void network_packed_map_variant_file_juju(char const * filename, bool load);
extern void network_load_and_use_packed_map_variant_file(char const * filename);
extern void multiplayer_game_hopper_voting_configuration_encode(c_bitstream * packet, s_hopper_voting_configuration const * configuration);
extern bool multiplayer_game_hopper_voting_configuration_decode(c_bitstream * packet, s_hopper_voting_configuration * configuration);
extern bool multiplayer_game_hopper_game_type_uses_game_variants(c_enum<e_hopper_game_type, unsigned char, 0, 3> game_type);
extern bool multiplayer_game_hopper_game_type_uses_map_variants(c_enum<e_hopper_game_type, unsigned char, 0, 3> game_type);

#endif // __NETWORK_STORAGE_MATCHMAKING_FILE_DEFINITIONS_H__
