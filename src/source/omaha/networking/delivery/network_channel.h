#pragma once
#ifndef __NETWORK_CHANNEL_H__
#define __NETWORK_CHANNEL_H__

/* ---------- headers */

#include "omaha\networking\messages\network_message_gateway.h"

/* ---------- constants */

enum e_network_channel_state
{
    _network_channel_state_none = 0,
    _network_channel_state_empty = 1,
    _network_channel_state_closed = 2,
    _network_channel_state_connecting = 3,
    _network_channel_state_established = 4,
    _network_channel_state_connected = 5,
    k_network_channel_state_count
};

enum e_network_channel_closure_reason
{
    _network_channel_closure_reason_none = 0,
    _network_channel_closure_reason_5 = 5,
    _network_channel_closure_reason_6 = 6,
    _network_channel_closure_reason_10 = 10,
    _network_channel_closure_reason_message_overflow = 12,
    k_network_channel_closure_reason_count
};

enum e_network_channel_message_queue
{
    _network_channel_message_queue_reliable = 0,
    k_network_channel_message_queue_count
};

enum e_network_read_result
{
    _network_read_result_ok = 0,
    _network_read_result_discarded = 2,
    _network_read_result_error = 2,
    _network_read_result_corrupt = 3,
};

/* ---------- definitions */

class c_bitstream;
class c_network_message_queue;
class c_transport_address_list;

struct s_received_packet_info
{
    long sequence_number;
    unsigned long timestamp;
    bool out_of_order;
    unsigned char m_pad_09[3];
};

class c_network_channel_client
{
public:
    virtual char const * get_client_name(void) const = 0;
    virtual bool connection_lost(e_network_channel_closure_reason * reason) const = 0;
    virtual bool has_data_to_transmit(bool * a1) const = 0;
    virtual long space_required_bits(long a1, long a2) = 0;
    virtual bool write_to_packet(long packet_sequence_number, c_bitstream * packet, long reserved_space_bits, long must_leave_space_bits) = 0;
    virtual e_network_read_result read_from_packet(s_received_packet_info * packet_info, c_bitstream * packet) = 0;
    virtual void notify_packet_acknowledged(long packet_sequence_number, bool a2) = 0;
    virtual void notify_packet_retired(long packet_sequence_number, bool delivered, bool unknown) = 0;
};

class c_network_channel
{
public:
    e_network_channel_state get_state(void) const;
    bool connected(void) const
    {
        return get_state() == _network_channel_state_connected;
    }
    bool closed(void) const;
    bool established(void) const;
    unsigned long get_identifier(void) const;
    unsigned long get_remote_identifier(void) const;
    char const * get_name(void) const;
    bool get_remote_address_list(c_transport_address_list * address_list) const;
    c_network_message_queue const * network_message_queue_get(e_network_channel_message_queue queue_type) const;
    void open(c_transport_address_list const * address_list, bool a2, long identifier);
    void close(e_network_channel_closure_reason reason);
    void establish(unsigned long remote_identifier);
    void send_message(e_network_channel_message_queue queue_type, e_network_message_type message_type, long data_length, void const * data);

    static char const * get_closure_reason_string(e_network_channel_closure_reason reason);
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __NETWORK_CHANNEL_H__
