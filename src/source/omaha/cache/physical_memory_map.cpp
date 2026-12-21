/* ---------- headers */

#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\cache\\physical_memory_map.cpp"

#include <string.h>
#include <xtl.h>

#include "omaha\cache\physical_memory_map.h"
#include "omaha\cseries\cseries_windows_debug.h"
#include "omaha\tag_files\files.h"
#include "core\corelib\config\version.h"
#include "core\corelib\cseries\cseries_asserts.h"
#include "core\corelib\cseries\cseries_events.h"
#include "core\corelib\cseries\cseries_macros.h"
#include "foundation\baselib\memory\debug_memory\debug_memory_allocators.h"
#include "foundation\baselib\memory\debug_memory\debug_memory_globals.h"

typedef unsigned long dword;

extern unsigned long align_up(unsigned long value, long alignment_bits);

/* ---------- constants */

unsigned long const k_tag_cache_alignment_bits = 16;

/* ---------- definitions */

/* ---------- prototypes */

/* ---------- globals */

static unsigned long const k_tag_cache_minimum_physical_address = 0xA0000000UL;
static unsigned long const k_tag_cache_maximum_physical_address = 0xBFC00000UL;

char const * k_physical_memory_dump_filename = "physical_memory.txt";

char const * k_physical_memory_stage_names[k_number_of_memory_stages] =
{
    "initial",
    "game_initialize",
    "resize_initialize",
    "resize_available",
    "map_type_configuration",
    "level_initialize",
    "resize_locked",
    "in_level",
    "temporary_scope",
};

void const * k_tag_cache_minimum_address = reinterpret_cast<void const *>(k_tag_cache_minimum_physical_address);
void const * k_tag_cache_maximum_address = reinterpret_cast<void const *>(k_tag_cache_maximum_physical_address);

s_physical_memory_globals physical_memory_globals;

/* ---------- public code */

unsigned long physical_memory_round_up_allocation_size(unsigned long size)
{
    return align_up(size, k_physical_memory_page_size_bits);
}

s_physical_memory_stage * physical_memory_get_current_stage(void)
{
    return &physical_memory_globals.memory_stages[physical_memory_globals.current_stage];
}

bool is_physical_memory_address(void const volatile * address)
{
    return reinterpret_cast<unsigned long>(address) >= 0xA0000000UL && reinterpret_cast<unsigned long>(address) <= 0xFFFFFFFFUL;
}

unsigned long physical_memory_get_page_size(void const volatile * address)
{
    return XMemGetPageSize(const_cast<void *>(address));
}

unsigned long physical_address_get_page_size(unsigned long address)
{
    return XMemGetPageSize(reinterpret_cast<void *>(address));
}

unsigned long physical_memory_align_up_to_next_page_address(unsigned long address)
{
    unsigned long mask = XMemGetPageSize(reinterpret_cast<void *>(address)) - 1;
    return (address + mask) & ~mask;
}

unsigned long physical_memory_align_down_to_previous_page_address(unsigned long address)
{
    unsigned long mask = XMemGetPageSize(reinterpret_cast<void *>(address)) - 1;
    return address & ~mask;
}

unsigned long physical_memory_get_broken_memory_offset(void)
{
    return k_physical_memory_broken_memory_offset;
}

unsigned long physical_memory_get_hardware_address(unsigned long physical_address)
{
    unsigned long hardware_address = physical_address & k_physical_memory_hardware_address_mask;
    if (IN_RANGE_INCLUSIVE(physical_address, 0xE0000000UL, 0xFFFFFFFFUL))
    {
        hardware_address += k_physical_memory_broken_memory_offset;
    }
    assert_tag_debug_untracked_jul_11_2011(500, hardware_address==GPU_CONVERT_CPU_TO_GPU_ADDRESS((void*)physical_address));
    return hardware_address;
}

void * physical_memory_from_hardware_address(unsigned long hardware_address, unsigned long base_cpu_address)
{
    assert_tag_debug_untracked_jul_11_2011(509, (base_cpu_address&k_physical_memory_valid_physical_base_address_mask)==base_cpu_address);
    unsigned long physical_address =
        hardware_address + base_cpu_address - ((base_cpu_address == 0xE0000000UL) ? k_physical_memory_broken_memory_offset : 0);
    assert_tag_debug_untracked_jul_11_2011(512, physical_memory_get_hardware_address(physical_address)==hardware_address);
    return reinterpret_cast<void *>(physical_address);
}

