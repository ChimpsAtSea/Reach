/* ---------- headers */

#include "omaha\tag_files\tag_api_interop.h"

#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\tag_files\\tag_api_interop.cpp"

/* ---------- public code */

bool tag_interop_descriptor_exists(s_tag_interop const *interop_object)
{
	assert_tag_debug_untracked_jul_11_2011(41, interop_object);
	assert_tag_debug_untracked_jul_11_2011(42, interop_object->definition);
	assert_tag_debug_untracked_jul_11_2011(43, interop_object->definition->get_descriptor_definition());
	bool result = interop_object->descriptor != NULL;
	return result;
}

bool tag_interop_fixup(s_tag_interop *interop_object)
{
	assert_tag_debug_untracked_jul_11_2011(95, interop_object);
	assert_tag_debug_untracked_jul_11_2011(96, interop_object->definition);
	bool result = false;
	if (tag_interop_type_is_valid(interop_object->definition->get_interop_type_identifier()))
	{
		c_tag_interop_allocator interop_allocator;
		c_unchecked_tag_interop_verifier verifier;
		result = tag_interop_fixup_manually(interop_object, &interop_allocator, &verifier);
	}
	return result;
}

bool tag_interop_type_is_valid(s_tag_persistent_identifier const &type_identifier)
{
	long type_index = cache_file_tag_interop_get_type_index(type_identifier);
	return type_index != NONE;
}

c_tag_interop_allocator::c_tag_interop_allocator(void) :
	c_aligned_allocator()
{
}

void *c_tag_interop_allocator::allocate(unsigned long size, unsigned long alignment_bits)
{
	return tag_memory_realloc(NULL, static_cast<long>(size), static_cast<long>(alignment_bits), NULL, NULL, 0);
}

void c_tag_interop_allocator::deallocate(void *address, unsigned long alignment_bits)
{
	tag_memory_free(address, static_cast<long>(alignment_bits));
}

c_unchecked_tag_interop_verifier::c_unchecked_tag_interop_verifier(void) :
	c_tag_interop_verifier()
{
}

bool c_unchecked_tag_interop_verifier::valid_buffer(c_basic_buffer<void const> buffer)
{
	return true;
}

void tag_interop_teardown(s_tag_interop *interop_object)
{
	if (tag_interop_object_exists(interop_object))
	{
		c_tag_interop_allocator allocator;
		tag_interop_teardown_manually(interop_object, &allocator);
	}
}

bool tag_interop_locked(s_tag_interop *interop_object)
{
	bool result = false;
	if (tag_interop_object_exists(interop_object))
	{
		long type_index = cache_file_tag_interop_get_type_index(interop_object->definition->get_interop_type_identifier());
		result = cache_file_tag_interop_locked(type_index, interop_object);
	}
	return result;
}

unsigned long tag_interop_type_get_object_unaligned_size(s_tag_persistent_identifier const &type_identifier)
{
	long type_index = cache_file_tag_interop_get_type_index(type_identifier);
	assert_tag_debug_untracked_jul_11_2011(139, type_index!=NONE);
	unsigned long alignment;
	unsigned long size = cache_file_tag_interop_get_object_size(type_index, &alignment);
	return size + (1 << alignment) - 1;
}

bool tag_interop_fixup_inline(s_tag_interop *interop_object, c_tag_interop_verifier *verifier)
{
	assert_tag_debug_untracked_jul_11_2011(152, interop_object);
	assert_tag_debug_untracked_jul_11_2011(153, interop_object->definition);
	assert_tag_debug_untracked_jul_11_2011(154, interop_object->address);
	long cache_file_type_index = cache_file_tag_interop_get_type_index(interop_object->definition->get_interop_type_identifier());
	bool success = cache_file_tag_interop_fixup(cache_file_type_index, interop_object, verifier);
	return success;
}

void tag_interop_teardown_inline(s_tag_interop *interop_object)
{
	assert_tag_debug_untracked_jul_11_2011(165, interop_object);
	assert_tag_debug_untracked_jul_11_2011(166, interop_object->definition);
	assert_tag_debug_untracked_jul_11_2011(167, interop_object->address);
	long type_index = cache_file_tag_interop_get_type_index(interop_object->definition->get_interop_type_identifier());
	bool success = cache_file_tag_interop_teardown(type_index, interop_object);
	assert_tag_debug_untracked_jul_11_2011(171, success);
}

