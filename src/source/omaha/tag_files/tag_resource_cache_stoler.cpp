/* ---------- headers */

#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\tag_files\\tag_resource_cache_stoler.cpp"

#include "omaha\tag_files\tag_resource_cache_stoler.h"

/* ---------- constants */

/* ---------- definitions */

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

void c_tag_resource_cache_stoler::initialize(void)
{
    s_stolen_memory_user default_user = {};
    m_memory_users.set_all(default_user);
    m_spam_initialized = false;
    status_lines_initialize_simple(
        m_status_lines.get_elements(),
        &m_spam_initialized,
        "stoler_spam",
        m_status_lines.get_count());
}

void c_tag_resource_cache_stoler::dispose(void)
{
    for (long index = 0; index < m_memory_users.get_count(); index++)
    {
        s_stolen_memory_user const * memory_user = get_stolen_memory_user(index);
        assert_tag_debug_untracked_jul_11_2011(33, !memory_user->pointer);
    }
}

void c_tag_resource_cache_stoler::initialize_for_new_map(void)
{
}

void c_tag_resource_cache_stoler::dispose_from_old_map(void)
{
    for (long index = 0; index < m_memory_users.get_count(); index++)
    {
        s_stolen_memory_user * memory_user = get_stolen_memory_user_mutable(index);
        assert_tag_debug_untracked_jul_11_2011(51, !memory_user->pointer);
        memory_user->pending = false;
    }
}

void c_tag_resource_cache_stoler::advance_age(void)
{
    m_age++;
}

void c_tag_resource_cache_stoler::hint_pending_steal(enum e_optional_cache_user user, unsigned long size)
{
    s_stolen_memory_user * memory_user = get_stolen_memory_user_mutable(user);
    if (!memory_user->pinned || memory_user->pointer == NULL)
    {
        if (!memory_user->pending)
        {
            memory_user->pending = true;
        }
        memory_user->age = m_age;
        memory_user->size = size;
    }
}

long c_tag_resource_cache_stoler::get_stolen_block_count(void) const
{
    return m_memory_users.get_count();
}

bool c_tag_resource_cache_stoler::stolen_block_pending(long index) const
{
    s_stolen_memory_user const * memory_user = get_stolen_memory_user(index);
    return memory_user->pending;
}

bool c_tag_resource_cache_stoler::stolen_block_pinned(long index) const
{
    s_stolen_memory_user const * memory_user = get_stolen_memory_user(index);
    return memory_user->pinned;
}

bool c_tag_resource_cache_stoler::stolen_block_can_reclaim(long index) const
{
    s_stolen_memory_user const * memory_user = get_stolen_memory_user(index);
    return memory_user->pointer != NULL
        && !memory_user->pinned
        && (!memory_user->pending || static_cast<unsigned long>(m_age - memory_user->age) > 2);
}

bool c_tag_resource_cache_stoler::stolen_block_has_memory(long index) const
{
    s_stolen_memory_user const * memory_user = get_stolen_memory_user(index);
    return memory_user->pointer != NULL;
}

unsigned long c_tag_resource_cache_stoler::get_stolen_block_size(long index) const
{
    s_stolen_memory_user const * memory_user = get_stolen_memory_user(index);
    assert_tag_debug_untracked_jul_11_2011(129, memory_user->pending || memory_user->pinned || memory_user->pointer);
    return memory_user->size;
}

void c_tag_resource_cache_stoler::set_stolen_block_memory(long index, void * pointer)
{
    s_stolen_memory_user * memory_user = get_stolen_memory_user_mutable(index);
    assert_tag_debug_untracked_jul_11_2011(140, memory_user->pending || memory_user->pinned);
    assert_tag_debug_untracked_jul_11_2011(141, memory_user->pointer==NULL);
    memory_user->pointer = pointer;
}

void * c_tag_resource_cache_stoler::get_stolen_block_memory(long index) const
{
    s_stolen_memory_user const * memory_user = get_stolen_memory_user(index);
    assert_tag_debug_untracked_jul_11_2011(153, memory_user->pointer);
    return memory_user->pointer;
}

void c_tag_resource_cache_stoler::clear_stolen_block_memory(long index)
{
    s_stolen_memory_user * memory_user = get_stolen_memory_user_mutable(index);
    assert_tag_debug_untracked_jul_11_2011(163, !memory_user->pinned);
    assert_tag_debug_untracked_jul_11_2011(164, memory_user->pointer);
    memory_user->pointer = NULL;
    memory_user->pending = false;
    memory_user->size = 0;
}

void c_tag_resource_cache_stoler::terminate_block(long index)
{
    s_stolen_memory_user const * memory_user = get_stolen_memory_user(index);
    assert_tag_debug_untracked_jul_11_2011(178, memory_user->pinned);
    assert_tag_debug_untracked_jul_11_2011(179, memory_user->pointer);
    assert_tag_debug_untracked_jul_11_2011(180, memory_user->callback);
    memory_user->callback->terminate(memory_user->pointer);
}

void c_tag_resource_cache_stoler::pin_stolen_block(long index, class c_optional_cache_user_callback * callback)
{
    s_stolen_memory_user * memory_user = get_stolen_memory_user_mutable(index);
    assert_tag_debug_untracked_jul_11_2011(193, !memory_user->pinned);
    assert_tag_debug_untracked_jul_11_2011(194, memory_user->pointer!=NULL);
    assert_tag_debug_untracked_jul_11_2011(195, memory_user->callback==NULL);
    memory_user->callback = callback;
    memory_user->pinned = true;
    memory_user->pending = false;
}

void c_tag_resource_cache_stoler::unpin_stolen_block(long index)
{
    s_stolen_memory_user * memory_user = get_stolen_memory_user_mutable(index);
    assert_tag_debug_untracked_jul_11_2011(209, memory_user->pinned);
    memory_user->callback = NULL;
    memory_user->pinned = false;
}

void c_tag_resource_cache_stoler::update_spam(void)
{
    if (m_spam_initialized)
    {
        for (long index = 0; index < get_stolen_block_count(); index++)
        {
            status_line_printf(
                &m_status_lines[index],
                "%s %s (%.2f kB)",
                get_stolen_block_name(index),
                get_stolen_block_status(index),
                try_to_get_stolen_block_size(index) / 1024.0f);
        }
    }
}

/* ---------- private code */

char const * c_tag_resource_cache_stoler::get_stolen_block_name(long index) const
{
    return optional_cache_user_get_name(static_cast<enum e_optional_cache_user>(index));
}

char const * c_tag_resource_cache_stoler::get_stolen_block_status(long index) const
{
    s_stolen_memory_user const * memory_user = get_stolen_memory_user(index);
    return memory_user->pinned
        ? "pinned"
        : (memory_user->pending
            ? (memory_user->pointer ? "available" : "pending")
            : (memory_user->pointer ? "unused" : "idle"));
}

unsigned long c_tag_resource_cache_stoler::try_to_get_stolen_block_size(long index) const
{
    s_stolen_memory_user const * memory_user = get_stolen_memory_user(index);
    return memory_user->pointer ? memory_user->size : 0;
}

c_tag_resource_cache_stoler::s_stolen_memory_user * c_tag_resource_cache_stoler::get_stolen_memory_user_mutable(long index)
{
    return &m_memory_users[index];
}

c_tag_resource_cache_stoler::s_stolen_memory_user const * c_tag_resource_cache_stoler::get_stolen_memory_user(long index) const
{
    return &m_memory_users[index];
}
