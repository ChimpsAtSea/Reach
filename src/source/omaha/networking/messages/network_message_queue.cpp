/* ---------- headers */

#include "omaha\networking\messages\network_message_queue.h"

#include <string.h>

#include "core\corelib\cseries\cseries_asserts.h"
#include "core\corelib\cseries\cseries_events.h"
#include "core\corelib\cseries\cseries_macros.h"
#include "baselib\system_time_xenon.h"
#include "omaha\cseries\cseries.h"
#include "omaha\math\real_math.h"
#include "omaha\memory\bitstream.h"
#include "omaha\memory\sliding_window.h"
#include "omaha\memory\static_arrays.h"
#include "omaha\networking\network_globals.h"
#include "omaha\networking\network_memory.h"
#include "omaha\networking\network_time.h"
#include "omaha\networking\network_utilities.h"
#include "omaha\networking\delivery\network_channel.h"
#include "omaha\networking\delivery\network_channel_manager.h"
#include "omaha\networking\delivery\network_link.h"
#include "omaha\networking\logic\network_broadcast_search.h"
#include "omaha\networking\logic\network_life_cycle.h"
#include "omaha\networking\messages\network_message_type_collection.h"
#include "omaha\networking\messages\network_messages_connect.h"
#include "omaha\networking\messages\network_messages_out_of_band.h"
#include "omaha\networking\messages\network_messages_session_membership.h"
#include "omaha\networking\messages\network_messages_session_parameters.h"
#include "omaha\networking\messages\network_messages_session_protocol.h"
#include "omaha\networking\messages\network_messages_simulation.h"
#include "omaha\networking\messages\network_messages_simulation_distributed.h"
#include "omaha\networking\messages\network_messages_simulation_synchronous.h"
#include "omaha\networking\messages\network_messages_test.h"
#include "omaha\networking\session\network_session.h"
#include "omaha\networking\session\network_session_manager.h"
#include "omaha\networking\session\network_session_parameter_types.h"
#include "omaha\game\player_rewards\player_grade_definitions.h"
#include "omaha\networking\session\network_session_parameters_matchmaking.h"
#include "omaha\units\units.h"
#include "omaha\game\player_control.h"
#include "omaha\sound\game_sound.h"
#include "omaha\simulation\simulation.h"
#include "omaha\simulation\simulation_queue.h"
#include "omaha\simulation\simulation_view.h"
#include "omaha\simulation\simulation_world.h"
#include "omaha\networking\test\network_test_messages.h"
#include "omaha\networking\transport\transport_address.h"
#include "omaha\networking\transport\transport_security.h"
#include "omaha\game\game_engine.h"
#include "networkinglib\simulation_profiler.h"

#pragma push_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\networking\\messages\\network_message_queue.cpp"

/* ---------- constants */

enum
{
    k_maximum_encodable_run_length = 128,
    k_retrieve_work_buffer_size = 72758,
};

#ifndef IS_POWER_OF_TWO
#define IS_POWER_OF_TWO(value) (((value) & ((value) - 1)) == 0 && (value) != 0)
#endif

/* ---------- public code */

void bitwise_rle_compress(
    unsigned char * uncompressed_data,
    unsigned long uncompressed_data_bits,
    unsigned char * compressed_data,
    unsigned long * compressed_data_bits,
    unsigned long maximum_compressed_bytes,
    unsigned long maximum_encodable_run_length)
{
    unsigned long uncompressed_data_bytes = uncompressed_data_bits * CHAR_BITS;
    c_bitstream uncompressed_stream(uncompressed_data, uncompressed_data_bytes);
    c_bitstream compressed_stream(compressed_data, maximum_compressed_bytes);
    long run_length_encoding_bits = required_encoding_bits_for_count(maximum_encodable_run_length);

    assert_tag_debug_untracked_jul_11_2011(91, IS_POWER_OF_TWO(maximum_encodable_run_length));
    assert_tag_debug_untracked_jul_11_2011(92, maximum_compressed_bytes >= uncompressed_data_bytes*2);

    uncompressed_stream.begin_reading();
    compressed_stream.begin_writing(1);

    {
        bool source_bit = uncompressed_stream.read_bool("bit");
        unsigned long next_bit_index = 1;
        unsigned long encoded_source_bits = 0;

        while (encoded_source_bits < uncompressed_data_bits)
        {
            bool run_bit = source_bit;
            unsigned long run_length = 1;
            assert_tag_debug_untracked_jul_11_2011(116, next_bit_index==encoded_source_bits+1);

            while (next_bit_index < uncompressed_data_bits && run_bit == source_bit)
            {
                source_bit = uncompressed_stream.read_bool("bit");
                next_bit_index++;
                if (source_bit == run_bit)
                {
                    run_length++;
                    if (run_length == maximum_encodable_run_length)
                    {
                        source_bit = uncompressed_stream.read_bool("bit");
                        next_bit_index++;
                        break;
                    }
                }
            }

            compressed_stream.write_bool("", run_bit);
            compressed_stream.write_integer("", run_length - 1, run_length_encoding_bits);
            encoded_source_bits += run_length;
        }

        assert_tag_debug_untracked_jul_11_2011(143, encoded_source_bits==uncompressed_data_bits);
    }
    uncompressed_stream.finish_reading();
    compressed_stream.finish_writing(0);
    *compressed_data_bits = compressed_stream.get_current_stream_bit_position();
}

void bitwise_rle_decompress(
    unsigned char * compressed_data,
    unsigned long compressed_data_bits,
    unsigned char * uncompressed_data,
    unsigned long * uncompressed_data_bits,
    unsigned long maximum_uncompressed_bytes,
    unsigned long maximum_encodable_run_length)
{
    unsigned long compressed_data_bytes = compressed_data_bits * CHAR_BITS;
    c_bitstream uncompressed_stream(uncompressed_data, maximum_uncompressed_bytes);
    c_bitstream compressed_stream(compressed_data, compressed_data_bytes);
    long run_length_encoding_bits = required_encoding_bits_for_count(maximum_encodable_run_length);

    compressed_stream.begin_reading();
    uncompressed_stream.begin_writing(1);

    assert_tag_debug_untracked_jul_11_2011(168, IS_POWER_OF_TWO(maximum_encodable_run_length));

    {
        long encodable_run_limit = k_maximum_encodable_run_length;
        unsigned char zero_run[64];
        unsigned char one_run[64];
        memset(zero_run, 0, sizeof(zero_run));
        memset(one_run, 255, sizeof(one_run));

        assert_tag_debug_untracked_jul_11_2011(178, maximum_encodable_run_length<k_maximum_encodable_run_length);

        {
            bool run_bit = compressed_stream.read_bool("");
            unsigned long read_bit_index = 1;
            unsigned long decoded_bit_count = 0;

            while (read_bit_index <= compressed_data_bits - run_length_encoding_bits)
            {
                unsigned long run_length = compressed_stream.read_integer("", run_length_encoding_bits) + 1;
                read_bit_index += run_length_encoding_bits;
                uncompressed_stream.write_raw_data("", run_bit ? one_run : zero_run, run_length);
                decoded_bit_count += run_length;
                run_bit = compressed_stream.read_bool("");
                read_bit_index++;
            }
        }
    }

    compressed_stream.finish_reading();
    uncompressed_stream.finish_writing(0);
    *uncompressed_data_bits = uncompressed_stream.get_current_stream_bit_position();
}

void simple_bitwise_rle_compress(
    unsigned char * uncompressed_data,
    unsigned long uncompressed_data_bytes,
    unsigned char * compressed_data,
    unsigned long * compressed_data_bytes,
    unsigned long maximum_compressed_bytes,
    unsigned long maximum_encodable_run_length)
{
    unsigned long compressed_bits = 0;
    unsigned long compressed_bytes = 0;
    memset(compressed_data, 0, maximum_compressed_bytes);
    bitwise_rle_compress(uncompressed_data, uncompressed_data_bytes * CHAR_BITS, compressed_data, &compressed_bits, maximum_compressed_bytes, maximum_encodable_run_length);
    unsigned long bit_count = (compressed_bits + CHAR_BITS - 1) & ~(CHAR_BITS - 1);
    compressed_bytes = bit_count >> 3;
    *compressed_data_bytes = compressed_bytes;
}

