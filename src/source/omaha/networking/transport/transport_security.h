#pragma once
#ifndef __TRANSPORT_SECURITY_H__
#define __TRANSPORT_SECURITY_H__

/* ---------- headers */

#include "omaha\networking\transport\transport_address.h"

/* ---------- constants */

enum e_transport_platform
{
    _transport_platform_unknown = 0,
    k_transport_platform_count
};

enum e_transport_secure_connection
{
    _transport_secure_connection_none = 0,
    _transport_secure_connection_unconnected = 1,
    _transport_secure_connection_failed = 2,
    _transport_secure_connection_connecting = 3,
    _transport_secure_connection_connected = 4,
    k_transport_secure_connection_count
};

/* ---------- definitions */

struct s_transport_secure_address
{
    unsigned char data[36];
};

struct s_transport_secure_identifier
{
    unsigned char data[8];
};

struct s_transport_session_description
{
    s_transport_secure_identifier id;
    s_transport_secure_address host_address;
    unsigned char key[16];
};

/* ---------- prototypes */

extern char const * transport_address_get_string(transport_address const * address);
extern s_transport_secure_address const * transport_secure_address_get_safe(void);
extern bool transport_secure_address_compare(s_transport_secure_address const * a, s_transport_secure_address const * b);
extern char * transport_secure_address_get_string(s_transport_secure_address const * address);
extern bool transport_secure_address_decode(
    s_transport_session_description const * session_description,
    s_transport_secure_address const * secure_address,
    unsigned short port,
    transport_address * out_address);
extern e_transport_secure_connection transport_secure_connection_status(transport_address const * address);
extern bool transport_secure_connection_initiate(transport_address const * address);
extern unsigned __int64 transport_local_machine_nonce_get(void);

/* ---------- globals */

/* ---------- public code */

#endif // __TRANSPORT_SECURITY_H__
