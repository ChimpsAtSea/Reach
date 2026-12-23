#pragma once
#ifndef __TRANSPORT_ADDRESS_H__
#define __TRANSPORT_ADDRESS_H__

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

struct transport_address
{
    union
    {
        unsigned long ipv4_address;
        unsigned char ina[4];
        unsigned char ina6[16];
    } address;
    unsigned short port;
    short address_length;
};

/* ---------- prototypes */

extern bool transport_address_valid(transport_address const * address);

/* ---------- globals */

/* ---------- public code */

#endif // __TRANSPORT_ADDRESS_H__
