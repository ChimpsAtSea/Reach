#pragma once
#ifndef __NETWORK_BROADCAST_SEARCH_H__
#define __NETWORK_BROADCAST_SEARCH_H__

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

struct s_network_message_broadcast_reply;
struct transport_address;

/* ---------- prototypes */

extern bool network_broadcast_search_active(unsigned __int64 * out_nonce);
extern void network_broadcast_search_handle_reply(transport_address const * address, s_network_message_broadcast_reply const * message);

/* ---------- globals */

/* ---------- public code */

#endif // __NETWORK_BROADCAST_SEARCH_H__