void simple_bitwise_rle_decompress(
    unsigned char * compressed_data,
    unsigned long compressed_data_bytes,
    unsigned char * uncompressed_data,
    unsigned long * uncompressed_data_bytes,
    unsigned long maximum_uncompressed_bytes,
    unsigned long maximum_encodable_run_length)
{
    unsigned long uncompressed_bits = 0;
    unsigned long uncompressed_bytes = 0;
    bitwise_rle_decompress(compressed_data, compressed_data_bytes * CHAR_BITS, uncompressed_data, &uncompressed_bits, maximum_uncompressed_bytes, maximum_encodable_run_length);
    unsigned long bit_count = (uncompressed_bits + CHAR_BITS - 1) & ~(CHAR_BITS - 1);
    uncompressed_bytes = bit_count >> 3;
    *uncompressed_data_bytes = uncompressed_bytes;
}

c_network_message_queue::c_network_message_queue(void) :
    c_network_channel_client(),
    m_outgoing_window(k_network_message_queue_outgoing_window_size),
    m_incoming_window(k_network_message_queue_incoming_window_size)
{
    m_allocated = false;
    m_name = NULL;
    m_message_types = NULL;
}

char const * c_network_message_queue::get_client_name(void) const
{
    char const * result = NULL;
    result = "message-queue";
    return result;
}

bool c_network_message_queue::connection_lost(e_network_channel_closure_reason * reason) const
{
    bool result = false;
    if (m_allocated && m_connection_lost)
    {
        result = true;
        if (reason != NULL)
        {
            *reason = _network_channel_closure_reason_message_overflow;
        }
    }
    return result;
}

c_network_message_queue::~c_network_message_queue(void)
{
    if (allocated())
    {
        deallocate();
    }
}

bool c_network_message_queue::allocated(void) const
{
    return m_allocated;
}

void c_network_message_queue::allocate(char const * name, c_network_message_type_collection const * message_types)
{
    assert_tag_debug_untracked_jul_11_2011(306, !m_allocated);
    assert_tag_debug_untracked_jul_11_2011(307, message_types);

    reset();
    m_allocated = true;
    m_name = name;
    m_message_types = message_types;
    configure(32);
}

void c_network_message_queue::deallocate(void)
{
    reset();
    assert_tag_debug_untracked_jul_11_2011(332, m_allocated);
    m_allocated = false;
    m_name = NULL;
}

void c_network_message_queue::reset(void)
{
    generate_event(_event_message, "networking:messages:queue: '%s' resetting", get_name());
    if (m_allocated)
    {
        if (!m_outgoing_window.empty())
        {
            for (long sequence_number = m_outgoing_window.oldest_sequence_number();
                sequence_number <= m_outgoing_window.newest_sequence_number();
                sequence_number++)
            {
                if (m_abstract_contents_reserved)
                {
                    m_abstract_contents_reserved = false;
                }
                else
                {
                    abstract_contents_remove_fragment(m_outgoing_fragment_list_head);
                }
                free_first_outgoing_fragment(m_outgoing_fragment_list_head);
            }
        }
        assert_tag_debug_untracked_jul_11_2011(375, m_outgoing_payload_bytes==0);
        assert_tag_debug_untracked_jul_11_2011(376, m_outgoing_fragment_list_head == NULL);
        assert_tag_debug_untracked_jul_11_2011(377, m_outgoing_fragment_list_tail == NULL);
        assert_tag_debug_untracked_jul_11_2011(378, abstract_contents_is_empty());

        if (!m_incoming_window.empty())
        {
            for (long sequence_number = m_incoming_window.oldest_sequence_number();
                sequence_number <= m_incoming_window.newest_sequence_number();
                sequence_number++)
            {
                free_first_incoming_fragment();
                m_incoming_window.close(sequence_number);
            }
        }
        assert_tag_debug_untracked_jul_11_2011(396, m_incoming_payload_bytes==0);
        assert_tag_debug_untracked_jul_11_2011(397, m_incoming_fragment_list_head == NULL);
        assert_tag_debug_untracked_jul_11_2011(398, m_incoming_fragment_list_tail == NULL);
    }

    m_connection_lost = false;
    m_first_fragment_reserved = false;
    m_second_fragment_sent = false;
    m_establishment_received = false;
    m_fragment_send_count = 1;
    m_outgoing_window.reset(true, 0);
    m_incoming_window.reset(true, 0);
    m_outgoing_payload_bytes = 0;
    m_incoming_payload_bytes = 0;
    m_outgoing_message_number = 0;

    {
        float zero_delay = 0.0f;
        m_outgoing_message_delays.set_all(zero_delay);
        unsigned long now = network_time_get();
        m_outgoing_message_timestamps.set_all(now);
    }
    m_send_logging_enabled = false;
    memset(&m_abstract_contents_reserved, 0, sizeof(m_abstract_contents_reserved) + 1 + sizeof(m_abstract_contents));
}

unsigned long network_time_get(void)
{
    return network_time_globals.clock_paused ? network_time_globals.time : network_time_get_exact();
}

unsigned long network_time_get_exact(void)
{
    return system_milliseconds();
}

void c_network_message_queue::reset_for_channel_connection(void)
{
    generate_event(_event_message, "networking:messages:queue: '%s' resetting for a newly reliable established channel", get_name());
    if (!m_incoming_window.empty())
    {
        for (long sequence_number = m_incoming_window.oldest_sequence_number();
            sequence_number <= m_incoming_window.newest_sequence_number();
            sequence_number++)
        {
            if (m_incoming_fragment_list_head != NULL)
            {
                free_first_incoming_fragment();
            }
            m_incoming_window.close(sequence_number);
        }
    }
    assert_tag_debug_untracked_jul_11_2011(465, m_incoming_payload_bytes==0);
    m_incoming_window.reset(true, 0);
}

void c_network_message_queue::force_establishment(void)
{
    reset_for_channel_connection();
    m_establishment_received = true;
}

void c_network_message_queue::configure(long fragment_size_bytes)
{
    assert_tag_debug_untracked_jul_11_2011(486, !m_second_fragment_sent && !m_first_fragment_reserved && !m_establishment_received);
    m_fragment_size_bytes = PIN(fragment_size_bytes, 1, 32);
    propagate_configuration_values();
    generate_event(
        _event_status,
        "networking:messages:queue: message queue configured with %d fragment size bytes, clamped to %d bytes, resulting in %d space required bits for encoding",
        fragment_size_bytes,
        m_fragment_size_bytes,
        space_required_bits(0, 0));
}

void c_network_message_queue::set_fragment_send_count(long count)
{
    m_fragment_send_count = int_pin(count, 1, k_maximum_identical_fragments_in_flight_count);
}

bool c_network_message_queue::has_data_to_transmit(bool * out_urgent) const
{
    bool result = false;
    if (!m_outgoing_window.empty())
    {
        s_outgoing_fragment_record const * fragment = get_first_outgoing_fragment();
        for (long sequence_number = m_outgoing_window.oldest_sequence_number();
            sequence_number <= m_outgoing_window.newest_sequence_number();
            sequence_number++)
        {
            assert_tag_debug_untracked_jul_11_2011(520, fragment);
            if (fragment->flags.test(_outgoing_fragment_ready_for_transmission_bit) &&
                (m_establishment_received || sequence_number == 1))
            {
                result = true;
                break;
            }
            fragment = fragment->next;
        }
    }
    if (result)
    {
        *out_urgent = true;
    }
    return result;
}

c_network_message_queue::s_outgoing_fragment_record const * c_network_message_queue::get_first_outgoing_fragment(void) const
{
    return m_outgoing_fragment_list_head;
}

long c_network_message_queue::space_required_bits(long a1, long a2)
{
    return m_sequence_number_encoding_bits + 16 + m_fragment_size_bits + 34;
}

