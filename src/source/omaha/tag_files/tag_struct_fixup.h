#pragma once
#ifndef __TAG_STRUCT_FIXUP_H__
#define __TAG_STRUCT_FIXUP_H__

/* ---------- headers */

#include "omaha/cseries/cseries.h"
#include "core/corelib/cseries/cseries_asserts.h"
#include "core/corelib/cseries/cseries_macros.h"
#include "foundation/baselib/datatypes/static_array.h"

/* ---------- constants */

/* ---------- definitions */

template<typename t_type>
class c_basic_buffer
{
public:
    c_basic_buffer(void);
    void set_buffer(t_type * buffer, unsigned long size);
    t_type * begin(void) const;
    bool empty(void) const;

private:
    t_type * m_data;
    unsigned long m_size;
};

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

struct s_tag_struct_definition;
struct s_tag_block;
struct s_cache_file_builder_stream_context;

class c_tag_struct_vtable_interface
{
public:
    virtual bool has_byte_swap_proc(void) const;
    virtual void byte_swap_block_proc(void *) const;
    virtual bool has_postprocess_proc(void) const;
    virtual bool postprocess_thunk(long, void *, bool) const;
    virtual bool has_format_proc(void) const;
    virtual char * format_thunk(long, __int64, s_tag_block *, long, char *, long) const;
    virtual bool has_on_delete_proc(void) const;
    virtual void on_delete_thunk(void *) const;
    virtual bool has_on_new_proc(void) const;
    virtual bool on_new_thunk(void *) const;
    virtual bool has_on_copy_proc(void) const;
    virtual bool on_copy_thunk(void const *, void *) const;
    virtual bool has_write_to_cache_file_proc(void) const;
    virtual void write_to_cache_file_thunk(long, s_tag_block *, s_cache_file_builder_stream_context const *, void **, void **) const;
    virtual bool has_block_does_not_exist_in_cache_file_proc(void) const;
    virtual bool block_does_not_exist_in_cache_file_thunk(void) const;
    virtual bool has_fixup_old_struct_definition(void) const;
    virtual s_tag_struct_definition * get_fixup_source_definition_thunk(void) const;
    virtual bool has_fixup_old_struct_proc(void) const;
    virtual bool fixup_old_struct_thunk(c_basic_buffer<void> &, s_tag_struct_definition const *, c_basic_buffer<void> &, s_tag_struct_definition const *, c_tag_allocator *, bool) const;
    virtual bool has_fixup_old_struct_from_disk_proc(void) const;
    virtual bool fixup_old_struct_from_disk_thunk(s_tag_struct_definition const *, c_basic_buffer<void> &, s_tag_struct_definition const *, c_basic_buffer<void> &, s_tag_struct_definition const *, c_tag_allocator *, bool) const;
};

struct s_tag_struct_definition
{
    long get_struct_size(void) const;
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

