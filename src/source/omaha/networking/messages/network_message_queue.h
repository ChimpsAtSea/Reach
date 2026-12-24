#pragma once
#ifndef __NETWORK_MESSAGE_QUEUE_H__
#define __NETWORK_MESSAGE_QUEUE_H__

/* ---------- headers */

#include "foundation\baselib\datatypes\static_array.h"
#include "omaha\memory\sliding_window.h"
#include "omaha\memory\static_arrays.h"
#include "omaha\networking\delivery\network_channel.h"
#include "omaha\networking\messages\network_message_gateway.h"

/* ---------- constants */

enum
{
    k_network_message_queue_outgoing_window_size = 1024,
    k_network_message_queue_incoming_window_size = 2048,
    k_network_message_queue_sequence_number_compressed_bits = 4,
    k_outgoing_fragment_seq_number_in_flight_count = 2,
    k_network_message_queue_maximum_fragment_payload_bytes = 256,
    k_network_message_maximum_size = 65536,
    k_network_message_maximum_encoded_size_bytes = 65536,
};

enum e_outgoing_fragment_flags
{
    _outgoing_fragment_acknowledged_bit = 0,
    _outgoing_fragment_transmitted_at_least_once_bit = 1,
    _outgoing_fragment_ready_for_transmission_bit = 2,
    _outgoing_fragment_completes_message_bit = 3,
    _outgoing_fragment_message_is_compressed_bit = 4,
    _outgoing_fragment_in_flight_first_bit = 5,
    _outgoing_fragment_in_flight_last_bit = 6,
    k_outgoing_fragment_flags_count = 7
};

enum e_incoming_fragment_flags
{
    _incoming_fragment_received_bit = 0,
    _incoming_fragment_completes_message_bit = 1,
    _incoming_fragment_message_is_compressed_bit = 2,
    k_incoming_fragment_flags_count = 3
};

/* ---------- definitions */

class c_network_message_type_collection;
class c_bitstream;

struct s_network_message_queue_status
{
    long incoming_newest_sequence_number;
    long incoming_trailing_edge;
    long incoming_window_size;
    long incoming_payload_bytes;
    long outgoing_newest_sequence_number;
    long outgoing_trailing_edge;
    long outgoing_window_size;
    long outgoing_payload_bytes;
    long outgoing_fragments_in_flight;
};

struct s_message_storage
{
    unsigned char buffer[k_network_message_maximum_size];
};

class c_network_message_queue : public c_network_channel_client
{
public:
    static long const k_maximum_identical_fragments_in_flight_count = 2;

    struct s_outgoing_fragment_description
    {
        unsigned long timestamp;
        unsigned short message_number;
        unsigned short raw_size_bytes;
        unsigned short encoded_size_bits;
        unsigned short total_fragment_count;
    };

    struct s_outgoing_fragment_record
    {
        unsigned char fragment_size_bytes(void) const;
        bool in_flight(void) const;
        void set_in_flight(long index, bool in_flight_flag);

        s_outgoing_fragment_description message_description;
        c_enum<e_network_message_type, char, 0, k_network_message_type_count> message_type;
        c_flags_no_init<long, unsigned char, 7> flags;
        unsigned short fragment_size_bits;
        s_outgoing_fragment_record * next;
        long packet_sequence_numbers[k_outgoing_fragment_seq_number_in_flight_count];
        unsigned char packet_sequence_number_count;
        unsigned char userdata;
        unsigned char fragment_payload_bytes;
        unsigned char payload[1];
    };

    struct s_incoming_fragment_record
    {
        unsigned char flags;
        unsigned char fragment_size_bytes;
        unsigned short fragment_size_bits;
        long sequence_number;
        s_incoming_fragment_record * next;
    };

    struct s_network_message_queue_message_presence_per_userdata
    {
        unsigned char userdata;
        unsigned short fragment_count;
    };

    struct s_network_message_queue_message_presence
    {
        s_static_array<s_network_message_queue_message_presence_per_userdata, 4> per_userdata;
    };

    c_network_message_queue(void);
    ~c_network_message_queue(void);

    virtual char const * get_client_name(void) const;
    virtual bool connection_lost(e_network_channel_closure_reason * reason) const;
    virtual bool has_data_to_transmit(bool * a1) const;
    virtual long space_required_bits(long a1, long a2);
    virtual bool write_to_packet(long packet_sequence_number, c_bitstream * packet, long reserved_space_bits, long must_leave_space_bits);
    virtual e_network_read_result read_from_packet(s_received_packet_info * packet_info, c_bitstream * packet);
    virtual void notify_packet_acknowledged(long packet_sequence_number, bool a2);
    virtual void notify_packet_retired(long packet_sequence_number, bool delivered, bool unknown);