bool c_network_message_queue::write_to_packet(long packet_sequence_number, c_bitstream * packet, long reserved_space_bits, long must_leave_space_bits)
{
    bool truncated = false;
    bool any_fragment_written = false;
    long packets_written = 2;
    assert_tag_debug_untracked_jul_11_2011(570, packet);
    assert_tag_debug_untracked_jul_11_2011(571, packet->get_space_left_in_bits() >= reserved_space_bits + must_leave_space_bits);
    assert_tag_debug_untracked_jul_11_2011(572, m_first_fragment_reserved == false);

    bandwidth_profiler_record_push(_bandwidth_usage_type_message_queue, _bandwidth_usage_context_send, packet);
    simulation_profiler_recorder_record_start(packet, _simulation_profiler_bandwidth_use_context_0, _simulation_profiler_attribute_type_value_message_type);
    packet->push_structure("messages", -1, 0);

    if (packet_sequence_number != NONE)
    {
        m_outgoing_fragments_in_flight = 0;
        if (!m_outgoing_window.empty())
        {
            long last_sequence_number = NONE;
            s_outgoing_fragment_record * fragment = get_first_outgoing_fragment();
            long sequence_number;
            for (sequence_number = m_outgoing_window.oldest_sequence_number();
                sequence_number <= m_outgoing_window.newest_sequence_number();
                sequence_number++)
            {
                assert_tag_debug_untracked_jul_11_2011(598, fragment);
                if (fragment->flags.test(_outgoing_fragment_ready_for_transmission_bit) &&
                    fragment->packet_sequence_number_count >= m_fragment_send_count)
                {
                    if (!fragment->in_flight())
                    {
                        fragment->packet_sequence_number_count = 0;
                    }
                    else
                    {
                        fragment->flags.set(_outgoing_fragment_ready_for_transmission_bit, false);
                    }
                }
                if (!m_establishment_received && sequence_number != 1)
                {
                    break;
                }
                simulation_profiler_recorder_record_set_attribute(
                    _simulation_profiler_attribute_message_type,
                    static_cast<unsigned char>(static_cast<e_network_message_type>(fragment->message_type)));

                if (fragment->flags.test(_outgoing_fragment_ready_for_transmission_bit))
                {
                    network_heap_verify_block(__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 643, 0, fragment);
                    long sequence_offset = sequence_number - last_sequence_number;
                    assert_tag_debug_untracked_jul_11_2011(647, sequence_offset>0);

                    long previous_space_remaining = packet->get_space_left_in_bits();
                    packet->push_position();
                    if (!any_fragment_written)
                    {
                        packet->write_bool("any_fragments_present", true);
                    }
                    if (last_sequence_number == NONE ||
                        sequence_offset > (1 << k_network_message_queue_sequence_number_compressed_bits))
                    {
                        packet->write_bool("bit0", false);
                        packet->write_bool("bit1", true);
                        packet->write_integer("sequence", sequence_number & 0x7FF, 11);
                    }
                    else if (sequence_offset == 1)
                    {
                        packet->write_bool("bit0", true);
                        packet->write_bool("bit1", true);
                    }
                    else
                    {
                        assert_tag_debug_untracked_jul_11_2011(683, sequence_offset>0 && sequence_offset<=(1<<k_network_message_queue_sequence_number_compressed_bits));
                        packet->write_bool("bit0", true);
                        packet->write_bool("bit1", false);
                        packet->write_integer("sequence", sequence_offset - 1, k_network_message_queue_sequence_number_compressed_bits);
                    }

                    if (fragment->flags.test(_outgoing_fragment_completes_message_bit))
                    {
                        packet->write_bool("completes-message", true);
                        packet->write_bool("compressed", fragment->flags.test(_outgoing_fragment_message_is_compressed_bit));
                        packet->write_integer("size", fragment->fragment_size_bits - 1, m_sequence_number_encoding_bits);
                        if (fragment->message_type == _network_message_type_synchronous_actions)
                        {
                            simulation_notify_synchronous_actions_message_send_delay(network_time_since(fragment->message_description.timestamp));
                        }
                    }
                    else
                    {
                        packet->write_bool("completes-message", false);
                        assert_tag_debug_untracked_jul_11_2011(719, fragment->fragment_size_bits==m_fragment_size_bits);
                    }

                    packet->write_integer("sequence_number", sequence_number, 32);
                    assert_tag_debug_untracked_jul_11_2011(729, fragment->fragment_size_bits>0 && fragment->fragment_size_bits<=m_fragment_size_bits);
                    packet->write_raw_data("payload", fragment->payload, fragment->fragment_size_bits);
                    assert_tag_debug_untracked_jul_11_2011(735, (previous_space_remaining - packet->get_space_left_in_bits()) <= space_required_bits(0, 0));

                    if (packet->get_space_left_in_bits() < must_leave_space_bits + 2)
                    {
                        if (last_sequence_number == NONE)
                        {
                            generate_event(
                                _event_critical,
                                "networking:messages:queue: '%s' fragment payload/total %d/%d bits doesn't fit in a single packet (%d bits)!",
                                get_name(),
                                fragment->fragment_size_bits,
                                previous_space_remaining - packet->get_space_left_in_bits(),
                                previous_space_remaining - (must_leave_space_bits + 2));
                            m_connection_lost = true;
                        }
                        truncated = true;
                        packet->pop_position(true);
                        break;
                    }
                    else
                    {
                        packet->pop_position(false);
                        generate_event(
                            _event_verbose,
                            "networking:messages:queue: '%s' outgoing fragment #%d written to packet, %d bits, %d bytes",
                            get_name(),
                            sequence_number,
                            fragment->fragment_size_bits,
                            fragment->fragment_size_bytes());

                        {
                            float message_age = static_cast<float>(network_time_since(fragment->message_description.timestamp)) / 1000.0f;
                            float queued_delay = static_cast<float>(network_time_since(m_outgoing_message_timestamps[fragment->message_type])) / 1000.0f;
                            m_outgoing_message_delays[fragment->message_type] = real_max(m_outgoing_message_delays[fragment->message_type], message_age);

                            if (m_outgoing_message_delays[fragment->message_type] > 1.0f && queued_delay >= 10.0f)
                            {
                                generate_event(
                                    _event_warning,
                                    "networking:messages:queue: '%s' outgoing fragment of type %s delayed %f seconds from queuing to transmission",
                                    get_name(),
                                    m_message_types->get_message_type_name(fragment->message_type),
                                    m_outgoing_message_delays[fragment->message_type]);
                                m_outgoing_message_delays[fragment->message_type] = 0.0f;
                                m_outgoing_message_timestamps[fragment->message_type] = network_time_get();
                            }
                        }

                        {
                            long seq_index = fragment->packet_sequence_number_count;
                            fragment->packet_sequence_number_count++;
                            fragment->packet_sequence_numbers[seq_index] = packet_sequence_number;
                            fragment->set_in_flight(seq_index, true);
                            if (fragment->packet_sequence_number_count >= m_fragment_send_count)
                            {
                                fragment->flags.set(_outgoing_fragment_ready_for_transmission_bit, false);
                            }
                            fragment->flags.set(_outgoing_fragment_transmitted_at_least_once_bit, true);
                            last_sequence_number = sequence_number;
                            any_fragment_written = true;
                        }
                    }
                }
                fragment = fragment->next;
            }

            while (fragment != NULL)
            {
                if (fragment->flags.test(_outgoing_fragment_ready_for_transmission_bit))
                {
                    m_outgoing_fragments_in_flight++;
                }
                fragment = fragment->next;
            }
        }

        if (any_fragment_written)
        {
            packet->write_bool("bit0", false);
            packet->write_bool("bit1", false);
        }
        else
        {
            packet->write_bool("any_fragments_present", false);
        }
    }

    assert_tag_debug_untracked_jul_11_2011(866, packet->get_space_left_in_bits() >= must_leave_space_bits);
    packet->pop_structure("messages", -1);
    simulation_profiler_recorder_record_stop(packet);
    bandwidth_profiler_record_pop(_bandwidth_usage_type_message_queue, _bandwidth_usage_context_send, packet);
    return truncated;
}

long network_time_since(unsigned long timestamp)
{
    return network_time_difference_msec(timestamp, network_time_get());
}

long network_time_difference_msec(unsigned long earlier, unsigned long later)
{
    return later - earlier;
}

c_network_message_queue::s_outgoing_fragment_record * c_network_message_queue::get_first_outgoing_fragment(void)
{
    return m_outgoing_fragment_list_head;
}

