/* ---------- headers */

#include <string.h>

#include "omaha\networking\logic\storage\game\network_storage_matchmaking_file_definitions.h"
#include "core\corelib\cseries\cseries_asserts.h"
#include "core\corelib\cseries\cseries_events.h"
#include "core\corelib\cseries\cseries_macros.h"
#include "core\corelib\cseries\cseries_string.h"
#include "core\corelib\config\version.h"
#include "omaha\memory\bitstream.h"
#include "omaha\memory\data_compress.h"
#include "omaha\networking\tools\network_blf.h"
#include "omaha\networking\logic\network_lsp_leaderboard.h"
#include "omaha\networking\logic\network_session_interface.h"
#include "omaha\game\game_engine_variant.h"
#include "omaha\scenario\scenario_map_variant.h"
#include "omaha\scenario\scenario_map_variant_blf.h"
#include "omaha\tag_files\files.h"
#include "omaha\math\random_math.h"

#pragma push_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\networking\\logic\\storage\\game\\network_storage_matchmaking_file_definitions.cpp"

/* ---------- macros */

#define BSWAP_IN_PLACE(x) ((x) = (x))

/* ---------- public code */

long multiplayer_game_hopper_pack_hopper_file(
    void * buffer,
    long buffer_size,
    s_hopper_configuration_table const * configuration_table)
{
    unsigned char * start = static_cast<unsigned char *>(buffer);
    unsigned char * current = start;
    long encoded_size = 0;

    memset(buffer, 0, buffer_size);
    assert_tag_debug_untracked_jul_11_2011(
        49,
        buffer_size > sizeof(s_blf_chunk_start_of_file) + sizeof(s_blf_chunk_author) + sizeof(s_blf_header) + sizeof(s_blf_chunk_end_of_file));

    s_blf_chunk_start_of_file * start_of_file = reinterpret_cast<s_blf_chunk_start_of_file *>(current);
    start_of_file->initialize_BE();
    csstrnzcpy(start_of_file->file_type, "hopper config", sizeof(start_of_file->file_type));
    current += sizeof(s_blf_chunk_start_of_file);

    s_blf_chunk_author * author = reinterpret_cast<s_blf_chunk_author *>(current);
    author->initialize();
    csstrnzcpy(author->build_name, version_get_build_name(), sizeof(author->build_name));
    author->build_identifier = version_get_build_identifier();
    csstrnzcpy(author->build_string, version_get_build_string(), sizeof(author->build_string));
    memset(author->padding, 0, sizeof(author->padding));
    current += sizeof(s_blf_chunk_author);

    s_blf_header * chunk_header = reinterpret_cast<s_blf_header *>(current);
    current += sizeof(s_blf_header);

    {
        c_bitstream packet(current, buffer_size - (current - start));
        packet.begin_writing(1);
        multiplayer_game_hopper_encode(&packet, configuration_table);
        packet.finish_writing(NULL);
        encoded_size = (packet.get_space_used_in_bits() + 8 - 1) / 8;
    }

    chunk_header->setup('mhcf', encoded_size + sizeof(s_blf_header), 27, 1);
    current += encoded_size;

    long end_of_file_offset = current - start;
    s_blf_chunk_end_of_file * end_of_file = reinterpret_cast<s_blf_chunk_end_of_file *>(current);
    current += sizeof(s_blf_chunk_end_of_file);
    end_of_file->initialize();
    end_of_file->authentication_data_size = end_of_file_offset;
    end_of_file->authentication_type = _blf_file_authentication_type_none;

    {
        s_hopper_configuration_table check_table;
        bool success = multiplayer_game_hopper_unpack_hopper_file(start, current - start, &check_table);
        assert_tag_debug_untracked_jul_11_2011(101, success);

        if (memcmp(&check_table, configuration_table, sizeof(s_hopper_configuration_table)) != 0)
        {
            for (long byte_index = 0; byte_index < sizeof(s_hopper_configuration_table); byte_index++)
            {
                if (reinterpret_cast<unsigned char const *>(&check_table)[byte_index] != reinterpret_cast<unsigned char const *>(configuration_table)[byte_index])
                {
                    assert_tag_debug_untracked_jul_11_2011(117, !"byte mismatch in encoded hopper files");
                }
            }
        }
    }

    assert_tag_debug_untracked_jul_11_2011(124, current - start <= buffer_size);
    return current - start;
}

bool multiplayer_game_hopper_unpack_hopper_file(
    void const * buffer,
    long bytes_read,
    s_hopper_configuration_table * configuration_table)
{
    bool success = false;
    unsigned char const * start = static_cast<unsigned char const *>(buffer);
    unsigned char const * current = start;
    unsigned char const * end = start + bytes_read;

    memset(configuration_table, 0, sizeof(s_hopper_configuration_table));
    assert_tag_debug_untracked_jul_11_2011(
        144,
        bytes_read > sizeof(s_blf_chunk_start_of_file) + sizeof(s_blf_chunk_author) + sizeof(s_blf_header) + sizeof(s_blf_chunk_end_of_file));

    s_blf_header const * header;
    while (current < end)
    {
        header = reinterpret_cast<s_blf_header const *>(current);
        if (header->chunk_type == 'mhcf')
        {
            break;
        }
        assert_tag_debug_untracked_jul_11_2011(156, header->chunk_size != 0);
        current += header->chunk_size;
    }

    if (current < end)
    {
        long payload_size = reinterpret_cast<s_blf_header const *>(current)->chunk_size - sizeof(s_blf_header);
        c_bitstream packet(const_cast<unsigned char *>(current) + sizeof(s_blf_header), payload_size);
        packet.begin_reading();
        success = multiplayer_game_hopper_decode(&packet, configuration_table);
        packet.finish_reading();
        if (success)
        {
            assert_tag_debug_untracked_jul_11_2011(173, header->chunk_size != 0);
            current += header->chunk_size;
            while (current < end)
            {
                header = reinterpret_cast<s_blf_header const *>(current);
                if (header->chunk_type == '_eof')
                {
                    break;
                }
                assert_tag_debug_untracked_jul_11_2011(186, header->chunk_size != 0);
                current += header->chunk_size;
            }
            if (current < end)
            {
                success = true;
            }
        }
    }

    return success;
}