void physical_memory_query_bounds(unsigned long physical_memory_base_address, unsigned long maximum_address, unsigned long * out_base_address, unsigned long * out_end_address)
{
    unsigned long alignment = 4;
    unsigned long actual_physical_page_size = XMemGetPageSize(reinterpret_cast<void *>(maximum_address));
    assert_tag_debug_untracked_jul_11_2011(527, actual_physical_page_size==XMemGetPageSize((void *)physical_memory_base_address));

    unsigned long region_len = 0;
    unsigned long aligned_addr = 0;

    unsigned long end_pg_idx = maximum_address / actual_physical_page_size;
    unsigned long bot_page_num = physical_memory_base_address / actual_physical_page_size;
    unsigned long rem_iter_cnt = end_pg_idx - bot_page_num;
    while (rem_iter_cnt > 0)
    {
        unsigned long probe_step = rem_iter_cnt / 2;
        unsigned long probe_mid = bot_page_num + probe_step;
        unsigned long alloc_base = probe_mid * actual_physical_page_size;
        unsigned long alloc_size = (end_pg_idx - probe_mid) * actual_physical_page_size;
        void * probe_blk = physical_memory_system_malloc(alloc_size, reinterpret_cast<void *>(alloc_base), alignment);
        if (probe_blk != NULL)
        {
            physical_memory_system_free(probe_blk);
        }
        if (false)
        {
            output_debug("grow down:    %p, %08x, %08x", probe_blk, alloc_base, alloc_size);
        }
        if (probe_blk == NULL)
        {
            bot_page_num = probe_mid + 1;
            rem_iter_cnt -= probe_step + 1;
        }
        else
        {
            rem_iter_cnt = probe_step;
        }
    }

    aligned_addr = bot_page_num * actual_physical_page_size;
    if (false)
    {
        output_debug("expand down: %p, %08x", aligned_addr, region_len);
    }

    {
        unsigned long upper_max_page = 0x20000000UL / actual_physical_page_size;
        unsigned long hi_cur_page = region_len / actual_physical_page_size;
        unsigned long up_range_count = upper_max_page - hi_cur_page;
        while (up_range_count > 0)
        {
            unsigned long step_half = up_range_count / 2;
            unsigned long up_mid_page = hi_cur_page + step_half;
            unsigned long hi_alloc_sz = up_mid_page * actual_physical_page_size;
            void * hi_block_ptr = physical_memory_system_malloc(hi_alloc_sz, reinterpret_cast<void *>(aligned_addr), alignment);
            if (hi_block_ptr != NULL)
            {
                physical_memory_system_free(hi_block_ptr);
            }
            if (false)
            {
                output_debug("grow up:    %p, %08x, %08x", hi_block_ptr, aligned_addr, hi_alloc_sz);
            }
            if (hi_block_ptr != NULL)
            {
                hi_cur_page = up_mid_page + 1;
                up_range_count -= step_half + 1;
            }
            else
            {
                up_range_count = step_half;
            }
        }

        region_len = MAX(hi_cur_page - 1, region_len / actual_physical_page_size) * actual_physical_page_size;
        if (false)
        {
            output_debug("grow up: %p, %08x", aligned_addr, region_len);
        }
    }

    {
        void * test = physical_memory_system_malloc(region_len, reinterpret_cast<void *>(aligned_addr), alignment);
        assert_tag_debug_untracked_jul_11_2011(617, test);
        if (test != NULL)
        {
            physical_memory_system_free(test);
            test = NULL;
        }
    }

    *out_base_address = aligned_addr;
    *out_end_address = aligned_addr + region_len;
}

unsigned long physical_address_get_page_address(unsigned long base_address, unsigned long page_index)
{
    unsigned long page_address = base_address + page_index * physical_address_get_page_size(base_address);
    assert_tag_debug_untracked_jul_11_2011(636, physical_address_get_page_size(page_address)==physical_address_get_page_size(base_address));
    return page_address;
}

void physical_memory_compute_allocation_bounds(void ** out_base_address, unsigned long * out_allocation_size)
{
    assert_tag_debug_untracked_jul_11_2011(644, out_base_address);
    assert_tag_debug_untracked_jul_11_2011(645, out_allocation_size);

    unsigned long end_addr;
    unsigned long region_base;
    physical_memory_query_bounds(0xA0000000UL, 0xBFC00000UL, &region_base, &end_addr);

    region_base = region_base;
    end_addr = end_addr;

    if (end_addr - region_base >= 0x03730000UL)
    {
        *out_allocation_size = 0x03730000UL;
        *out_base_address = reinterpret_cast<void *>(region_base);
    }
    else
    {
        *out_allocation_size = 0;
        *out_base_address = NULL;
    }
}

void physical_memory_initialize(void)
{
    void * base_address;
    unsigned long allocation_size;
    physical_memory_compute_allocation_bounds(&base_address, &allocation_size);
    assert_tag_debug_untracked_jul_11_2011(693, ((dword)base_address&k_physical_memory_page_mask)==0);
    assert_tag_debug_untracked_jul_11_2011(694, (allocation_size&k_physical_memory_page_mask)==0);

    void * result = physical_memory_system_malloc(allocation_size, base_address, PAGE_READONLY);
    assert_tag_debug_untracked_jul_11_2011(701, result==(void *)base_address);
    assert_tag_debug_untracked_jul_11_2011(702, ((dword)result & ~k_physical_memory_hardware_address_mask)==k_physical_memory_allocation_or);
    vassert_tag_debug_untracked_jul_11_2011(715, result != NULL, "initial physical allocation failed");

    debug_pretrack_nonheap_alloc_static(result, XPhysicalSize(result));
    memset(&physical_memory_globals, 0, sizeof(physical_memory_globals));
    physical_memory_globals.no_mans_land = 1;
    physical_memory_globals.current_stage = _memory_stage_initial;
    physical_memory_globals.base_address = reinterpret_cast<unsigned long>(result) & k_physical_memory_hardware_address_mask;
    physical_memory_globals.end_address = physical_memory_globals.base_address + allocation_size;
    physical_memory_globals.temporary_memory_stage_active = false;

    s_physical_memory_stage * first_stage = &physical_memory_globals.memory_stages[0];
    assert_tag_debug_untracked_jul_11_2011(731, physical_memory_globals.current_stage==0);
    first_stage->low_address = physical_memory_globals.base_address;
    first_stage->high_address = physical_memory_globals.end_address;
    first_stage->next_available_zero_allocation = physical_memory_globals.no_mans_land;
    first_stage->allocation_count = 0;
    first_stage->high_allocation_count = 0;
    first_stage->total_allocated_padding = 0;
}

void physical_memory_register_allocation(void)
{
    debug_track_nonheap_alloc(
        physical_memory_map_physical_address(physical_memory_globals.base_address),
        XPhysicalSize(physical_memory_map_physical_address(physical_memory_globals.base_address)),
        static_cast<e_debug_memory_flags>(5),
        __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__,
        759,
        NONE,
        "available physical memory map",
        NULL,
        NULL);
}

void physical_memory_dispose(void)
{
    memset(&physical_memory_globals, 0, sizeof(physical_memory_globals));
    physical_memory_system_free(physical_memory_map_physical_address(physical_memory_globals.base_address));
    debug_track_nonheap_free(physical_memory_map_physical_address(physical_memory_globals.base_address), __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 767);
}

void physical_memory_resize_region_initialize(void)
{
    physical_memory_stage_push(_memory_stage_resize_initialize);
    physical_memory_stage_push(_memory_stage_resize_available);
}

void physical_memory_resize_region_dispose(void)
{
    physical_memory_stage_pop(_memory_stage_resize_available);
    physical_memory_stage_pop(_memory_stage_resize_initialize);
}