e_network_read_result c_network_message_queue::read_from_packet(s_received_packet_info * packet_info, c_bitstream * packet)
{
    e_network_read_result packet_result = _network_read_result_ok;
    long previous_sequence = NONE;
    bool reading_fragments = true;

    assert_tag_debug_untracked_jul_11_2011(885, packet_info);
    assert_tag_debug_untracked_jul_11_2011(886, packet);

    bandwidth_profiler_record_push(_bandwidth_usage_type_message_queue, _bandwidth_usage_context_receive, packet);
    simulation_profiler_recorder_record_start(packet, _simulation_profiler_bandwidth_use_context_1, _simulation_profiler_attribute_type_value_message_type);
    packet->push_structure("messages", -1, 0);

    if (packet_info->sequence_number != NONE && packet->read_bool("any_fragments_present"))
    {
        do
        {
            bool bit0 = packet->read_bool("bit0");
            bool bit1 = packet->read_bool("bit1");
            long fragment_sequence_number = NONE;

            if (!bit0 && !bit1)
            {
                reading_fragments = false;
            }
            else if (!bit0 && bit1)
            {
                unsigned long compressed_seq = packet->read_integer("sequence", 11);
                if (!packet->read_only_for_consistency())
                {
                    long trailing = m_incoming_window.trailing_edge();
                    unsigned long masked_seq = trailing & 0x7FF;
                    long delta = compressed_seq - masked_seq;
                    if (delta > 1024)
                    {
                        delta -= 2048;
                    }
                    else if (delta <= -1024)
                    {
                        delta += 2048;
                    }
                    fragment_sequence_number = trailing + delta;
                    if (!packet->read_only_for_consistency() && !m_establishment_received && fragment_sequence_number != 1)
                    {
                        generate_event(
                            _event_warning,
                            "networking:messages:queue: [%s] discarding packet with non-1 sequence number (%d) because we haven't received an establishment message yet, so it's not safe to assume that packets aren't just old.",
                            get_name(),
                            fragment_sequence_number);
                        packet_result = _network_read_result_discarded;
                    }
                }
            }
            else if (bit0 && !bit1)
            {
                unsigned long offset = packet->read_integer("sequence", k_network_message_queue_sequence_number_compressed_bits);
                if (!packet->read_only_for_consistency())
                {
                    if (previous_sequence != NONE)
                    {
                        fragment_sequence_number = (previous_sequence + 1) + offset;
                    }
                    else
                    {
                        generate_event(
                            _event_error,
                            "networking:messages:queue: [%s] received compressed sequence number for first fragment",
                            get_name());
                        packet_result = _network_read_result_corrupt;
                    }
                }
            }
            else if (bit0 && bit1)
            {
                if (!packet->read_only_for_consistency())
                {
                    if (previous_sequence != NONE)
                    {
                        fragment_sequence_number = previous_sequence + 1;
                    }
                    else
                    {
                        generate_event(
                            _event_warning,
                            "networking:messages:queue: [%s] received following sequence number for first fragment",
                            get_name());
                        packet_result = _network_read_result_corrupt;
                    }
                }
            }

            if (reading_fragments && packet_result == _network_read_result_ok)
            {
                unsigned char payload[32];
                bool fragment_compressed = false;
                long size_bits;
                long fragment_bytes;
                previous_sequence = fragment_sequence_number;

                bool end_of_message = packet->read_bool("completes-message");
                if (end_of_message)
                {
                    fragment_compressed = packet->read_bool("compressed");
                    size_bits = packet->read_integer("size", m_sequence_number_encoding_bits) + 1;
                    fragment_bytes = (size_bits + CHAR_BITS - 1) / CHAR_BITS;
                }
                else
                {
                    size_bits = m_fragment_size_bits;
                    fragment_bytes = m_fragment_size_bytes;
                }

                long expected_sequence = packet->read_integer("sequence_number", 32);
                if (!packet->read_only_for_consistency())
                {
                    vassert_tag_debug_untracked_jul_11_2011(1072, expected_sequence == fragment_sequence_number, "Network message queue failed to reconstruct sequence number.");
                }
                packet->read_raw_data("payload", payload, size_bits);
                if (!packet->read_only_for_consistency())
                {
                    if (handle_fragment(
                            fragment_sequence_number,
                            end_of_message,
                            fragment_compressed,
                            size_bits,
                            fragment_bytes,
                            payload))
                    {
                    }
                    else
                    {
                        packet_result = _network_read_result_discarded;
                    }
                }
            }
        }
        while (reading_fragments && packet_result == _network_read_result_ok);
    }

    packet->pop_structure("messages", -1);
    simulation_profiler_recorder_record_stop(packet);
    bandwidth_profiler_record_pop(_bandwidth_usage_type_message_queue, _bandwidth_usage_context_receive, packet);
    return packet_result;
}

void c_network_message_queue::notify_packet_acknowledged(long packet_sequence_number, bool a2)
{
    halt_tag_debug_untracked_jul_11_2011(1135, "unreachable");
}

void c_network_message_queue::notify_packet_retired(long packet_sequence_number, bool delivered, bool unknown)
{
    if (!m_outgoing_window.empty())
    {
        s_outgoing_fragment_record * fragment = get_first_outgoing_fragment();
        for (long sequence_number = m_outgoing_window.oldest_sequence_number();
            sequence_number <= m_outgoing_window.newest_sequence_number();
            sequence_number++)
        {
            assert_tag_debug_untracked_jul_11_2011(1156, fragment);
            for (long i = 0; i < fragment->packet_sequence_number_count; i++)
            {
                if (fragment->packet_sequence_numbers[i] == packet_sequence_number)
                {
                    fragment->set_in_flight(i, false);
                    if (delivered)
                    {
                        fragment->flags.set(_outgoing_fragment_acknowledged_bit, true);
                        fragment->flags.set(_outgoing_fragment_ready_for_transmission_bit, false);
                    }
                    else
                    {
                        if (fragment->flags.test(_outgoing_fragment_ready_for_transmission_bit))
                        {
                        }
                        else if (!fragment->in_flight())
                        {
                            fragment->flags.set(_outgoing_fragment_ready_for_transmission_bit, true);
                            fragment->packet_sequence_number_count = 0;
                        }
                    }
                }
            }
            fragment = fragment->next;
        }
    }

    while (!m_outgoing_window.empty())
    {
        long oldest_sequence = m_outgoing_window.oldest_sequence_number();
        s_outgoing_fragment_record * fragment = get_first_outgoing_fragment();
        assert_tag_debug_untracked_jul_11_2011(1212, fragment);
        if (fragment->flags.test(_outgoing_fragment_acknowledged_bit))
        {
            assert_tag_debug_untracked_jul_11_2011(1215, fragment->flags.test(_outgoing_fragment_transmitted_at_least_once_bit));
            generate_event(
                _event_verbose,
                "networking:messages:queue: '%s' outgoing fragment #%d retired, %d bits, %d bytes",
                get_name(),
                oldest_sequence,
                fragment->fragment_size_bits,
                fragment->fragment_size_bytes());
            abstract_contents_remove_fragment(fragment);
            free_first_outgoing_fragment(fragment);
            m_outgoing_window.close(oldest_sequence);
        }
        else
        {
            break;
        }
    }
}

void c_network_message_queue::reserve_first_fragment(void)
{
    assert_tag_debug_untracked_jul_11_2011(1246, m_first_fragment_reserved == false);
    assert_tag_debug_untracked_jul_11_2011(1247, m_outgoing_fragment_list_head == NULL);
    assert_tag_debug_untracked_jul_11_2011(1248, m_outgoing_window.empty());
    assert_tag_debug_untracked_jul_11_2011(1249, m_outgoing_window.newest_sequence_number() == 0);

    s_outgoing_fragment_record * fragment = allocate_last_outgoing_fragment(m_fragment_size_bytes);
    if (fragment)
    {
        long sequence_number = m_outgoing_window.newest_sequence_number() + 1;
        m_outgoing_window.open(sequence_number);
        assert_tag_debug_untracked_jul_11_2011(1262, sequence_number == 1);
        memset(fragment, 0, sizeof(s_outgoing_fragment_record));
        fragment->fragment_payload_bytes = static_cast<unsigned char>(m_fragment_size_bytes);
        m_first_fragment_reserved = true;
        m_abstract_contents_reserved = true;
    }
    else
    {
        char heap_description[1024];
        generate_event(
            _event_error,
            "networking:messages:queue: [%s] OUT OF MEMORY reserving the initial fragment [%s]",
            m_name,
            network_heap_describe(heap_description, sizeof(heap_description)));
    }
}

