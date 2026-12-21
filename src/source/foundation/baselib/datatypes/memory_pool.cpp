#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\foundation\\baselib\\datatypes\\memory_pool.cpp"

/* ---------- headers */

#include "foundation\baselib\datatypes\memory_pool.h"
#include "core\corelib\cseries\cseries_asserts.h"
#include "core\corelib\cseries\cseries_events.h"
#include "core\corelib\cseries\cseries_string.h"
#include "foundation\baselib\files\simple_file.h"
#include "baselib\system_time_xenon.h"
#include "omaha\cseries\cseries.h"

/* ---------- constants */

enum
{
    k_pool_signature = 'pool',
    k_block_header_signature = 'head',
};

typedef long intptr;

/* ---------- definitions */

template<typename t_type>
t_type int_max(t_type const & a, t_type const & b)
{
    return a > b ? a : b;
}

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

struct s_memory_pool * memory_pool_new(
    char const * name,
    unsigned int size,
    t_memory_pool_relocation_function const relocation_function,
    c_allocation_interface * allocation,
    char const * file,
    long line)
{
    assert_tag_debug_untracked_jul_11_2011(237, name);
    assert_tag_debug_untracked_jul_11_2011(238, allocation);
    assert_tag_debug_untracked_jul_11_2011(239, size>0);

    struct s_memory_pool * pool = static_cast<struct s_memory_pool *>(
        allocation->allocate(memory_pool_allocation_size(size), file, line, "memory_pool", name, "pool"));
    if (pool != NULL)
    {
        memory_pool_initialize(pool, name, size, relocation_function, allocation);
    }
    return pool;
}

void memory_pool_dispose(struct s_memory_pool * pool, char const * file, long line)
{
    memory_pool_verify(pool);
    c_allocation_interface * allocation = pool->allocation_interface;
    csmemset(pool, 0, sizeof(*pool));
    allocation->deallocate(pool, file, line);
}

struct s_memory_pool * memory_pool_inplace_new(
    char const * name,
    void * buffer,
    unsigned int size,
    t_memory_pool_relocation_function const relocation_function)
{
    unsigned int available_size = memory_pool_compute_available_inplace_size(size);
    struct s_memory_pool * pool = NULL;
    if (available_size > 0)
    {
        pool = static_cast<struct s_memory_pool *>(buffer);
        memory_pool_initialize(pool, name, available_size, relocation_function, NULL);
    }
    else
    {
        static long category = -1;
        s_event_properties properties = { _event_error, 0, category };
        if (event_query(&properties))
        {
            long event_id = event_process(
                &properties,
                "memory_pool: can't allocate inplace (buffer %d@%p), requires at least %d bytes",
                size,
                buffer,
                memory_pool_allocation_size(0));
            if (properties.category_index == -1)
            {
                event_store_category(event_id, &category);
            }
        }
    }
    return pool;
}

void memory_pool_inplace_dispose(struct s_memory_pool * pool)
{
    memory_pool_verify(pool);
    assert_tag_debug_untracked_jul_11_2011(292, memory_pool_get_number_of_blocks(pool)==0);
    assert_tag_debug_untracked_jul_11_2011(293, pool->free_size==pool->size);
    csmemset(pool, 0, sizeof(*pool));
}

unsigned int memory_pool_allocation_size(unsigned int size)
{
    return size + sizeof(struct s_memory_pool) + 16;
}

void memory_pool_clear(struct s_memory_pool * pool)
{
    memory_pool_verify(pool);
    pool->first_block_handle = k_memory_pool_null_handle;
    pool->last_block_handle = k_memory_pool_null_handle;
    pool->incremental_compact_block_handle = k_memory_pool_null_handle;
    pool->free_size = pool->size;
}

void memory_pool_compact(struct s_memory_pool * pool)
{
    vassert_tag_debug_untracked_jul_11_2011(
        318,
        !pool->flags.test(_memory_pool_doesnt_track_references_bit),
        "can't compact memory pools unless they use tracked references");
    memory_pool_verify(pool);

    unsigned long block_handle = pool->first_block_handle;
    while (block_handle != k_memory_pool_null_handle)
    {
        struct s_memory_pool_block_info * block = memory_pool_get_block(pool, block_handle);
        block = memory_pool_compact_block(pool, block);
        block_handle = block->next_block_handle;
    }

    pool->incremental_compact_block_handle = k_memory_pool_null_handle;
    memory_pool_verify(pool);
}

struct s_memory_pool_block_info * memory_pool_get_block(struct s_memory_pool const * pool, unsigned long handle)
{
    return static_cast<struct s_memory_pool_block_info *>(memory_pool_address_from_handle(pool, handle));
}

void * memory_pool_address_from_handle(struct s_memory_pool const * pool, unsigned long handle)
{
    assert_tag_debug_untracked_jul_11_2011(153, handle!=k_memory_pool_null_handle);
    assert_tag_debug_untracked_jul_11_2011(154, handle>=sizeof(*pool));
    assert_tag_debug_untracked_jul_11_2011(155, handle<=memory_pool_allocation_size(pool->size));
    return const_cast<void *>(offset_pointer(pool, handle));
}

void memory_pool_compact_incrementally(struct s_memory_pool * pool, long count)
{
    for (long i = 0; i < count; ++i)
    {
        unsigned long block_handle;
        if (pool->incremental_compact_block_handle == k_memory_pool_null_handle)
        {
            block_handle = pool->first_block_handle;
        }
        else
        {
            block_handle = memory_pool_get_block(pool, pool->incremental_compact_block_handle)->next_block_handle;
        }

        if (block_handle != k_memory_pool_null_handle)
        {
            struct s_memory_pool_block_info * block = memory_pool_get_block(pool, block_handle);
            block_handle = memory_pool_handle_from_address(pool, memory_pool_compact_block(pool, block));
            pool->incremental_compact_block_handle = block_handle;
        }
        else
        {
            pool->incremental_compact_block_handle = k_memory_pool_null_handle;
            break;
        }
    }
    memory_pool_verify(pool);
}

