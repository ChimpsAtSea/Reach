#pragma once
#ifndef __NETWORK_MESSAGES_TEST_H__
#define __NETWORK_MESSAGES_TEST_H__

/* ---------- headers */

#include "omaha\cseries\cseries_strings.h"
#include "omaha\memory\static_arrays.h"
#include "omaha\networking\logic\network_life_cycle.h"

/* ---------- constants */

/* ---------- definitions */

struct s_network_message_test
{
    bool m_unknown_00;
    long m_unknown_04;
};

struct s_network_message_test_force_host_machine_name
{
    c_flags_no_init<e_life_cycle_session_type, unsigned char, k_life_cycle_session_type_count, s_default_enum_string_resolver> m_flags;
    s_static_string<64> m_machine_name;
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __NETWORK_MESSAGES_TEST_H__