    bool allocated(void) const;
    bool has_channel_been_used(void) const
    {
        return m_second_fragment_sent;
    }
    char const * get_name(void) const;
    void allocate(char const * name, c_network_message_type_collection const * message_types);
    void deallocate(void);
    void reset(void);
    void reset_for_channel_connection(void);
    void force_establishment(void);
    void configure(long fragment_size_bytes);
    void set_fragment_send_count(long count);
    void reserve_first_fragment(void);
    void send_message_in_first_fragment(e_network_message_type message_type, long raw_message_size_bytes, void const * message_data, unsigned char userdata);
    void send_message(e_network_message_type message_type, long raw_message_size_bytes, void const * message_data, unsigned char userdata);
    bool retrieve_message(e_network_message_type * out_message_type, long * out_message_size_bytes, long maximum_message_size_bytes, unsigned char * out_userdata);
    void get_connection_status(s_network_message_queue_status * status) const;
    long get_space_available_bytes(void) const;
    long get_space_available_fragments(void) const;
    bool has_messages(void) const;
    bool has_outgoing_messages(void) const;
    long get_message_space_maximum_size_bytes(void) const;
    long get_outgoing_fragment_count(e_network_message_type message_type, unsigned char userdata) const;
    void generate_outgoing_message_summary(void) const;
    void set_send_logging_enabled(bool enabled);

private:
    s_outgoing_fragment_record const * get_first_outgoing_fragment(void) const;
    s_outgoing_fragment_record * get_first_outgoing_fragment(void);
    s_incoming_fragment_record * get_first_incoming_fragment(void);
    void message_compare(e_network_message_type message_type, long raw_message_size_bytes, void const * message_data, c_bitstream * encoded_stream, long encoded_bits);
    void message_compress(s_message_storage * storage, bool * out_compressed, long * out_encoded_bits, long * out_compressed_bits, long * out_message_length_bytes);
    s_outgoing_fragment_record * allocate_last_outgoing_fragment(long payload_size_bytes);
    void free_first_outgoing_fragment(s_outgoing_fragment_record * fragment);
    s_incoming_fragment_record * allocate_last_incoming_fragment(long payload_size_bytes);
    void free_first_incoming_fragment(void);
    bool handle_fragment(long sequence_number, bool out_of_order, bool completes_message, long fragment_size_bits, long payload_bytes, void const * payload);
    void abstract_contents_add_fragment(s_outgoing_fragment_record const * fragment);
    void abstract_contents_remove_fragment(s_outgoing_fragment_record const * fragment);
    bool abstract_contents_is_empty(void);
    void propagate_configuration_values(void);

    bool m_allocated;
    bool m_connection_lost;
    bool m_first_fragment_reserved;
    bool m_second_fragment_sent;
    bool m_establishment_received;
    long m_fragment_size_bytes;
    long m_fragment_size_bits;
    long m_sequence_number_encoding_bits;
    long m_fragment_send_count;
    char const * m_name;
    c_network_message_type_collection const * m_message_types;
    c_sliding_window m_outgoing_window;
    s_outgoing_fragment_record * m_outgoing_fragment_list_head;
    s_outgoing_fragment_record * m_outgoing_fragment_list_tail;
    c_sliding_window m_incoming_window;
    s_incoming_fragment_record * m_incoming_fragment_list_head;
    s_incoming_fragment_record * m_incoming_fragment_list_tail;
    long m_outgoing_payload_bytes;
    long m_incoming_payload_bytes;
    long m_outgoing_fragments_in_flight;
    long m_outgoing_message_number;
    s_static_array<float, k_network_message_type_count> m_outgoing_message_delays;
    s_static_array<unsigned long, k_network_message_type_count> m_outgoing_message_timestamps;
    bool m_send_logging_enabled;
    bool m_unknown_205;
    bool m_abstract_contents_reserved;
    s_static_array<s_network_message_queue_message_presence, k_network_message_type_count> m_abstract_contents;
};

/* ---------- prototypes */

extern void bitwise_rle_compress(unsigned char * src_bytes, unsigned long src_bits, unsigned char * dst_bytes, unsigned long * dst_bits, unsigned long run_bits_zero, unsigned long run_bits_one);
extern void bitwise_rle_decompress(unsigned char * src_bytes, unsigned long src_bits, unsigned char * dst_bytes, unsigned long * dst_bits, unsigned long run_bits_zero, unsigned long run_bits_one);
extern void simple_bitwise_rle_compress(unsigned char * src_bytes, unsigned long src_bits, unsigned char * dst_bytes, unsigned long * dst_bits, unsigned long run_bits_zero, unsigned long run_bits_one);
extern void simple_bitwise_rle_decompress(unsigned char * src_bytes, unsigned long src_bits, unsigned char * dst_bytes, unsigned long * dst_bits, unsigned long run_bits_zero, unsigned long run_bits_one);

/* ---------- globals */

/* ---------- public code */

#pragma push_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\networking\\messages\\network_message_queue.h"

inline unsigned char c_network_message_queue::s_outgoing_fragment_record::fragment_size_bytes(void) const
{
    return static_cast<unsigned char>((fragment_size_bits + (CHAR_BITS - 1)) / CHAR_BITS);
}

inline bool c_network_message_queue::s_outgoing_fragment_record::in_flight(void) const
{
    return flags.test_range(_outgoing_fragment_in_flight_first_bit, _outgoing_fragment_in_flight_last_bit);
}

inline void c_network_message_queue::s_outgoing_fragment_record::set_in_flight(long packet_sequence_number_index, bool in_flight_flag)
{
    assert_tag_debug_untracked_jul_11_2011(279, packet_sequence_number_index<k_outgoing_fragment_seq_number_in_flight_count);
    flags.set(_outgoing_fragment_in_flight_first_bit + packet_sequence_number_index, in_flight_flag);
}

#pragma pop_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")

#endif // __NETWORK_MESSAGE_QUEUE_H__