unsigned long memory_pool_handle_from_address(struct s_memory_pool const * pool, void const * pointer)
{
    assert_tag_debug_untracked_jul_11_2011(143, pointer);
    assert_tag_debug_untracked_jul_11_2011(144, pointer>=offset_pointer(pool, sizeof(*pool)));
    assert_tag_debug_untracked_jul_11_2011(145, pointer<offset_pointer(pool, sizeof(*pool)+pool->size));
    return pointer_distance(pool, pointer);
}

struct s_memory_pool_block_info * memory_pool_compact_block(
    struct s_memory_pool * pool,
    struct s_memory_pool_block_info * block)
{
    void * base = memory_pool_block_get_base(pool, block);
    void * target_base;
    struct s_memory_pool_block_info * previous_block;

    pool->flags.set(_memory_pool_currently_compacting_bit, true);
    vassert_tag_debug_untracked_jul_11_2011(
        385,
        !pool->flags.test(_memory_pool_doesnt_track_references_bit),
        "can't compact memory pools unless they use tracked references");

    if (block->previous_block_handle != k_memory_pool_null_handle)
    {
        previous_block = memory_pool_get_block(pool, block->previous_block_handle);
        void * base_address = memory_pool_block_get_base(pool, previous_block);
        target_base = offset_pointer(base_address, previous_block->total_size);
    }
    else
    {
        previous_block = NULL;
        target_base = memory_pool_get_base_address(pool);
    }

    assert_tag_debug_untracked_jul_11_2011(401, memory_pool_block_valid(pool, block));

    if (base > target_base)
    {
        csmemmove(target_base, base, block->total_size);
        base = target_base;
        block = memory_pool_block_base_get_block(pool, base);
        memory_block_notify_reference(pool, block);

        if (previous_block != NULL)
        {
            previous_block->next_block_handle = memory_pool_handle_from_address(pool, block);
        }
        else
        {
            pool->first_block_handle = memory_pool_handle_from_address(pool, block);
        }

        if (block->next_block_handle != k_memory_pool_null_handle)
        {
            struct s_memory_pool_block_info * next_block = memory_pool_get_block(pool, block->next_block_handle);
            next_block->previous_block_handle = memory_pool_handle_from_address(pool, block);
        }
        else
        {
            pool->last_block_handle = memory_pool_handle_from_address(pool, block);
        }
    }

    pool->flags.set(_memory_pool_currently_compacting_bit, false);
    assert_tag_debug_untracked_jul_11_2011(441, memory_pool_block_valid(pool, block));
    return block;
}

void * memory_pool_get_base_address(struct s_memory_pool const * pool)
{
    return memory_pool_address_from_handle(pool, pool->base_handle);
}

void memory_pool_verify(struct s_memory_pool const * pool)
{
    assert_tag_debug_untracked_jul_11_2011(450, pool!=NULL);
    assert_tag_debug_untracked_jul_11_2011(451, pool->signature==k_pool_signature);
    assert_tag_debug_untracked_jul_11_2011(452, pool->size>=0);

    if (!pool->flags.test(_memory_pool_disable_verification_bit) &&
        !pool->flags.test(_memory_pool_currently_compacting_bit))
    {
        unsigned long max_blocks;
        unsigned long next_handle;
        struct s_memory_pool_block_info const * previous_block;
        long block_count;
        bool found_incremental_compact_block_handle;
        void const * cursor;

        next_handle = pool->first_block_handle;
        previous_block = NULL;
        max_blocks = pool->size / memory_pool_overhead_size(pool);
        block_count = 0;
        found_incremental_compact_block_handle = false;
        cursor = memory_pool_get_base_address(pool);

        while (next_handle != k_memory_pool_null_handle)
        {
            struct s_memory_pool_block_info const * block = memory_pool_get_block_const(pool, next_handle);
            assert_tag_debug_untracked_jul_11_2011(472, memory_pool_block_valid(pool, block));
            assert_tag_debug_untracked_jul_11_2011(
                474,
                (block->previous_block_handle==k_memory_pool_null_handle && previous_block==NULL) ||
                (block->previous_block_handle!=k_memory_pool_null_handle && memory_pool_get_block(pool, block->previous_block_handle)==previous_block));
            assert_tag_debug_untracked_jul_11_2011(
                475,
                block->next_block_handle || memory_pool_get_block(pool, pool->last_block_handle)==block);

            if (next_handle == pool->incremental_compact_block_handle)
            {
                found_incremental_compact_block_handle = true;
            }
            block_count++;
            vassert_tag_debug_untracked_jul_11_2011(483, block_count < static_cast<long>(max_blocks), "infinite loop in memory pool");

            previous_block = block;
            next_handle = block->next_block_handle;
            cursor = offset_pointer(
                memory_pool_block_get_base_const(pool, previous_block),
                previous_block->total_size);
        }

        assert_tag_debug_untracked_jul_11_2011(
            490,
            pool->incremental_compact_block_handle==k_memory_pool_null_handle || found_incremental_compact_block_handle);
    }
}

struct s_memory_pool_block_info const * memory_pool_get_block_const(struct s_memory_pool const * pool, unsigned long handle)
{
    return static_cast<struct s_memory_pool_block_info const *>(memory_pool_address_from_handle(pool, handle));
}

