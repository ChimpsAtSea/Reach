#pragma once
#ifndef __CACHE_FILE_TAG_RESOURCE_CHECKSUM_H__
#define __CACHE_FILE_TAG_RESOURCE_CHECKSUM_H__

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

struct s_cache_file_resource_checksum
{
    unsigned long crc;
    unsigned char hash_data[60];
};

/* ---------- prototypes */

extern bool cache_file_resource_checksum_validate(void const * buffer, unsigned long size, struct s_cache_file_resource_checksum const * checksum);
extern bool cache_file_resource_checksum_validate_fast(void const * buffer, unsigned long size, struct s_cache_file_resource_checksum const * checksum);

/* ---------- globals */

/* ---------- public code */

#endif // __CACHE_FILE_TAG_RESOURCE_CHECKSUM_H__
