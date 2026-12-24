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

struct c_transport_address_list_iterator
{
    long m_index;
};

class c_transport_address_list
{
public:
    c_transport_address_list(void);
    void iterator_new(c_transport_address_list_iterator * iterator) const;
    bool iterator_next(c_transport_address_list_iterator * iterator, transport_address * address) const;

private:
    unsigned char m_data[292];
};

/* ---------- prototypes */

extern bool transport_address_valid(transport_address const * address);

/* ---------- globals */

/* ---------- public code */

#endif // __TRANSPORT_ADDRESS_H__