void tag_interop_initialize(s_tag_interop *interop_object, s_tag_interop_definition const *definition)
{
	assert_tag_debug_untracked_jul_11_2011(180, interop_object);
	interop_object->descriptor = NULL;
	interop_object->address = NULL;
	interop_object->definition = definition;
}

bool tag_interop_create(s_tag_interop *interop_object)
{
	assert_tag_debug_untracked_jul_11_2011(191, interop_object);
	vassert_tag_debug_untracked_jul_11_2011(192, !tag_interop_object_exists(interop_object), "do you really want to create over a fixed-up interop??");
	bool result = tag_interop_descriptor_create(interop_object);
	return result;
}

bool tag_interop_descriptor_create(s_tag_interop *interop_object)
{
	assert_tag_debug_untracked_jul_11_2011(53, interop_object);
	assert_tag_debug_untracked_jul_11_2011(54, interop_object->definition);
	assert_tag_debug_untracked_jul_11_2011(55, interop_object->definition->get_descriptor_definition());
	if (!tag_interop_descriptor_exists(interop_object))
	{
		interop_object->descriptor = tag_struct_instance_new(interop_object->definition->get_descriptor_definition());
	}
	bool result = tag_interop_descriptor_exists(interop_object);
	return result;
}

void tag_interop_destroy(s_tag_interop *interop_object)
{
	assert_tag_debug_untracked_jul_11_2011(202, interop_object);
	tag_interop_teardown(interop_object);
	tag_interop_descriptor_destroy(interop_object);
}

void tag_interop_descriptor_destroy(s_tag_interop *interop_object)
{
	if (tag_interop_descriptor_exists(interop_object))
	{
		tag_struct_instance_delete(interop_object->descriptor, interop_object->definition->get_descriptor_definition());
		interop_object->descriptor = NULL;
	}
}

long s_tag_interop_definition::get_descriptor_size(void) const
{
	assert_tag_debug_untracked_jul_11_2011(212, descriptor_struct_definition);
	return descriptor_struct_definition->get_struct_size();
}

c_tag_interop_vtable_interface const *s_tag_interop_definition::get_interop_vtable(void) const
{
	return interop_vtable;
}

s_tag_struct_definition const *s_tag_interop_definition::get_descriptor_definition(void) const
{
	return descriptor_struct_definition;
}

s_tag_struct_definition *s_tag_interop_definition::get_descriptor_definition(void)
{
	return descriptor_struct_definition;
}

s_tag_persistent_identifier const &s_tag_interop_definition::get_interop_type_identifier(void) const
{
	return identifier;
}

char const *s_tag_interop_definition::get_interop_name(void) const
{
	return "blah";
}

bool tag_interop_copy(s_tag_interop const *source_interop, s_tag_interop *dest_interop)
{
	bool result = true;
	assert_tag_debug_untracked_jul_11_2011(252, source_interop->definition==dest_interop->definition);
	if (tag_interop_descriptor_exists(source_interop))
	{
		result = tag_interop_descriptor_create(dest_interop) &&
			tag_struct_copy(
				tag_interop_descriptor_get(source_interop),
				source_interop->definition->get_descriptor_definition(),
				tag_interop_descriptor_get(dest_interop),
				dest_interop->definition->get_descriptor_definition());
	}
	if (!result)
	{
		tag_interop_descriptor_destroy(dest_interop);
	}
	if (result && tag_interop_object_exists(source_interop))
	{
		result = tag_interop_fixup(dest_interop);
	}
	return result;
}

bool tag_interop_fixup_manually(s_tag_interop *interop_object, c_aligned_allocator *allocator, c_tag_interop_verifier *verifier)
{
	assert_tag_debug_untracked_jul_11_2011(284, !tag_interop_object_exists(interop_object));
	assert_tag_debug_untracked_jul_11_2011(285, interop_object->definition);
	assert_tag_debug_untracked_jul_11_2011(286, allocator);
	c_tag_interop_object_type_info object_type_info(interop_object->definition->get_interop_type_identifier());
	assert_tag_debug_untracked_jul_11_2011(289, object_type_info.valid());
	interop_object->address = allocator->allocate(object_type_info.size(), object_type_info.alignment_bits());
	bool result = tag_interop_fixup_inline(interop_object, verifier);
	return result;
}