long multiplayer_game_hopper_pack_hopper_description(
    void * buffer,
    long buffer_size,
    s_game_hopper_description_table const * description_table)
{
    unsigned char * start = static_cast<unsigned char *>(buffer);
    unsigned char * current = start;
    long encoded_size = 0;

    memset(buffer, 0, buffer_size);
    assert_tag_debug_untracked_jul_11_2011(
        217,
        buffer_size > sizeof(s_blf_chunk_start_of_file) + sizeof(s_blf_chunk_author) + sizeof(s_blf_header) + sizeof(s_blf_chunk_end_of_file));

    s_blf_chunk_start_of_file * start_of_file = reinterpret_cast<s_blf_chunk_start_of_file *>(current);
    start_of_file->initialize_BE();
    csstrnzcpy(start_of_file->file_type, "hopper desc", sizeof(start_of_file->file_type));
    current += sizeof(s_blf_chunk_start_of_file);

    s_blf_chunk_author * author = reinterpret_cast<s_blf_chunk_author *>(current);
    author->initialize();
    csstrnzcpy(author->build_name, version_get_build_name(), sizeof(author->build_name));
    author->build_identifier = version_get_build_identifier();
    csstrnzcpy(author->build_string, version_get_build_string(), sizeof(author->build_string));
    memset(author->padding, 0, sizeof(author->padding));
    current += sizeof(s_blf_chunk_author);

    s_blf_header * chunk_header = reinterpret_cast<s_blf_header *>(current);
    current += sizeof(s_blf_header);

    {
        c_bitstream packet(current, buffer_size - (current - start));
        packet.begin_writing(1);
        multiplayer_game_hopper_description_encode(&packet, description_table);
        packet.finish_writing(NULL);
        encoded_size = (packet.get_space_used_in_bits() + 8 - 1) / 8;
    }

    chunk_header->setup('mhdf', encoded_size + sizeof(s_blf_header), 3, 1);
    current += encoded_size;

    long end_of_file_offset = current - start;
    s_blf_chunk_end_of_file * end_of_file = reinterpret_cast<s_blf_chunk_end_of_file *>(current);
    current += sizeof(s_blf_chunk_end_of_file);
    end_of_file->initialize();
    end_of_file->authentication_data_size = end_of_file_offset;
    end_of_file->authentication_type = _blf_file_authentication_type_none;

    {
        s_game_hopper_description_table test_description_table;
        bool success = multiplayer_game_hopper_unpack_hopper_description(start, current - start, &test_description_table);
        assert_tag_debug_untracked_jul_11_2011(269, success);
        assert_tag_debug_untracked_jul_11_2011(270, !memcmp(&test_description_table, description_table, sizeof(s_game_hopper_description_table)));
    }
    assert_tag_debug_untracked_jul_11_2011(274, current - start <= buffer_size);
    return current - start;
}

bool multiplayer_game_hopper_unpack_hopper_description(
    void const * buffer,
    long bytes_read,
    s_game_hopper_description_table * description_table)
{
    bool success = false;
    unsigned char const * start = static_cast<unsigned char const *>(buffer);
    unsigned char const * current = start;
    unsigned char const * end = start + bytes_read;

    memset(description_table, 0, sizeof(s_game_hopper_description_table));
    assert_tag_debug_untracked_jul_11_2011(
        294,
        bytes_read > sizeof(s_blf_chunk_start_of_file) + sizeof(s_blf_chunk_author) + sizeof(s_blf_header) + sizeof(s_blf_chunk_end_of_file));

    s_blf_header const * header;
    while (current < end)
    {
        header = reinterpret_cast<s_blf_header const *>(current);
        if (header->chunk_type == 'mhdf')
        {
            break;
        }
        assert_tag_debug_untracked_jul_11_2011(306, header->chunk_size != 0);
        current += header->chunk_size;
    }

    if (current < end)
    {
        long payload_size = reinterpret_cast<s_blf_header const *>(current)->chunk_size - sizeof(s_blf_header);
        c_bitstream packet(const_cast<unsigned char *>(current) + sizeof(s_blf_header), payload_size);
        packet.begin_reading();
        success = multiplayer_game_hopper_description_decode(&packet, description_table);
        packet.finish_reading();
        if (success)
        {
            assert_tag_debug_untracked_jul_11_2011(323, header->chunk_size != 0);
            current += header->chunk_size;
            while (current < end)
            {
                header = reinterpret_cast<s_blf_header const *>(current);
                if (header->chunk_type == '_eof')
                {
                    break;
                }
                assert_tag_debug_untracked_jul_11_2011(336, header->chunk_size != 0);
                current += header->chunk_size;
            }
            if (current < end)
            {
                success = true;
            }
        }
    }

    return success;
}

