#pragma once
#ifndef __NETWORK_LINK_H__
#define __NETWORK_LINK_H__

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

struct transport_address;
class c_network_channel;

class c_network_link
{
public:
    static c_network_channel * get_associated_channel(transport_address const * address);
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __NETWORK_LINK_H__
