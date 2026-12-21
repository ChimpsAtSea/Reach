#ifndef __TAG_GROUP_SERIES_H__
#define __TAG_GROUP_SERIES_H__
#pragma once

/* ---------- headers */

#include "core\corelib\cseries\cseries_asserts.h"

/* ---------- constants */

enum e_tag_field
{
    _field_block = 40,
    _field_struct = 57,
    _field_array = 58,
    _field_resource = 59,
    _field_interop = 60,
};

enum e_tag_field_base_type
{
    _tag_field_base_type_block = 1,
    _tag_field_base_type_char_enum = 4,
    _tag_field_base_type_custom_block = 5,
    _tag_field_base_type_long_block_flags = 7,
};

/* ---------- definitions */

struct s_tag_struct_definition;
struct s_string_list_definition;

struct s_tag_block_definition
{
    unsigned char pad[16];
    s_tag_struct_definition *struct_definition;
    __int64 get_exploded_maximum_block_size(void) const;
    char const *get_block_name(void) const;
};

struct s_tag_array_definition
{
    unsigned char pad[4];
    long element_count;
    unsigned char pad2[4];
    s_tag_struct_definition *struct_definition;
    long get_element_size(void) const;
    char const *get_array_name(void) const;
};

struct s_tag_resource_definition
{
    unsigned char pad[8];
    s_tag_struct_definition *struct_definition;
    char const *get_resource_name(void) const;
};

struct s_tag_persistent_identifier
{
    unsigned long data[4];
};

class c_tag_interop_vtable_interface;

struct s_tag_interop_definition
{
    s_tag_persistent_identifier identifier;
    s_tag_struct_definition *descriptor_struct_definition;
    c_tag_interop_vtable_interface const *interop_vtable;

    long get_descriptor_size(void) const;
    c_tag_interop_vtable_interface const *get_interop_vtable(void) const;
    s_tag_struct_definition const *get_descriptor_definition(void) const;
    s_tag_struct_definition *get_descriptor_definition(void);
    s_tag_persistent_identifier const &get_interop_type_identifier(void) const;
    char const *get_interop_name(void) const;
};

struct s_tag_field
{
    e_tag_field type;
    char const *name;
    void const *definition;
    void const *custom_data;
};

template<e_tag_field k_field_type>
struct s_tag_field_type_traits;

template<> struct s_tag_field_type_traits<_field_block> { typedef s_tag_block_definition t_definition; };
template<> struct s_tag_field_type_traits<_field_struct> { typedef s_tag_struct_definition t_definition; };
template<> struct s_tag_field_type_traits<_field_array> { typedef s_tag_array_definition t_definition; };
template<> struct s_tag_field_type_traits<_field_resource> { typedef s_tag_resource_definition t_definition; };
template<> struct s_tag_field_type_traits<_field_interop> { typedef s_tag_interop_definition t_definition; };

template<e_tag_field_base_type k_field_base_type>
struct s_tag_field_base_type_traits;

template<> struct s_tag_field_base_type_traits<_tag_field_base_type_block> { typedef s_tag_block_definition t_definition; };
template<> struct s_tag_field_base_type_traits<_tag_field_base_type_char_enum> { typedef s_string_list_definition t_definition; };
template<> struct s_tag_field_base_type_traits<_tag_field_base_type_custom_block> { typedef s_tag_block_definition t_definition; };
template<> struct s_tag_field_base_type_traits<_tag_field_base_type_long_block_flags> { typedef s_string_list_definition t_definition; };

/* ---------- prototypes */

extern e_tag_field_base_type tag_field_get_base_type(s_tag_field const *field);

template<e_tag_field k_field_type>
extern typename s_tag_field_type_traits<k_field_type>::t_definition *get_field_definition(s_tag_field const *field);

extern bool tag_field_is_non_custom_block_reference(s_tag_field const *field);
extern bool tag_field_is_block_reference(s_tag_field const *field);
extern s_tag_block_definition const *tag_field_get_block_reference_definition(s_tag_field const *field);
extern bool tag_field_is_aggregate(s_tag_field const *field);
extern bool tag_field_is_inlined_aggregate(s_tag_field const *field);
extern bool tag_field_is_external_aggregate(s_tag_field const *field);
extern long tag_field_get_inline_aggregate_count(s_tag_field const *field);
extern s_tag_struct_definition const *tag_field_get_aggregate_definition(s_tag_field const *field);
extern long tag_field_get_external_element_count(s_tag_field const *field, void const *external_aggregate);
extern long tag_field_get_external_maximum_element_count(s_tag_field const *field);
extern s_string_list_definition const *tag_field_get_string_list_definition(s_tag_field const *field);

/* ---------- globals */

/* ---------- public code */

#pragma push_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\tag_files\\tag_group_series.h"

#line 59
template<e_tag_field_base_type k_field_base_type>
typename s_tag_field_base_type_traits<k_field_base_type>::t_definition const *get_field_definition(s_tag_field const *field)
{
    assert_tag_debug_untracked_jul_11_2011(61, field);
    assert_tag_debug_untracked_jul_11_2011(62, tag_field_get_base_type(field)==k_field_base_type);
    return static_cast<typename s_tag_field_base_type_traits<k_field_base_type>::t_definition const *>(field->definition);
}

#pragma pop_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")

#endif // __TAG_GROUP_SERIES_H__