long multiplayer_game_hopper_pack_game_set(
    void * buffer,
    long buffer_size,
    s_game_set const * game_set)
{
    unsigned char * start = static_cast<unsigned char *>(buffer);
    unsigned char * current = start;
    s_game_set working_game_set = *game_set;
    long encoded_size = 0;

    memset(buffer, 0, buffer_size);
    assert_tag_debug_untracked_jul_11_2011(
        368,
        buffer_size > sizeof(s_blf_chunk_start_of_file) + sizeof(s_blf_chunk_author) + sizeof(s_blf_header) + sizeof(s_blf_chunk_end_of_file));

    s_blf_chunk_start_of_file * start_of_file = reinterpret_cast<s_blf_chunk_start_of_file *>(current);
    start_of_file->initialize_BE();
    csstrnzcpy(start_of_file->file_type, "game set", sizeof(start_of_file->file_type));
    current += sizeof(s_blf_chunk_start_of_file);

    s_blf_chunk_author * author = reinterpret_cast<s_blf_chunk_author *>(current);
    author->initialize();
    csstrnzcpy(author->build_name, version_get_build_name(), sizeof(author->build_name));
    author->build_identifier = version_get_build_identifier();
    csstrnzcpy(author->build_string, version_get_build_string(), sizeof(author->build_string));
    memset(author->padding, 0, sizeof(author->padding));
    current += sizeof(s_blf_chunk_author);

    s_blf_header * chunk_header = reinterpret_cast<s_blf_header *>(current);
    current += sizeof(s_blf_header);

    {
        c_bitstream packet(current, buffer_size - (current - start));
        packet.begin_writing(1);
        multiplayer_game_set_encode(&packet, &working_game_set);
        packet.finish_writing(NULL);
        encoded_size = (packet.get_space_used_in_bits() + 8 - 1) / 8;
    }

    chunk_header->setup('gset', encoded_size + sizeof(s_blf_header), 15, 1);
    current += encoded_size;

    long end_of_file_offset = current - start;
    s_blf_chunk_end_of_file * end_of_file = reinterpret_cast<s_blf_chunk_end_of_file *>(current);
    current += sizeof(s_blf_chunk_end_of_file);
    end_of_file->initialize();
    end_of_file->authentication_data_size = end_of_file_offset;
    end_of_file->authentication_type = _blf_file_authentication_type_none;

    {
        s_game_set test_game_set;
        bool success = multiplayer_game_hopper_unpack_game_set(start, current - start, &test_game_set);
        assert_tag_debug_untracked_jul_11_2011(420, success);
        assert_tag_debug_untracked_jul_11_2011(421, !memcmp(&test_game_set, &working_game_set, sizeof(s_game_set)));
    }
    assert_tag_debug_untracked_jul_11_2011(425, current - start <= buffer_size);
    return current - start;
}

bool multiplayer_game_hopper_unpack_game_set(
    void const * buffer,
    long bytes_read,
    s_game_set * game_set)
{
    bool success = false;
    unsigned char const * start = static_cast<unsigned char const *>(buffer);
    unsigned char const * current = start;
    unsigned char const * end = start + bytes_read;

    memset(game_set, 0, sizeof(s_game_set));
    assert_tag_debug_untracked_jul_11_2011(
        445,
        bytes_read > sizeof(s_blf_chunk_start_of_file) + sizeof(s_blf_chunk_author) + sizeof(s_blf_header) + sizeof(s_blf_chunk_end_of_file));

    s_blf_header const * header;
    while (current < end)
    {
        header = reinterpret_cast<s_blf_header const *>(current);
        if (header->chunk_type == 'gset')
        {
            break;
        }
        assert_tag_debug_untracked_jul_11_2011(457, header->chunk_size != 0);
        current += header->chunk_size;
    }

    if (current < end)
    {
        long payload_size = reinterpret_cast<s_blf_header const *>(current)->chunk_size - sizeof(s_blf_header);
        c_bitstream packet(const_cast<unsigned char *>(current) + sizeof(s_blf_header), payload_size);
        packet.begin_reading();
        success = multiplayer_game_set_decode(&packet, game_set);
        packet.finish_reading();
        if (success)
        {
            assert_tag_debug_untracked_jul_11_2011(474, header->chunk_size != 0);
            current += header->chunk_size;
            while (current < end)
            {
                header = reinterpret_cast<s_blf_header const *>(current);
                if (header->chunk_type == '_eof')
                {
                    break;
                }
                assert_tag_debug_untracked_jul_11_2011(487, header->chunk_size != 0);
                current += header->chunk_size;
            }
            if (current < end)
            {
                success = true;
            }
        }
    }

    return success;
}

long multiplayer_game_hopper_pack_game_variant(
    void * buffer,
    long buffer_size,
    c_game_variant const * game_variant)
{
    unsigned char * start = static_cast<unsigned char *>(buffer);
    unsigned char * current = start;
    long encoded_size = 0;

    memset(buffer, 0, buffer_size);
    assert_tag_debug_untracked_jul_11_2011(
        518,
        buffer_size > sizeof(s_blf_chunk_start_of_file) + sizeof(s_blf_chunk_author) + sizeof(s_blf_header) + sizeof(s_blf_chunk_end_of_file));

    s_blf_chunk_start_of_file * start_of_file = reinterpret_cast<s_blf_chunk_start_of_file *>(current);
    start_of_file->initialize_BE();
    csstrnzcpy(start_of_file->file_type, "game var", sizeof(start_of_file->file_type));
    current += sizeof(s_blf_chunk_start_of_file);

    s_blf_chunk_author * author = reinterpret_cast<s_blf_chunk_author *>(current);
    author->initialize();
    csstrnzcpy(author->build_name, version_get_build_name(), sizeof(author->build_name));
    author->build_identifier = version_get_build_identifier();
    csstrnzcpy(author->build_string, version_get_build_string(), sizeof(author->build_string));
    memset(author->padding, 0, sizeof(author->padding));
    current += sizeof(s_blf_chunk_author);

    s_blf_header * chunk_header = reinterpret_cast<s_blf_header *>(current);
    current += sizeof(s_blf_header);

    {
        c_bitstream packet(current, buffer_size - (current - start));
        packet.begin_writing(1);
        game_variant->encode(&packet);
        packet.finish_writing(NULL);
        encoded_size = (packet.get_space_used_in_bits() + 8 - 1) / 8;
    }

    chunk_header->setup('gvar', encoded_size + sizeof(s_blf_header), 54, 1);
    current += encoded_size;

    long end_of_file_offset = current - start;
    s_blf_chunk_end_of_file * end_of_file = reinterpret_cast<s_blf_chunk_end_of_file *>(current);
    current += sizeof(s_blf_chunk_end_of_file);
    end_of_file->initialize();
    end_of_file->authentication_data_size = end_of_file_offset;
    end_of_file->authentication_type = _blf_file_authentication_type_none;

    {
        c_game_variant test_game_variant;
        bool success = multiplayer_game_hopper_unpack_game_variant(start, current - start, &test_game_variant);
        assert_tag_debug_untracked_jul_11_2011(570, success);
        assert_tag_debug_untracked_jul_11_2011(571, !memcmp(&test_game_variant, game_variant, sizeof(c_game_variant)));
    }
    assert_tag_debug_untracked_jul_11_2011(575, current - start <= buffer_size);
    return current - start;
}