c_basic_buffer<void> physical_memory_resize_region_lock(void)
{
    s_physical_memory_stage * current_stage = physical_memory_get_current_stage();
    current_stage->resize_region_locked = true;
    physical_memory_stage_push(_memory_stage_resize_locked);
    c_basic_buffer<void> resize_region = physical_memory_get_free_memory_region();
    void * gobble = _physical_memory_malloc(_memory_stage_resize_locked, "resize region locked", resize_region.size(), 10, __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 821);
    assert_tag_debug_untracked_jul_11_2011(823, gobble==resize_region.begin());
    assert_tag_debug_untracked_jul_11_2011(824, physical_memory_get_remaining()==0);
    return resize_region;
}

c_basic_buffer<void> physical_memory_get_free_memory_region(void)
{
    s_physical_memory_stage * current_stage = physical_memory_get_current_stage();
    c_basic_buffer<void> free_region(
        physical_memory_map_physical_address(current_stage->low_address),
        physical_memory_map_physical_address(current_stage->high_address));
    return free_region;
}

void physical_memory_resize_region_unlock(c_basic_buffer<void> resize_region)
{
    physical_memory_free(resize_region.begin());
    physical_memory_stage_pop(_memory_stage_resize_locked);
}

void physical_memory_stage_push_internal(memory_stage new_stage)
{
    physical_memory_globals.memory_stages[new_stage] = physical_memory_globals.memory_stages[physical_memory_globals.current_stage];
    physical_memory_globals.current_stage = new_stage;
    assert_tag_debug_untracked_jul_11_2011(843, (physical_memory_globals.memory_stages[new_stage].low_address&k_physical_memory_page_mask)==0);
    assert_tag_debug_untracked_jul_11_2011(844, (physical_memory_globals.memory_stages[new_stage].high_address&k_physical_memory_page_mask)==0);
}

void physical_memory_stage_pop_internal(memory_stage stage, memory_stage new_stage)
{
    assert_tag_debug_untracked_jul_11_2011(851, stage == physical_memory_globals.current_stage);
    assert_tag_debug_untracked_jul_11_2011(852, stage != _memory_stage_initial);
    assert_tag_debug_untracked_jul_11_2011(854, stage>new_stage);

    bool failed = false;
    s_physical_memory_journal_entry * entry;
    for (entry = physical_memory_get_next_journal_entry(stage, NULL);
        entry != NULL;
        entry = physical_memory_get_next_journal_entry(stage, entry))
    {
        if (assert_is_debugger_present())
        {
            output_debug("%s(%d): physical memory %s length %d allocated", entry->file, entry->line, entry->name.get_string(), entry->length);
        }
        else
        {
            static long event_category = -1;
            s_event_properties properties = { _event_warning, 0, event_category };
            c_event_wrapper event_wrapper(&properties);
            if (event_query(&properties))
            {
                long category = event_wrapper.process("%s(%d): physical memory %s length %d allocated", entry->file, entry->line, entry->name.get_string(), entry->length);
                if (properties.category_index == -1)
                {
                    event_store_category(category, &event_category);
                }
            }
        }
        failed = true;
    }

    vassert_tag_debug_untracked_jul_11_2011(874, !failed, "failed to free physical memory before physical_memory_stage_pop");

    c_basic_buffer<void> old_region = physical_memory_get_free_memory_region();
    physical_memory_globals.current_stage = new_stage;
    {
        c_basic_buffer<void> final_free_region = physical_memory_get_free_memory_region();
        physical_memory_mark_free_memory(old_region, final_free_region);
    }
}

void physical_memory_mark_free_memory(c_basic_buffer<void> previous_free_region, c_basic_buffer<void> new_free_region)
{
    physical_memory_adjust_resize_region(previous_free_region, new_free_region);
}

void physical_memory_adjust_resize_region(c_basic_buffer<void> previous_free_region, c_basic_buffer<void> new_free_region)
{
    if (!previous_free_region.empty())
    {
        debug_track_nonheap_free(previous_free_region.begin(), __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 407);
    }
    if (!new_free_region.empty())
    {
        debug_track_nonheap_alloc(
            new_free_region.begin(),
            new_free_region.size(),
            _debug_memory_none,
            __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__,
            412,
            NONE,
            NULL,
            NULL,
            "available physical memory map");
    }
    memory_stage current_stage = get_overall_current_memory_stage_for_resize_notification_purposes();
}

memory_stage get_overall_current_memory_stage_for_resize_notification_purposes(void)
{
    return physical_memory_globals.temporary_memory_stage_active
        ? physical_memory_globals.saved_stage
        : physical_memory_globals.current_stage;
}

void physical_memory_stage_push(memory_stage stage)
{
    assert_tag_debug_untracked_jul_11_2011(894, !physical_memory_globals.temporary_memory_stage_active);
    assert_tag_debug_untracked_jul_11_2011(895, stage!=_memory_stage_temporary);
    memory_stage new_stage = static_cast<memory_stage>(physical_memory_globals.current_stage + 1);
    assert_tag_debug_untracked_jul_11_2011(899, stage == new_stage);
    physical_memory_stage_push_internal(stage);
}

void physical_memory_stage_pop(memory_stage stage)
{
    assert_tag_debug_untracked_jul_11_2011(908, !physical_memory_globals.temporary_memory_stage_active);
    assert_tag_debug_untracked_jul_11_2011(909, stage!=_memory_stage_temporary);
    assert_tag_debug_untracked_jul_11_2011(911, stage == physical_memory_globals.current_stage);
    assert_tag_debug_untracked_jul_11_2011(912, stage != _memory_stage_initial);
    physical_memory_stage_pop_internal(stage, static_cast<memory_stage>(physical_memory_globals.current_stage - 1));
}

void physical_memory_stage_push_temporary(void)
{
    assert_tag_debug_untracked_jul_11_2011(922, !physical_memory_globals.temporary_memory_stage_active);
    physical_memory_globals.saved_stage = physical_memory_globals.current_stage;
    physical_memory_globals.temporary_memory_stage_active = true;
    physical_memory_stage_push_internal(_memory_stage_temporary);
}

