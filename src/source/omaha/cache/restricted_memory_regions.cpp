/* ---------- headers */

#include "omaha\cache\restricted_memory_regions.h"
#include "core\corelib\cseries\cseries_asserts.h"
#include "omaha\cseries\cseries.h"

#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\cache\\restricted_memory_regions.cpp"

/* ---------- globals */

c_restricted_memory g_restricted_regions[k_total_restricted_memory_regions];
char const * g_restricted_region_names[k_total_restricted_memory_regions] =
{
    "game_state_header_region",
    "game_state_update_region",
    "game_state_audio_region",
    "game_state_render_region",
    "game_state_shared_region",
    "game_state_update_film_persisted_region",
    "global_render_data_region",
    "global_shared_data_region",
    "global_audio_data_region",
};

__declspec(thread) bool g_restricted_alias[k_total_restricted_memory_regions];
__declspec(thread) void * g_restricted_address[k_total_restricted_memory_regions];

/* ---------- public code */

char const * restricted_region_get_name(long index)
{
    assert_tag_debug_untracked_jul_11_2011(29, index>=0 && index<k_total_restricted_memory_regions);
    return g_restricted_region_names[index];
}

void restricted_memory_set_base_address(long index, void * address)
{
    assert_tag_debug_untracked_jul_11_2011(40, index>=0 && index<k_total_restricted_memory_regions);
    g_restricted_address[index] = address;
}

void * restricted_memory_get_address(long index, unsigned long offset)
{
    assert_tag_debug_untracked_jul_11_2011(46, index>=0 && index<k_total_restricted_memory_regions);
    void * address = g_restricted_address[index];
    assert_tag_debug_untracked_jul_11_2011(48, address != NULL);
    assert_tag_debug_untracked_jul_11_2011(49, offset < g_restricted_regions[index].subsection_size());
    return static_cast<unsigned char *>(address) + offset;
}

bool restricted_region_valid(long index)
{
    assert_tag_debug_untracked_jul_11_2011(56, index>=0 && index<k_total_restricted_memory_regions);
    return g_restricted_regions[index].initialized();
}

bool c_restricted_memory::initialized(void) const
{
    return m_initialized;
}

bool restricted_region_locked_for_current_thread(long index)
{
    assert_tag_debug_untracked_jul_11_2011(63, index>=0 && index<k_total_restricted_memory_regions);
    assert_tag_debug_untracked_jul_11_2011(64, g_restricted_regions[index].initialized());
    return g_restricted_address[index] != NULL;
}

bool restricted_region_primary_locked_for_current_thread(long index)
{
    assert_tag_debug_untracked_jul_11_2011(71, index>=0 && index<k_total_restricted_memory_regions);
    assert_tag_debug_untracked_jul_11_2011(72, g_restricted_regions[index].initialized());
    return g_restricted_address[index] != NULL && !g_restricted_regions[index].mirror_locked_for_current_thread();
}

bool restricted_region_mirror_locked_for_current_thread(long index)
{
    assert_tag_debug_untracked_jul_11_2011(79, index>=0 && index<k_total_restricted_memory_regions);
    assert_tag_debug_untracked_jul_11_2011(80, g_restricted_regions[index].initialized());
    return g_restricted_regions[index].mirror_locked_for_current_thread();
}

bool restricted_region_aliased_for_current_thread(long index)
{
    assert_tag_debug_untracked_jul_11_2011(87, index>=0 && index<k_total_restricted_memory_regions);
    assert_tag_debug_untracked_jul_11_2011(88, g_restricted_regions[index].initialized());
    return g_restricted_address[index] != NULL && g_restricted_alias[index] == true;
}

void restricted_region_create(long index, c_restricted_section * primary_section, e_critical_sections critical_section, c_restricted_memory_callbacks * callbacks)
{
    assert_tag_debug_untracked_jul_11_2011(99, index>=0 && index<k_total_restricted_memory_regions);
    g_restricted_regions[index].initialize(index, primary_section, critical_section, callbacks);
}

