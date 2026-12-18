#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\memory\\byte_swapping.cpp"

/* ---------- headers */

#include <stdlib.h>

#include "omaha\cseries\cseries.h"
#include "omaha\cseries\cseries_strings.h"
#include "core\corelib\cseries\cseries_asserts.h"
#include "foundation\baselib\errors\output\output_globals.h"
#include "omaha\memory\byte_swapping.h"

/* ---------- constants */

/* ---------- definitions */

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

e_byte_order byte_swap_get_runtime_byte_order(void)
{
    unsigned long value = 0x0a0b0c0d;
    e_byte_order order;

    if (reinterpret_cast<unsigned char const *>(&value)[0] == 0x0au &&
        reinterpret_cast<unsigned char const *>(&value)[1] == 0x0bu &&
        reinterpret_cast<unsigned char const *>(&value)[2] == 0x0cu &&
        reinterpret_cast<unsigned char const *>(&value)[3] == 0x0du)
    {
        order = _byte_order_big_endian;
    }
    else if (reinterpret_cast<unsigned char const *>(&value)[0] == 0x0du &&
        reinterpret_cast<unsigned char const *>(&value)[1] == 0x0cu &&
        reinterpret_cast<unsigned char const *>(&value)[2] == 0x0bu &&
        reinterpret_cast<unsigned char const *>(&value)[3] == 0x0au)
    {
        order = _byte_order_little_endian;
    }
    else if (reinterpret_cast<unsigned char const *>(&value)[0] == 0x0bu &&
        reinterpret_cast<unsigned char const *>(&value)[1] == 0x0au &&
        reinterpret_cast<unsigned char const *>(&value)[2] == 0x0du &&
        reinterpret_cast<unsigned char const *>(&value)[3] == 0x0cu)
    {
        order = _byte_order_middle_endian;
        halt_tag_debug_untracked_jul_11_2011(50, "middle-endian byte ordering not supported!");
    }
    else
    {
        order = static_cast<e_byte_order>(NONE);
        halt_tag_debug_untracked_jul_11_2011(55, "unsupported byte ordering on this platform!");
    }

    return order;
}

void byte_swap_data_explicit(char const * name, long size, long const * codes, long data_count, void * data)
{
    assert_tag_debug_untracked_jul_11_2011(70, codes);
    assert_tag_debug_untracked_jul_11_2011(71, data_count>=0);
    assert_tag_debug_untracked_jul_11_2011(72, size>=0);

    byte_swap_definition definition;
    definition.name = name;
    definition.size = size;
    definition.codes = codes;
    definition.signature = 'bysw';
    definition.verified = data != NULL;
    definition.file = __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__;
    definition.line = 82;

    byte_swap_data(&definition, data, data_count);
}

long byte_swap_codes_size(char const * name, long const * codes)
{
    byte_swap_definition definition;
    long code_count;
    long total_size;

    definition.name = name;
    definition.size = 0;
    definition.codes = codes;
    definition.signature = 'bysw';
    definition.file = __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__;
    definition.line = 104;

    _byte_swap_data(&definition, NULL, codes, &total_size, &code_count);
    return total_size;
}

void byte_swap_data(byte_swap_definition * definition, void * data, long data_count)
{
    assert_tag_debug_untracked_jul_11_2011(116, definition);

    if (!definition->verified && definition->size >= 0)
    {
        long code_count;
        long total_size;
        _byte_swap_data(definition, NULL, definition->codes, &total_size, &code_count);
        if (total_size != definition->size)
        {
            output_debug(
                "%s(%d): %s bs data @%p is #%d but should be #%d bytes",
                definition->file ? definition->file : "<unknown>",
                definition->line,
                definition->name,
                definition,
                total_size,
                definition->size);
            __debugbreak();
        }
        definition->verified = true;
    }

    if (data)
    {
        for (long index = 0; index < data_count; index++)
        {
            _byte_swap_data(
                definition,
                reinterpret_cast<unsigned char *>(data) + index * definition->size,
                definition->codes,
                NULL,
                NULL);
        }
    }
}

void byte_swap_memory(void * memory, long count, long code)
{
    assert_tag_debug_untracked_jul_11_2011(169, memory || count==0);
    assert_tag_debug_untracked_jul_11_2011(170, count>=0);
    assert_tag_debug_untracked_jul_11_2011(171, code==_2byte || code==_4byte || code==_8byte);

    switch (code)
    {
    case _2byte:
        {
            unsigned short * ptr = reinterpret_cast<unsigned short *>(memory);
            while (count-- > 0)
            {
                *reinterpret_cast<short *>(ptr) = ((*ptr) >> 8) | ((*ptr) << 8);
                ptr++;
            }
        }
        break;
    case _4byte:
        {
            unsigned long * ptr = reinterpret_cast<unsigned long *>(memory);
            while (count-- > 0)
            {
                *ptr = ((*ptr) >> 24) | (((*ptr) >> 8) & 0x0000ff00) | (((*ptr) << 8) & 0x00ff0000) | ((*ptr) << 24);
                ptr++;
            }
        }
        break;
    case _8byte:
        {
            unsigned long long * ptr = reinterpret_cast<unsigned long long *>(memory);
            while (count-- > 0)
            {
                *ptr =
                    ((*ptr) >> 56) |
                    (((*ptr) >> 40) & 0x000000000000ff00ULL) |
                    (((*ptr) >> 24) & 0x0000000000ff0000ULL) |
                    (((*ptr) >> 8) & 0x00000000ff000000ULL) |
                    (((*ptr) << 8) & 0x000000ff00000000ULL) |
                    (((*ptr) << 24) & 0x0000ff0000000000ULL) |
                    (((*ptr) << 40) & 0x00ff000000000000ULL) |
                    ((*ptr) << 56);
                ptr++;
            }
        }
        break;
    }
}

