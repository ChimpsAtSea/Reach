#ifndef __CONTENT_ITEM_MINI_METADATA_H__
#define __CONTENT_ITEM_MINI_METADATA_H__
#pragma once

/* ---------- headers */

#include "omaha\memory\static_arrays.h"
#include "omaha\saved_games\content\content_item_metadata.h"

/* ---------- constants */

/* ---------- definitions */

struct s_content_item_mini_metadata
{
    c_enum_no_init<e_content_item_type, char, k_content_item_type_none, k_content_item_type_count> type;
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __CONTENT_ITEM_MINI_METADATA_H__