void memory_pool_set_relocation_function(
    struct s_memory_pool * pool,
    t_memory_pool_relocation_function const relocation_function)
{
    assert_tag_debug_untracked_jul_11_2011(499, pool);
    if (relocation_function != NULL)
    {
        vassert_tag_debug_untracked_jul_11_2011(
            500,
            !pool->flags.test(_memory_pool_doesnt_track_references_bit),
            "this pool does not track references so it can't use a relocation function");
    }
    pool->relocation_function = relocation_function;
}

void memory_pool_set_reference_tracking(struct s_memory_pool * pool, bool track_references)
{
    assert_tag_debug_untracked_jul_11_2011(508, pool);
    vassert_tag_debug_untracked_jul_11_2011(
        509,
        pool->first_block_handle == k_memory_pool_null_handle,
        "can't change memory pool behavior after allocations commence");
    if (!track_references)
    {
        vassert_tag_debug_untracked_jul_11_2011(
            510,
            pool->relocation_function == NULL,
            "pools with a relocation function must track references");
    }
    pool->flags.set(_memory_pool_doesnt_track_references_bit, !track_references);
}

void memory_pool_set_allow_block_pointers(struct s_memory_pool * pool, bool allow_block_pointers)
{
    assert_tag_debug_untracked_jul_11_2011(518, pool);
    vassert_tag_debug_untracked_jul_11_2011(
        519,
        pool->first_block_handle == k_memory_pool_null_handle,
        "can't change memory pool behavior after allocations commence");
    pool->flags.set(_memory_pool_doesnt_allow_block_pointers_bit, !allow_block_pointers);
}

void memory_pool_set_allocation_from_anywhere_in_pool(struct s_memory_pool * pool, bool allow)
{
    assert_tag_debug_untracked_jul_11_2011(527, pool);
    pool->flags.set(_memory_pool_allocate_from_anywhere_in_pool_bit, allow);
}

void memory_pool_set_allocation_from_anywhere_in_pool_on_failure(struct s_memory_pool * pool, bool allow)
{
    assert_tag_debug_untracked_jul_11_2011(536, pool);
    pool->flags.set(_memory_pool_allocate_from_anywhere_in_pool_on_failure_bit, allow);
}

void memory_pool_set_allow_compact_on_allocate(struct s_memory_pool * pool, bool allow)
{
    assert_tag_debug_untracked_jul_11_2011(544, pool);
    pool->flags.set(_memory_pool_allow_compact_on_allocate_bit, allow);
}

void memory_pool_set_verification(struct s_memory_pool * pool, bool verify)
{
    assert_tag_debug_untracked_jul_11_2011(552, pool);
    pool->flags.set(_memory_pool_disable_verification_bit, !verify);
}

long memory_pool_get_number_of_blocks(struct s_memory_pool const * pool)
{
    long count = 0;
    assert_tag_debug_untracked_jul_11_2011(561, pool);
    for (unsigned long handle = pool->first_block_handle;
         handle != k_memory_pool_null_handle;
         handle = memory_pool_get_block(pool, handle)->next_block_handle)
    {
        ++count;
    }
    return count;
}

unsigned int memory_pool_get_free_size(struct s_memory_pool const * pool)
{
    assert_tag_debug_untracked_jul_11_2011(573, pool);
    return pool->free_size;
}

unsigned int memory_pool_get_used_size(struct s_memory_pool const * pool)
{
    unsigned int used_size = 0;
    assert_tag_debug_untracked_jul_11_2011(582, pool);
    if (pool->last_block_handle != k_memory_pool_null_handle)
    {
        struct s_memory_pool_block_info const * last_block = memory_pool_get_block(pool, pool->last_block_handle);
        void const * end_of_block = memory_pool_block_get_end_of_block_const(pool, last_block);
        intptr distance = pointer_distance(memory_pool_get_base_address(pool), end_of_block);
        assert_tag_debug_untracked_jul_11_2011(589, distance>=0 && distance<=static_cast<intptr>(pool->size));
        used_size = static_cast<unsigned int>(distance);
    }
    return used_size;
}

void const * memory_pool_block_get_end_of_block_const(
    struct s_memory_pool const * pool,
    struct s_memory_pool_block_info const * block)
{
    return offset_pointer(memory_pool_block_get_base_const(pool, block), block->total_size);
}

unsigned int memory_pool_get_contiguous_free_size(struct s_memory_pool const * pool)
{
    assert_tag_debug_untracked_jul_11_2011(599, pool);
    return pool->size - memory_pool_get_used_size(pool);
}

void memory_pool_get_bounds(struct s_memory_pool const * pool, void ** out_low_bound, void ** out_high_bound)
{
    assert_tag_debug_untracked_jul_11_2011(608, pool);
    assert_tag_debug_untracked_jul_11_2011(609, out_low_bound);
    assert_tag_debug_untracked_jul_11_2011(610, out_high_bound);
    *out_low_bound = memory_pool_get_base_address(pool);
    *out_high_bound = memory_pool_get_end_address(pool);
}

void * memory_pool_get_end_address(struct s_memory_pool const * pool)
{
    return memory_pool_address_from_handle(pool, pool->base_handle + pool->size);
}