bool multiplayer_game_hopper_unpack_game_variant(
    void const * buffer,
    long bytes_read,
    c_game_variant * game_variant)
{
    bool success = false;
    unsigned char const * start = static_cast<unsigned char const *>(buffer);
    unsigned char const * current = start;
    unsigned char const * end = start + bytes_read;

    memset(game_variant, 0, sizeof(c_game_variant));
    assert_tag_debug_untracked_jul_11_2011(
        595,
        bytes_read > sizeof(s_blf_chunk_start_of_file) + sizeof(s_blf_chunk_author) + sizeof(s_blf_header) + sizeof(s_blf_chunk_end_of_file));

    s_blf_header const * header;
    while (current < end)
    {
        header = reinterpret_cast<s_blf_header const *>(current);
        if (header->chunk_type == 'gvar')
        {
            break;
        }
        assert_tag_debug_untracked_jul_11_2011(607, header->chunk_size != 0);
        current += header->chunk_size;
    }

    if (current < end)
    {
        long payload_size = reinterpret_cast<s_blf_header const *>(current)->chunk_size - sizeof(s_blf_header);
        c_bitstream packet(const_cast<unsigned char *>(current) + sizeof(s_blf_header), payload_size);
        packet.begin_reading();
        success = game_variant->decode(&packet);
        packet.finish_reading();
        if (success)
        {
            assert_tag_debug_untracked_jul_11_2011(624, header->chunk_size != 0);
            current += header->chunk_size;
            while (current < end)
            {
                header = reinterpret_cast<s_blf_header const *>(current);
                if (header->chunk_type == '_eof')
                {
                    break;
                }
                assert_tag_debug_untracked_jul_11_2011(637, header->chunk_size != 0);
                current += header->chunk_size;
            }
            if (current < end)
            {
                success = true;
            }
        }
    }

    return success;
}

void multiplayer_game_hopper_encode(
    c_bitstream * packet,
    s_hopper_configuration_table const * configuration_table)
{
    packet->push_structure("hopper-configuration-table", -1, 0);

    for (unsigned long hopper_index = 0; hopper_index < NUMBEROF(configuration_table->configurations); hopper_index++)
    {
        c_hopper_configuration const * hopper = &configuration_table->configurations[hopper_index];
        s_hopper_universal_configuration const * universal = hopper;

        assert_tag_debug_untracked_jul_11_2011(
            858,
            universal->hopper_access_bit == NONE || universal->hopper_access_bit >= 0 && universal->hopper_access_bit < 8);
        assert_tag_debug_untracked_jul_11_2011(
            859,
            universal->account_type_access >= 0 && universal->account_type_access < k_live_account_access_count);
        assert_tag_debug_untracked_jul_11_2011(
            860,
            universal->pre_match_voice_configuration >= 0 && universal->pre_match_voice_configuration < k_hopper_voice_configuration_count);
        assert_tag_debug_untracked_jul_11_2011(
            861,
            universal->in_match_voice_configuration >= 0 && universal->in_match_voice_configuration < k_hopper_voice_configuration_count);
        assert_tag_debug_untracked_jul_11_2011(
            862,
            universal->post_match_voice_configuration >= 0 && universal->post_match_voice_configuration < k_hopper_voice_configuration_count);
        assert_tag_debug_untracked_jul_11_2011(
            863,
            universal->post_match_countdown_time_seconds >= 0 && universal->post_match_countdown_time_seconds < k_post_match_max_countdown_timer_seconds);
    }

    {
        s_hopper_configuration_table hopper_copy = *configuration_table;
        multiplayer_game_hopper_byte_swap_BE(&hopper_copy, true);

        unsigned long compressed_size_bytes = 0;
        unsigned char compressed_buffer[10240];
        unsigned char compression_scratch[0x4B000];
        bool success = runtime_data_compress(
            &hopper_copy,
            sizeof(s_hopper_configuration_table),
            compressed_buffer,
            &compressed_size_bytes,
            sizeof(compressed_buffer),
            _zlib_compression_level_best,
            sizeof(compression_scratch),
            compression_scratch);
        assert_tag_debug_untracked_jul_11_2011(886, success);

        packet->write_integer("hopper-configuration-table-size-bytes", compressed_size_bytes, 14);
        packet->write_raw_data("hopper-configuration-table", compressed_buffer, compressed_size_bytes * 8);
    }
    packet->pop_structure("hopper-configuration-table", -1);
}