void physical_memory_stage_pop_temporary(void)
{
    assert_tag_debug_untracked_jul_11_2011(943, physical_memory_globals.temporary_memory_stage_active);
    physical_memory_globals.temporary_memory_stage_active = false;
    physical_memory_stage_pop_internal(_memory_stage_temporary, physical_memory_globals.saved_stage);
}

void * _physical_memory_malloc(memory_stage stage, char const * name, long size, unsigned long flags, char const * file, long line)
{
    return _physical_memory_malloc_internal(stage, name, size, k_physical_memory_page_size_bits, flags, file, line);
}

void * _physical_memory_malloc_internal(memory_stage stage, char const * name, long size, long alignment_bits, unsigned long flags, char const * file, long line)
{
    assert_tag_debug_untracked_jul_11_2011(971, stage != _memory_stage_initial);
    assert_tag_debug_untracked_jul_11_2011(972, stage != _memory_stage_in_level);
    assert_tag_debug_untracked_jul_11_2011(973, stage == physical_memory_globals.current_stage);

    void * result = NULL;
    s_physical_memory_stage * current_stage = physical_memory_get_current_stage();
    assert_tag_debug_untracked_jul_11_2011(978, alignment_bits==k_physical_memory_page_size_bits);

    unsigned long aligned_size = physical_memory_round_up_allocation_size(size);
    if (aligned_size > 0)
    {
        c_basic_buffer<void> previous_free_region = physical_memory_get_free_memory_region();
        unsigned long low_address = current_stage->low_address;
        unsigned long high_address = current_stage->high_address;
        unsigned long physical_address = 0;

        bool allocate_from_top = current_stage->resize_region_locked || ((flags & FLAG(2)) != 0);
        if ((flags & FLAG(2)) != 0)
        {
            vassert_tag_debug_untracked_jul_11_2011(995, stage == _memory_stage_level_initialize, "after the game is initialized, we only fixed address allocation at level initialization!");
            vassert_tag_debug_untracked_jul_11_2011(996, current_stage->high_allocation_count == 0, "after the game is initialized, we only support one fixed address allocation!");
        }
        if ((flags & FLAG(3)) != 0)
        {
            assert_tag_debug_untracked_jul_11_2011(1001, size==physical_memory_get_remaining());
            assert_tag_debug_untracked_jul_11_2011(1002, stage==_memory_stage_resize_locked);
        }

        bool alloc_low = !allocate_from_top;
        if (alloc_low)
        {
            unsigned long next_low = low_address + aligned_size;
            if (next_low <= high_address)
            {
                current_stage->low_address = next_low;
                physical_address = low_address;
            }
        }
        else
        {
            unsigned long next_high = high_address - aligned_size;
            if (next_high >= low_address)
            {
                current_stage->high_address = next_high;
                physical_address = next_high;
            }
        }

        if (physical_address == 0)
        {
            physical_memory_dump();
        }
        vassert_tag_debug_untracked_jul_11_2011(1043, physical_address != 0,
            c_string_builder("%s(%d): physical_memory_malloc failed: %s, tried to allocated %d, only %d left",
                file, line, name, aligned_size, high_address - low_address));

        assert_tag_debug_untracked_jul_11_2011(1045, physical_address && (physical_address&k_physical_memory_page_mask)==0);
        if (physical_address != 0)
        {
            result = physical_memory_map_physical_address(physical_address);
        }
        if (result != NULL)
        {
            physical_memory_adjust_resize_region(previous_free_region, physical_memory_get_free_memory_region());
        }
        if (result != NULL)
        {
            DWORD protect = PAGE_READWRITE;
            XPhysicalProtect(result, aligned_size, protect);
        }
        if (result != NULL)
        {
            assert_tag_debug_untracked_jul_11_2011(1072, physical_memory_range_writable(result, size));
            if (allocate_from_top)
            {
                current_stage->high_allocation_count++;
            }
        }
        assert_tag_debug_untracked_jul_11_2011(1080, result != NULL);
    }
    else
    {
        result = reinterpret_cast<void *>(current_stage->next_available_zero_allocation);
        current_stage->next_available_zero_allocation++;
        vassert_tag_debug_untracked_jul_11_2011(1087, current_stage->next_available_zero_allocation - physical_memory_globals.no_mans_land < static_cast<unsigned long>(k_maximum_physical_allocations), "current_stage->next_available_zero_allocation - physical_memory_globals.no_mans_land < k_maximum_physical_allocations");
    }

    if ((flags & FLAG(3)) == 0)
    {
        memory_set_4byte(result, static_cast<long>(0xBEEFBABEUL), aligned_size);
    }

    {
        static long event_category = -1;
        s_event_properties properties = { _event_message, 0, event_category };
        c_event_wrapper event_wrapper(&properties);
        if (event_query(&properties))
        {
            long category = event_wrapper.process(
                "system:physical_memory: stage %s malloc %s %ld%s (alignment %d) at 0x%08X, remaining: %ld (alignment %d)",
                k_physical_memory_stage_names[stage],
                name,
                size,
                ((flags & FLAG(2)) != 0) ? " (fixed)" : "",
                aligned_size - size,
                result,
                physical_memory_get_remaining(),
                current_stage->total_allocated_padding + aligned_size - size);
            if (properties.category_index == -1)
            {
                event_store_category(category, &event_category);
            }
        }
    }

    if (result != NULL)
    {
        current_stage->total_allocated_padding += aligned_size - size;
        physical_memory_record_journal_entry(result, stage, name, size, flags, file, line);
    }
    if (result != NULL)
    {
        current_stage->allocation_count++;
    }

    return result;
}

void memory_set_4byte(void * destination, long value, long length)
{
    long total_words = length / 4;
    long * word_ptr = reinterpret_cast<long *>(destination);
    assert_tag_debug_untracked_jul_11_2011(358, (length % 4) == 0);
    for (long index = 0; index < total_words; index++)
    {
        word_ptr[index] = value;
    }
}

