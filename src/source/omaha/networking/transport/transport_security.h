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

struct s_transport_unique_identifier
{
    unsigned char data[6];
};

struct s_transport_session_description
{
    s_transport_secure_identifier id;
    s_transport_secure_address host_address;
    unsigned char key[16];
};

/* ---------- prototypes */

extern char const * transport_address_get_string(transport_address const * address);
extern bool transport_secure_address_get(s_transport_secure_address * out_address);
extern bool transport_secure_nonce_compare(unsigned __int64 a, unsigned __int64 b);
extern char const * transport_secure_identifier_get_string(s_transport_secure_identifier const * identifier);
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
extern void transport_secure_address_extract_identifier(s_transport_secure_address const * secure_address, s_transport_unique_identifier * unique_identifier);
extern bool transport_secure_address_retrieve(transport_address const * address, e_transport_platform platform, s_transport_secure_address * out_secure_address);
extern char const * transport_secure_nonce_get_string(unsigned __int64 nonce);
extern bool managed_session_compare_id(long managed_session_index, s_transport_secure_identifier const * id);
extern bool managed_session_get_id(long managed_session_index, s_transport_secure_identifier * out_id);
extern bool managed_session_get_security_information(long managed_session_index, bool a2, s_transport_session_description * out_description, e_transport_platform * out_platform);
extern void managed_session_connect_client_to_new_host(long managed_session_index, s_transport_session_description const * security_description, e_transport_platform platform);

/* ---------- globals */

/* ---------- public code */

#endif // __TRANSPORT_SECURITY_H__