unsigned long memory_pool_block_allocate_handle_tracked(
    struct s_memory_pool * pool,
    long user_data,
    unsigned int size,
    char const * file,
    long line)
{
    unsigned int actual_size = memory_pool_block_compute_actual_size(pool, size);
    unsigned long handle = k_memory_pool_null_handle;

    assert_tag_debug_untracked_jul_11_2011(625, pool);
    assert_tag_debug_untracked_jul_11_2011(626, size>0);
    memory_pool_verify(pool);

    struct s_memory_pool_block_info * new_block = memory_pool_block_new(pool, actual_size, file, line);
    if (new_block == NULL && pool->flags.test(_memory_pool_allow_compact_on_allocate_bit))
    {
        memory_pool_compact(pool);
        new_block = memory_pool_block_new(pool, actual_size, file, line);
    }

    if (new_block != NULL)
    {
        assert_tag_debug_untracked_jul_11_2011(645, memory_pool_block_valid(pool, new_block));
        new_block->user_data = user_data;
        pool->free_size -= new_block->total_size;
        assert_tag_debug_untracked_jul_11_2011(652, pool->free_size>=0);

        unsigned long block_handle = memory_pool_handle_from_address(pool, new_block);
        handle = memory_pool_payload_handle_from_block_handle(block_handle);
    }
    memory_pool_verify(pool);

    return handle;
}

unsigned long memory_pool_payload_handle_from_block_handle(unsigned long block_handle)
{
    return block_handle + sizeof(struct s_memory_pool_block_info);
}

unsigned long memory_pool_block_reallocate_handle_tracked(
    struct s_memory_pool * pool,
    unsigned long payload_handle,
    unsigned int new_size,
    char const * file,
    long line)
{
    unsigned int actual_new_size = memory_pool_block_compute_actual_size(pool, new_size);
    struct s_memory_pool_block_info * block = memory_pool_get_block(
        pool,
        memory_pool_block_handle_from_payload_handle(payload_handle));
    unsigned long block_handle = memory_pool_block_handle_from_payload_handle(payload_handle);
    unsigned long result = k_memory_pool_null_handle;

    if (block_handle == pool->incremental_compact_block_handle)
    {
        assert_tag_debug_untracked_jul_11_2011(676, pool->incremental_compact_block_handle!=k_memory_pool_null_handle);
        pool->incremental_compact_block_handle = block->previous_block_handle;
    }

    memory_pool_verify(pool);
    assert_tag_debug_untracked_jul_11_2011(683, new_size>=0);
    assert_tag_debug_untracked_jul_11_2011(684, memory_pool_block_valid(pool, block));

    if (actual_new_size == block->total_size)
    {
        result = payload_handle;
    }
    else if (new_size == 0)
    {
        memory_pool_block_free_handle(pool, payload_handle);
    }
    else
    {
        void const * upper_bound;
        if (block->next_block_handle != k_memory_pool_null_handle)
        {
            upper_bound = memory_pool_get_block(pool, block->next_block_handle);
        }
        else
        {
            upper_bound = memory_pool_get_end_address(pool);
        }

        if (offset_pointer(block, actual_new_size) <= upper_bound)
        {
            pool->free_size += block->total_size - actual_new_size;
            assert_tag_debug_untracked_jul_11_2011(715, pool->free_size>=0 && pool->free_size<=pool->size);
            block->total_size = actual_new_size;

            struct s_memory_pool_block_header * header = memory_pool_block_get_header(pool, block);
            if (header != NULL)
            {
                header->file = file;
                header->line = line;
                header->allocation_time = system_milliseconds();
            }

            assert_tag_debug_untracked_jul_11_2011(736, memory_pool_block_valid(pool, block));
            result = payload_handle;
        }

        if (result == k_memory_pool_null_handle)
        {
            unsigned long new_handle = memory_pool_block_allocate_handle_tracked(pool, block->user_data, new_size, file, line);
            if (new_handle != k_memory_pool_null_handle)
            {
                void * dst_ptr = memory_pool_address_from_handle(pool, new_handle);
                void * old_address = memory_pool_address_from_handle(pool, payload_handle);
                assert_tag_debug_untracked_jul_11_2011(752, actual_new_size>block->total_size);
                csmemcpy(dst_ptr, old_address, block->total_size - memory_pool_overhead_size(pool));
                memory_pool_block_free_handle(pool, payload_handle);

                struct s_memory_pool_block_info * new_block = memory_pool_payload_get_block(pool, new_handle);
                memory_block_notify_reference(pool, new_block);
                assert_tag_debug_untracked_jul_11_2011(764, memory_pool_block_valid(pool, new_block));
                result = new_handle;
            }
        }
    }
    memory_pool_verify(pool);

    return result;
}

unsigned long memory_pool_block_handle_from_payload_handle(unsigned long payload_handle)
{
    return payload_handle - sizeof(struct s_memory_pool_block_info);
}

void memory_pool_block_free_handle(struct s_memory_pool * pool, unsigned long payload_handle)
{
    struct s_memory_pool_block_info * block = memory_pool_payload_get_block(pool, payload_handle);
    unsigned long block_handle = memory_pool_block_handle_from_payload_handle(payload_handle);

    if (pool->incremental_compact_block_handle == block_handle)
    {
        assert_tag_debug_untracked_jul_11_2011(786, pool->incremental_compact_block_handle!=k_memory_pool_null_handle);
        pool->incremental_compact_block_handle = block->previous_block_handle;
    }

    assert_tag_debug_untracked_jul_11_2011(791, memory_pool_block_valid(pool, block));
    memory_pool_verify(pool);
    pool->free_size += block->total_size;
    assert_tag_debug_untracked_jul_11_2011(796, pool->free_size<=pool->size);

    if (block->previous_block_handle != k_memory_pool_null_handle)
    {
        memory_pool_get_block(pool, block->previous_block_handle)->next_block_handle = block->next_block_handle;
    }
    else
    {
        pool->first_block_handle = block->next_block_handle;
    }

    if (block->next_block_handle != k_memory_pool_null_handle)
    {
        memory_pool_get_block(pool, block->next_block_handle)->previous_block_handle = block->previous_block_handle;
    }
    else
    {
        pool->last_block_handle = block->previous_block_handle;
    }

    csmemset(memory_pool_block_get_base(pool, block), 0xDD, block->total_size);
    memory_pool_verify(pool);
}

