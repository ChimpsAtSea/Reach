#pragma once
#ifndef __DETERMINISM_DEBUG_CONSUMER_OBJECTS_H__
#define __DETERMINISM_DEBUG_CONSUMER_OBJECTS_H__

/* ---------- headers */

#include "foundation\baselib\datatypes\data_array.h"
#include "foundation\baselib\datatypes\static_string.h"
#include "omaha\objects\objects.h"

/* ---------- constants */

/* ---------- definitions */

struct s_game_state_consumer_iterator;

template<typename t_datum>
class c_game_state_consumer_datum_array
{
protected:
    static c_data_iterator<t_datum> * get_data_iterator(s_game_state_consumer_iterator const * iterator);
};

class c_game_state_consumer_objects : public c_game_state_consumer_datum_array<object_header_datum>
{
public:
    virtual long get_item_size(s_game_state_consumer_iterator const * iterator);
    virtual void describe_item(s_game_state_consumer_iterator const * iterator, c_static_string<128> * description_out);
    virtual unsigned long get_deterministic_item_checksum(unsigned long checksum, long item_index, void const * game_state_base_address);
    virtual void get_deterministic_item_data(long item_index, void const * game_state_base_address, void * data_out, long max_size, long * size_out);
    virtual bool compare_deterministic_item_data(long index_1, long size_1, void const * data_1, long index_2, long size_2, void const * data_2);

private:
    unsigned long determinism_debug_consumer_object_get_checksum(unsigned long checksum, long object_index);
    static long determinism_debug_consumer_object_get_data(long object_index, void * data_out, long max_size);
};

/* ---------- prototypes */

extern long determinism_debug_manager_get_scratch_space_size(void);
extern void * determinism_debug_manager_get_scratch_space(void);
extern unsigned long fast_checksum_new(void);
extern unsigned long fast_checksum_buffer(unsigned long checksum, void const * buffer, long size);
extern void * tag_get(unsigned long group_tag, long index);

template<typename t_type>
void prefetch(t_type const * data)
{
    prefetch_block(data, sizeof(t_type));
}

template<typename t_type>
unsigned long fast_checksum(unsigned long initial_checksum, t_type const * data)
{
    unsigned long const * pointer = reinterpret_cast<unsigned long const *>(data);
    unsigned long c = 0xDEADBEEF + sizeof(t_type) + initial_checksum;
    unsigned long b = c;
    unsigned long a = b;

    prefetch(data);

    for (unsigned long block = 0; block < sizeof(t_type) / 12; ++block)
    {
        a += pointer[0];
        b += pointer[1];
        c += pointer[2];
        a -= c; a ^= ((c << 4) ^ (c >> 28)); c += b;
        b -= a; b ^= ((a << 6) ^ (a >> 26)); a += c;
        c -= b; c ^= ((b << 8) ^ (b >> 24)); b += a;
        a -= c; a ^= ((c << 16) ^ (c >> 16)); c += b;
        b -= a; b ^= ((a << 19) ^ (a >> 13)); a += c;
        c -= b; c ^= ((b << 4) ^ (b >> 28)); b += a;
        pointer += 3;
    }

    switch (sizeof(t_type) % 12)
    {
    case 12: a += pointer[0]; b += pointer[1]; c += pointer[2]; break;
    case 11: a += pointer[0]; b += pointer[1]; c += pointer[2] >> 8; break;
    case 10: a += pointer[0]; b += pointer[1]; c += pointer[2] >> 16; break;
    case 9:  a += pointer[0]; b += pointer[1]; c += pointer[2] >> 24; break;
    case 8:  a += pointer[0]; b += pointer[1]; break;
    case 7:  a += pointer[0]; b += pointer[1] >> 8; break;
    case 6:  a += pointer[0]; b += pointer[1] >> 16; break;
    case 5:  a += pointer[0]; b += pointer[1] >> 24; break;
    case 4:  a += pointer[0]; break;
    case 3:  a += pointer[0] >> 8; break;
    case 2:  a += pointer[0] >> 16; break;
    case 1:  a += pointer[0] >> 24; break;
    }

    c ^= b; c -= ((b << 14) ^ (b >> 18));
    a ^= c; a -= ((c << 11) ^ (c >> 21));
    b ^= a; b -= ((a << 25) ^ (a >> 7));
    c ^= b; c -= ((b << 16) ^ (b >> 16));
    a ^= c; a -= ((c << 4) ^ (c >> 28));
    b ^= a; b -= ((a << 14) ^ (a >> 18));
    c ^= b; c -= ((b << 24) ^ (b >> 8));
    return c;
}

#endif // __DETERMINISM_DEBUG_CONSUMER_OBJECTS_H__
