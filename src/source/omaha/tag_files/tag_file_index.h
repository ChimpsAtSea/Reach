#pragma once
#ifndef __TAG_FILE_INDEX_H__
#define __TAG_FILE_INDEX_H__

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

struct s_tag_file_index_accelerator;

struct s_tag_file_index_entry
{
	unsigned long group_tag;
	unsigned char last_modification_date[8];
	long unknown[2];
	char name[260];
};

/* ---------- prototypes */

extern bool tag_file_index_lookup_from_short_name_identifier(s_tag_file_index_accelerator const * accelerator, unsigned long short_name_identifier, s_tag_file_index_entry * out_entry);

/* ---------- globals */

/* ---------- public code */

#endif // __TAG_FILE_INDEX_H__