void multiplayer_game_hopper_byte_swap_BE(
    s_hopper_configuration_table * configuration_table,
    bool encode)
{
    BSWAP_IN_PLACE(configuration_table->unknown0);
    BSWAP_IN_PLACE(configuration_table->unknown4);

    for (long category_index = 0; category_index < NUMBEROF(configuration_table->categories); category_index++)
    {
        s_hopper_category * category = &configuration_table->categories[category_index];
        BSWAP_IN_PLACE(category->unknown0);
        BSWAP_IN_PLACE(category->unknown22);
    }

    for (long hopper_index = 0; hopper_index < NUMBEROF(configuration_table->configurations); hopper_index++)
    {
        c_hopper_configuration * hopper = &configuration_table->configurations[hopper_index];
        s_hopper_universal_configuration * universal = hopper;
        BSWAP_IN_PLACE(universal->unknown34);
        BSWAP_IN_PLACE(universal->unknown36);
        BSWAP_IN_PLACE(universal->unknown3C);
        BSWAP_IN_PLACE(universal->unknown40);
        BSWAP_IN_PLACE(universal->unknown48);
        BSWAP_IN_PLACE(universal->unknown50);
        BSWAP_IN_PLACE(universal->unknown58);
        BSWAP_IN_PLACE(universal->unknown5C);
        BSWAP_IN_PLACE(universal->unknown60);
        BSWAP_IN_PLACE(universal->unknown64);
        BSWAP_IN_PLACE(universal->unknown68);
        BSWAP_IN_PLACE(universal->unknown6C);
        BSWAP_IN_PLACE(universal->unknown70);
        BSWAP_IN_PLACE(universal->unknown74);
        BSWAP_IN_PLACE(universal->unknown78);
        BSWAP_IN_PLACE(universal->unknown7C);
        BSWAP_IN_PLACE(universal->hopper_access_bit);
        BSWAP_IN_PLACE(universal->account_type_access);
        BSWAP_IN_PLACE(universal->unknown98);
        BSWAP_IN_PLACE(universal->unknown9C);
        BSWAP_IN_PLACE(universal->unknownA0);
        BSWAP_IN_PLACE(universal->unknownA4);
        BSWAP_IN_PLACE(universal->unknownA8);
        BSWAP_IN_PLACE(universal->unknownAC);
        BSWAP_IN_PLACE(universal->arena_season_start);
        BSWAP_IN_PLACE(universal->arena_season_end);
        BSWAP_IN_PLACE(universal->unknownC8);
        BSWAP_IN_PLACE(universal->post_match_countdown_time_seconds);
        BSWAP_IN_PLACE(universal->unknownD4);
        BSWAP_IN_PLACE(universal->unknownD8);
        BSWAP_IN_PLACE(universal->unknownDC);
        BSWAP_IN_PLACE(universal->unknownE4);
        BSWAP_IN_PLACE(universal->unknownE8);
        BSWAP_IN_PLACE(universal->unknownEC);
        BSWAP_IN_PLACE(universal->unknown104);
        BSWAP_IN_PLACE(universal->unknown108);
        BSWAP_IN_PLACE(universal->unknown110);
        BSWAP_IN_PLACE(universal->unknown114);
        BSWAP_IN_PLACE(universal->unknown118);
        BSWAP_IN_PLACE(universal->unknown11C);
        BSWAP_IN_PLACE(universal->pre_match_voice_configuration);
        BSWAP_IN_PLACE(universal->in_match_voice_configuration);
        BSWAP_IN_PLACE(universal->post_match_voice_configuration);
        BSWAP_IN_PLACE(universal->unknown130);

        for (long query_index = 0; query_index < k_hopper_query_configuration_count; query_index++)
        {
            s_hopper_query_configuration * query = &universal->queries[query_index];
            BSWAP_IN_PLACE(query->unknown0);
            BSWAP_IN_PLACE(query->unknown8);
            BSWAP_IN_PLACE(query->unknown10);
            BSWAP_IN_PLACE(query->unknown18);
            BSWAP_IN_PLACE(query->unknown1C);
            BSWAP_IN_PLACE(query->unknown20);
            BSWAP_IN_PLACE(query->unknown28);
            BSWAP_IN_PLACE(query->unknown2C);
            BSWAP_IN_PLACE(query->unknown30);

            for (long latency_index = 0; latency_index < query->latency_desirability.get_count(); latency_index++)
            {
                s_hopper_query_latency_desirability_configuration * latency = &query->latency_desirability[latency_index];
                BSWAP_IN_PLACE(latency->unknown0);
                BSWAP_IN_PLACE(latency->unknown4);
                BSWAP_IN_PLACE(latency->unknown8);
            }

            for (long weight_index = 0; weight_index < 17; weight_index++)
            {
                BSWAP_IN_PLACE(*reinterpret_cast<unsigned long *>(&query->weights[weight_index]));
            }
        }

        BSWAP_IN_PLACE(universal->unknown388);
        BSWAP_IN_PLACE(universal->unknown38C);
        BSWAP_IN_PLACE(universal->unknown390);
        BSWAP_IN_PLACE(universal->unknown394);
        BSWAP_IN_PLACE(universal->unknown398);

        for (long team_index = 0; team_index < 8u; team_index++)
        {
            s_hopper_universal_configuration::s_per_team_data * team_data = &universal->per_team_data[team_index];
            BSWAP_IN_PLACE(team_data->unknown0);
            BSWAP_IN_PLACE(team_data->unknown4);
            BSWAP_IN_PLACE(team_data->unknown8);
            BSWAP_IN_PLACE(team_data->unknownC);
        }

        BSWAP_IN_PLACE(universal->unknown41C);
        BSWAP_IN_PLACE(universal->unknown420);
        BSWAP_IN_PLACE(universal->unknown424);
        BSWAP_IN_PLACE(universal->unknown42C);
        BSWAP_IN_PLACE(universal->unknown430);

        for (long jackpot_index = 0; jackpot_index < universal->jackpots.get_count(); jackpot_index++)
        {
            s_hopper_jackpot_configuration * jackpot = &universal->jackpots[jackpot_index];
            BSWAP_IN_PLACE(jackpot->weight);
            BSWAP_IN_PLACE(jackpot->minimum);
            BSWAP_IN_PLACE(jackpot->maximum);
        }
    }
}

