#pragma once
#ifndef __NETWORK_MESSAGES_SESSION_PARAMETERS_H__
#define __NETWORK_MESSAGES_SESSION_PARAMETERS_H__

/* ---------- headers */

#include "omaha\networking\transport\transport_security.h"

/* ---------- constants */

/* ---------- definitions */

struct s_network_message_parameters_update
{
    s_transport_secure_identifier session_id;
    unsigned char m_data_08[6176 - 8];
};

struct s_network_message_parameters_request
{
    s_transport_secure_identifier session_id;
    unsigned char m_data_08[6168 - 8];
};

struct s_network_message_security
{
    s_transport_secure_identifier session_id;
    unsigned char m_data_08[56 - 8];
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __NETWORK_MESSAGES_SESSION_PARAMETERS_H__