bool memory_pool_block_verify_handle(struct s_memory_pool const * pool, unsigned long payload_handle)
{
    bool valid = true;
    struct s_memory_pool_block_info const * block = memory_pool_payload_get_block_const(pool, payload_handle);
    valid = memory_pool_block_valid(pool, block);
    return valid;
}

void * memory_pool_handle_get_address(struct s_memory_pool const * pool, unsigned long payload_handle)
{
    void * result = NULL;
    if (payload_handle != k_memory_pool_null_handle)
    {
        assert_tag_debug_untracked_jul_11_2011(
            849,
            memory_pool_block_valid(pool, memory_pool_payload_get_block_const(pool, payload_handle)));
        result = memory_pool_address_from_handle(pool, payload_handle);
    }
    return result;
}

unsigned int memory_pool_get_block_handle_size(struct s_memory_pool const * pool, unsigned long payload_handle)
{
    struct s_memory_pool_block_info const * block = memory_pool_payload_get_block_const(pool, payload_handle);
    unsigned int overhead = memory_pool_overhead_size(pool);
    unsigned int payload_size = block->total_size - overhead;

    memory_pool_verify(pool);
    assert_tag_debug_untracked_jul_11_2011(865, memory_pool_block_valid(pool, block));
    assert_tag_debug_untracked_jul_11_2011(867, payload_size>0 && payload_size<=pool->size);
    return payload_size;
}

bool memory_pool_block_allocate_tracked(
    struct s_memory_pool * pool,
    void ** pointer,
    unsigned int size,
    char const * file,
    long line)
{
    bool success = false;
    assert_tag_debug_untracked_jul_11_2011(880, pool);
    assert_tag_debug_untracked_jul_11_2011(881, pointer);
    assert_tag_debug_untracked_jul_11_2011(882, size>0);
    vassert_tag_debug_untracked_jul_11_2011(
        883,
        !pool->flags.test(_memory_pool_doesnt_allow_block_pointers_bit),
        "can't use this method on this pool, use handle based allocation");

    unsigned long block_handle = memory_pool_block_allocate_handle_tracked(pool, 0, size, file, line);
    if (block_handle != k_memory_pool_null_handle)
    {
        *pointer = memory_pool_handle_get_address(pool, block_handle);
        success = true;
    }
    return success;
}

bool memory_pool_block_reallocate_tracked(
    struct s_memory_pool * pool,
    void ** pointer,
    unsigned int new_size,
    char const * file,
    long line)
{
    bool success = false;
    assert_tag_debug_untracked_jul_11_2011(905, pool);
    assert_tag_debug_untracked_jul_11_2011(906, pointer);
    assert_tag_debug_untracked_jul_11_2011(907, *pointer);
    vassert_tag_debug_untracked_jul_11_2011(
        908,
        !pool->flags.test(_memory_pool_doesnt_allow_block_pointers_bit),
        "can't use this method on this pool, use handle based allocation");

    unsigned long current_handle = memory_pool_handle_from_address(pool, *pointer);
    unsigned long new_handle = memory_pool_block_reallocate_handle_tracked(pool, current_handle, new_size, file, line);
    if (new_handle != k_memory_pool_null_handle)
    {
        *pointer = memory_pool_handle_get_address(pool, new_handle);
        success = true;
    }
    return success;
}

void memory_pool_block_free(struct s_memory_pool * pool, void ** pointer)
{
    assert_tag_debug_untracked_jul_11_2011(927, pool);
    assert_tag_debug_untracked_jul_11_2011(928, pointer);
    assert_tag_debug_untracked_jul_11_2011(929, *pointer);

    unsigned long handle = memory_pool_handle_from_address(pool, *pointer);
    memory_pool_block_free_handle(pool, handle);
}

bool memory_pool_block_verify(struct s_memory_pool * pool, void ** pointer)
{
    assert_tag_debug_untracked_jul_11_2011(941, pool);
    assert_tag_debug_untracked_jul_11_2011(942, pointer);
    assert_tag_debug_untracked_jul_11_2011(943, *pointer);

    unsigned long handle = memory_pool_handle_from_address(pool, *pointer);
    return memory_pool_block_verify_handle(pool, handle);
}

unsigned int memory_pool_get_block_size(struct s_memory_pool const * pool, void ** pointer)
{
    assert_tag_debug_untracked_jul_11_2011(955, pool);
    assert_tag_debug_untracked_jul_11_2011(956, pointer);
    assert_tag_debug_untracked_jul_11_2011(957, *pointer);

    unsigned long handle = memory_pool_handle_from_address(pool, *pointer);
    return memory_pool_get_block_handle_size(pool, handle);
}

void memory_pool_dump_to_file(struct s_memory_pool const * pool, char const * dump_prefix)
{
    assert_tag_debug_untracked_jul_11_2011(968, pool);
    assert_tag_debug_untracked_jul_11_2011(969, dump_prefix);

    if (pool->flags.test(_memory_pool_track_headers_bit))
    {
        c_simple_file dump_file;
        s_static_string<256> filename;
        filename.print("%s_memory_dump.txt", dump_prefix);
        dump_file.set_debug_filename(filename);
        if (dump_file.open(4))
        {
            memory_pool_dump(pool, dump_prefix, &dump_file);
        }
    }
    else
    {
        static long category = -1;
        s_event_properties properties = { _event_warning, 0, category };
        if (event_query(&properties))
        {
            long event_id = event_process(
                &properties,
                "memory_pool: %s does not have tracked headers, cannot dump to file",
                pool->name.get_string());
            if (properties.category_index == -1)
            {
                event_store_category(event_id, &category);
            }
        }
    }
}

