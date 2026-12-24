#pragma once
#ifndef __NETWORK_MESSAGE_TYPE_COLLECTION_H__
#define __NETWORK_MESSAGE_TYPE_COLLECTION_H__

/* ---------- headers */

#include "omaha\networking\messages\network_message_gateway.h"

/* ---------- constants */

/* ---------- definitions */

class c_bitstream;

class c_network_message_type_collection
{
public:
    void check_message_types(void) const;
    char const * get_message_type_name(e_network_message_type message_type) const;
    void encode_message(c_bitstream * packet, e_network_message_type message_type, long message_storage_size, void const * message_storage) const;
    bool decode_message(c_bitstream * packet, e_network_message_type * out_message_type, long * out_message_storage_size, void * out_message_storage) const;
    void dispose_message(e_network_message_type message_type, long message_storage_size, void * message_storage) const;
    bool compare_messages(e_network_message_type message_type, long message_storage_size, void const * a, void const * b, bool log_differences) const;
    bool decode_message_header(c_bitstream * packet, e_network_message_type * out_message_type, long * out_message_storage_size) const;
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __NETWORK_MESSAGE_TYPE_COLLECTION_H__
