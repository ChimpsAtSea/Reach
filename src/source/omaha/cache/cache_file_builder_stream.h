#pragma once
#ifndef __CACHE_FILE_BUILDER_STREAM_H__
#define __CACHE_FILE_BUILDER_STREAM_H__

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

class c_cache_file_scratch_allocator;
class c_cache_file_resource_library;
class c_cache_file_tracer;
class c_cache_file_space_marker;
class c_cache_file_tag_memory_query;
class c_cache_file_determinism_log;
struct s_tag_block;
struct s_tag_interop;
struct s_tag_struct_definition;

struct s_cache_file_builder_stream_extra
{
    long unknown0;
    long unknown4;
};

struct s_cache_file_builder_stream_context
{
    unsigned long flags;
    c_cache_file_scratch_allocator * scratch_allocator;
    c_cache_file_resource_library * resource_library;
    c_cache_file_tracer * tracer;
    c_cache_file_space_marker * space_marker;
    union
    {
        struct
        {
            c_cache_file_tag_memory_query * memory_query;
            c_cache_file_determinism_log * determinism_log;
        };
        s_cache_file_builder_stream_extra extra_data;
    };
    s_cache_file_builder_stream_extra * extra_ptr;
};

/* ---------- prototypes */

extern void cache_file_builder_track_aggregate_sharing(
    void * aggregate_address,
    s_tag_struct_definition const * aggregate_definition,
    c_cache_file_resource_library * cache_file_resources);

extern void cache_file_builder_stream_tag_block_default(
    long tag_index,
    s_tag_block * block,
    s_cache_file_builder_stream_context const * context,
    void ** out_virtual_base_address);

extern void cache_file_builder_stream_tag_block(
    long tag_index,
    s_tag_block * block,
    s_cache_file_builder_stream_context const * context,
    void ** out_virtual_base_address);

extern void cache_file_builder_stream_tag(
    long tag_index,
    s_cache_file_builder_stream_context const * context,
    void ** out_virtual_base_address);

extern void cache_file_builder_stream_tag_interop_default(
    long tag_index,
    s_tag_interop const * source_interop,
    s_tag_interop * out_interop,
    s_cache_file_builder_stream_context const * context);

extern void cache_file_builder_stream_tag_interop(
    long tag_index,
    s_tag_interop const * source_interop,
    s_tag_interop * out_interop,
    s_cache_file_builder_stream_context const * context);

/* ---------- globals */

extern bool dump_cache_builder_determinism_log;
extern bool dump_cache_builder_determinism_log_full;

/* ---------- public code */

#endif // __CACHE_FILE_BUILDER_STREAM_H__