void memory_pool_dump_to_debugger(struct s_memory_pool const * pool, char const * dump_prefix)
{
}

void memory_pool_dump(struct s_memory_pool const * pool, char const * dump_prefix, class c_simple_file * file)
{
    struct s_memory_pool_block_info const * last_dumped_block = NULL;
    struct s_memory_pool_block_header const * last_header = NULL;
    long block_count = 0;
    unsigned int byte_sum = 0;
    unsigned int min_block_size = 0xFFFFFFFF;
    unsigned int max_size = 0;
    unsigned int block_mean;

    file->printf("MEMORY POOL DUMP FOR '%s'\n", dump_prefix);
    file->printf("=========================\n");
    file->printf("\n\n");
    file->printf("pool '%s' size %d free %d\n", pool->name.get_string(), pool->size, pool->free_size);
    file->printf("\n");

    while (true)
    {
        unsigned long next_handle = pool->first_block_handle;
        struct s_memory_pool_block_info const * best_block = NULL;
        unsigned long prev_end_time = 0xFFFFFFFF;

        while (next_handle != k_memory_pool_null_handle)
        {
            struct s_memory_pool_block_info const * block = memory_pool_get_block(pool, next_handle);
            struct s_memory_pool_block_header const * header = memory_pool_block_get_header_const(pool, block);
            if ((last_dumped_block == NULL ||
                 header->allocation_time > last_header->allocation_time ||
                 (header->allocation_time == last_header->allocation_time && block > last_dumped_block)) &&
                header->allocation_time < prev_end_time)
            {
                best_block = block;
                prev_end_time = header->allocation_time;
            }
            next_handle = block->next_block_handle;
        }

        if (best_block != NULL)
        {
            char const * filename;
            unsigned int block_size;
            block_size = best_block->total_size - memory_pool_overhead_size(pool);
            filename = "NULL";
            struct s_memory_pool_block_header const * best_header = memory_pool_block_get_header_const(pool, best_block);
            void const * payload = memory_pool_payload_from_block_const(best_block);

            if (best_header->file != NULL)
            {
                char const * last_slash = strrchr_debug(best_header->file, '\\');
                filename = (last_slash != NULL) ? (last_slash + 1) : best_header->file;
            }

            file->printf(
                "block@0x%08p size: %7d time: %10d from: %s(%d)\n",
                payload,
                block_size,
                best_header->allocation_time,
                filename,
                best_header->line);

            block_count++;
            byte_sum += block_size;
            min_block_size = int_min<unsigned int>(min_block_size, block_size);
            max_size = int_max<unsigned int>(max_size, block_size);
            last_dumped_block = best_block;
            last_header = best_header;
        }
        else
        {
            break;
        }
    }

    {
        long test_block_count = 0;
        for (unsigned long handle = pool->first_block_handle;
             handle != k_memory_pool_null_handle;
             handle = memory_pool_get_block(pool, handle)->next_block_handle)
        {
            ++test_block_count;
        }
        assert_tag_debug_untracked_jul_11_2011(1105, block_count==test_block_count);
    }

    block_mean = (block_count == 0) ? 0 : (byte_sum / block_count);
    file->printf("\n");
    file->printf("%d blocks %d bytes (min/avg/max %d/%d/%d)\n", block_count, byte_sum, min_block_size, block_mean, max_size);
}

void const * memory_pool_payload_from_block_const(struct s_memory_pool_block_info const * block)
{
    return offset_pointer(block, sizeof(struct s_memory_pool_block_info));
}

void memory_pool_initialize(
    struct s_memory_pool * pool,
    char const * name,
    unsigned int size,
    t_memory_pool_relocation_function const relocation_function,
    c_allocation_interface * allocation)
{
    csmemset(pool, 0, sizeof(*pool));
    pool->signature = k_pool_signature;
    pool->name.set(name);
    pool->allocation_interface = allocation;
    pool->relocation_function = relocation_function;
    pool->size = size;
    pool->free_size = size;
    pool->first_block_handle = k_memory_pool_null_handle;
    pool->last_block_handle = k_memory_pool_null_handle;
    pool->incremental_compact_block_handle = k_memory_pool_null_handle;

    void * base_address = offset_pointer(pool, sizeof(*pool));
    void * aligned_base_address = align_pointer(base_address, 4);
    assert_tag_debug_untracked_jul_11_2011(
        1143,
        offset_pointer(aligned_base_address, size)<=offset_pointer(pool, memory_pool_allocation_size(size)));

    pool->base_handle = memory_pool_handle_from_address(pool, aligned_base_address);
    pool->flags.set(_memory_pool_track_headers_bit, true);
    csmemset(memory_pool_get_base_address(pool), 0xFE, pool->size);
}

unsigned int memory_pool_block_compute_actual_size(struct s_memory_pool const * pool, unsigned int size)
{
    unsigned int actual_size = size + memory_pool_overhead_size(pool);
    actual_size = (actual_size + 15) & ~15;
    return actual_size;
}

unsigned int memory_pool_overhead_size(struct s_memory_pool const * pool)
{
    unsigned int overhead = sizeof(struct s_memory_pool_block_info);
    if (pool->flags.test(_memory_pool_track_headers_bit))
    {
        overhead += sizeof(struct s_memory_pool_block_header);
    }
    return overhead;
}

unsigned int memory_pool_compute_available_inplace_size(unsigned int buffer_size)
{
    unsigned int available_size = 0;
    unsigned int overhead_size = memory_pool_allocation_size(0);
    if (buffer_size > overhead_size)
    {
        available_size = buffer_size - overhead_size;
    }
    return available_size;
}

