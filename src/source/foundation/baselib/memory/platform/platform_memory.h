#ifndef __PLATFORM_MEMORY_H__
#define __PLATFORM_MEMORY_H__
#pragma once

#include <ppcintrinsics.h>
#include "core\corelib\cseries\cseries_asserts.h"
#include "core\corelib\cseries\cseries_macros.h"

#pragma push_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\foundation\\baselib\\memory\\platform\\platform_memory.h"

#ifndef FLAG
#define FLAG(bit) (1 << (bit))
#endif
#ifndef MASK
#define MASK(count) ((1 << (count)) - 1)
#endif

extern void prefetch_memory(void const * pointer, unsigned long offset);
extern void prefetch_block(void const * pointer, long size);
extern unsigned long address_from_pointer(void const * pointer);
extern void * pointer_from_address(unsigned long address);
extern bool pointer_is_aligned(void const * pointer, long alignment_bits);

inline void prefetch_for_write(void const * pointer, long size)
{
    prefetch_memory(pointer, 0);
    long const bits_to_provide_128_byte_alignment = 7;
    void * beginning_of_first_cache_line_to_fully_zero =
        pointer_from_address((address_from_pointer(pointer) + (size_t)FLAG(bits_to_provide_128_byte_alignment) - 1) & ~MASK(bits_to_provide_128_byte_alignment));
    void const * end_of_write = (char const *)pointer + size;
    void const * zero_bytes = (void const *)(((size_t)end_of_write) & ~MASK(bits_to_provide_128_byte_alignment));
    long bytes_to_zero = (char const *)zero_bytes - (char const *)beginning_of_first_cache_line_to_fully_zero;
    assert_tag_debug_untracked_jul_11_2011(229, ((size_t)beginning_of_first_cache_line_to_fully_zero & MASK(bits_to_provide_128_byte_alignment)) == 0);
    assert_tag_debug_untracked_jul_11_2011(230, (size_t)beginning_of_first_cache_line_to_fully_zero >= ((size_t)pointer));
    for (long byte_offset = 0; byte_offset < bytes_to_zero; byte_offset += 128)
    {
        __dcbz128(byte_offset, beginning_of_first_cache_line_to_fully_zero);
    }
}

#pragma pop_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")

#endif // __PLATFORM_MEMORY_H__