void c_network_message_queue::send_message_in_first_fragment(e_network_message_type message_type, long raw_message_size, void const * raw_message_payload, unsigned char userdata)
{
    assert_tag_debug_untracked_jul_11_2011(1290, message_type == _network_message_connect_establish);
    assert_tag_debug_untracked_jul_11_2011(1291, raw_message_size>0);
    assert_tag_debug_untracked_jul_11_2011(1292, raw_message_payload!=NULL);
    assert_tag_debug_untracked_jul_11_2011(1297, userdata != NONE);

    if (m_first_fragment_reserved)
    {
        assert_tag_debug_untracked_jul_11_2011(1301, m_outgoing_fragment_list_head != NULL);
        s_outgoing_fragment_record * fragment = m_outgoing_fragment_list_head;
        s_message_storage storage;
        c_bitstream bitstream(storage.buffer, sizeof(storage.buffer));
        bitstream.begin_writing(1);
        m_message_types->encode_message(&bitstream, message_type, raw_message_size, raw_message_payload);
        bitstream.finish_writing(0);

        long compressed_bits = bitstream.get_space_used_in_bits();
        long first_bits = compressed_bits;
        long message_length_bytes = (first_bits + CHAR_BITS - 1) / CHAR_BITS;
        assert_tag_debug_untracked_jul_11_2011(1319, message_length_bytes <= m_fragment_size_bytes);

        fragment->message_type = message_type;
        fragment->userdata = userdata;
        fragment->flags.set_unsafe(FLAG(_outgoing_fragment_ready_for_transmission_bit));
        fragment->flags.set(_outgoing_fragment_completes_message_bit, true);
        fragment->fragment_size_bits = static_cast<unsigned short>(first_bits);
        fragment->packet_sequence_number_count = 0;
        fragment->message_description.message_number = static_cast<unsigned short>(m_outgoing_message_number);
        fragment->message_description.encoded_size_bits = static_cast<unsigned short>(first_bits);
        fragment->message_description.raw_size_bytes = static_cast<unsigned short>(raw_message_size);
        fragment->message_description.timestamp = network_time_get();

        generate_event(
            _event_verbose,
            "networking:messages:queue: '%s' filled reserved outgoing fragment #%d, %d bits, %d bytes",
            get_name(),
            1,
            first_bits,
            message_length_bytes);

        memcpy(fragment->payload, storage.buffer, message_length_bytes);
        abstract_contents_add_fragment(fragment);
        m_abstract_contents_reserved = false;
    }
    else
    {
        generate_event(
            _event_error,
            "networking:messages:queue: '%s' previously failed to allocate its first fragment but it wasn't safe to close the connectionat that time, mark it to be closed now",
            m_name);
        m_connection_lost = true;
    }
    m_outgoing_message_number++;
    m_first_fragment_reserved = false;
}

void c_network_message_queue::message_compare(
    e_network_message_type message_type,
    long raw_message_size_bytes,
    void const * message_data,
    c_bitstream * encoded_stream,
    long encoded_bits)
{
    char reason[1024];
    csstrnzcpy(reason, "", sizeof(reason));

    if (encoded_bits > 0)
    {
        if (encoded_stream->begin_consistency_check())
        {
            unsigned char decoded_storage[131072];
            long decoded_message_size;
            e_network_message_type decoded_message_type;

            memset(decoded_storage, 0, sizeof(decoded_storage));
            if (m_message_types->decode_message(encoded_stream, &decoded_message_type, &decoded_message_size, decoded_storage))
            {
                if (!encoded_stream->error_occurred())
                {
                    encoded_stream->finish_consistency_check();
                    if (decoded_message_type == message_type && decoded_message_size == raw_message_size_bytes)
                    {
                        if (m_message_types->compare_messages(message_type, raw_message_size_bytes, message_data, decoded_storage, true))
                        {
                        }
                        else
                        {
                            csstrnzcpy(reason, "decoded to different byte pattern", sizeof(reason));
                            halt_tag_debug_untracked_jul_11_2011(1409, "network message decoded to different byte pattern");
                        }
                    }
                    else
                    {
                        csnzprintf(reason, sizeof(reason), "decoded to type %s size %d", m_message_types->get_message_type_name(decoded_message_type), decoded_message_size);
                    }
                }
                else
                {
                    csstrnzcpy(reason, "decode caused bitstream error", sizeof(reason));
                }
                m_message_types->dispose_message(message_type, raw_message_size_bytes, decoded_storage);
            }
            else
            {
                csstrnzcpy(reason, "decode failed", sizeof(reason));
            }
        }
    }
    else
    {
        csstrnzcpy(reason, "failed to encode to any data", sizeof(reason));
    }

    if (reason[0] != '\0')
    {
        generate_event(
            _event_critical,
            "networking:messages:queue: SANITY CHECK: '%s' outgoing message type %s size %d %s",
            get_name(),
            m_message_types->get_message_type_name(message_type),
            raw_message_size_bytes,
            reason);
        halt_tag_debug_untracked_jul_11_2011(1448, "unable to encode message");
        m_connection_lost = true;
    }
}

void c_network_message_queue::message_compress(
    s_message_storage * storage,
    bool * out_compressed,
    long * out_encoded_bits,
    long * out_compressed_bits,
    long * out_message_length_bytes)
{
}

void c_network_message_queue::send_message(
    e_network_message_type message_type,
    long raw_message_size_bytes,
    void const * message_data,
    unsigned char userdata)
{
    s_message_storage storage;
    c_bitstream bitstream(storage.buffer, sizeof(storage.buffer));
    long chunk_count = 0;
    bool message_sent = false;
    bool stream_compressed = false;

    assert_tag_debug_untracked_jul_11_2011(1550, userdata != NONE);
    assert_tag_debug_untracked_jul_11_2011(1553, message_type>=0 && message_type<k_network_message_type_count);

    m_second_fragment_sent = true;
    bitstream.begin_writing(1);
    simulation_profiler_recorder_record_start(&bitstream, _simulation_profiler_bandwidth_use_context_2, _simulation_profiler_attribute_type_value_message_type);
    simulation_profiler_recorder_record_set_attribute(_simulation_profiler_attribute_message_type, static_cast<unsigned char>(message_type));
    m_message_types->encode_message(&bitstream, message_type, raw_message_size_bytes, message_data);
    simulation_profiler_recorder_record_stop(&bitstream);

    long encoded_bits = bitstream.get_space_used_in_bits();
    long bits_compressed = encoded_bits;
    long message_length_bytes = (bits_compressed + CHAR_BITS - 1) / CHAR_BITS;
    bitstream.finish_writing(0);
    assert_tag_debug_untracked_jul_11_2011(1574, message_length_bytes<=k_network_message_maximum_encoded_size_bytes);

    message_compare(message_type, raw_message_size_bytes, message_data, &bitstream, encoded_bits);
    message_compress(
        &storage,
        &stream_compressed,
        &encoded_bits,
        &bits_compressed,
        &message_length_bytes);

    if (m_send_logging_enabled || network_globals.m_send_logging_enabled)
    {
        generate_event(
            _event_message,
            "networking:messages:queue:send_log: [%s] Sending message of type %d, encoded bytes %d, current queue %d/%d bytes used.",
            get_name(),
            message_type,
            message_length_bytes,
            get_message_space_maximum_size_bytes() - get_space_available_bytes(),
            get_message_space_maximum_size_bytes());
    }

    while (!message_sent && !connection_lost(NULL))
    {
        if (!m_outgoing_window.full())
        {

            long bits_remaining = bits_compressed - chunk_count * m_fragment_size_bits;
            assert_tag_debug_untracked_jul_11_2011(1608, bits_remaining>0);

            bool last_fragment;
            long fragment_size_bits;
            long fragment_size_bytes;

            if (bits_remaining <= m_fragment_size_bits)
            {
                last_fragment = true;
                fragment_size_bits = bits_remaining;
                fragment_size_bytes = (fragment_size_bits + CHAR_BITS - 1) / CHAR_BITS;
                assert_tag_debug_untracked_jul_11_2011(1618, fragment_size_bytes>0 && fragment_size_bytes<=m_fragment_size_bytes);
            }
            else
            {
                last_fragment = false;
                fragment_size_bits = m_fragment_size_bits;
                fragment_size_bytes = m_fragment_size_bytes;
            }

            s_outgoing_fragment_record * fragment = allocate_last_outgoing_fragment(fragment_size_bytes);
            if (fragment)
            {

                unsigned char * fragment_payload = storage.buffer + chunk_count * m_fragment_size_bytes;
                long sequence_number = m_outgoing_window.newest_sequence_number() + 1;
                m_outgoing_window.open(sequence_number);
                memset(fragment, 0, sizeof(s_outgoing_fragment_record));
                fragment->message_type = message_type;
                fragment->userdata = userdata;
                fragment->fragment_payload_bytes = static_cast<unsigned char>(fragment_size_bytes);
                fragment->flags.set_unsafe(FLAG(_outgoing_fragment_ready_for_transmission_bit));
                fragment->flags.set(_outgoing_fragment_completes_message_bit, last_fragment);
                if (last_fragment)
                {
                    fragment->flags.set(_outgoing_fragment_message_is_compressed_bit, stream_compressed);
                }
                fragment->fragment_size_bits = static_cast<unsigned short>(fragment_size_bits);
                fragment->packet_sequence_number_count = 0;
                fragment->message_description.message_number = static_cast<unsigned short>(m_outgoing_message_number);
                fragment->message_description.encoded_size_bits = static_cast<unsigned short>(bits_compressed);
                fragment->message_description.raw_size_bytes = static_cast<unsigned short>(raw_message_size_bytes);
                fragment->message_description.timestamp = network_time_get();

                generate_event(
                    _event_verbose,
                    "networking:messages:queue: '%s' queued outgoing fragment #%d, %d bits, %d bytes",
                    get_name(),
                    sequence_number,
                    fragment_size_bits,
                    fragment_size_bytes);

                memcpy(fragment->payload, fragment_payload, fragment_size_bytes);
                chunk_count++;
                if (last_fragment)
                {
                    message_sent = true;
                }
                abstract_contents_add_fragment(fragment);
            }
            else
            {
                char heap_description[1024];
                generate_event(
                    _event_error,
                    "networking:messages:queue: [%s] OUT OF MEMORY sending %s (raw-%d-byte/enc-%d-bit) [%s]",
                    m_name,
                    m_message_types->get_message_type_name(message_type),
                    raw_message_size_bytes,
                    bits_compressed,
                    network_heap_describe(heap_description, sizeof(heap_description)));
                m_connection_lost = true;
            }
        }
        else
        {
                generate_event(
                    _event_warning,
                    "networking:messages:queue: '%s' overflowed its outgoing message window (%d) sending %s (raw-%d-byte/enc-%d-bit/frag-%d)",
                    m_name,
                    m_outgoing_window.current_size(),
                    m_message_types->get_message_type_name(message_type),
                    raw_message_size_bytes,
                    bits_compressed,
                    chunk_count);
                m_connection_lost = true;
        }
    }

    if (static_cast<float>(m_outgoing_window.current_size()) >= 768.0f)
    {
        generate_event(
            _event_warning,
            "networking:messages:queue: Outgoing window is over 75 pct full on channel %s, sending %s. Could be introducing latency!  %d/%d",
            m_name,
            m_message_types->get_message_type_name(message_type),
            m_outgoing_window.current_size(),
            k_network_message_queue_outgoing_window_size);
    }

    m_outgoing_message_number++;
    generate_event(
        _event_status,
        "networking:messages:queue:send: '%s' sent message %s/raw-%d-byte/enc-%d-bit/frag-%d",
        get_name(),
        m_message_types->get_message_type_name(message_type),
        raw_message_size_bytes,
        bits_compressed,
        chunk_count);
    assert_tag_debug_untracked_jul_11_2011(1725, message_sent || m_connection_lost);
}




