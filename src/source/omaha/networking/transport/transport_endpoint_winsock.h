#pragma once
#ifndef __TRANSPORT_ENDPOINT_WINSOCK_H__
#define __TRANSPORT_ENDPOINT_WINSOCK_H__

/* ---------- headers */

#include "omaha\networking\transport\transport.h"
#include "omaha\networking\transport\transport_address.h"

/* ---------- constants */

/* ---------- definitions */

struct transport_endpoint
{
    unsigned char storage[52];
};

/* ---------- prototypes */

extern void transport_endpoint_setup(transport_endpoint * endpoint, e_transport_type type, char const * name);
extern void transport_endpoint_set_is_alpha(transport_endpoint * endpoint, bool is_alpha);
extern void transport_endpoint_disconnect(transport_endpoint * endpoint);
extern bool transport_endpoint_async_connect(transport_endpoint * endpoint, transport_address const * address);
extern bool transport_endpoint_async_is_connected(transport_endpoint * endpoint, bool * out_connected);
extern bool transport_endpoint_writeable(transport_endpoint * endpoint);
extern long transport_endpoint_write(transport_endpoint * endpoint, void const * buffer, long length);
extern long transport_endpoint_read(transport_endpoint * endpoint, void * buffer, long length);

/* ---------- globals */

/* ---------- public code */

#endif // __TRANSPORT_ENDPOINT_WINSOCK_H__
