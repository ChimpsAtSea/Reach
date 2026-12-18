#ifndef __HASH_TABLE_H__
#define __HASH_TABLE_H__
#pragma once

/* ---------- headers */

#include "core\corelib\cseries\cseries_asserts.h"
#include "foundation\baselib\memory\allocation_interface.h"

#pragma push_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\foundation\\baselib/datatypes/hash_table.h"

/* ---------- constants */

/* ---------- definitions */

struct s_hash_table_internals;

template<typename t_user_data, typename t_key = void>
class c_hash_table
{
public:
    bool is_created(void) const
    {
        return m_hash_table != NULL;
    }

    bool create(
        char const * name,
        long bucket_count,
        long maximum_count,
        unsigned long (* const hash_function)(void const *),
        bool (* const compare_function)(void const *, void const *),
        char const * file,
        long line,
        c_allocation_interface * allocation)
    {
        assert_tag_debug_untracked_jul_11_2011(140, m_hash_table==NULL);
        m_hash_table = hash_table_create(name, sizeof(t_user_data), bucket_count, maximum_count, hash_function, compare_function, file, line, allocation);
        m_self = this;
        return is_created();
    }

    void dispose(char const * file, long line)
    {
        assert_tag_debug_untracked_jul_11_2011(152, is_created());
        hash_table_dispose(m_hash_table, file, line);
        m_hash_table = NULL;
    }

    void reset(void)
    {
        assert_tag_debug_untracked_jul_11_2011(161, is_created());
        hash_table_reset(m_hash_table);
    }

    bool add(t_key const * key, t_user_data const * user_data)
    {
        assert_tag_debug_untracked_jul_11_2011(209, is_created());
        return hash_table_add(m_hash_table, key, user_data);
    }

    t_key const * find(t_key const * key, t_user_data * user_data) const
    {
        assert_tag_debug_untracked_jul_11_2011(226, is_created());
        t_key const * result = static_cast<t_key const *>(hash_table_find(m_hash_table, key, user_data));
        return result;
    }

private:
    s_hash_table_internals * m_hash_table;
    c_hash_table const * m_self;
};

#pragma pop_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")

/* ---------- prototypes */

extern s_hash_table_internals * hash_table_create(
    char const * name,
    unsigned int user_data_size,
    long bucket_count,
    long maximum_count,
    unsigned long (* const hash_function)(void const *),
    bool (* const compare_function)(void const *, void const *),
    char const * file,
    long line,
    c_allocation_interface * allocation);
extern void hash_table_dispose(s_hash_table_internals * table, char const * file, long line);
extern void hash_table_reset(s_hash_table_internals * table);
extern bool hash_table_add(s_hash_table_internals * table, void const * key, void const * user_data);
extern void const * hash_table_find(s_hash_table_internals const * table, void const * key, void * user_data);

/* ---------- globals */

/* ---------- public code */

#endif // __HASH_TABLE_H__
