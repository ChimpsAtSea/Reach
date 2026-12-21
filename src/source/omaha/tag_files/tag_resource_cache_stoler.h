#pragma once
#ifndef __TAG_RESOURCE_CACHE_STOLER_H__
#define __TAG_RESOURCE_CACHE_STOLER_H__

/* ---------- headers */

#include "core\corelib\cseries\cseries_asserts.h"
#include "core\corelib\cseries\cseries_macros.h"
#include "foundation\baselib\datatypes\static_array.h"
#include "omaha\cache\optional_cache.h"
#include "omaha\main\console.h"

/* ---------- constants */

/* ---------- definitions */

class c_tag_resource_cache_stoler
{
public:
    struct s_stolen_memory_user
    {
        long age;
        bool pinned;
        bool pending;
        void * pointer;
        unsigned long size;
        c_optional_cache_user_callback * callback;
    };

    void initialize(void);
    void dispose(void);
    void initialize_for_new_map(void);
    void dispose_from_old_map(void);
    void advance_age(void);
    void hint_pending_steal(enum e_optional_cache_user user, unsigned long size);
    long get_stolen_block_count(void) const;
    bool stolen_block_pending(long index) const;
    bool stolen_block_pinned(long index) const;
    bool stolen_block_can_reclaim(long index) const;
    bool stolen_block_has_memory(long index) const;
    unsigned long get_stolen_block_size(long index) const;
    void set_stolen_block_memory(long index, void * pointer);
    void * get_stolen_block_memory(long index) const;
    void clear_stolen_block_memory(long index);
    void terminate_block(long index);
    void pin_stolen_block(long index, class c_optional_cache_user_callback * callback);
    void unpin_stolen_block(long index);
    void update_spam(void);

private:
    char const * get_stolen_block_name(long index) const;
    char const * get_stolen_block_status(long index) const;
    unsigned long try_to_get_stolen_block_size(long index) const;
    struct s_stolen_memory_user * get_stolen_memory_user_mutable(long index);
    struct s_stolen_memory_user const * get_stolen_memory_user(long index) const;

    long m_age;
    s_static_array<s_stolen_memory_user, k_optional_cache_user_count> m_memory_users;
    s_static_array<c_status_line, k_optional_cache_user_count> m_status_lines;
    bool m_spam_initialized;
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __TAG_RESOURCE_CACHE_STOLER_H__

