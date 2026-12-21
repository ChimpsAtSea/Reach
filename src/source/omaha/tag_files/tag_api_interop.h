#ifndef __TAG_API_INTEROP_H__
#define __TAG_API_INTEROP_H__
#pragma once

/* ---------- headers */

#include "omaha\cseries\cseries.h"
#include "core\corelib\cseries\cseries_asserts.h"
#include "omaha\tag_files\tag_struct_fixup.h"
#include "omaha\tag_files\tag_group_series.h"
#include "omaha\tag_files\tag_field_locator.h"

/* ---------- constants */

/* ---------- definitions */

class c_aligned_allocator
{
public:
	c_aligned_allocator(void);
	virtual void *allocate(unsigned long size, unsigned long alignment_bits) = 0;
	virtual void deallocate(void *address, unsigned long alignment_bits) = 0;
};

class c_tag_interop_allocator : public c_aligned_allocator
{
public:
	c_tag_interop_allocator(void);
	virtual void *allocate(unsigned long size, unsigned long alignment_bits);
	virtual void deallocate(void *address, unsigned long alignment_bits);
};

class c_tag_interop_verifier
{
public:
	c_tag_interop_verifier(void);
	virtual bool valid_buffer(c_basic_buffer<void const> buffer) = 0;
};

class c_unchecked_tag_interop_verifier : public c_tag_interop_verifier
{
public:
	c_unchecked_tag_interop_verifier(void);
	virtual bool valid_buffer(c_basic_buffer<void const> buffer);
};

class c_tag_interop_object_type_info
{
public:
	c_tag_interop_object_type_info(s_tag_persistent_identifier const &type_identifier);
	c_tag_interop_object_type_info(long type_index);
	bool valid(void) const;
	unsigned long size(void) const;
	unsigned long alignment_bits(void) const;

private:
	long m_type_index;
	unsigned long m_size;
	unsigned long m_alignment_bits;
};

/* ---------- prototypes */

extern long cache_file_tag_interop_get_type_index(s_tag_persistent_identifier const &type_identifier);
extern bool cache_file_tag_interop_fixup(long type_index, s_tag_interop *interop_object, c_tag_interop_verifier *verifier);
extern bool cache_file_tag_interop_teardown(long type_index, s_tag_interop *interop_object);
extern bool cache_file_tag_interop_locked(long type_index, s_tag_interop *interop_object);
extern unsigned long cache_file_tag_interop_get_object_size(long type_index, unsigned long *alignment_bits);

extern void *tag_memory_realloc(void *ptr, long size, long alignment_bits, char const *file, char const *type, unsigned long flags);
extern void tag_memory_free(void *ptr, long alignment_bits);
extern void *tag_struct_instance_new(s_tag_struct_definition const *definition);
extern void tag_struct_instance_delete(void *ptr, s_tag_struct_definition const *definition);
extern bool tag_struct_copy(void const *source, s_tag_struct_definition const *source_definition, void *dest, s_tag_struct_definition const *dest_definition);

extern bool tag_interop_descriptor_exists(s_tag_interop const *interop_object);
extern bool tag_interop_fixup(s_tag_interop *interop_object);
extern bool tag_interop_type_is_valid(s_tag_persistent_identifier const &type_identifier);
extern void tag_interop_teardown(s_tag_interop *interop_object);
extern bool tag_interop_locked(s_tag_interop *interop_object);
extern unsigned long tag_interop_type_get_object_unaligned_size(s_tag_persistent_identifier const &type_identifier);
extern bool tag_interop_fixup_inline(s_tag_interop *interop_object, c_tag_interop_verifier *verifier);
extern void tag_interop_teardown_inline(s_tag_interop *interop_object);
extern void tag_interop_initialize(s_tag_interop *interop_object, s_tag_interop_definition const *definition);
extern bool tag_interop_create(s_tag_interop *interop_object);
extern bool tag_interop_descriptor_create(s_tag_interop *interop_object);
extern void tag_interop_destroy(s_tag_interop *interop_object);
extern void tag_interop_descriptor_destroy(s_tag_interop *interop_object);
extern bool tag_interop_copy(s_tag_interop const *source_interop, s_tag_interop *dest_interop);
extern bool tag_interop_fixup_manually(s_tag_interop *interop_object, c_aligned_allocator *allocator, c_tag_interop_verifier *verifier);
extern void tag_interop_teardown_manually(s_tag_interop *interop_object, c_aligned_allocator *allocator);
extern bool tag_interop_fixup_manually_for_cache(s_tag_interop *interop_object, long cache_file_type_index, c_aligned_allocator *allocator, c_tag_interop_verifier *verifier);
extern void tag_interop_teardown_manually_for_cache(s_tag_interop *interop_object, long cache_file_type_index, c_aligned_allocator *allocator);
extern void *tag_interop_descriptor_get_with_size(s_tag_interop const *interop_object, unsigned long size);
extern void *tag_interop_descriptor_get_with_definition(s_tag_interop const *interop_object, s_tag_struct_definition const *descriptor_definition);
extern void *tag_interop_descriptor_get(s_tag_interop const *interop_object);
extern bool tag_interop_object_exists(s_tag_interop const *interop_object);

/* ---------- globals */

/* ---------- public code */

#endif // __TAG_API_INTEROP_H__
