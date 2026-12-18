#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\foundation\\baselib\\datatypes\\constant_pool.cpp"

/* ---------- headers */

#include "foundation\baselib\datatypes\constant_pool.h"
#include "core\corelib\cseries\cseries_asserts.h"
#include "core\corelib\cseries\cseries_memory.h"
#include "core\corelib\cseries\cseries_string.h"
#include "omaha\cseries\cseries.h"

/* ---------- constants */

/* ---------- definitions */

/* ---------- prototypes */

template<typename t_type>
bool operator!=(t_type const & lhs, e_none_sentinel const & rhs);

/* ---------- globals */

/* ---------- public code */

s_constant_pool * constant_pool_new(
    char const * name,
    long maximum_count,
    long data_size_limit,
    unsigned int (* const size_function)(void const *),
    unsigned long (* const hash_function)(void const *),
    void (* const simplify_function)(void *),
    bool (* const compare_function)(void const *, void const *),
    void (* const copy_function)(void const *, unsigned int, void *),
    c_allocation_interface * allocation,
    char const * file,
    long line)
{
    assert_tag_debug_untracked_jul_11_2011(79, size_function);
    assert_tag_debug_untracked_jul_11_2011(80, allocation);

    s_constant_pool * pool = static_cast<s_constant_pool *>(allocation->allocate(sizeof(s_constant_pool), file, line, "constant pool", "", name));
    if (pool)
    {
        csmemset(pool, 0, sizeof(s_constant_pool));
        pool->name.set(name);
        pool->size_function = size_function;
        pool->hash_function = hash_function;
        pool->simplify_function = simplify_function;
        pool->compare_function = compare_function;
        pool->copy_function = copy_function;
        pool->allocation = allocation;
        pool->hash_table.create(name, maximum_count * 2, maximum_count, hash_function, compare_function, __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 94, allocation);
        pool->elements = data_new(name, maximum_count, sizeof(s_constant_pool_element), 0, file, line, allocation);
        if (pool->elements)
        {
            data_make_valid(pool->elements);
        }
        pool->memory_pool = memory_pool_new("constant pool", data_size_limit, NULL, allocation, file, line);
        if (pool->memory_pool)
        {
            memory_pool_set_reference_tracking(pool->memory_pool, false);
            memory_pool_set_verification(pool->memory_pool, false);
        }
        if (!pool->elements || !pool->hash_table.is_created() || !pool->memory_pool)
        {
            constant_pool_dispose(pool, file, line);
            pool = NULL;
        }
    }
    return pool;
}

long constant_pool_item_count(s_constant_pool const * pool)
{
    assert_tag_debug_untracked_jul_11_2011(125, pool);
    return data_get_count(pool->elements);
}

unsigned int constant_pool_used_size(s_constant_pool const * pool)
{
    assert_tag_debug_untracked_jul_11_2011(132, pool);
    return memory_pool_get_used_size(pool->memory_pool);
}

void constant_pool_dispose(s_constant_pool * pool, char const * file, long line)
{
    assert_tag_debug_untracked_jul_11_2011(142, pool);

    c_allocation_interface * allocation = pool->allocation;
    constant_pool_reset(pool);
    if (pool->hash_table.is_created())
    {
        pool->hash_table.dispose(__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 149);
    }
    if (pool->elements)
    {
        data_dispose(pool->elements, file, line);
        pool->elements = NULL;
    }
    if (pool->memory_pool)
    {
        memory_pool_dispose(pool->memory_pool, file, line);
        pool->memory_pool = NULL;
    }
    allocation->deallocate(pool, file, line);
}

void constant_pool_reset(s_constant_pool * pool)
{
    assert_tag_debug_untracked_jul_11_2011(170, pool);

    pool->hash_table.reset();

    c_data_iterator<s_constant_pool_element> iterator;
    iterator.begin(pool->elements);
    while (iterator.next())
    {
        memory_pool_block_free(pool->memory_pool, &iterator.m_datum->data);
    }

    memory_pool_clear(pool->memory_pool);
    data_delete_all(pool->elements);
}

void const * constant_pool_add(s_constant_pool * pool, void const * key)
{
    void const * result = constant_pool_find(pool, key);
    if (!result)
    {
        long datum_index = datum_new(pool->elements);
        if (datum_index != NONE)
        {
            s_constant_pool_element * element;
            bool added = false;
            unsigned int size = constant_pool_size(pool, key);
            element = static_cast<s_constant_pool_element *>(datum_get(pool->elements, datum_index));
            if (memory_pool_block_allocate_tracked(pool->memory_pool, &element->data, size, __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 206))
            {
                constant_pool_copy(pool, key, size, element->data);
                constant_pool_simplify(pool, element->data);
                added = pool->hash_table.add(element->data, &datum_index);
            }
            if (added)
            {
                result = element->data;
            }
            else if (!added)
            {
                if (element->data)
                {
                    memory_pool_block_free(pool->memory_pool, &element->data);
                }
                datum_delete(pool->elements, datum_index);
            }
        }
    }
    return result;
}

void const * constant_pool_find(s_constant_pool const * pool, void const * key)
{
    char buffer[1024];
    assert_tag_debug_untracked_jul_11_2011(240, pool->size_function(key)<sizeof(buffer));
    constant_pool_copy(pool, key, sizeof(buffer), buffer);
    constant_pool_simplify(pool, buffer);
    void const * found = pool->hash_table.find(buffer, NULL);
    return found;
}

bool constant_pool_contains(s_constant_pool const * pool, void const * key)
{
    void * start;
    void * end;
    assert_tag_debug_untracked_jul_11_2011(257, pool);
    memory_pool_get_bounds(pool->memory_pool, &start, &end);
    return key >= start && key < end;
}

unsigned int constant_pool_string_size_function(void const * key)
{
    char const * string = static_cast<char const *>(key);
    unsigned int size = static_cast<unsigned int>(strlen_debug(string)) + 1;
    return size;
}

unsigned int constant_pool_size(s_constant_pool const * pool, void const * key)
{
    assert_tag_debug_untracked_jul_11_2011(278, pool);
    assert_tag_debug_untracked_jul_11_2011(279, pool->size_function);
    return pool->size_function(key);
}

void constant_pool_simplify(s_constant_pool const * pool, void * data)
{
    assert_tag_debug_untracked_jul_11_2011(287, pool);
    if (pool->simplify_function)
    {
        pool->simplify_function(data);
    }
}

void constant_pool_copy(s_constant_pool const * pool, void const * src, unsigned int dst_size, void * dst)
{
    if (pool->copy_function)
    {
        pool->copy_function(src, dst_size, dst);
    }
    else
    {
        unsigned int src_size = constant_pool_size(pool, src);
        assert_tag_debug_untracked_jul_11_2011(360, src_size<=dst_size);
        csmemcpy(dst, src, src_size);
    }
}

/* ---------- private code */
