#pragma once
#ifndef __SAVED_GAME_FILES_H__
#define __SAVED_GAME_FILES_H__

/* ---------- headers */

#include "omaha\saved_games\content\content_item_metadata.h"

/* ---------- constants */

/* ---------- definitions */

struct s_blffile_saved_game_file
{
    s_blffile_saved_game_file(void);
    unsigned char m_data[752];
};

/* ---------- prototypes */

extern s_content_item_metadata const * saved_game_files_find_metadata_in_buffer(
    s_blffile_saved_game_file const * buffer,
    unsigned int buffer_size);
extern bool saved_game_files_read_metadata_from_buffer(
    s_blffile_saved_game_file const * buffer,
    unsigned int buffer_size,
    s_content_item_metadata * out_metadata);
extern char const * saved_game_files_get_filename_for_type(e_content_item_type content_type);

/* ---------- globals */

/* ---------- public code */

#endif // __SAVED_GAME_FILES_H__
