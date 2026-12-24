#ifndef __NETWORK_BLF_H__
#define __NETWORK_BLF_H__
#pragma once

/* ---------- headers */

#include "omaha\memory\static_arrays.h"

/* ---------- constants */

enum e_blf_file_authentication_type
{
    _blf_file_authentication_type_none = 0,
    k_blf_file_authentication_type_count = 4,
};

/* ---------- definitions */

struct s_blf_header
{
    long chunk_type; // 0x0
    long chunk_size; // 0x4
    short major_version; // 0x8
    short minor_version; // 0xA

    void setup(long type, long size, long major, long minor);
}; // 0xC

#pragma pack(push, 1)
struct s_blf_chunk_start_of_file
{
    s_blf_chunk_start_of_file(void);

    s_blf_header header; // 0x0
    short byte_order_mark; // 0xC
    char file_type[32]; // 0xE
    short padding2E; // 0x2E

    void initialize(void);
    void initialize_BE(void);
}; // 0x30

struct s_blf_chunk_author
{
    s_blf_chunk_author(void);

    s_blf_header header; // 0x0
    char build_name[16]; // 0xC
    unsigned __int64 build_identifier; // 0x1C
    char build_string[28]; // 0x24
    unsigned char padding[16]; // 0x40

    void initialize(void);
}; // 0x50

struct s_blf_chunk_end_of_file
{
    s_blf_header header; // 0x0
    long authentication_data_size; // 0xC
    c_enum<e_blf_file_authentication_type, unsigned char, 0, 4> authentication_type; // 0x10

    void initialize(void);
}; // 0x11
#pragma pack(pop)

struct s_blf_chunk_end_of_file_with_crc
    : public s_blf_chunk_end_of_file
{
    s_blf_chunk_end_of_file_with_crc(void);

    unsigned long crc; // 0x14
}; // 0x18

/* ---------- prototypes */

extern bool network_blf_verify_start_of_file(char const * buffer, long buffer_size, bool * out_byte_swapped, long * out_file_size);

/* ---------- globals */

/* ---------- public code */

#endif // __NETWORK_BLF_H__