bool multiplayer_game_hopper_decode(
    c_bitstream * packet,
    s_hopper_configuration_table * configuration_table)
{
    bool success = true;
    packet->push_structure("hopper-configuration-table", -1, 0);
    unsigned long size = 0;
    unsigned long decompressed_size_bytes = 0;
    size = packet->read_integer("hopper-configuration-table-size-bytes", 14);
    unsigned char decompression_scratch[0x10000];
    {
        unsigned char compressed_buffer[10240];
        packet->read_raw_data("hopper-configuration-table", compressed_buffer, size * 8);
        success = runtime_data_decompress(
            compressed_buffer,
            size,
            configuration_table,
            &decompressed_size_bytes,
            sizeof(s_hopper_configuration_table),
            sizeof(decompression_scratch),
            decompression_scratch);
        assert_tag_debug_untracked_jul_11_2011(926, success);
        assert_tag_debug_untracked_jul_11_2011(927, decompressed_size_bytes==sizeof(*configuration_table));
    }
    multiplayer_game_hopper_byte_swap_BE(configuration_table, false);
    packet->pop_structure("hopper-configuration-table", -1);
    return success;
}

void multiplayer_game_hopper_description_encode(
    c_bitstream * packet,
    s_game_hopper_description_table const * description_table)
{
    assert_tag_debug_untracked_jul_11_2011(
        942,
        description_table->hopper_description_count >= 0 && description_table->hopper_description_count < NUMBEROF(description_table->hopper_descriptions));
    packet->push_structure("hopper-description-table", -1, 0);
    packet->write_non_zero_count<k_hopper_description_count>("hopper_description_count", description_table->hopper_description_count);

    for (long description_index = 0; description_index < description_table->hopper_description_count; description_index++)
    {
        s_game_hopper_description const * entry = &description_table->hopper_descriptions[description_index];
        packet->write_integer("hopper-identifier", entry->identifier & 0xFFFF, 16);
        packet->write_integer("hopper-description-type", entry->description_type, 1);
        packet->write_string_utf8("hopper-description", entry->description, 256);
    }

    packet->pop_structure("hopper-description-table", -1);
}

bool multiplayer_game_hopper_description_decode(
    c_bitstream * packet,
    s_game_hopper_description_table * description_table)
{
    bool success = true;
    packet->push_structure("hopper-description-table", -1, 0);
    description_table->hopper_description_count = packet->read_non_zero_count<k_hopper_description_count>("hopper_description_count");
    success = success && description_table->hopper_description_count >= 0 && description_table->hopper_description_count < NUMBEROF(description_table->hopper_descriptions);

    for (long description_index = 0; success && description_index < description_table->hopper_description_count; description_index++)
    {
        s_game_hopper_description * entry = &description_table->hopper_descriptions[description_index];
        entry->identifier = static_cast<unsigned short>(packet->read_integer("hopper-identifier", 16));
        entry->description_type = packet->read_integer("hopper-description-type", 1);
        packet->read_string_utf8("hopper-description", entry->description, 256);
    }

    packet->pop_structure("hopper-description-table", -1);
    return success;
}

void multiplayer_game_set_replicated_data_encode(
    c_bitstream * packet,
    s_game_set_replicated_data const * replicated_data)
{
    packet->push_structure("game-set-replicated-data", -1, 0);
    packet->write_flags("flags", replicated_data->flags);
    packet->write_valid_index<k_game_set_entry_count>("game_set_entry_index", replicated_data->game_set_entry_index);
    if (replicated_data->flags.test(static_cast<e_game_set_replicated_data_flags>(0)))
    {
        packet->write_raw_data("cookie_earn_scaling_factor", &replicated_data->cookie_earn_scaling_factor, 32);
        packet->write_raw_data("cookie_winner_bonus_scaling_factor", &replicated_data->cookie_winner_bonus_scaling_factor, 32);
        packet->write_raw_data("cookie_performance_scaling_factor", &replicated_data->cookie_performance_scaling_factor, 32);
    }
    packet->write_integer("leaderboard_column_index", replicated_data->leaderboard_column_index, 5);
    packet->pop_structure("game-set-replicated-data", -1);
}

void multiplayer_game_set_encode(
    c_bitstream * packet,
    s_game_set const * game_set)
{
    assert_tag_debug_untracked_jul_11_2011(
        1023,
        game_set->game_entry_count >= 0 && game_set->game_entry_count < NUMBEROF(game_set->entries));
    packet->push_structure("game-set", -1, 0);

    s_game_set game_set_copy = *game_set;
    multiplayer_game_set_byte_swap_BE(&game_set_copy);

    unsigned long compressed_size_bytes = 0;
    unsigned char compressed_buffer[10240];
    unsigned char compression_scratch[0x4B000];
    bool success = runtime_data_compress(
        &game_set_copy,
        sizeof(s_game_set),
        compressed_buffer,
        &compressed_size_bytes,
        sizeof(compressed_buffer),
        _zlib_compression_level_best,
        sizeof(compression_scratch),
        compression_scratch);
    assert_tag_debug_untracked_jul_11_2011(1052, success);

    packet->write_integer("game-set-size-bytes", compressed_size_bytes, 14);
    packet->write_raw_data("game-set", compressed_buffer, compressed_size_bytes * 8);
    packet->pop_structure("game-set", -1);
}

void multiplayer_game_set_byte_swap_BE(
    s_game_set * game_set)
{
    BSWAP_IN_PLACE(game_set->game_entry_count);
    for (long entry_index = 0; entry_index < NUMBEROF(game_set->entries); entry_index++)
    {
        s_game_set_entry * entry = &game_set->entries[entry_index];
        BSWAP_IN_PLACE(entry->unknown0);
        BSWAP_IN_PLACE(entry->unknown4);
        BSWAP_IN_PLACE(entry->unknown8);
        BSWAP_IN_PLACE(entry->unknownC);
        BSWAP_IN_PLACE(entry->unknown10);
        BSWAP_IN_PLACE(entry->unknown14);
        BSWAP_IN_PLACE(entry->unknown18);
        BSWAP_IN_PLACE(entry->unknown20);
        BSWAP_IN_PLACE(entry->unknown28);
        BSWAP_IN_PLACE(entry->unknown30);
        BSWAP_IN_PLACE(entry->unknown2E);
        BSWAP_IN_PLACE(entry->unknown34);
        BSWAP_IN_PLACE(entry->unknown38);
        BSWAP_IN_PLACE(entry->unknown3C);
        BSWAP_IN_PLACE(entry->unknown44);
    }
}