void * _physical_memory_malloc_fixed(memory_stage stage, char const * name, void const * expected_address, long size, unsigned long flags, char const * file, long line)
{
    void * physical_address = _physical_memory_malloc(stage, name, size, flags | FLAG(2), file, line);
    assert_tag_debug_untracked_jul_11_2011(1133, physical_address==expected_address);
    return physical_address;
}

bool physical_memory_can_allocate_fixed_allocations(void)
{
    return physical_memory_globals.current_stage < _memory_stage_in_level;
}

void physical_memory_free(void * address)
{
    s_physical_memory_journal_entry * journal_entry = physical_memory_get_journal_entry(address);
    assert_tag_debug_untracked_jul_11_2011(1150, journal_entry->stage == physical_memory_globals.current_stage);
    if (journal_entry->length > 0)
    {
        XPhysicalProtect(journal_entry->address, journal_entry->length, PAGE_READONLY);
    }
    physical_memory_free_journal_entry(journal_entry);
}

void * physical_memory_map_physical_address(unsigned long physical_address)
{
    assert_tag_debug_untracked_jul_11_2011(1166, (physical_address & k_physical_memory_hardware_address_mask)==physical_address);
    return reinterpret_cast<void *>(physical_address | k_physical_memory_allocation_or);
}

long physical_memory_get_remaining(void)
{
    s_physical_memory_stage * current_stage = physical_memory_get_current_stage();
    unsigned long stage_high = current_stage->high_address;
    unsigned long stage_start = current_stage->low_address;
    long remaining = stage_high - stage_start;
    return remaining;
}

bool physical_memory_range_writable(void * base, long length)
{
    bool writable = true;
    unsigned long rounded_length = physical_memory_round_up_allocation_size(length);
    long page_count = rounded_length / k_physical_memory_page_size;
    for (long page_index = 0; page_index < page_count; page_index++)
    {
        void * page_address = reinterpret_cast<char *>(base) + page_index * k_physical_memory_page_size;
        DWORD protect = XQueryMemoryProtect(page_address);
        writable = writable && ((protect & PAGE_READWRITE) != 0);
        if (!writable)
        {
            long unmapped_flag = 0;
        }
    }
    return writable;
}

void physical_memory_make_range_writeable(void * base, unsigned long length)
{
    unsigned long page_size = physical_memory_get_page_size(base);
    assert_tag_debug_untracked_jul_11_2011(1213, is_physical_memory_address(base));
    vassert_tag_debug_untracked_jul_11_2011(1214, (reinterpret_cast<unsigned long>(base) % page_size) == 0, "physical memory address not aligned to page size");
    vassert_tag_debug_untracked_jul_11_2011(1215, (length % page_size) == 0, "physical memory size not aligned to page size");
    XPhysicalProtect(base, length, PAGE_READWRITE);
}

void physical_memory_make_range_write_combined(void * base, unsigned long length)
{
    unsigned long page_size = physical_memory_get_page_size(base);
    assert_tag_debug_untracked_jul_11_2011(1230, is_physical_memory_address(base));
    vassert_tag_debug_untracked_jul_11_2011(1231, (reinterpret_cast<unsigned long>(base) % page_size) == 0, "physical memory address not aligned to page size");
    vassert_tag_debug_untracked_jul_11_2011(1232, (length % page_size) == 0, "physical memory size not aligned to page size");
    XPhysicalProtect(base, length, PAGE_READWRITE | PAGE_WRITECOMBINE);
    DWORD protection = XQueryMemoryProtect(base);
    assert_tag_debug_untracked_jul_11_2011(1237, length==0 || (protection&PAGE_WRITECOMBINE));
}

void physical_memory_make_range_readonly(void * base, unsigned long length)
{
    unsigned long page_size = physical_memory_get_page_size(base);
    assert_tag_debug_untracked_jul_11_2011(1249, is_physical_memory_address(base));
    vassert_tag_debug_untracked_jul_11_2011(1250, (reinterpret_cast<unsigned long>(base) % page_size) == 0, "physical memory address not aligned to page size");
    vassert_tag_debug_untracked_jul_11_2011(1251, (length % page_size) == 0, "physical memory size not aligned to page size");
    XPhysicalProtect(base, length, PAGE_READONLY);
}

void physical_memory_dump(void)
{
    c_debug_output_path debug_path;
    char const * path = debug_path.get_path(k_physical_memory_dump_filename);
    s_file_reference file;
    unsigned long io_err = 0;

    file_reference_create_from_path(&file, path, false);
    if (file_create(&file) && file_open(&file, 2, &io_err))
    {
        file_printf(&file, "physical memory journal: %s\r\n", version_get_full_string());

        unsigned long prev_low_addr = physical_memory_globals.base_address;
        unsigned long previous_high = physical_memory_globals.end_address;
        long previous_count = 0;

        file_printf(&file, "\r\n");
        file_printf(&file, "% 25s,   % 8s,   % 8s,%9s,%9s,%9s,%4s\r\n",
            "stage name", "low", "high", "free", "low size", "high size", "count");

        long stage_index;
        for (stage_index = 0; stage_index <= physical_memory_globals.current_stage; stage_index++)
        {
            s_physical_memory_stage * stage = &physical_memory_globals.memory_stages[stage_index];
            assert_tag_debug_untracked_jul_11_2011(1288, VALID_INDEX(stage_index, NUMBEROF(k_physical_memory_stage_names)));
            file_printf(&file, "% 25s, 0x%08X, 0x%08X,%9d,%9d,%9d,%4d\r\n",
                k_physical_memory_stage_names[stage_index],
                stage->low_address,
                stage->high_address,
                stage->high_address - stage->low_address,
                stage->low_address - prev_low_addr,
                previous_high - stage->high_address,
                stage->allocation_count - previous_count);
            previous_count = stage->allocation_count;
            prev_low_addr = stage->low_address;
            previous_high = stage->high_address;
        }

        file_printf(&file, "\r\n");
        file_printf(&file, "% 64s,% 25s,   % 8s,   % 8s,%9s,% 60s,% 5s\r\n",
            "name", "stage", "low", "high", "size", "file", "line");

        for (long index = 0; index < static_cast<unsigned long>(k_maximum_physical_allocations); index++)
        {
            s_physical_memory_journal_entry * entry = &physical_memory_globals.journal_entries[index];
            if (entry->address != NULL)
            {
                assert_tag_debug_untracked_jul_11_2011(1311, VALID_INDEX(entry->stage, NUMBEROF(k_physical_memory_stage_names)));
                file_printf(&file, "% 64s,% 25s, 0x%08X, 0x%08X,%9d,% 60s,%5d\r\n",
                    entry->name.get_string(),
                    k_physical_memory_stage_names[entry->stage],
                    entry->address,
                    offset_pointer(entry->address, entry->length),
                    entry->length,
                    entry->file,
                    entry->line);
            }
        }

        file_close(&file);
    }
    else
    {
        static long event_category = -1;
        s_event_properties properties = { _event_error, 0, event_category };
        c_event_wrapper event_wrapper(&properties);
        if (event_query(&properties))
        {
            long category = event_wrapper.process("system:physical_memory: unable to open '%s' for writing", path);
            if (properties.category_index == -1)
            {
                event_store_category(category, &event_category);
            }
        }
    }
}

