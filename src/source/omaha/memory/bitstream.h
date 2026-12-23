#ifndef __BITSTREAM_H__
#define __BITSTREAM_H__
#pragma once

/* ---------- headers */

#include "core\corelib\cseries\cseries_asserts.h"
#include "core\corelib\cseries\cseries_macros.h"
#include "omaha\cseries\cseries.h"
#include "omaha\memory\static_arrays.h"

#pragma push_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\memory\\bitstream.h"

/* ---------- constants */

#define BITSTREAM_BIT_COUNT_FOR_MAX(k_max) \
    ((k_max) <= 2 ? 1 : \
    ((k_max) <= 4 ? 2 : \
    ((k_max) <= 8 ? 3 : \
    ((k_max) <= 16 ? 4 : \
    ((k_max) <= 32 ? 5 : \
    ((k_max) <= 64 ? 6 : \
    ((k_max) <= 128 ? 7 : \
    ((k_max) <= 256 ? 8 : \
    ((k_max) <= 512 ? 9 : \
    ((k_max) <= 1024 ? 10 : \
    ((k_max) <= 2048 ? 11 : \
    ((k_max) <= 4096 ? 12 : 16))))))))))))

/* ---------- definitions */

struct utf8;

class c_bitstream
{
public:
    c_bitstream(unsigned char * data, long data_length) :
        m_state(1),
        m_error_occurred(false)
    {
        set_data(data, data_length);
    }

    ~c_bitstream(void);

    long get_space_used_in_bits(void) const;
    long get_space_used_in_bytes(void) const;
    bool error_occurred(void) const;
    void set_data(unsigned char * data, long data_length);
    void begin_writing(long maximum_size);
    void begin_reading(void);
    void finish_writing(long * out_size);
    void finish_reading(void);

    void push_structure(char const * name, long count, unsigned long flags);
    void pop_structure(char const * name, long count);

    void write_bool(char const * name, bool value);
    bool read_bool(char const * name);
    void write_integer(char const * name, unsigned long value, long size_in_bits);
    unsigned long read_integer(char const * name, long size_in_bits);
    void write_qword(char const * name, unsigned __int64 value, long size_in_bits);
    unsigned __int64 read_qword(char const * name, long size_in_bits);
    void write_raw_data(char const * name, void const * data, long size_in_bits);
    void read_raw_data(char const * name, void * data, long size_in_bits);
    void write_string_utf8(char const * name, utf8 const * string, long maximum_length);
    void read_string_utf8(char const * name, utf8 * string, long maximum_length);

    template<typename t_enum>
    void write_enum(char const * name, t_enum enum_value)
    {
#line 186
        assert_tag_debug_untracked_jul_11_2011(186, enum_value.in_range());
        write_integer(name, enum_value, required_encoding_bits_for_enum(enum_value));
    }

    template<typename t_enum>
    void read_enum(char const * name, t_enum * enum_value)
    {
        enum_value->set_raw_value(t_enum::cast_to_storage(
            read_integer(name, required_encoding_bits_for_enum(*enum_value)) + t_enum::cast_to_enum(t_enum::k_minimum_value)));
#line 327
        assert_tag_debug_untracked_jul_11_2011(327, enum_value->in_range());
    }

    template<unsigned long k_maximum_count, typename t_value>
    void write_valid_index(char const * name, t_value value)
    {
        assert_tag_debug_untracked_jul_11_2011(266, value!=NONE);
        assert_tag_debug_untracked_jul_11_2011(267, VALID_INDEX(value, k_maximum_count));
        write_integer(name, value, BITSTREAM_BIT_COUNT_FOR_MAX(k_maximum_count));
    }

    template<unsigned long k_maximum_count, typename t_value>
    void write_non_zero_count(char const * name, t_value value)
    {
        assert_tag_debug_untracked_jul_11_2011(289, value>0);
        assert_tag_debug_untracked_jul_11_2011(290, VALID_COUNT(value, k_maximum_count));
        write_integer(name, value - 1, BITSTREAM_BIT_COUNT_FOR_MAX(k_maximum_count));
    }

    template<typename t_flags>
    void write_flags(char const * name, t_flags value)
    {
        write_integer(name, value.get_unsafe(), t_flags::k_maximum_flag_count);
    }

    template<unsigned long k_maximum_count>
    long read_valid_index(char const * name)
    {
        long value = read_integer(name, BITSTREAM_BIT_COUNT_FOR_MAX(k_maximum_count));
        assert_tag_debug_untracked_jul_11_2011(428, value!=NONE);
        assert_tag_debug_untracked_jul_11_2011(429, VALID_INDEX(value, k_maximum_count));
        return value;
    }

    template<unsigned long k_maximum_count>
    long read_non_zero_count(char const * name)
    {
        long value = read_integer(name, BITSTREAM_BIT_COUNT_FOR_MAX(k_maximum_count)) + 1;
        assert_tag_debug_untracked_jul_11_2011(452, value>0);
        assert_tag_debug_untracked_jul_11_2011(453, VALID_COUNT(value, k_maximum_count));
        return value;
    }

    template<typename t_flags>
    void read_flags(char const * name, t_flags * out_value)
    {
        out_value->set_unsafe(static_cast<unsigned char>(read_integer(name, t_flags::k_maximum_flag_count)));
    }

private:
    unsigned char m_data0[0xC];
    long m_state; // 0xC
    unsigned char m_data10[0x2C];
    bool m_error_occurred; // 0x3C
    unsigned char m_data3D[0x10160 - 0x3D];
};

#pragma pop_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")

#endif // __BITSTREAM_H__
