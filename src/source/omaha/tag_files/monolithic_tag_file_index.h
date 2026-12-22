#pragma once
#ifndef __MONOLITHIC_TAG_FILE_INDEX_H__
#define __MONOLITHIC_TAG_FILE_INDEX_H__

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

struct s_tag_file_partition_block
{
    long file_index;
    unsigned long offset;
    unsigned long size;
};

class c_monolithic_tag_file_index
{
public:
    __int64 get_tag_file_block_index_from_transient_entry_index(long transient_entry_index) const;
    bool get_tag_partition_block(__int64 tag_file_block_index, s_tag_file_partition_block * out_block) const;
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __MONOLITHIC_TAG_FILE_INDEX_H__