long physical_memory_get_minidump_count(void)
{
    long count = 0;
    for (long index = 0; index < static_cast<unsigned long>(k_maximum_physical_allocations); index++)
    {
        s_physical_memory_journal_entry * entry = &physical_memory_globals.journal_entries[index];
        if ((entry->flags & FLAG(_debug_memory_zero_bit)) != 0)
        {
            count++;
        }
    }
    return count;
}

void * physical_memory_get_minidump_block(long target_index, unsigned long * out_size)
{
    long current_index = 0;
    void * address = NULL;
    for (long index = 0; index < static_cast<unsigned long>(k_maximum_physical_allocations); index++)
    {
        s_physical_memory_journal_entry * entry = &physical_memory_globals.journal_entries[index];
        if ((entry->flags & FLAG(_debug_memory_zero_bit)) != 0)
        {
            if (current_index == target_index)
            {
                address = entry->address;
                if (out_size != NULL)
                {
                    *out_size = entry->length;
                }
                break;
            }
            current_index++;
        }
    }
    return address;
}

s_physical_memory_journal_entry * physical_memory_get_journal_entry(void const * address)
{
    s_physical_memory_journal_entry * result = NULL;
    long count = k_maximum_physical_allocations;
    for (long index = 0; index < count; index++)
    {
        if (physical_memory_globals.journal_entries[index].address == address)
        {
            result = &physical_memory_globals.journal_entries[index];
            break;
        }
    }
    return result;
}

void physical_memory_free_journal_entry(s_physical_memory_journal_entry * entry)
{
    if ((entry->flags & FLAG(_debug_memory_free_implicitly_on_exit_bit)) == 0)
    {
        debug_track_nonheap_free(entry->address, __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 1408);
    }
    memset(entry, 0, sizeof(*entry));
}

s_physical_memory_journal_entry * physical_memory_get_next_journal_entry(memory_stage stage, s_physical_memory_journal_entry const * previous)
{
    s_physical_memory_journal_entry * result = NULL;
    long count = k_maximum_physical_allocations;
    for (long index = 0; index < count; index++)
    {
        s_physical_memory_journal_entry * entry = &physical_memory_globals.journal_entries[index];
        if (entry > previous && entry->address != NULL && entry->stage == stage)
        {
            result = entry;
            break;
        }
    }
    return result;
}

void physical_memory_record_journal_entry(void * address, memory_stage stage, char const * name, long size, unsigned long flags, char const * file, long line)
{
    s_physical_memory_journal_entry * entry = physical_memory_get_free_journal_entry();
    vassert_tag_debug_untracked_jul_11_2011(1452, entry != NULL, "exceeded k_maximum_physical_allocations");

    entry->address = address;
    entry->file = file;
    entry->flags = flags;
    entry->line = line;
    e_debug_memory_flags nonheap_flags;
    {
        c_static_string<64> name_string(name);
        entry->name = name_string;
    }
    entry->length = size;
    entry->stage = stage;

    if ((flags & FLAG(_debug_memory_free_implicitly_on_exit_bit)) == 0)
    {
        nonheap_flags = static_cast<e_debug_memory_flags>((flags & FLAG(_debug_memory_zero_bit)) == 0);
        debug_track_nonheap_alloc(
            address,
            physical_memory_round_up_allocation_size(size),
            nonheap_flags,
            file,
            line,
            NONE,
            "physical memory allocation",
            k_physical_memory_stage_names[stage],
            name);
    }
}

s_physical_memory_journal_entry * physical_memory_get_free_journal_entry(void)
{
    s_physical_memory_journal_entry * entry = physical_memory_get_journal_entry(NULL);
    return entry;
}

void * physical_memory_system_malloc(unsigned long size, void * expected_address, unsigned long flags)
{
    DWORD alloc_prot = flags;
    ULONG_PTR desired_address = (expected_address == NULL)
        ? MAXULONG_PTR
        : physical_memory_get_hardware_address(reinterpret_cast<unsigned long>(expected_address));
    unsigned long page_size = (expected_address == NULL)
        ? k_physical_memory_page_size
        : physical_memory_get_page_size(expected_address);

    DWORD page_flags = (page_size == 4096)
        ? 0
        : ((page_size == 0x10000)
            ? MEM_LARGE_PAGES
            : ((page_size == 0x1000000) ? MEM_16MB_PAGES : 0));

    void * result = XPhysicalAlloc(size, desired_address, 0, alloc_prot | page_flags);
    assert_tag_debug_untracked_jul_11_2011(1505, result==NULL || expected_address==NULL || result==expected_address);
    return result;
}

void physical_memory_system_free(void * address)
{
    assert_tag_debug_untracked_jul_11_2011(1513, address!=NULL);
    XPhysicalFree(address);
}

void physical_memory_create_resizeable_contiguous_region(c_physical_memory_contiguous_region_listener * region_listener)
{
    assert_tag_debug_untracked_jul_11_2011(1522, region_listener!=NULL);
    assert_tag_debug_untracked_jul_11_2011(1523, physical_memory_globals.resize_region_listener==NULL);
    physical_memory_globals.resize_region_listener = region_listener;
}

