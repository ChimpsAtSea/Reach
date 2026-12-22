#pragma once
#ifndef __TAG_RESOURCE_RUNTIME_H__
#define __TAG_RESOURCE_RUNTIME_H__

/* ---------- headers */

#include "omaha\memory\wrapped_arrays.h"

/* ---------- constants */

/* ---------- definitions */

struct s_tag_group;
struct s_tag_resource_definition;
struct s_tag_resource_location_handle_struct;

class c_tag_resource_runtime_active_set
{
public:
    virtual bool any_resources_active(void) const = 0;
    virtual bool is_resource_required(long resource_owner, long external_resource_handle) const = 0;
    virtual bool is_resource_deferred(long resource_owner, long external_resource_handle) const = 0;
    virtual bool is_resource_pending(long resource_owner, long external_resource_handle) const = 0;
    virtual bool describe_active_set(c_wrapped_array<char> description) const = 0;
};

class c_tag_resource_runtime_listener
{
public:
    virtual long lookup_resource_owner(s_tag_group const * group, char const * name) = 0;
    virtual bool resource_owner_is_reloading(long resource_owner) = 0;
    virtual bool describe_resource_owner(long resource_owner, s_tag_group const ** out_group, c_wrapped_array<char> out_description) = 0;
    virtual c_tag_resource_runtime_active_set const * get_resource_active_set_dont_cache(void) = 0;
    virtual bool register_resource(long resource_owner, long external_resource_handle, s_tag_resource_definition const * definition, void * root_address) = 0;
    virtual void unregister_resource(long resource_owner, long external_resource_handle, s_tag_resource_definition const * definition, void * root_address) = 0;
};

class c_tag_resource_control_datum_visitor
{
public:
    virtual void visit(s_tag_resource_location_handle_struct * page_handle, unsigned long resource_owner, long external_resource_handle, s_tag_group const * group) = 0;
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __TAG_RESOURCE_RUNTIME_H__
