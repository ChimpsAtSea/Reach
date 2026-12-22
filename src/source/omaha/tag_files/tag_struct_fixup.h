#pragma once
#ifndef __TAG_STRUCT_FIXUP_H__
#define __TAG_STRUCT_FIXUP_H__

/* ---------- headers */

#include "omaha/cseries/cseries.h"
#include "core/corelib/cseries/cseries_asserts.h"
#include "core/corelib/cseries/cseries_macros.h"
#include "foundation/baselib/datatypes/static_array.h"
#include "omaha/memory/wrapped_arrays.h"
#include "omaha/tag_files/tag_group_definitions.h"

/* ---------- constants */

/* ---------- definitions */

class c_tag_allocator
{
public:
    virtual void vslot0(void) = 0;
    virtual void vslot1(void) = 0;
    virtual void vslot2(void) = 0;
    virtual void vslot3(void) = 0;
    virtual void vslot4(void) = 0;
    virtual void vslot5(void) = 0;
    virtual void vslot6(void) = 0;
    virtual void * allocate_buffer(long size, long alignment_bits, char const * name) = 0;
    virtual void deallocate_buffer(void * ptr, long alignment_bits) = 0;
};

struct s_tag_struct_definition
{
    long get_struct_size(void) const;
    __int64 get_exploded_struct_size(void) const;
    long get_alignment_bits(void) const;
    c_tag_struct_vtable_interface const * get_struct_vtable(void) const;
    s_tag_struct_definition const * get_ancestor_definition(void) const;
    s_tag_struct_definition const * get_descendent_definition(void) const;
    char const * get_name(void) const;
};

class c_tag_struct_fixup_iterator
{
public:
    c_tag_struct_fixup_iterator(
        c_basic_buffer<void> & source_struct,
        s_tag_struct_definition const * source_struct_definition,
        c_basic_buffer<void> & dest_struct,
        s_tag_struct_definition const * dest_struct_definition,
        c_tag_allocator * allocator);
    ~c_tag_struct_fixup_iterator(void);
    bool next(void);
    s_tag_struct_definition const * get_dest_struct_definition(void) const;
    s_tag_struct_definition const * get_source_struct_definition(void) const;
    c_basic_buffer<void> & get_source_struct(void);
    c_basic_buffer<void> & get_dest_struct(void);
    bool can_dispose_source_struct(void) const;

private:
    s_tag_struct_definition const * m_source_struct_definition;
    s_tag_struct_definition const * m_dest_struct_definition;
    c_tag_allocator * m_allocator;
    s_tag_struct_definition const * m_current_source_definition;
    s_tag_struct_definition const * m_current_dest_definition;
    long m_maximum_alignment_bits;
    c_basic_buffer<void> m_source_struct;
    c_basic_buffer<void> m_dest_struct;
    s_static_array<c_basic_buffer<void>, 2> m_temp_buffers;
    long m_step_index;
};

/* ---------- prototypes */

extern bool tag_struct_construct_in_place(s_tag_struct_definition const * struct_definition, c_basic_buffer<void> & buffer, unsigned long count);
extern void tag_struct_destroy_in_place(s_tag_struct_definition const * struct_definition, c_basic_buffer<void> & buffer, unsigned long count);
extern void tag_struct_initialize(c_basic_buffer<void> & struct_buffer, s_tag_struct_definition const * struct_definition);
extern void tag_struct_dispose(c_basic_buffer<void> & struct_buffer, s_tag_struct_definition const * struct_definition, c_tag_allocator * allocator);
extern bool tag_struct_fixup_manually(
    s_tag_struct_definition const * root_struct_definition,
    c_basic_buffer<void> & source_struct,
    s_tag_struct_definition const * source_struct_definition,
    c_basic_buffer<void> & dest_struct,
    s_tag_struct_definition const * dest_struct_definition,
    c_tag_allocator * allocator,
    bool source_from_disk);

/* ---------- globals */

/* ---------- public code */

#endif // __TAG_STRUCT_FIXUP_H__

