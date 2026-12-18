#pragma once
#ifndef __TAG_GROUPS_H__
#define __TAG_GROUPS_H__

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

struct s_tag_block_definition;

struct s_tag_block
{
    long count;
    void *address;
    s_tag_block_definition const *definition;
};

/* ---------- prototypes */

extern s_tag_block * tag_try_and_get_alternate_stream_block(long tag_index, unsigned long stream_name);
extern void * tag_block_get_element(s_tag_block const * block, long element_index);
extern bool tag_block_resize(s_tag_block * block, long new_count);
extern void tag_block_delete_all_elements(s_tag_block * block);

/* ---------- globals */

/* ---------- public code */

#endif // __TAG_GROUPS_H__