bool multiplayer_game_set_replicated_data_decode(
    c_bitstream * packet,
    s_game_set_replicated_data * replicated_data)
{
    bool success = true;
    packet->push_structure("game-set-replicated-data", -1, 0);
    packet->read_flags("flags", &replicated_data->flags);
    replicated_data->game_set_entry_index = static_cast<short>(packet->read_valid_index<k_game_set_entry_count>("game_set_entry_index"));
    if (replicated_data->flags.test(static_cast<e_game_set_replicated_data_flags>(0)))
    {
        packet->read_raw_data("cookie_earn_scaling_factor", &replicated_data->cookie_earn_scaling_factor, 32);
        packet->read_raw_data("cookie_winner_bonus_scaling_factor", &replicated_data->cookie_winner_bonus_scaling_factor, 32);
        packet->read_raw_data("cookie_performance_scaling_factor", &replicated_data->cookie_performance_scaling_factor, 32);
    }
    replicated_data->leaderboard_column_index = packet->read_integer("leaderboard_column_index", 5);
    packet->pop_structure("game-set-replicated-data", -1);
    return success;
}

bool multiplayer_game_set_decode(
    c_bitstream * packet,
    s_game_set * game_set)
{
    bool success = true;
    memset(game_set, 0, sizeof(s_game_set));
    packet->push_structure("game-set", -1, 0);
    unsigned long size = 0;
    unsigned long decompressed_size_bytes = 0;
    size = packet->read_integer("game-set-size-bytes", 14);
    unsigned char decompression_scratch[0x10000];
    {
        unsigned char compressed_buffer[10240];
        packet->read_raw_data("game-set", compressed_buffer, size * 8);
        success = runtime_data_decompress(
            compressed_buffer,
            size,
            game_set,
            &decompressed_size_bytes,
            sizeof(s_game_set),
            sizeof(decompression_scratch),
            decompression_scratch);
        assert_tag_debug_untracked_jul_11_2011(1133, success);
        assert_tag_debug_untracked_jul_11_2011(1134, decompressed_size_bytes==sizeof(*game_set));
    }
    multiplayer_game_set_byte_swap_BE(game_set);
    packet->pop_structure("game-set", -1);
    return success;
}

void network_verify_packed_game_variant_file(
    char const * filename)
{
    network_packed_game_variant_file_juju(filename, false);
}

void network_packed_game_variant_file_juju(
    char const * filename,
    bool load)
{
    s_file_reference reference;
    unsigned long open_error;
    file_reference_create_from_path(&reference, filename, false);
    if (file_open(&reference, 1, &open_error))
    {
        unsigned long file_size;
        if (file_get_size(&reference, &file_size))
        {
            unsigned char buffer[0x5400];
            memset(buffer, 0, sizeof(buffer));
            if (file_size <= sizeof(buffer))
            {
                if (file_read(&reference, file_size, false, buffer))
                {
                    c_game_variant game_variant;
                    if (multiplayer_game_hopper_unpack_game_variant(buffer, file_size, &game_variant))
                    {
                        if (game_engine_variant_is_valid(&game_variant))
                        {
                            generate_event(_event_status, "networking:configuration: CONGRATULATIONS! variant file '%s' is valid", filename);
                            if (load)
                            {
                                if (network_squad_session_set_game_variant(&game_variant))
                                {
                                }
                                else
                                {
                                    generate_event(_event_warning, "networking:configuration: failed to set session game variant traits, probably not in a session");
                                }
                            }
                        }
                        else
                        {
                            generate_event(_event_warning, "networking:configuration: game variant in file '%s' is invalid", filename);
                        }
                    }
                    else
                    {
                        generate_event(_event_warning, "networking:configuration: failed to unpack game variant in file '%s'", filename);
                    }
                }
                else
                {
                    generate_event(_event_warning, "networking:configuration: failed to read from file '%s'", filename);
                }
            }
            else
            {
                generate_event(_event_warning, "networking:configuration: invalid file size for '%s' (%ld bytes/%ld max)", filename, file_size, sizeof(buffer));
            }
        }
        else
        {
            generate_event(_event_warning, "networking:configuration: failed to determine file size for file '%s'", filename);
        }
        file_close(&reference);
    }
    else
    {
        generate_event(_event_warning, "networking:configuration: failed to open file '%s'", filename);
    }
}

void network_load_and_use_packed_game_variant_file(
    char const * filename)
{
    network_packed_game_variant_file_juju(filename, true);
}

void network_verify_packed_map_variant_file(
    char const * filename)
{
    network_packed_map_variant_file_juju(filename, false);
}

void network_packed_map_variant_file_juju(
    char const * filename,
    bool load)
{
    s_file_reference reference;
    unsigned long open_error;
    file_reference_create_from_path(&reference, filename, false);
    if (file_open(&reference, 1, &open_error))
    {
        unsigned long file_size;
        if (file_get_size(&reference, &file_size))
        {
            unsigned char buffer[0x7400];
            memset(buffer, 0, sizeof(buffer));
            if (file_size <= sizeof(buffer))
            {
                if (file_read(&reference, file_size, false, buffer))
                {
                    s_blffile_hopper_map_variant blf;
                    c_map_variant map_variant;
                    if (read_map_variant_blf_from_buffer(buffer, file_size, &blf))
                    {
                        if (read_map_variant_from_blf(&blf, &map_variant))
                        {
                            if (map_variant.validate())
                            {
                                generate_event(_event_status, "networking:configuration: CONGRATULATIONS! variant file '%s' is valid", filename);
                                if (load)
                                {
                                    if (network_squad_session_set_map_variant(&map_variant))
                                    {
                                    }
                                    else
                                    {
                                        generate_event(_event_warning, "networking:configuration: failed to set session map variant traits, probably not in a session");
                                    }
                                }
                            }
                            else
                            {
                                generate_event(_event_warning, "networking:configuration: map variant in file '%s' is invalid", filename);
                            }
                        }
                        else
                        {
                            generate_event(_event_warning, "networking:configuration: failed to unpack map variant from blf in file '%s'", filename);
                        }
                    }
                    else
                    {
                        generate_event(_event_warning, "networking:configuration: failed to unpack map variant blf from file '%s'", filename);
                    }
                }
                else
                {
                    generate_event(_event_warning, "networking:configuration: failed to read from file '%s'", filename);
                }
            }
            else
            {
                generate_event(_event_warning, "networking:configuration: invalid file size for '%s' (%ld bytes/%ld max)", filename, file_size, sizeof(buffer));
            }
        }
        else
        {
            generate_event(_event_warning, "networking:configuration: failed to determine file size for file '%s'", filename);
        }
        file_close(&reference);
    }
    else
    {
        generate_event(_event_warning, "networking:configuration: failed to open file '%s'", filename);
    }
}

