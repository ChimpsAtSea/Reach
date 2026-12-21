#pragma once
#ifndef __TAG_RESOURCE_CACHE_ACCESS_CACHE_H__
#define __TAG_RESOURCE_CACHE_ACCESS_CACHE_H__

/* ---------- headers */

/* ---------- constants */

enum e_tag_resource_access_state_bit
{
	_tag_resource_access_state_unknown0 = 0,
	_tag_resource_access_state_unknown1 = 1,
};

/* ---------- definitions */

class c_allocation_interface;
template<typename t_element> class c_wrapped_array;

class c_tag_resource_cache_file_access_cache
{
public:
    void allocate_storage(unsigned long count, c_allocation_interface * allocator);
    void initialize(unsigned long count, c_allocation_interface * allocator);
    void free_storage(void);
    void dispose(void);
    void clear(void);
    void set_resource(long resource_handle, unsigned __int64 snapshot, void * address);
    void set_resource_flag(long resource_handle, e_tag_resource_access_state_bit bit);
    bool cached_resource_available(long resource_handle) const;
    bool cached_resource_test_access_state(long resource_handle, e_tag_resource_access_state_bit bit) const;
    void * get_cached_resource_data(long resource_handle) const;
    void * try_to_get_cached_resource_data(long resource_handle) const;
    unsigned __int64 get_cached_resource_snapshot(long resource_handle) const;
    bool all_resource_snapshots_valid(c_wrapped_array<unsigned __int64 const> snapshots) const;

private:
    unsigned char m_storage[40];
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __TAG_RESOURCE_CACHE_ACCESS_CACHE_H__

