#ifndef __CACHE_FILE_TAG_BUILDER_COPY_H__
#define __CACHE_FILE_TAG_BUILDER_COPY_H__
#pragma once

/* ---------- headers */

#include "core\corelib\cseries\cseries_asserts.h"
#include "omaha\tag_files\tag_field_locator.h"
#include "omaha\tag_files\tag_group_series.h"
#include "omaha\tag_files\tag_groups.h"
#include "omaha\tag_files\tag_resource_cache_scratch_allocator.h"

/* ---------- constants */

/* ---------- definitions */

class c_cache_file_tag_object_writer
{
public:
    c_cache_file_tag_object_writer(
        c_cache_file_scratch_allocator * allocator,
        void * dest,
        bool placeholder,
        long * copy_size) :
        m_allocator(allocator),
        m_dest(dest),
        m_placeholder(placeholder),
        m_copy_size(copy_size)
    {
    }

    void track_tag_interop(s_tag_field const * field)
    {
        s_tag_interop_definition * definition = get_field_definition<_field_interop>(field);
        if (m_placeholder)
        {
            s_tag_interop * out_interop = (s_tag_interop *)m_dest;
            m_allocator->track_allocation((void **)out_interop);
            assert_decomp(out_interop->address==NULL, "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\cache\\cache_file_tag_builder_copy.h", 33);
            m_allocator->track_interop(out_interop, definition);
        }
        else
        {
            s_tag_interop * out_interop = (s_tag_interop *)m_dest;
            m_allocator->track_allocation((void **)out_interop);
            assert_decomp(out_interop->address==NULL, "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\cache\\cache_file_tag_builder_copy.h", 42);
            m_allocator->track_interop(out_interop, definition);
        }
    }

    void write_tag_interop(s_tag_interop const * source_interop)
    {
        if (m_placeholder)
        {
            s_tag_interop * dest_interop = (s_tag_interop *)m_dest;
            dest_interop->descriptor = source_interop->descriptor;
            dest_interop->address = source_interop->address;
            *m_copy_size += sizeof(s_tag_interop);
        }
        else
        {
            s_tag_interop * dest_interop = (s_tag_interop *)m_dest;
            *dest_interop = *source_interop;
            dest_interop->definition = NULL;
            *m_copy_size += sizeof(s_tag_interop);
        }
    }

    void track_tag_block(void)
    {
        if (m_placeholder)
        {
            s_tag_block * dest_block = (s_tag_block *)m_dest;
            m_allocator->track_allocation(&dest_block->address);
        }
        else
        {
            s_tag_block * dest_block = (s_tag_block *)m_dest;
            m_allocator->track_allocation(&dest_block->address);
        }
    }

    void write_tag_block(s_tag_block const * source_block)
    {
        if (m_placeholder)
        {
            s_tag_block * dest_block = (s_tag_block *)m_dest;
            dest_block->address = source_block->address;
            dest_block->count = source_block->count;
            *m_copy_size += sizeof(s_tag_block);
        }
        else
        {
            s_tag_block * dest_block = (s_tag_block *)m_dest;
            *dest_block = *source_block;
            dest_block->definition = NULL;
            *m_copy_size += sizeof(s_tag_block);
        }
    }

    void track_tag_data(void)
    {
        if (m_placeholder)
        {
            s_tag_data * dest_data = (s_tag_data *)m_dest;
            m_allocator->track_allocation(&dest_data->address);
        }
        else
        {
            s_tag_data * dest_data = (s_tag_data *)m_dest;
            m_allocator->track_allocation(&dest_data->address);
        }
    }

    void write_tag_data(s_tag_data const * source_data)
    {
        if (m_placeholder)
        {
            s_tag_data * dest_data = (s_tag_data *)m_dest;
            dest_data->address = source_data->address;
            dest_data->size = source_data->size;
            *m_copy_size += sizeof(s_tag_data);
        }
        else
        {
            s_tag_data * dest_data = (s_tag_data *)m_dest;
            *dest_data = *source_data;
            *m_copy_size += sizeof(s_tag_data);
        }
    }

    void write_tag_resource(s_tag_resource const * source_resource)
    {
        if (m_placeholder)
        {
            s_tag_resource * dest_resource = (s_tag_resource *)m_dest;
            dest_resource->resource_handle = source_resource->resource_handle;
            *m_copy_size += sizeof(s_tag_resource);
        }
        else
        {
            s_tag_resource * dest_resource = (s_tag_resource *)m_dest;
            *dest_resource = *source_resource;
            dest_resource->definition = NULL;
            *m_copy_size += sizeof(s_tag_resource);
        }
    }

    void write_tag_reference(s_tag_reference const * source_reference)
    {
        if (m_placeholder)
        {
            s_tag_reference * dest_reference = (s_tag_reference *)m_dest;
            dest_reference->group_tag = source_reference->group_tag;
            dest_reference->index = source_reference->index;
            *m_copy_size += sizeof(s_tag_reference);
        }
        else
        {
            s_tag_reference * dest_reference = (s_tag_reference *)m_dest;
            *dest_reference = *source_reference;
            dest_reference->name = NULL;
            dest_reference->name_length = 0;
            *m_copy_size += sizeof(s_tag_reference);
        }
    }

private:
    c_cache_file_scratch_allocator * m_allocator;
    void * m_dest;
    bool m_placeholder;
    long * m_copy_size;
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __CACHE_FILE_TAG_BUILDER_COPY_H__