void network_load_and_use_packed_map_variant_file(
    char const * filename)
{
    network_packed_map_variant_file_juju(filename, true);
}

void multiplayer_game_hopper_voting_configuration_encode(
    c_bitstream * packet,
    s_hopper_voting_configuration const * configuration)
{
    packet->write_non_zero_count<3>("number_of_displayed_voting_categories", configuration->number_of_displayed_voting_categories);
    packet->write_integer("number_of_votes_per_peer", configuration->number_of_votes_per_peer, 3);
    packet->write_non_zero_count<8>("number_of_allowed_voting_rounds", configuration->number_of_allowed_voting_rounds);
    packet->write_integer("number_of_allowed_veto_rounds", configuration->number_of_allowed_veto_rounds, 4);
    packet->write_integer("number_of_allowed_load_failures", configuration->number_of_allowed_load_failures, 3);
    packet->write_non_zero_count<30>("voting_time_seconds", configuration->voting_time_seconds);
    packet->write_flags("flags", configuration->flags);
}

bool multiplayer_game_hopper_voting_configuration_decode(
    c_bitstream * packet,
    s_hopper_voting_configuration * configuration)
{
    bool success = true;
    configuration->number_of_displayed_voting_categories = packet->read_non_zero_count<3>("number_of_displayed_voting_categories");
    success = success && configuration->number_of_displayed_voting_categories > 0 && IN_RANGE_INCLUSIVE(configuration->number_of_displayed_voting_categories, 0, 3);
    configuration->number_of_votes_per_peer = packet->read_integer("number_of_votes_per_peer", 3);
    success = success && IN_RANGE_INCLUSIVE(configuration->number_of_displayed_voting_categories, 0, 4);
    configuration->number_of_allowed_voting_rounds = packet->read_non_zero_count<8>("number_of_allowed_voting_rounds");
    success = success && configuration->number_of_allowed_voting_rounds > 0 && IN_RANGE_INCLUSIVE(configuration->number_of_allowed_voting_rounds, 0, 8);
    configuration->number_of_allowed_veto_rounds = packet->read_integer("number_of_allowed_veto_rounds", 4);
    success = success && IN_RANGE_INCLUSIVE(configuration->number_of_allowed_veto_rounds, 0, 8);
    configuration->number_of_allowed_load_failures = packet->read_integer("number_of_allowed_load_failures", 3);
    success = success && IN_RANGE_INCLUSIVE(configuration->number_of_allowed_load_failures, 0, 4);
    configuration->voting_time_seconds = packet->read_non_zero_count<30>("voting_time_seconds");
    success = success && configuration->voting_time_seconds > 0 && IN_RANGE_INCLUSIVE(configuration->voting_time_seconds, 0, 30);
    packet->read_flags("flags", &configuration->flags);
    success = success && configuration->flags.valid();
    return success;
}

bool multiplayer_game_hopper_game_type_uses_game_variants(
    c_enum<e_hopper_game_type, unsigned char, 0, 3> game_type)
{
    return game_type == _hopper_game_type_none || game_type == _hopper_game_type_1 || game_type == _hopper_game_type_2;
}

bool multiplayer_game_hopper_game_type_uses_map_variants(
    c_enum<e_hopper_game_type, unsigned char, 0, 3> game_type)
{
    return game_type == _hopper_game_type_none;
}

bool c_hopper_configuration::is_active_for_current_arena_season(void) const
{
    bool active = false;
    assert_tag_debug_untracked_jul_11_2011(1411, uses_arena_lsp_stats());
    if (!arena_season_override)
    {
        if (network_lsp_leaderboard_ready())
        {
            long current_season = network_lsp_leaderboard_get_current_season();
            bool is_even = (current_season % 2) == 0;
            if (is_even == even_season_parity)
            {
                if (arena_season_start == 0 || arena_season_start <= current_season)
                {
                    if (arena_season_end == 0 || arena_season_end >= current_season)
                    {
                        active = true;
                    }
                }
            }
        }
    }
    return active;
}

long c_hopper_configuration::roll_jackpot(void) const
{
    long jackpot_reward = 0;
    long total_weight = 0;
    for (long jackpot_index = 0; jackpot_index < jackpots.get_count(); jackpot_index++)
    {
        total_weight += jackpots[jackpot_index].weight;
    }

    long weight_roll = _random_range(get_local_random_seed_address(), NULL, __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 1452, 0, static_cast<short>(total_weight));
    for (long index = 0; index < jackpots.get_count(); index++)
    {
        s_hopper_jackpot_configuration const & jackpot = jackpots[index];
        if (weight_roll < jackpot.weight)
        {
            jackpot_reward = _random_range(get_local_random_seed_address(), NULL, __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 1460, static_cast<short>(jackpot.minimum), static_cast<short>(jackpot.maximum));
            break;
        }
        else
        {
            weight_roll -= jackpot.weight;
        }
    }
    return jackpot_reward;
}

#pragma pop_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