void physical_memory_destroy_resizeable_contiguous_region(c_physical_memory_contiguous_region_listener const * region_listener)
{
    assert_tag_debug_untracked_jul_11_2011(1537, physical_memory_globals.resize_region_listener==region_listener);
    physical_memory_globals.resize_region_listener = NULL;
}

void * c_physical_memory_index::allocate_region(unsigned long minimum_region_size, unsigned long desired_region_size, unsigned long * out_actual_region_size)
{
    assert_tag_debug_untracked_jul_11_2011(1586, out_actual_region_size);
    void * region = NULL;
    unsigned long page_start;
    unsigned long actual_pages;
    unsigned long minimum_page_count = get_page_count(minimum_region_size);
    unsigned long desired_page_count = get_page_count(desired_region_size);
    if (allocate_region_pages(minimum_page_count, desired_page_count, &page_start, &actual_pages))
    {
        region = page_index_to_address(page_start);
        *out_actual_region_size = get_region_size(actual_pages);
    }
    return region;
}

bool c_physical_memory_index::grow_region(void * region, unsigned long original_region_size, unsigned long minimum_new_region_size, unsigned long desired_new_region_size, unsigned long * out_actual_region_size)
{
    unsigned long start_page = address_to_page_index(region);
    unsigned long old_page_count = get_page_count(original_region_size);
    unsigned long needed_min_pages = get_page_count(minimum_new_region_size);
    unsigned long target_page_count = get_page_count(desired_new_region_size);
    unsigned long expanded_pages;
    bool is_grown = grow_region_pages(start_page, old_page_count, needed_min_pages, target_page_count, &expanded_pages);
    if (is_grown)
    {
        *out_actual_region_size = get_region_size(expanded_pages);
    }
    return is_grown;
}

void c_physical_memory_index::shrink_region(void * region, unsigned long original_region_size, unsigned long new_region_size)
{
    unsigned long first_page_index = address_to_page_index(region);
    unsigned long original_page_count = get_page_count(original_region_size);
    unsigned long new_page_count = get_page_count(new_region_size);
    shrink_region_pages(first_page_index, original_page_count, new_page_count);
}

void c_physical_memory_index::free_region(void * region, unsigned long region_size)
{
    unsigned long first_page_index = address_to_page_index(region);
    unsigned long page_count = get_page_count(region_size);
    free_region_pages(first_page_index, page_count);
}

bool c_physical_memory_index::allocate_region_pages(unsigned long minimum_page_count, unsigned long desired_page_count, unsigned long * out_first_page_index, unsigned long * out_actual_page_count)
{
    assert_tag_debug_untracked_jul_11_2011(1659, desired_page_count>=minimum_page_count);
    bool succeeded = false;
    unsigned long first_page_index = allocate_page();
    if (first_page_index != NONE)
    {
        if (desired_page_count == 1)
        {
            *out_actual_page_count = 1;
            succeeded = true;
        }
        else
        {
            succeeded = grow_region_pages(first_page_index, 1, minimum_page_count, desired_page_count, out_actual_page_count);
        }
        if (succeeded)
        {
            *out_first_page_index = first_page_index;
        }
        else
        {
            free_specific_page(first_page_index);
        }
    }
    return succeeded;
}

bool c_physical_memory_index::grow_region_pages(unsigned long first_page_index, unsigned long original_page_count, unsigned long minimum_new_page_count, unsigned long desired_new_page_count, unsigned long * out_actual_page_count)
{
    assert_tag_debug_untracked_jul_11_2011(1696, out_actual_page_count);
    assert_tag_debug_untracked_jul_11_2011(1697, desired_new_page_count>original_page_count);
    assert_tag_debug_untracked_jul_11_2011(1698, desired_new_page_count>=minimum_new_page_count);

    unsigned long page_index;
    for (page_index = original_page_count; page_index < desired_new_page_count; page_index++)
    {
        if (!allocate_specific_page(first_page_index + page_index))
        {
            break;
        }
    }

    bool succeeded = page_index >= minimum_new_page_count;
    if (succeeded)
    {
        *out_actual_page_count = page_index;
    }
    else if (page_index != original_page_count)
    {
        shrink_region_pages(first_page_index, page_index, original_page_count);
    }
    return succeeded;
}

void c_physical_memory_index::shrink_region_pages(unsigned long first_page_index, unsigned long original_page_count, unsigned long new_page_count)
{
    assert_tag_debug_untracked_jul_11_2011(1729, original_page_count>new_page_count);
    unsigned long page_count = original_page_count;
    while (page_count > new_page_count)
    {
        page_count--;
        free_specific_page(first_page_index + page_count);
    }
}

void c_physical_memory_index::free_region_pages(unsigned long first_page_index, unsigned long page_count)
{
    shrink_region_pages(first_page_index, page_count, 0);
}

void * c_physical_memory_index::page_index_to_address(unsigned long page_index)
{
    unsigned long hardware_address = page_index << k_page_bits;
    return physical_memory_from_hardware_address(hardware_address, 0xA0000000UL);
}

unsigned long c_physical_memory_index::address_to_page_index(void * address)
{
    assert_tag_debug_untracked_jul_11_2011(1760, address);
    unsigned long hardware_address = physical_memory_get_hardware_address(reinterpret_cast<unsigned long>(address));
    unsigned long page_index = hardware_address >> k_page_bits;
    return page_index;
}

unsigned long c_physical_memory_index::allocate_page(void)
{
    unsigned long free_page = static_cast<unsigned long>(NONE);
    unsigned long page_index = address_to_page_index(reinterpret_cast<void *>(0xA0000000UL));
    while (page_index < k_maximum_page_count && !allocate_specific_page(page_index))
    {
        page_index++;
    }
    if (page_index < k_maximum_page_count)
    {
        free_page = page_index;
    }
    return free_page;
}

unsigned long c_physical_memory_index::get_page_count(unsigned long size_in_bytes)
{
    return align_up(size_in_bytes, k_page_bits) >> k_page_bits;
}