bool c_network_message_queue::retrieve_message(
    e_network_message_type * message_type,
    long * raw_message_size,
    long raw_message_buffer_size,
    unsigned char * raw_message_buffer)
{
    bool retrieved = false;

    assert_tag_debug_untracked_jul_11_2011(1739, message_type);
    assert_tag_debug_untracked_jul_11_2011(1740, raw_message_size);
    assert_tag_debug_untracked_jul_11_2011(1741, raw_message_buffer_size>0);
    assert_tag_debug_untracked_jul_11_2011(1742, raw_message_buffer);

    if (!m_incoming_window.empty())
    {
        s_incoming_fragment_record * fragment_record = get_first_incoming_fragment();
        long sequence_number;
        for (sequence_number = m_incoming_window.oldest_sequence_number();
            sequence_number <= m_incoming_window.newest_sequence_number();
            sequence_number++)
        {
            assert_tag_debug_untracked_jul_11_2011(1756, fragment_record != NULL);
            if (TEST_BIT(fragment_record->flags, _incoming_fragment_received_bit))
            {
                if (TEST_BIT(fragment_record->flags, _incoming_fragment_completes_message_bit))
                {
                    retrieved = true;
                }
            }
            else
            {
                break;
            }
            fragment_record = fragment_record->next;
        }
    }

    if (retrieved)
    {
        unsigned char work_buffer[k_retrieve_work_buffer_size];
        c_bitstream bitstream(raw_message_buffer, raw_message_buffer_size);
        long bytes_encoded = 0;
        long frag_bits = 0;
        long fragment_count = 0;
        bool at_end = false;
        bool is_compressed = false;

        assert_tag_debug_untracked_jul_11_2011(1790, sizeof(work_buffer) >= k_network_message_maximum_encoded_size_bytes);
        assert_tag_debug_untracked_jul_11_2011(1792, raw_message_buffer_size>=k_network_message_maximum_encoded_size_bytes);

        s_incoming_fragment_record * fragment_record = get_first_incoming_fragment();
        long sequence_number;
        for (sequence_number = m_incoming_window.oldest_sequence_number();
            !at_end &&
            sequence_number <= m_incoming_window.newest_sequence_number();
            sequence_number++)
        {
            generate_event(
                _event_verbose,
                "networking:messages:queue: '%s' consumed incoming fragment #%d, %d bits, %d bytes",
                get_name(),
                sequence_number,
                fragment_record->fragment_size_bits,
                fragment_record->fragment_size_bytes);

            assert_tag_debug_untracked_jul_11_2011(1810, fragment_record);
            assert_tag_debug_untracked_jul_11_2011(1811, fragment_record->sequence_number == sequence_number);
            assert_tag_debug_untracked_jul_11_2011(1812, TEST_BIT(fragment_record->flags, _incoming_fragment_received_bit));
            network_heap_verify_block(__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 1813, 1, fragment_record);

            long fragment_bytes;
            if (TEST_BIT(fragment_record->flags, _incoming_fragment_completes_message_bit))
            {
                is_compressed = TEST_BIT(fragment_record->flags, _incoming_fragment_message_is_compressed_bit) != 0;
                assert_tag_debug_untracked_jul_11_2011(1823, fragment_record->fragment_size_bits>0 && fragment_record->fragment_size_bits<=m_fragment_size_bits);
                fragment_bytes = (fragment_record->fragment_size_bits + CHAR_BITS - 1) / CHAR_BITS;
                at_end = true;
            }
            else
            {
                assert_tag_debug_untracked_jul_11_2011(1829, !TEST_BIT(fragment_record->flags, _incoming_fragment_message_is_compressed_bit));
                assert_tag_debug_untracked_jul_11_2011(1830, fragment_record->fragment_size_bits==m_fragment_size_bits);
                fragment_bytes = m_fragment_size_bytes;
            }

            if (bytes_encoded + fragment_bytes > sizeof(work_buffer))
            {
                vassert_tag_debug_untracked_jul_11_2011(1837, false, "Network message larger than work buffer!  ");
                generate_event(
                    _event_critical,
                    "networking: message larger than work buffer, connection lost!");
                m_connection_lost = true;
                retrieved = false;
                break;
            }
            else
            {
                memcpy(work_buffer + bytes_encoded, fragment_record + 1, fragment_bytes);
                bytes_encoded += fragment_bytes;
                frag_bits += fragment_record->fragment_size_bits;
                fragment_count++;
                fragment_record = fragment_record->next;
            }
        }

        bitstream.set_data(work_buffer, bytes_encoded);
        bitstream.begin_reading();
        if (m_message_types->decode_message(&bitstream, message_type, raw_message_size, raw_message_buffer))
        {
            bitstream.finish_reading();
            assert_tag_debug_untracked_jul_11_2011(1919, *message_type != _network_message_connect_establish || sequence_number == 2);
        }
        else
        {
            generate_event(
                _event_error,
                "networking:messages:queue: '%s' could not decode message (claimed type %d (%s)) (%d fragments starting seq-#%d, %d bytes)",
                get_name(),
                *message_type,
                m_message_types->get_message_type_name(*message_type),
                fragment_count,
                sequence_number - fragment_count,
                bytes_encoded);
            m_connection_lost = true;
            retrieved = false;
        }

        sequence_number = m_incoming_window.oldest_sequence_number();
        for (long i = 0; i < fragment_count; i++)
        {
            free_first_incoming_fragment();
            m_incoming_window.close(sequence_number);
            sequence_number++;
        }

        generate_event(
            _event_status,
            "networking:messages:queue:receive: '%s' received message %s/raw-%d-byte/enc-%d-bit/frag-%d, %d",
            get_name(),
            m_message_types->get_message_type_name(*message_type),
            *raw_message_size,
            frag_bits,
            fragment_count,
            retrieved);
    }

    return retrieved;
}


c_network_message_queue::s_incoming_fragment_record * c_network_message_queue::get_first_incoming_fragment(void)
{
    return m_incoming_fragment_list_head;
}

