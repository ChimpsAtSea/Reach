#pragma once
#ifndef __TAG_HELPERS_H__
#define __TAG_HELPERS_H__

/* ---------- headers */

#include "omaha\tag_files\tag_groups.h"
#include "omaha\tag_files\tag_group_series.h"

/* ---------- constants */

/* ---------- definitions */

struct s_tag_struct_definition;

class c_tag_block_from_struct :
    public s_tag_block
{
public:
    c_tag_block_from_struct(void const * data, s_tag_struct_definition const * definition);

private:
    s_tag_block_definition m_block_definition;
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __TAG_HELPERS_H__