struct s_memory_pool_block_info * memory_pool_block_new(
    struct s_memory_pool * pool,
    unsigned int size,
    char const * file,
    long line)
{
    struct s_memory_pool_block_info * block = NULL;
    if (pool->flags.test(_memory_pool_allocate_from_anywhere_in_pool_bit))
    {
        block = memory_pool_block_new_from_in_between_blocks(pool, size, file, line);
        if (block == NULL)
        {
            block = memory_pool_block_new_from_front_of_pool(pool, size, file, line);
            if (block == NULL)
            {
                block = memory_pool_block_new_from_end_of_pool(pool, size, file, line);
            }
        }
    }
    else
    {
        block = memory_pool_block_new_from_end_of_pool(pool, size, file, line);
        if (block == NULL && pool->flags.test(_memory_pool_allocate_from_anywhere_in_pool_on_failure_bit))
        {
            block = memory_pool_block_new_from_in_between_blocks(pool, size, file, line);
            if (block == NULL)
            {
                block = memory_pool_block_new_from_front_of_pool(pool, size, file, line);
            }
        }
    }
    return block;
}

struct s_memory_pool_block_info * memory_pool_block_new_from_end_of_pool(
    struct s_memory_pool * pool,
    unsigned int size,
    char const * file,
    long line)
{
    struct s_memory_pool_block_info * allocated = NULL;
    struct s_memory_pool_block_info * previous_block;
    void * address;

    if (pool->last_block_handle == k_memory_pool_null_handle)
    {
        previous_block = NULL;
        address = memory_pool_get_base_address(pool);
    }
    else
    {
        previous_block = memory_pool_get_block(pool, pool->last_block_handle);
        address = memory_pool_block_get_end_of_block(pool, previous_block);
    }

    if (offset_pointer(address, size) <= memory_pool_get_end_address(pool))
    {
        allocated = memory_pool_block_initialize(pool, address, size, file, line, NULL, previous_block);
    }
    return allocated;
}

void * memory_pool_block_get_end_of_block(
    struct s_memory_pool const * pool,
    struct s_memory_pool_block_info * block)
{
    return offset_pointer(memory_pool_block_get_base(pool, block), block->total_size);
}

struct s_memory_pool_block_info * memory_pool_block_new_from_front_of_pool(
    struct s_memory_pool * pool,
    unsigned int size,
    char const * file,
    long line)
{
    struct s_memory_pool_block_info * allocated = NULL;
    void * base_address = memory_pool_get_base_address(pool);
    void * limit_address;
    struct s_memory_pool_block_info * next_block;

    if (pool->first_block_handle == k_memory_pool_null_handle)
    {
        next_block = NULL;
        limit_address = memory_pool_get_end_address(pool);
    }
    else
    {
        next_block = memory_pool_get_block(pool, pool->first_block_handle);
        limit_address = memory_pool_block_get_base(pool, next_block);
    }

    if (offset_pointer(base_address, size) <= limit_address)
    {
        allocated = memory_pool_block_initialize(pool, base_address, size, file, line, next_block, NULL);
    }
    return allocated;
}

struct s_memory_pool_block_info * memory_pool_block_new_from_in_between_blocks(
    struct s_memory_pool * pool,
    unsigned int size,
    char const * file,
    long line)
{
    struct s_memory_pool_block_info * new_block = NULL;
    for (unsigned long block_handle = pool->first_block_handle;
         block_handle != k_memory_pool_null_handle;
         )
    {
        struct s_memory_pool_block_info * block = memory_pool_get_block(pool, block_handle);
        if (block->next_block_handle != k_memory_pool_null_handle)
        {
            struct s_memory_pool_block_info * next_block = memory_pool_get_block(pool, block->next_block_handle);
            void * next_base = memory_pool_block_get_base(pool, next_block);
            void * end_ptr = memory_pool_block_get_end_of_block(pool, block);
            if (offset_pointer(end_ptr, size) <= next_base)
            {
                new_block = memory_pool_block_initialize(pool, end_ptr, size, file, line, next_block, block);
                break;
            }
        }
        block_handle = block->next_block_handle;
    }
    return new_block;
}

struct s_memory_pool_block_info * memory_pool_block_initialize(
    struct s_memory_pool * pool,
    void * base_address,
    unsigned int total_size,
    char const * file,
    long line,
    struct s_memory_pool_block_info * next_block,
    struct s_memory_pool_block_info * previous_block)
{
    struct s_memory_pool_block_info * new_block = memory_pool_block_base_get_block(pool, base_address);
    struct s_memory_pool_block_header * header = memory_pool_block_get_header(pool, new_block);

    if (header != NULL)
    {
        csmemset(header, 0, sizeof(*header));
        header->signature = k_block_header_signature;
        header->file = file;
        header->line = line;
        header->allocation_time = system_milliseconds();
    }

    csmemset(new_block, 0, sizeof(*new_block));
    new_block->total_size = total_size;
    new_block->next_block_handle = (next_block == NULL) ? k_memory_pool_null_handle : memory_pool_handle_from_address(pool, next_block);
    new_block->previous_block_handle = (previous_block == NULL) ? k_memory_pool_null_handle : memory_pool_handle_from_address(pool, previous_block);

    if (previous_block == NULL)
    {
        assert_tag_debug_untracked_jul_11_2011(
            1364,
            (pool->first_block_handle==k_memory_pool_null_handle && next_block==NULL) ||
            memory_pool_get_block(pool, pool->first_block_handle)==next_block);
        pool->first_block_handle = memory_pool_handle_from_address(pool, new_block);
    }
    else
    {
        previous_block->next_block_handle = memory_pool_handle_from_address(pool, new_block);
    }

