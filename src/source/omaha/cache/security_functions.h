#pragma once
#ifndef __SECURITY_FUNCTIONS_H__
#define __SECURITY_FUNCTIONS_H__

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

struct s_network_http_request_hash
{
    unsigned char hash[20];
};

/* ---------- prototypes */

extern bool security_incremental_hash_begin(void * workspace, long workspace_size, bool secure, void * seed, long seed_size);
extern void security_incremental_hash_update(void * workspace, long workspace_size, void const * data, unsigned long data_size);
extern void security_incremental_hash_finish(void * workspace, long workspace_size, s_network_http_request_hash * out_hash);

/* ---------- globals */

/* ---------- public code */

#endif // __SECURITY_FUNCTIONS_H__
