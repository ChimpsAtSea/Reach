#pragma once
#ifndef __TAG_FIELD_SCAN_H__
#define __TAG_FIELD_SCAN_H__

/* ---------- headers */

#include "omaha\memory\static_arrays.h"
#include "omaha\tag_files\tag_group_series.h"

/* ---------- constants */

/* ---------- definitions */

struct s_tag_struct_definition;
struct s_tag_block_definition;
struct s_tag_field;

struct tag_field_scan_state
{
    s_tag_struct_definition const * struct_definition;
    s_tag_field const * fields;
    void const * base_address;
    unsigned long scan_flags;
    unsigned long field_type_flags[2];
    unsigned long unknown18[3];
    unsigned long size;
    unsigned char pad28[10];
    short state_index;
    unsigned char pad34[128];
    s_tag_field const * field;
    void const * address;
    long base_address_offset;
    long cache_file_base_address_offset;
    __int64 external_element_locator_base;
};

/* ---------- prototypes */

extern void tag_field_scan_state_new(
    tag_field_scan_state * state,
    s_tag_block_definition const * block_definition,
    void const * address);

extern void tag_field_scan_state_new(
    tag_field_scan_state * state,
    s_tag_struct_definition const * struct_definition,
    void const * address);

extern void tag_field_scan_state_add_field_type(
    tag_field_scan_state * state,
    e_tag_field field_type);

extern void tag_field_scan_state_add_all_field_types(
    tag_field_scan_state * state);

extern bool tag_field_scan(tag_field_scan_state * state);

/* ---------- globals */

/* ---------- public code */

#endif // __TAG_FIELD_SCAN_H__
