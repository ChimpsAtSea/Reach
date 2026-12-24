#pragma once
#ifndef __NETWORK_UTILITIES_H__
#define __NETWORK_UTILITIES_H__

/* ---------- headers */

/* ---------- constants */

enum e_bandwidth_usage_type
{
    _bandwidth_usage_type_0 = 0,
    _bandwidth_usage_type_1 = 1,
    _bandwidth_usage_type_message_queue = 2,
    k_bandwidth_usage_type_count = 87
};

enum e_bandwidth_usage_context
{
    _bandwidth_usage_context_send = 0,
    _bandwidth_usage_context_receive = 1,
    k_bandwidth_usage_context_count
};

/* ---------- definitions */

class c_bitstream;

/* ---------- prototypes */

extern long get_network_protocol_version(void);
extern void network_get_build_identifiers(long * executable_type, long * compatible_version, long * minor_version);
extern void bandwidth_profiler_record_push(e_bandwidth_usage_type type, e_bandwidth_usage_context context, c_bitstream * packet);
extern void bandwidth_profiler_record_pop(e_bandwidth_usage_type type, e_bandwidth_usage_context context, c_bitstream * packet);

/* ---------- globals */

/* ---------- public code */

#endif // __NETWORK_UTILITIES_H__