void restricted_region_add_mirror(long index, c_restricted_section * mirror_section)
{
    assert_tag_debug_untracked_jul_11_2011(107, index>=0 && index<k_total_restricted_memory_regions);
    g_restricted_regions[index].add_mirror(mirror_section);
}

void restricted_region_destroy(long index)
{
    assert_tag_debug_untracked_jul_11_2011(114, index>=0 && index<k_total_restricted_memory_regions);
    g_restricted_regions[index].destroy();
}

unsigned int restricted_region_get_total_size(long index)
{
    assert_tag_debug_untracked_jul_11_2011(121, index>=0 && index<k_total_restricted_memory_regions);
    return g_restricted_regions[index].total_size();
}

unsigned int restricted_region_get_sector_size(long index)
{
    assert_tag_debug_untracked_jul_11_2011(128, index>=0 && index<k_total_restricted_memory_regions);
    return g_restricted_regions[index].subsection_size();
}

long restricted_region_get_mirror_count(long index)
{
    assert_tag_debug_untracked_jul_11_2011(135, index>=0 && index<k_total_restricted_memory_regions);
    return g_restricted_regions[index].mirror_count();
}

bool restricted_region_publish_to_mirror(long index)
{
    assert_tag_debug_untracked_jul_11_2011(142, index>=0 && index<k_total_restricted_memory_regions);
    return g_restricted_regions[index].mirror_contents(false);
}

bool restricted_region_publish_to_mirror_blocking(long index)
{
    assert_tag_debug_untracked_jul_11_2011(149, index>=0 && index<k_total_restricted_memory_regions);
    return g_restricted_regions[index].mirror_contents(true);
}

void restricted_region_reset_mirrors(long index)
{
    assert_tag_debug_untracked_jul_11_2011(156, index>=0 && index<k_total_restricted_memory_regions);
    g_restricted_regions[index].reset_mirrors();
}

long restricted_region_add_member(long index, char const * name, char const * file, unsigned int allocation, long alignment_bits, void (* tls_update_callback)(void *), void (* primary_update_callback)(void *), void (* mirror_update_callback)(void *))
{
    assert_tag_debug_untracked_jul_11_2011(170, allocation);
    assert_tag_debug_untracked_jul_11_2011(171, tls_update_callback);
    assert_tag_debug_untracked_jul_11_2011(172, alignment_bits>=0 && alignment_bits< 8);
    assert_tag_debug_untracked_jul_11_2011(173, index>=0 && index<k_total_restricted_memory_regions);
    long member_index = g_restricted_regions[index].add_member(name, file, allocation, alignment_bits, tls_update_callback, primary_update_callback, mirror_update_callback);
    assert_tag_debug_untracked_jul_11_2011(175, member_index != NONE);
    void * address = restricted_region_get_member_address(index, member_index);
    assert_tag_debug_untracked_jul_11_2011(178, align_pointer(address, alignment_bits) == address);
    tls_update_callback(address);
    return member_index;
}

void restricted_region_free_member(long index, long member_index)
{
    assert_tag_debug_untracked_jul_11_2011(188, index>=0 && index<k_total_restricted_memory_regions);
    g_restricted_regions[index].free_member(member_index);
}

unsigned long restricted_region_get_member_offset(long index, long member_index)
{
    assert_tag_debug_untracked_jul_11_2011(194, index>=0 && index<k_total_restricted_memory_regions);
    return g_restricted_regions[index].get_member_offset(member_index);
}

void * restricted_region_get_member_address(long index, long member_index)
{
    assert_tag_debug_untracked_jul_11_2011(200, index>=0 && index<k_total_restricted_memory_regions);
    void * address = g_restricted_address[index];
    assert_tag_debug_untracked_jul_11_2011(202, address != NULL);
    unsigned long offset = g_restricted_regions[index].get_member_offset(member_index);
    return static_cast<unsigned char *>(address) + offset;
}