void tag_interop_teardown_manually(s_tag_interop *interop_object, c_aligned_allocator *allocator)
{
	assert_tag_debug_untracked_jul_11_2011(302, tag_interop_object_exists(interop_object));
	assert_tag_debug_untracked_jul_11_2011(303, interop_object->definition);
	assert_tag_debug_untracked_jul_11_2011(304, allocator);
	c_tag_interop_object_type_info object_type_info(interop_object->definition->get_interop_type_identifier());
	assert_tag_debug_untracked_jul_11_2011(307, object_type_info.valid());
	tag_interop_teardown_inline(interop_object);
	allocator->deallocate(interop_object->address, object_type_info.alignment_bits());
	interop_object->address = NULL;
}

bool tag_interop_fixup_manually_for_cache(s_tag_interop *interop_object, long cache_file_type_index, c_aligned_allocator *allocator, c_tag_interop_verifier *verifier)
{
	assert_tag_debug_untracked_jul_11_2011(324, !tag_interop_object_exists(interop_object));
	assert_tag_debug_untracked_jul_11_2011(325, cache_file_type_index!=NONE);
	assert_tag_debug_untracked_jul_11_2011(326, allocator);
	c_tag_interop_object_type_info object_type_info(cache_file_type_index);
	assert_tag_debug_untracked_jul_11_2011(329, object_type_info.valid());
	interop_object->address = allocator->allocate(object_type_info.size(), object_type_info.alignment_bits());
	bool result = cache_file_tag_interop_fixup(cache_file_type_index, interop_object, verifier);
	return result;
}

void tag_interop_teardown_manually_for_cache(s_tag_interop *interop_object, long cache_file_type_index, c_aligned_allocator *allocator)
{
	assert_tag_debug_untracked_jul_11_2011(343, tag_interop_object_exists(interop_object));
	assert_tag_debug_untracked_jul_11_2011(344, cache_file_type_index!=NONE);
	assert_tag_debug_untracked_jul_11_2011(345, allocator);
	c_tag_interop_object_type_info object_type_info(cache_file_type_index);
	assert_tag_debug_untracked_jul_11_2011(348, object_type_info.valid());
	cache_file_tag_interop_teardown(cache_file_type_index, interop_object);
	allocator->deallocate(interop_object->address, object_type_info.alignment_bits());
	interop_object->address = NULL;
}

void *tag_interop_descriptor_get_with_size(s_tag_interop const *interop_object, unsigned long size)
{
	assert_tag_debug_untracked_jul_11_2011(361, interop_object);
	assert_tag_debug_untracked_jul_11_2011(362, interop_object->descriptor);
	assert_tag_debug_untracked_jul_11_2011(365, interop_object->definition);
	assert_tag_debug_untracked_jul_11_2011(366, interop_object->definition->get_descriptor_definition());
	assert_tag_debug_untracked_jul_11_2011(367, interop_object->definition->get_descriptor_definition()->get_struct_size()==(long)size);
	return interop_object->descriptor;
}

void *tag_interop_descriptor_get_with_definition(s_tag_interop const *interop_object, s_tag_struct_definition const *descriptor_definition)
{
	assert_tag_debug_untracked_jul_11_2011(379, interop_object);
	assert_tag_debug_untracked_jul_11_2011(380, interop_object->descriptor);
	assert_tag_debug_untracked_jul_11_2011(383, interop_object->definition);
	assert_tag_debug_untracked_jul_11_2011(384, interop_object->definition->get_descriptor_definition());
	assert_tag_debug_untracked_jul_11_2011(385, descriptor_definition==interop_object->definition->get_descriptor_definition());
	return interop_object->descriptor;
}

void *tag_interop_descriptor_get(s_tag_interop const *interop_object)
{
	assert_tag_debug_untracked_jul_11_2011(396, interop_object);
	assert_tag_debug_untracked_jul_11_2011(397, interop_object->descriptor);
	assert_tag_debug_untracked_jul_11_2011(400, interop_object->definition);
	assert_tag_debug_untracked_jul_11_2011(401, interop_object->definition->get_descriptor_definition());
	return interop_object->descriptor;
}

bool tag_interop_object_exists(s_tag_interop const *interop_object)
{
	assert_tag_debug_untracked_jul_11_2011(410, interop_object);
	assert_tag_debug_untracked_jul_11_2011(413, interop_object->definition);
	bool result = interop_object->address != NULL;
	return result;
}