byte_swap_definition * byte_swap_definition_verify(byte_swap_definition * definition)
{
    byte_swap_data(definition, NULL, 0);
    return definition;
}

/* ---------- private code */

void _byte_swap_data(byte_swap_definition * definition, void * data, long const * codes, long * total_size, long * code_count)
{
    vassert_tag_debug_untracked_jul_11_2011(239, definition->signature=='bysw', c_string_builder("%s bs data has bad signature", definition->name));
    vassert_tag_debug_untracked_jul_11_2011(244, *codes==_begin_bs_array, c_string_builder("%s bs data @%p.#0 has bad start #%d", definition->name, codes, *definition->codes));

    long num_elements = codes[1];
    vassert_tag_debug_untracked_jul_11_2011(250, num_elements>=0, c_string_builder("%s bs data @%p.#1 has invalid array size #%d", definition->name, codes, num_elements));

    long byte_offset = 0;
    long index;

    for (long array_index = 0; array_index < num_elements; array_index++)
    {
        index = 2;
        bool done = false;

        while (!done)
        {
            long code = codes[index];

            switch (code)
            {
            case _2byte:
                if (data)
                {
                    unsigned short * p = reinterpret_cast<unsigned short *>(reinterpret_cast<unsigned char *>(data) + byte_offset);
                    unsigned short swapped = _byteswap_ushort(*p);
                    *p = swapped;
                }
                index++;
                byte_offset += 2;
                break;
            case _4byte:
                if (data)
                {
                    unsigned long * p = reinterpret_cast<unsigned long *>(reinterpret_cast<unsigned char *>(data) + byte_offset);
                    unsigned long swapped = _byteswap_ulong(*p);
                    *p = swapped;
                }
                index++;
                byte_offset += 4;
                break;
            case _8byte:
                if (data)
                {
                    unsigned long long * p = reinterpret_cast<unsigned long long *>(reinterpret_cast<unsigned char *>(data) + byte_offset);
                    unsigned long long swapped = _byteswap_uint64(*p);
                    *p = swapped;
                }
                index++;
                byte_offset += 8;
                break;
            case _begin_bs_array:
                {
                    long nested_codes;
                    long nested_size;
                    _byte_swap_data(
                        definition,
                        data ? reinterpret_cast<unsigned char *>(data) + byte_offset : NULL,
                        &codes[index],
                        &nested_size,
                        &nested_codes);
                    index += nested_codes;
                    byte_offset += nested_size;
                }
                break;
            case _end_bs_array:
                index++;
                done = true;
                break;
            case _extern_bs_code:
                {
                    byte_swap_definition * extern_def = reinterpret_cast<byte_swap_definition *>(codes[index + 1]);
                    long extern_size;
                    _byte_swap_data(
                        extern_def,
                        data ? reinterpret_cast<unsigned char *>(data) + byte_offset : NULL,
                        extern_def->codes,
                        &extern_size,
                        NULL);
                    index += 2;
                    byte_offset += extern_size;
                }
                break;
            default:
                if (code > 0)
                {
                    index++;
                    byte_offset += code;
                }
                else
                {
                    vassert_tag_debug_untracked_jul_11_2011(360, false, c_string_builder("%s bs @%p.#%d has invalid code #%d", definition->name, codes, index, code));
                }
                break;
            }
        }
    }

    if (total_size)
    {
        *total_size = byte_offset;
    }

    if (code_count)
    {
        *code_count = index;
    }
}

/* ---------- reverse engineering */

// long const *const const byte_bs_codes; // "?byte_bs_codes@@3QBJB"
// long const *const const word_bs_codes; // "?word_bs_codes@@3QBJB"
// long const *const const long_bs_codes; // "?long_bs_codes@@3QBJB"
// long const *const const int64_bs_codes; // "?int64_bs_codes@@3QBJB"
// struct byte_swap_definition byte_bs_definition; // "?byte_bs_definition@@3Ubyte_swap_definition@@A"
// struct byte_swap_definition word_bs_definition; // "?word_bs_definition@@3Ubyte_swap_definition@@A"
// struct byte_swap_definition long_bs_definition; // "?long_bs_definition@@3Ubyte_swap_definition@@A"
// struct byte_swap_definition int64_bs_definition; // "?int64_bs_definition@@3Ubyte_swap_definition@@A"