void restricted_region_clear_membership(long index)
{
    assert_tag_debug_untracked_jul_11_2011(210, index>=0 && index<k_total_restricted_memory_regions);
    g_restricted_regions[index].clear_membership();
}

void restricted_region_lock_primary(long index)
{
    assert_tag_debug_untracked_jul_11_2011(217, index>=0 && index<k_total_restricted_memory_regions);
    void * base_address = g_restricted_regions[index].lock_primary();
    assert_tag_debug_untracked_jul_11_2011(221, base_address);
    assert_tag_debug_untracked_jul_11_2011(223, g_restricted_address[index] == NULL);
    g_restricted_address[index] = base_address;
}

bool restricted_region_try_and_lock_primary(long index)
{
    assert_tag_debug_untracked_jul_11_2011(230, index>=0 && index<k_total_restricted_memory_regions);
    void * address = g_restricted_regions[index].try_and_lock_primary();
    assert_tag_debug_untracked_jul_11_2011(235, g_restricted_address[index] == NULL);
    g_restricted_address[index] = address;
    return address != NULL;
}

void restricted_region_lock_primary_read_only(long index)
{
    assert_tag_debug_untracked_jul_11_2011(244, index>=0 && index<k_total_restricted_memory_regions);
    void * base_address = g_restricted_regions[index].lock_primary_read_only();
    assert_tag_debug_untracked_jul_11_2011(248, base_address);
    assert_tag_debug_untracked_jul_11_2011(250, g_restricted_address[index] == NULL);
    g_restricted_address[index] = base_address;
}

bool restricted_region_try_and_lock_primary_read_only(long index)
{
    assert_tag_debug_untracked_jul_11_2011(257, index>=0 && index<k_total_restricted_memory_regions);
    void * address = g_restricted_regions[index].try_and_lock_primary_read_only();
    assert_tag_debug_untracked_jul_11_2011(262, g_restricted_address[index] == NULL);
    g_restricted_address[index] = address;
    return address != NULL;
}

void restricted_region_unlock_primary_read_only(long index)
{
    assert_tag_debug_untracked_jul_11_2011(271, index>=0 && index<k_total_restricted_memory_regions);
    assert_tag_debug_untracked_jul_11_2011(272, g_restricted_address[index] != NULL);
    g_restricted_address[index] = NULL;
    g_restricted_regions[index].unlock_primary_read_only();
}

bool restricted_region_lock_mirror(long index)
{
    assert_tag_debug_untracked_jul_11_2011(282, index>=0 && index<k_total_restricted_memory_regions);
    void * address = g_restricted_regions[index].lock_mirror();
    assert_tag_debug_untracked_jul_11_2011(287, g_restricted_address[index] == NULL);
    g_restricted_address[index] = address;
    return address != NULL;
}

bool restricted_region_try_and_lock_mirror(long index)
{
    assert_tag_debug_untracked_jul_11_2011(296, index>=0 && index<k_total_restricted_memory_regions);
    void * address = g_restricted_regions[index].try_and_lock_mirror();
    assert_tag_debug_untracked_jul_11_2011(301, g_restricted_address[index] == NULL);
    g_restricted_address[index] = address;
    return address != NULL;
}

void restricted_region_unlock_primary(long index)
{
    assert_tag_debug_untracked_jul_11_2011(310, index>=0 && index<k_total_restricted_memory_regions);
    assert_tag_debug_untracked_jul_11_2011(311, g_restricted_address[index] != NULL);
    g_restricted_address[index] = NULL;
    g_restricted_regions[index].unlock_primary();
}

void restricted_region_allow_mirror_aliasing(long index)
{
    assert_tag_debug_untracked_jul_11_2011(321, index>=0 && index<k_total_restricted_memory_regions);
    assert_tag_debug_untracked_jul_11_2011(322, g_restricted_address[index] != NULL);
    g_restricted_regions[index].allow_aliasing();
}