    if (next_block == NULL)
    {
        assert_tag_debug_untracked_jul_11_2011(
            1375,
            (pool->last_block_handle==k_memory_pool_null_handle && previous_block==NULL) ||
            memory_pool_get_block(pool, pool->last_block_handle)==previous_block);
        pool->last_block_handle = memory_pool_handle_from_address(pool, new_block);
    }
    else
    {
        next_block->previous_block_handle = memory_pool_handle_from_address(pool, new_block);
    }

    csmemset(
        memory_pool_payload_from_block(new_block),
        0xCD,
        new_block->total_size - memory_pool_overhead_size(pool));
    assert_tag_debug_untracked_jul_11_2011(1388, memory_pool_block_valid(pool, new_block));
    return new_block;
}

void * memory_pool_payload_from_block(struct s_memory_pool_block_info * block)
{
    return offset_pointer(block, sizeof(struct s_memory_pool_block_info));
}

bool memory_pool_block_valid(struct s_memory_pool const * pool, struct s_memory_pool_block_info const * block)
{
    bool valid = true;
    struct s_memory_pool_block_header const * header = memory_pool_block_get_header_const(pool, block);
    if (block == NULL)
    {
        valid = false;
    }
    else if (header != NULL && header->signature != k_block_header_signature)
    {
        valid = false;
    }
    else if (block->total_size <= memory_pool_overhead_size(pool) || block->total_size > pool->size)
    {
        valid = false;
    }
    else if (block < memory_pool_get_base_address(pool))
    {
        valid = false;
    }
    else if (memory_pool_block_get_end_of_block_const(pool, block) > memory_pool_get_end_address(pool))
    {
        valid = false;
    }
    return valid;
}

void memory_block_notify_reference(struct s_memory_pool const * pool, struct s_memory_pool_block_info * block)
{
    assert_tag_debug_untracked_jul_11_2011(1431, pool);
    assert_tag_debug_untracked_jul_11_2011(1432, block);
    if (pool->relocation_function != NULL)
    {
        vassert_tag_debug_untracked_jul_11_2011(
            1434,
            !pool->flags.test(_memory_pool_doesnt_track_references_bit),
            "this pool does not track references so it can't use a relocation function");
    }
    if (pool->relocation_function != NULL)
    {
        unsigned long block_handle = memory_pool_handle_from_address(pool, block);
        unsigned long payload_handle = memory_pool_payload_handle_from_block_handle(block_handle);
        assert_tag_debug_untracked_jul_11_2011(1440, !pool->flags.test(_memory_pool_doesnt_track_references_bit));
        pool->relocation_function(block->user_data, payload_handle);
    }
}

struct s_memory_pool_block_info * memory_pool_block_base_get_block(
    struct s_memory_pool const * pool,
    void * base_address)
{
    void * block = base_address;
    if (pool->flags.test(_memory_pool_track_headers_bit))
    {
        block = offset_pointer(block, sizeof(struct s_memory_pool_block_header));
    }
    return static_cast<struct s_memory_pool_block_info *>(block);
}

void * memory_pool_block_get_base(struct s_memory_pool const * pool, struct s_memory_pool_block_info * block)
{
    void * base = block;
    if (pool->flags.test(_memory_pool_track_headers_bit))
    {
        base = offset_pointer(base, -static_cast<long>(sizeof(struct s_memory_pool_block_header)));
    }
    return base;
}

void const * memory_pool_block_get_base_const(
    struct s_memory_pool const * pool,
    struct s_memory_pool_block_info const * block)
{
    return memory_pool_block_get_base(pool, const_cast<struct s_memory_pool_block_info *>(block));
}

struct s_memory_pool_block_header * memory_pool_block_get_header(
    struct s_memory_pool const * pool,
    struct s_memory_pool_block_info * block)
{
    struct s_memory_pool_block_header * header = NULL;
    if (pool->flags.test(_memory_pool_track_headers_bit))
    {
        header = static_cast<struct s_memory_pool_block_header *>(
            offset_pointer(block, -static_cast<long>(sizeof(struct s_memory_pool_block_header))));
    }
    return header;
}

struct s_memory_pool_block_header const * memory_pool_block_get_header_const(
    struct s_memory_pool const * pool,
    struct s_memory_pool_block_info const * block)
{
    return memory_pool_block_get_header(pool, const_cast<struct s_memory_pool_block_info *>(block));
}

struct s_memory_pool_block_info * memory_pool_payload_get_block(
    struct s_memory_pool * pool,
    unsigned long payload_handle)
{
    assert_tag_debug_untracked_jul_11_2011(1520, pool);
    assert_tag_debug_untracked_jul_11_2011(1521, payload_handle);

    memory_pool_verify(pool);
    unsigned long block_handle = memory_pool_block_handle_from_payload_handle(payload_handle);
    struct s_memory_pool_block_info * block = memory_pool_get_block(pool, block_handle);
    assert_tag_debug_untracked_jul_11_2011(1528, memory_pool_block_valid(pool, block));

    if (!pool->flags.test(_memory_pool_disable_verification_bit) &&
        !pool->flags.test(_memory_pool_currently_compacting_bit))
    {
        unsigned long current_handle;
        for (current_handle = pool->first_block_handle;
             current_handle != k_memory_pool_null_handle && current_handle != block_handle;
             current_handle = memory_pool_get_block(pool, current_handle)->next_block_handle)
        {
        }
        vassert_tag_debug_untracked_jul_11_2011(
            1541,
            current_handle == block_handle,
            "memory_pool: can't find block in pool - accessing a freed block?");
    }

    return block;
}

struct s_memory_pool_block_info const * memory_pool_payload_get_block_const(
    struct s_memory_pool const * pool,
    unsigned long payload_handle)
{
    return memory_pool_payload_get_block(const_cast<struct s_memory_pool *>(pool), payload_handle);
}
