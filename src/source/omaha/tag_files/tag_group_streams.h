#pragma once
#ifndef __TAG_GROUP_STREAMS_H__
#define __TAG_GROUP_STREAMS_H__

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

struct s_tag_block;

/* ---------- prototypes */

extern void * tag_get_alternate_stream(long tag_index, unsigned long stream_name);
extern void * tag_try_and_get_alternate_stream(long tag_index, unsigned long stream_name);
extern bool tag_alternate_stream_exists(long tag_index, unsigned long stream_name);
extern bool tag_alternate_stream_create(long tag_index, unsigned long stream_name);
extern void tag_alternate_stream_destroy(long tag_index, unsigned long stream_name);
extern bool tag_alternate_stream_reset(long tag_index, unsigned long stream_name);
extern void * tag_try_and_get_or_create_alternate_stream(long tag_index, unsigned long stream_name);
extern s_tag_block * tag_get_alternate_stream_root_block(long tag_index, unsigned long stream_name);

/* ---------- globals */

/* ---------- public code */

#endif // __TAG_GROUP_STREAMS_H__

