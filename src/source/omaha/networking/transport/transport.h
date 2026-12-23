#pragma once
#ifndef __TRANSPORT_H__
#define __TRANSPORT_H__

/* ---------- headers */

/* ---------- constants */

enum e_transport_type
{
    _transport_type_none = 0,
    _transport_type_udp,
    _transport_type_tcp,
    k_transport_type_count,
};

enum e_with_voice
{
    _with_voice_none = 0,
    _with_voice = 1,
};

/* ---------- definitions */

typedef void (*transport_transition_function)(void *);

/* ---------- prototypes */

extern long transport_get_packet_overhead(long transport_type, e_with_voice with_voice);

extern void transport_register_transition_functions(
    transport_transition_function startup_function,
    transport_transition_function shutdown_function,
    transport_transition_function reset_function,
    void * user_data);

/* ---------- globals */

/* ---------- public code */

#endif // __TRANSPORT_H__
