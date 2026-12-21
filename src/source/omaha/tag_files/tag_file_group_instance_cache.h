#pragma once
#ifndef __TAG_FILE_GROUP_INSTANCE_CACHE_H__
#define __TAG_FILE_GROUP_INSTANCE_CACHE_H__

/* ---------- headers */

#include "omaha/memory/wrapped_arrays.h"
#include "omaha/tag_files/tag_files.h"
#include "omaha/tag_files/tag_groups.h"

/* ---------- constants */

/* ---------- definitions */

class c_allocation_interface;
class c_tag_file_read_backend;
class c_tag_file_resource_backend;
class c_tag_file_read_interface;
struct s_tag_file_index_accelerator;
struct s_tag_read_parameters;
struct s_tag_persist_parameters;

struct s_tag_file_group_cached_instance
{
	e_tag_file_open_result open_result;
	bool unknown04;
	unsigned long checksum;
	unsigned __int64 allocation_time;
	unsigned __int64 open_time;
	s_tag_block instance_block;
};

class c_tag_file_group_instance_cache
{
public:
	struct s_cache_entry
	{
		long index;
		s_tag_file_group_cached_instance cached_instance;
		bool valid;
	};

	class c_cache_entry_compare
	{
	public:
		bool operator()(s_cache_entry const & a, s_cache_entry const & b) const
		{
			return a.index < b.index;
		}
		bool operator()(long a, s_cache_entry const & b) const
		{
			return a < b.index;
		}
		bool operator()(s_cache_entry const & a, long b) const
		{
			return a.index < b;
		}
	};

	c_tag_file_group_instance_cache(c_allocation_interface * allocator, unsigned long entry_count, void const * tag_file_index, s_tag_file_index_accelerator const * accelerator);
	~c_tag_file_group_instance_cache(void);
	void add_group_instance_simple(s_tag_read_parameters * parameters, c_tag_file_read_backend * read_backend, c_tag_file_resource_backend * resource_backend, long entry_index, s_tag_group const * group, char const * path);
	void add_group_instance(s_tag_persist_parameters * persist_parameters, c_tag_file_read_interface * read_interface, long entry_index, e_tag_file_open_result open_result, bool unknown04, unsigned long checksum);
	void finished_prefetching(void);
	bool get_group_instance(long entry_index, s_tag_file_group_cached_instance * out_cached_instance);

private:
	c_allocation_interface * m_allocator;
	void const * m_tag_file_index;
	s_tag_file_index_accelerator const * m_accelerator;
	c_fixed_sized_dynamic_array<s_cache_entry> m_entries;
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __TAG_FILE_GROUP_INSTANCE_CACHE_H__