unsigned long c_physical_memory_index::get_region_size(unsigned long page_count)
{
    return page_count << k_page_bits;
}

bool c_physical_memory_index::allocate_specific_page(unsigned long page_index)
{
    void * expected_address = page_index_to_address(page_index);
    void * address = physical_memory_system_malloc(k_page_size, expected_address, PAGE_READWRITE);
    assert_tag_debug_untracked_jul_11_2011(1814, address==NULL || address_to_page_index(address)==page_index);
    return address != NULL;
}

void c_physical_memory_index::free_specific_page(unsigned long page_index)
{
    void * address = page_index_to_address(page_index);
    unsigned long allocation_size = XPhysicalSize(address);
    assert_tag_debug_untracked_jul_11_2011(1825, allocation_size==k_page_size);
    XPhysicalFree(address);
}

bool physical_memory_try_to_resize_contiguous_region(c_physical_memory_contiguous_region_listener const * region_listener, void * base_address, unsigned long in_region_size, unsigned long minimum_new_size, unsigned long requested_size, unsigned long reserve_bytes, void ** out_new_base_address, unsigned long * out_new_region_size)
{
    bool did_succeed = false;
    assert_tag_debug_untracked_jul_11_2011(1843, region_listener==physical_memory_globals.resize_region_listener);
    assert_tag_debug_untracked_jul_11_2011(1844, out_new_base_address);
    assert_tag_debug_untracked_jul_11_2011(1845, out_new_region_size);
    assert_tag_debug_untracked_jul_11_2011(1846, requested_size>=minimum_new_size);

    c_physical_memory_index index_map;
    void * new_base = NULL;
    unsigned long new_region_size = 0;

    s_base_memory_information base_info;
    base_memory_information_get(&base_info);

    unsigned long avail_room = in_region_size + base_info.free_bytes;
    unsigned long max_growth = (avail_room >= minimum_new_size + reserve_bytes)
        ? (avail_room - (minimum_new_size + reserve_bytes))
        : 0;
    unsigned long actual_requested_size = ((requested_size - minimum_new_size > max_growth) ? max_growth : (requested_size - minimum_new_size)) + minimum_new_size;

    assert_tag_debug_untracked_jul_11_2011(1860, in_region_size==align_up(in_region_size, c_physical_memory_index::k_page_bits));
    minimum_new_size = align_up(minimum_new_size, c_physical_memory_index::k_page_bits);
    actual_requested_size = align_up(actual_requested_size, c_physical_memory_index::k_page_bits);

    if (base_address == NULL)
    {
        assert_tag_debug_untracked_jul_11_2011(1866, in_region_size==0);
        if (requested_size > 0)
        {
            new_base = index_map.allocate_region(minimum_new_size, actual_requested_size, &new_region_size);
        }
        else
        {
            did_succeed = true;
        }
    }
    else if (requested_size == 0)
    {
        index_map.free_region(base_address, in_region_size);
        did_succeed = true;
    }
    else
    {
        if (actual_requested_size < in_region_size)
        {
            index_map.shrink_region(base_address, in_region_size, actual_requested_size);
            new_region_size = actual_requested_size;
            did_succeed = true;
        }
        else if (actual_requested_size > in_region_size)
        {
            did_succeed = index_map.grow_region(base_address, in_region_size, minimum_new_size, actual_requested_size, &new_region_size);
        }
        else
        {
            assert_tag_debug_untracked_jul_11_2011(1898, actual_requested_size==in_region_size);
            new_region_size = actual_requested_size;
            did_succeed = true;
        }
        if (did_succeed)
        {
            new_base = base_address;
        }
    }

    if (new_base != NULL)
    {
        did_succeed = true;
    }

    if (did_succeed)
    {
        if (base_address != NULL)
        {
            debug_track_nonheap_free(base_address, __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 1919);
        }
        if (new_base != NULL)
        {
            debug_track_nonheap_alloc(new_base, new_region_size, _debug_memory_none, __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 1924, NONE, NULL, NULL, "growable physical memory");
        }

        {
            static long event_category = -1;
            s_event_properties properties = { _event_message, 0, event_category };
            c_event_wrapper event_wrapper(&properties);
            if (event_query(&properties))
            {
                long category = event_wrapper.process("system:physical_memory:growable_region: %p, %d", new_base, new_region_size);
                if (properties.category_index == -1)
                {
                    event_store_category(category, &event_category);
                }
            }
        }

        assert_tag_debug_untracked_jul_11_2011(1929, new_region_size==align_up(new_region_size, c_physical_memory_index::k_page_bits));
        *out_new_base_address = new_base;
        *out_new_region_size = new_region_size;
    }

    return did_succeed;
}

void physical_memory_release_contiguous_region(c_physical_memory_contiguous_region_listener * region_listener, void * base_address, unsigned long region_size)
{
    void * new_base_address;
    unsigned long new_region_size;
    physical_memory_try_to_resize_contiguous_region(region_listener, base_address, region_size, 0, 0, 0, &new_base_address, &new_region_size);
}

void * c_physical_memory_allocation::allocate(unsigned int size, char const * file, long line, char const * group, char const * type, char const * name)
{
    return _physical_memory_malloc(m_stage, c_string_builder("%s::%s", m_prefix, name), size, 1, file, line);
}

void const * physical_memory_xenon_convert_cached_memory_to_read_only_cached_address(void const * address)
{
    return GPU_CONVERT_CPU_TO_CPU_CACHED_READONLY_ADDRESS(address);
}

bool physical_memory_try_to_resize_contiguous_buffer_simple(c_physical_memory_contiguous_region_listener const * region_listener, c_basic_buffer<void> in_buffer, unsigned long requested_size, c_basic_buffer<void> * out_buffer)
{
    void * new_base;
    unsigned long resized_size;
    bool succeeded = physical_memory_try_to_resize_contiguous_region(
        region_listener,
        in_buffer.begin(),
        in_buffer.size(),
        requested_size,
        requested_size,
        0,
        &new_base,
        &resized_size);
    if (succeeded)
    {
        out_buffer->set_buffer(new_base, resized_size);
    }
    return succeeded;
}
