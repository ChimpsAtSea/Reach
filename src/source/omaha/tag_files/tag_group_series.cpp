/* ---------- headers */

#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\tag_files\\tag_group_series.cpp"

#include "omaha\tag_files\tag_group_series.h"

/* ---------- constants */

/* ---------- definitions */

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

bool tag_field_is_non_custom_block_reference(s_tag_field const *field)
{
    assert_tag_debug_untracked_jul_11_2011(16, field);

    bool result = false;
    switch (tag_field_get_base_type(field))
    {
    case _tag_field_base_type_block:
    case _tag_field_base_type_custom_block:
        result = true;
        break;
    }

    return result;
}

bool tag_field_is_block_reference(s_tag_field const *field)
{
    assert_tag_debug_untracked_jul_11_2011(33, field);

    bool result = false;
    switch (tag_field_get_base_type(field))
    {
    case _tag_field_base_type_block:
    case 2:
    case _tag_field_base_type_custom_block:
        result = true;
        break;
    }

    return result;
}

s_tag_block_definition const *tag_field_get_block_reference_definition(s_tag_field const *field)
{
    assert_tag_debug_untracked_jul_11_2011(51, field);

    s_tag_block_definition const *definition = NULL;
    switch (tag_field_get_base_type(field))
    {
    case _tag_field_base_type_custom_block:
        definition = get_field_definition<_tag_field_base_type_custom_block>(field);
        break;

    case _tag_field_base_type_block:
        definition = get_field_definition<_tag_field_base_type_block>(field);
        break;

    default:
        halt_tag_debug_untracked_jul_11_2011(65, "can't get a block definition from a non-block reference field");
        break;
    }

    return definition;
}

bool tag_field_is_aggregate(s_tag_field const *field)
{
    assert_tag_debug_untracked_jul_11_2011(74, field);

    bool result = false;
    switch (field->type)
    {
    case _field_block:
    case _field_struct:
    case _field_array:
    case _field_resource:
    case _field_interop:
        result = true;
        break;
    }

    return result;
}

bool tag_field_is_inlined_aggregate(s_tag_field const *field)
{
    assert_tag_debug_untracked_jul_11_2011(94, field);

    bool result = false;
    switch (field->type)
    {
    case _field_struct:
    case _field_array:
        result = true;
        break;
    }

    return result;
}

bool tag_field_is_external_aggregate(s_tag_field const *field)
{
    assert_tag_debug_untracked_jul_11_2011(111, field);

    bool result = false;
    switch (field->type)
    {
    case _field_block:
    case _field_resource:
    case _field_interop:
        result = true;
        break;
    }

    return result;
}

long tag_field_get_inline_aggregate_count(s_tag_field const *field)
{
    assert_tag_debug_untracked_jul_11_2011(129, field);

    long count = -1;
    switch (field->type)
    {
    case _field_struct:
        count = 1;
        break;

    case _field_array:
        count = get_field_definition<_field_array>(field)->element_count;
        break;

    default:
        halt_tag_debug_untracked_jul_11_2011(143, "unreachable");
        break;
    }

    return count;
}

s_tag_struct_definition const *tag_field_get_aggregate_definition(s_tag_field const *field)
{
    assert_tag_debug_untracked_jul_11_2011(152, field);

    s_tag_struct_definition const *definition = NULL;
    switch (field->type)
    {
    case _field_struct:
        definition = get_field_definition<_field_struct>(field);
        break;

    case _field_block:
        definition = get_field_definition<_field_block>(field)->struct_definition;
        break;

    case _field_array:
        definition = get_field_definition<_field_array>(field)->struct_definition;
        break;

    case _field_resource:
        definition = get_field_definition<_field_resource>(field)->struct_definition;
        break;

    case _field_interop:
        definition = get_field_definition<_field_interop>(field)->get_descriptor_definition();
        break;

    default:
        halt_tag_debug_untracked_jul_11_2011(180, "attempting to get aggregate definition from a non-aggregate field");
        break;
    }

    return definition;
}

s_string_list_definition const *tag_field_get_string_list_definition(s_tag_field const *field)
{
    assert_tag_debug_untracked_jul_11_2011(189, field);

    s_string_list_definition const *definition = NULL;
    switch (tag_field_get_base_type(field))
    {
    case _tag_field_base_type_char_enum:
        definition = get_field_definition<_tag_field_base_type_char_enum>(field);
        break;

    case _tag_field_base_type_long_block_flags:
        definition = get_field_definition<_tag_field_base_type_long_block_flags>(field);
        break;

    default:
        halt_tag_debug_untracked_jul_11_2011(203, "attempting to get string list definition from non-string-list typed field");
        break;
    }

    return definition;
}

/* ---------- private code */