void restricted_region_block_mirror_aliasing(long index)
{
    assert_tag_debug_untracked_jul_11_2011(332, index>=0 && index<k_total_restricted_memory_regions);
    assert_tag_debug_untracked_jul_11_2011(333, g_restricted_address[index] != NULL);
    g_restricted_regions[index].block_aliasing();
}

void restricted_region_unlock_mirror(long index)
{
    assert_tag_debug_untracked_jul_11_2011(343, index>=0 && index<k_total_restricted_memory_regions);
    assert_tag_debug_untracked_jul_11_2011(344, g_restricted_address[index] != NULL);
    g_restricted_address[index] = NULL;
    g_restricted_regions[index].unlock_mirror();
}

bool restricted_region_lock_mirror_read_only(long index)
{
    assert_tag_debug_untracked_jul_11_2011(354, index>=0 && index<k_total_restricted_memory_regions);
    void * address = g_restricted_regions[index].lock_mirror_read_only();
    assert_tag_debug_untracked_jul_11_2011(359, g_restricted_address[index] == NULL);
    g_restricted_address[index] = address;
    return address != NULL;
}

bool restricted_region_try_and_lock_mirror_read_only(long index)
{
    assert_tag_debug_untracked_jul_11_2011(368, index>=0 && index<k_total_restricted_memory_regions);
    void * address = g_restricted_regions[index].try_and_lock_mirror_read_only();
    assert_tag_debug_untracked_jul_11_2011(373, g_restricted_address[index] == NULL);
    g_restricted_address[index] = address;
    return address != NULL;
}

void restricted_region_unlock_mirror_read_only(long index)
{
    assert_tag_debug_untracked_jul_11_2011(382, index>=0 && index<k_total_restricted_memory_regions);
    assert_tag_debug_untracked_jul_11_2011(383, g_restricted_address[index] != NULL);
    g_restricted_address[index] = NULL;
    g_restricted_regions[index].unlock_mirror_read_only();
}

void restricted_region_handle_gamestate_load(long index)
{
    assert_tag_debug_untracked_jul_11_2011(414, index>=0 && index<k_total_restricted_memory_regions);
    g_restricted_regions[index].handle_gamestate_load();
}

bool restricted_region_validate_address(long index, void const * address)
{
    assert_tag_debug_untracked_jul_11_2011(424, index>=0 && index<k_total_restricted_memory_regions);
    bool valid = false;
    if (g_restricted_address[index] != NULL)
    {
        void * base_address = g_restricted_address[index];
        void * end_address = static_cast<unsigned char *>(base_address) + g_restricted_regions[index].subsection_size();
        valid = address >= base_address && address < end_address;
    }
    return valid;
}

long restricted_region_find_address(void const * address)
{
    long region_index = NONE;
    for (long index = 0; region_index == NONE && index < k_total_restricted_memory_regions; ++index)
    {
        if (restricted_region_validate_address(index, address))
        {
            region_index = index;
        }
    }
    return region_index;
}

void restricted_region_handle_crash_of_current_thread(void)
{
    for (long index = 0; index < k_total_restricted_memory_regions; ++index)
    {
        g_restricted_address[index] = NULL;
        if (g_restricted_regions[index].initialized())
        {
            g_restricted_regions[index].handle_crash_of_current_thread();
        }
    }
}

bool restricted_region_wait_for_available_mirror(long index, unsigned long timeout_ms)
{
    assert_tag_debug_untracked_jul_11_2011(472, index>=0 && index<k_total_restricted_memory_regions);
    return g_restricted_regions[index].wait_for_available_mirror(timeout_ms);
}

bool restricted_region_wait_for_new_write_mirror(long index, unsigned long timeout_ms)
{
    assert_tag_debug_untracked_jul_11_2011(480, index>=0 && index<k_total_restricted_memory_regions);
    return g_restricted_regions[index].wait_for_new_write_mirror(timeout_ms);
}