void c_network_message_queue::get_connection_status(s_network_message_queue_status * out_status) const
{
    assert_tag_debug_untracked_jul_11_2011(1956, out_status);
    memset(out_status, 0, sizeof(s_network_message_queue_status));
    if (allocated())
    {
        out_status->incoming_newest_sequence_number = m_incoming_window.newest_sequence_number();
        out_status->incoming_trailing_edge = m_incoming_window.trailing_edge();
        out_status->incoming_window_size = m_incoming_window.current_size();
        out_status->incoming_payload_bytes = m_incoming_payload_bytes;
        out_status->outgoing_newest_sequence_number = m_outgoing_window.newest_sequence_number();
        out_status->outgoing_trailing_edge = m_outgoing_window.trailing_edge();
        out_status->outgoing_window_size = m_outgoing_window.current_size();
        out_status->outgoing_payload_bytes = m_outgoing_payload_bytes;
        out_status->outgoing_fragments_in_flight = m_outgoing_fragments_in_flight;
    }
}

long c_network_message_queue::get_space_available_bytes(void) const
{
    return get_space_available_fragments() * m_fragment_size_bytes;
}

long c_network_message_queue::get_space_available_fragments(void) const
{
    long available = k_network_message_queue_outgoing_window_size - m_outgoing_window.current_size();
    return available;
}

bool c_network_message_queue::has_messages(void) const
{
    return !m_outgoing_window.empty() || !m_incoming_window.empty();
}

bool c_network_message_queue::has_outgoing_messages(void) const
{
    return !m_outgoing_window.empty();
}

long c_network_message_queue::get_message_space_maximum_size_bytes(void) const
{
    return k_network_message_queue_outgoing_window_size * m_fragment_size_bytes;
}

long c_network_message_queue::get_outgoing_fragment_count(e_network_message_type message_type, unsigned char userdata) const
{
    s_network_message_queue_message_presence const & message_presence = m_abstract_contents[message_type];
    long count = 0;

    for (long i = 0; i < 4; i++)
    {
        if (userdata == NONE || message_presence.per_userdata[i].userdata == userdata)
        {
            count += message_presence.per_userdata[i].fragment_count;
        }
    }

    return count;
}

void c_network_message_queue::generate_outgoing_message_summary(void) const
{
    if (m_first_fragment_reserved)
    {
        generate_event(
            _event_message,
            "networking:messages:queue: '%s' outgoing message queue reserved but not filled",
            m_name);
    }
    else if (!m_outgoing_window.empty())
    {
        long sequence_number = m_outgoing_window.oldest_sequence_number();
        long finished = 0;
        s_outgoing_fragment_record const * fragment = get_first_outgoing_fragment();
        long message_fragment_tally = 0;
        long bits_total = 0;
        s_outgoing_fragment_description outgoing_message_description = fragment->message_description;

        while (!finished)
        {
            bool end_of_message = false;
            assert_tag_debug_untracked_jul_11_2011(2060, fragment->message_description.message_number==outgoing_message_description.message_number);
            message_fragment_tally++;
            bits_total += fragment->fragment_size_bits;
            finished = (m_outgoing_window.newest_sequence_number() - sequence_number) == 0;
            if (!finished)
            {
                sequence_number++;
                fragment = fragment->next;
                if (fragment->message_description.message_number != outgoing_message_description.message_number)
                {
                    end_of_message = true;
                }
            }
            else
            {
                end_of_message = true;
            }

            if (end_of_message)
            {
                long total_message_fragment_count = (outgoing_message_description.encoded_size_bits + m_fragment_size_bits - 1) / m_fragment_size_bits;
                assert_tag_debug_untracked_jul_11_2011(2092, total_message_fragment_count<=k_network_message_queue_outgoing_window_size);
                generate_event(
                    _event_message,
                    "networking:messages:queue: '%s' sending #%d %s (%.3fs ago, raw-%d-byte/enc-%d-bit/frag-%d) [still-in-flight: %d-bit/frag-%d]",
                    m_name,
                    outgoing_message_description.message_number,
                    m_message_types->get_message_type_name(fragment->message_type),
                    static_cast<float>(network_time_since(outgoing_message_description.timestamp)) / 1000.0f,
                    outgoing_message_description.raw_size_bytes,
                    outgoing_message_description.encoded_size_bits,
                    total_message_fragment_count,
                    bits_total,
                    message_fragment_tally);
                message_fragment_tally = 0;
                bits_total = 0;
                outgoing_message_description = fragment->message_description;
            }
        }
    }
    else
    {
        generate_event(
            _event_message,
            "networking:messages:queue: '%s' outgoing message queue is empty",
            m_name);
    }
}

void c_network_message_queue::set_send_logging_enabled(bool enabled)
{
    m_send_logging_enabled = enabled;
}

c_network_message_queue::s_outgoing_fragment_record * c_network_message_queue::allocate_last_outgoing_fragment(long payload_size_bytes)
{
    s_outgoing_fragment_record * record = static_cast<s_outgoing_fragment_record *>(
        network_heap_allocate_block(__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 2138, 0, payload_size_bytes + sizeof(s_outgoing_fragment_record)));
    if (record)
    {
        m_outgoing_payload_bytes += payload_size_bytes + sizeof(s_outgoing_fragment_record);
        record->next = NULL;
        if (!m_outgoing_fragment_list_head)
        {
            m_outgoing_fragment_list_head = record;
            m_outgoing_fragment_list_tail = record;
        }
        else
        {
            m_outgoing_fragment_list_tail->next = record;
            m_outgoing_fragment_list_tail = record;
        }
    }
    return record;
}

void c_network_message_queue::free_first_outgoing_fragment(s_outgoing_fragment_record * fragment)
{
    assert_tag_debug_untracked_jul_11_2011(2166, fragment);
    assert_tag_debug_untracked_jul_11_2011(2167, fragment != NULL);
    assert_tag_debug_untracked_jul_11_2011(2170, fragment==m_outgoing_fragment_list_head);

    if (fragment == m_outgoing_fragment_list_tail)
    {
        m_outgoing_fragment_list_head = NULL;
        m_outgoing_fragment_list_tail = NULL;
    }
    else
    {
        m_outgoing_fragment_list_head = fragment->next;
    }

    assert_tag_debug_untracked_jul_11_2011(2184, m_outgoing_payload_bytes >= fragment->fragment_payload_bytes + sizeof(struct s_outgoing_fragment_record));
    m_outgoing_payload_bytes -= fragment->fragment_payload_bytes + sizeof(s_outgoing_fragment_record);
    memset(fragment, 0x69, fragment->fragment_payload_bytes + sizeof(s_outgoing_fragment_record));
    network_heap_free_block(__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 2192, 0, fragment);
}

c_network_message_queue::s_incoming_fragment_record * c_network_message_queue::allocate_last_incoming_fragment(long payload_size_bytes)
{
    s_incoming_fragment_record * record = static_cast<s_incoming_fragment_record *>(
        network_heap_allocate_block(__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 2203, 1, payload_size_bytes + sizeof(s_incoming_fragment_record)));
    if (record)
    {
        m_incoming_payload_bytes += payload_size_bytes + sizeof(s_incoming_fragment_record);
        record->next = NULL;
        if (!m_incoming_fragment_list_head)
        {
            m_incoming_fragment_list_head = record;
            m_incoming_fragment_list_tail = record;
        }
        else
        {
            m_incoming_fragment_list_tail->next = record;
            m_incoming_fragment_list_tail = record;
        }
    }
    return record;
}

void c_network_message_queue::free_first_incoming_fragment(void)
{
    s_incoming_fragment_record * fragment = m_incoming_fragment_list_head;
    assert_tag_debug_untracked_jul_11_2011(2232, fragment != NULL);
    assert_tag_debug_untracked_jul_11_2011(2234, fragment->sequence_number == m_incoming_window.oldest_sequence_number());

    generate_event(
        _event_verbose,
        "networking:messages:queue: '%s' free incoming fragment #%d, %d bits, %d bytes",
        get_name(),
        m_incoming_window.oldest_sequence_number(),
        fragment->fragment_size_bits,
        fragment->fragment_size_bytes);

    if (fragment == m_incoming_fragment_list_tail)
    {
        m_incoming_fragment_list_head = NULL;
        m_incoming_fragment_list_tail = NULL;
    }
    else
    {
        m_incoming_fragment_list_head = fragment->next;
    }

    assert_tag_debug_untracked_jul_11_2011(2255, m_incoming_payload_bytes >= (m_fragment_size_bytes + sizeof(struct s_incoming_fragment_record)));
    m_incoming_payload_bytes -= m_fragment_size_bytes + sizeof(s_incoming_fragment_record);
    memset(fragment, 0x69, fragment->fragment_size_bytes + sizeof(s_incoming_fragment_record));
    network_heap_free_block(__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 2264, 1, fragment);
}

