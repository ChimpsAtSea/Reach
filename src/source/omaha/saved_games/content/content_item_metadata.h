#ifndef __CONTENT_ITEM_METADATA_H__
#define __CONTENT_ITEM_METADATA_H__
#pragma once

/* ---------- headers */

/* ---------- constants */

enum e_content_item_type
{
    k_content_item_type_none = -1,
    k_content_item_type_count = 8,
};

/* ---------- definitions */

struct s_content_item_metadata
{
    unsigned char m_data[688];
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __CONTENT_ITEM_METADATA_H__