void restricted_region_begin_primary_aliasing(long index)
{
    assert_tag_debug_untracked_jul_11_2011(487, index>=0 && index<k_total_restricted_memory_regions);
    assert_tag_debug_untracked_jul_11_2011(488, g_restricted_address[index] != NULL);
    g_restricted_regions[index].begin_primary_aliasing();
}

void restricted_region_begin_aliasing_unprotected(long index)
{
    assert_tag_debug_untracked_jul_11_2011(496, index>=0 && index<k_total_restricted_memory_regions);
    assert_tag_debug_untracked_jul_11_2011(497, g_restricted_address[index] != NULL);
    g_restricted_regions[index].begin_aliasing_unprotected();
}

void restricted_region_end_primary_aliasing(long index)
{
    assert_tag_debug_untracked_jul_11_2011(505, index>=0 && index<k_total_restricted_memory_regions);
    assert_tag_debug_untracked_jul_11_2011(506, g_restricted_address[index] != NULL);
    g_restricted_regions[index].end_primary_aliasing();
}

void restricted_region_add_primary_alias(long index)
{
    assert_tag_debug_untracked_jul_11_2011(514, index>=0 && index<k_total_restricted_memory_regions);
    assert_tag_debug_untracked_jul_11_2011(515, g_restricted_address[index] == NULL);
    g_restricted_address[index] = g_restricted_regions[index].add_primary_alias();
    g_restricted_alias[index] = true;
}

void restricted_region_remove_primary_alias(long index)
{
    assert_tag_debug_untracked_jul_11_2011(524, index>=0 && index<k_total_restricted_memory_regions);
    assert_tag_debug_untracked_jul_11_2011(525, restricted_region_aliased_for_current_thread(index));
    g_restricted_regions[index].remove_primary_alias();
    g_restricted_address[index] = NULL;
    g_restricted_alias[index] = false;
}

void restricted_region_begin_mirror_aliasing(long index)
{
    assert_tag_debug_untracked_jul_11_2011(535, index>=0 && index<k_total_restricted_memory_regions);
    assert_tag_debug_untracked_jul_11_2011(536, g_restricted_address[index] != NULL);
    g_restricted_regions[index].begin_mirror_aliasing();
}

void restricted_region_begin_mirror_aliasing_unprotected(long index)
{
    assert_tag_debug_untracked_jul_11_2011(544, index>=0 && index<k_total_restricted_memory_regions);
    assert_tag_debug_untracked_jul_11_2011(545, g_restricted_address[index] != NULL);
    g_restricted_regions[index].begin_mirror_aliasing_unprotected();
}

void restricted_region_end_mirror_aliasing(long index)
{
    assert_tag_debug_untracked_jul_11_2011(553, index>=0 && index<k_total_restricted_memory_regions);
    assert_tag_debug_untracked_jul_11_2011(554, g_restricted_address[index] != NULL);
    g_restricted_regions[index].end_mirror_aliasing();
}

void restricted_region_add_mirror_alias(long index)
{
    assert_tag_debug_untracked_jul_11_2011(562, index>=0 && index<k_total_restricted_memory_regions);
    assert_tag_debug_untracked_jul_11_2011(563, g_restricted_address[index] == NULL);
    g_restricted_address[index] = g_restricted_regions[index].add_mirror_alias();
    g_restricted_alias[index] = true;
}

void restricted_region_remove_mirror_alias(long index)
{
    assert_tag_debug_untracked_jul_11_2011(572, index>=0 && index<k_total_restricted_memory_regions);
    assert_tag_debug_untracked_jul_11_2011(573, restricted_region_aliased_for_current_thread(index));
    g_restricted_regions[index].remove_mirror_alias();
    g_restricted_address[index] = NULL;
    g_restricted_alias[index] = false;
}