bool c_network_message_queue::handle_fragment(
    long fragment_sequence_number,
    bool completes_message,
    bool message_is_compressed,
    long fragment_size_bits,
    long fragment_size_bytes,
    void const * payload)
{
    bool handled = false;
    assert_tag_debug_untracked_jul_11_2011(2278, fragment_size_bits>0 && fragment_size_bits<=m_fragment_size_bits);
    assert_tag_debug_untracked_jul_11_2011(2279, fragment_size_bytes>0 && fragment_size_bytes<=m_fragment_size_bytes);
    assert_tag_debug_untracked_jul_11_2011(2280, fragment_size_bytes==(fragment_size_bits + CHAR_BITS-1)/CHAR_BITS);

    if (fragment_sequence_number == 1 && completes_message)
    {
        assert_tag_debug_untracked_jul_11_2011(2295, !message_is_compressed);
        void * data_ptr = const_cast<void *>(payload);
        c_bitstream bitstream(static_cast<unsigned char *>(data_ptr), 131072);
        e_network_message_type message_type;
        long message_size;

        bitstream.begin_reading();
        if (m_message_types->decode_message_header(&bitstream, &message_type, &message_size) &&
            message_type == _network_message_type_connect_establish)
        {
            force_establishment();
        }
    }

    if (fragment_sequence_number <= m_incoming_window.trailing_edge())
    {
        generate_event(
            _event_verbose,
            "networking:messages:queue: '%s' discarding old and irrelavent fragment (current window #%d-#%d -> decoded #%d)",
            get_name(),
            m_incoming_window.newest_sequence_number(),
            m_incoming_window.trailing_edge(),
            fragment_sequence_number);
        handled = true;
    }
    else
    {
        s_incoming_fragment_record * fragment_record = NULL;
        if (m_incoming_window.newest_sequence_number() < fragment_sequence_number)
        {
            while (m_incoming_window.newest_sequence_number() < fragment_sequence_number)
            {
                if (m_incoming_window.full())
                {
                    fragment_record = NULL;
                    break;
                }
                long new_sequence_number = m_incoming_window.newest_sequence_number() + 1;
                fragment_record = allocate_last_incoming_fragment(m_fragment_size_bytes);
                if (!fragment_record)
                {
                    char heap_description[1024];
                    generate_event(
                        _event_error,
                        "networking:messages:queue: [%s] OUT OF MEMORY receiving fragment [#%d] [size %d/%d bits/bytes] [current usage out/in %d/%d bytes] [heap %s]",
                        get_name(),
                        fragment_sequence_number,
                        fragment_size_bits,
                        fragment_size_bytes,
                        m_outgoing_payload_bytes,
                        m_incoming_payload_bytes,
                        network_heap_describe(heap_description, sizeof(heap_description)));
                    break;
                }
                else
                {
                    m_incoming_window.open(new_sequence_number);
                }
                memset(fragment_record, 0, sizeof(s_incoming_fragment_record));
                fragment_record->sequence_number = new_sequence_number;
            }
        }
        else if (fragment_sequence_number >= m_incoming_window.oldest_sequence_number())
        {
            fragment_record = get_first_incoming_fragment();
            for (long i = m_incoming_window.oldest_sequence_number();
                i <= m_incoming_window.newest_sequence_number();
                i++)
            {
                if (i == fragment_sequence_number)
                {
                    assert_tag_debug_untracked_jul_11_2011(2389, fragment_record->sequence_number == fragment_sequence_number);
                    break;
                }
                fragment_record = fragment_record->next;
            }
        }

        if (!fragment_record)
        {
            generate_event(
                _event_message,
                "networking:messages:queue: '%s' discarding incoming fragment #%d, window is full (%d) (%d, %d]",
                get_name(),
                fragment_sequence_number,
                m_incoming_window.current_size(),
                m_incoming_window.trailing_edge(),
                m_incoming_window.newest_sequence_number());
        }
        else if (TEST_BIT(fragment_record->flags, _incoming_fragment_received_bit))
        {
            generate_event(
                _event_verbose,
                "networking:messages:queue: '%s' received duplicate fragment #%d window (%d, %d]",
                get_name(),
                fragment_sequence_number,
                m_incoming_window.trailing_edge(),
                m_incoming_window.newest_sequence_number());
            handled = true;
            network_heap_verify_block(__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 2413, 1, fragment_record);
            if (fragment_size_bits != fragment_record->fragment_size_bits ||
                fragment_size_bytes != fragment_record->fragment_size_bytes)
            {
                generate_event(
                    _event_error,
                    "networking:messages:queue: [%s] received copy of fragment [#%d] with different size [%d/%d!=%d/%d bits/bytes]",
                    get_name(),
                    fragment_sequence_number,
                    fragment_size_bits,
                    fragment_size_bytes,
                    fragment_record->fragment_size_bits,
                    fragment_record->fragment_size_bytes);
            }
            else if (memcmp(payload, fragment_record + 1, fragment_size_bytes) != 0)
            {
                generate_event(
                    _event_error,
                    "networking:messages:queue: [%s] received copy of fragment [#%d] with different payload [%d/%d bits/bytes, 0x%08X/0x%08X]",
                    get_name(),
                    fragment_sequence_number,
                    fragment_size_bits,
                    fragment_size_bytes,
                    *static_cast<unsigned long const *>(payload),
                    *reinterpret_cast<unsigned long const *>(fragment_record + 1));
            }
        }
        else
        {
            SET_FLAG(fragment_record->flags, _incoming_fragment_received_bit, true);
            SET_FLAG(fragment_record->flags, _incoming_fragment_completes_message_bit, completes_message);
            SET_FLAG(fragment_record->flags, _incoming_fragment_message_is_compressed_bit, message_is_compressed);
            fragment_record->fragment_size_bits = static_cast<unsigned short>(fragment_size_bits);
            fragment_record->fragment_size_bytes = static_cast<unsigned char>(fragment_size_bytes);
            memcpy(fragment_record + 1, payload, fragment_size_bytes);
            generate_event(
                _event_verbose,
                "networking:messages:queue: '%s' stored incoming fragment #%d, %d bits, %d bytes",
                get_name(),
                fragment_sequence_number,
                fragment_size_bits,
                fragment_size_bytes);
            handled = true;
        }
    }

    return handled;
}

void c_network_message_queue::abstract_contents_add_fragment(s_outgoing_fragment_record const * fragment)
{
    s_network_message_queue_message_presence * message_presence = &m_abstract_contents[fragment->message_type];
    bool matched = false;
    long free_slot_index = NONE;

    for (long i = 0; i < 4; i++)
    {
        if (message_presence->per_userdata[i].userdata == fragment->userdata)
        {
            matched = true;
            message_presence->per_userdata[i].fragment_count += 1;
            break;
        }
        else if (message_presence->per_userdata[i].fragment_count == 0 && free_slot_index == NONE)
        {
            free_slot_index = i;
        }
    }

    if (!matched)
    {
        if (free_slot_index != NONE)
        {
            message_presence->per_userdata[free_slot_index].userdata = fragment->userdata;
            message_presence->per_userdata[free_slot_index].fragment_count += 1;
        }
        else
        {
            generate_event(
                _event_error,
                "networking:messages:queue: Failed to find a free userdata slot to track this fragment.");
        }
    }
}

void c_network_message_queue::abstract_contents_remove_fragment(s_outgoing_fragment_record const * fragment)
{
    s_network_message_queue_message_presence * message_presence = &m_abstract_contents[fragment->message_type];
    bool found_existing_tracking_of_this_userdata = false;

    for (long userdata_index = 0; userdata_index < 4; userdata_index++)
    {
        if (message_presence->per_userdata[userdata_index].userdata == fragment->userdata)
        {
            assert_tag_debug_untracked_jul_11_2011(2519, message_presence->per_userdata[userdata_index].fragment_count>0);
            message_presence->per_userdata[userdata_index].fragment_count -= 1;
            found_existing_tracking_of_this_userdata = true;
            break;
        }
    }

    assert_tag_debug_untracked_jul_11_2011(2527, found_existing_tracking_of_this_userdata);
}

bool c_network_message_queue::abstract_contents_is_empty(void)
{
    bool empty = true;
    for (long i = 0; i < k_network_message_type_count; i++)
    {
        s_network_message_queue_message_presence * message_presence = &m_abstract_contents[i];
        for (long j = 0; j < 4; j++)
        {
            if (message_presence->per_userdata[j].fragment_count > 0)
            {
                empty = false;
                break;
            }
        }
    }
    return empty;
}

void c_network_message_queue::propagate_configuration_values(void)
{
    m_fragment_size_bits = m_fragment_size_bytes * CHAR_BITS;
    m_sequence_number_encoding_bits = required_encoding_bits_for_count(m_fragment_size_bits);
}
