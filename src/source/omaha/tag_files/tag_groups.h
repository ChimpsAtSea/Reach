#pragma once
#ifndef __TAG_GROUPS_H__
#define __TAG_GROUPS_H__

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

struct s_tag_block_definition;
struct s_tag_data_definition;
struct s_tag_group;
class c_string_builder;

struct s_tag_block
{
    long count;
    void *address;
    s_tag_block_definition const *definition;
};

struct s_tag_data
{
    long size;
    long flags;
    long file_offset;
    void *address;
    s_tag_data_definition const *definition;
};

struct s_tag_reference
{
    unsigned long group_tag;
    char const *name;
    long name_length;
    long index;
};

/* ---------- prototypes */

extern unsigned long tag_get_group_tag(long tag_index);
extern s_tag_group const * tag_group_get(unsigned long group_tag);
extern s_tag_block * tag_get_root_block(long tag_index);
extern c_string_builder tag_dump_name(long tag_index);
extern s_tag_block * tag_try_and_get_alternate_stream_block(long tag_index, unsigned long stream_name);
extern void * tag_block_get_element(s_tag_block const * block, long element_index);
extern bool tag_block_resize(s_tag_block * block, long new_count);
extern void tag_block_delete_all_elements(s_tag_block * block);
extern void tag_block_delete_all_elements_internal(s_tag_block * block, bool unknown, char const * name);
extern unsigned __int64 tag_groups_get_total_allocation_time(void);
extern char const * tag_group_get_name(unsigned long group_tag);

/* ---------- globals */

/* ---------- public code */

#endif // __TAG_GROUPS_H__

