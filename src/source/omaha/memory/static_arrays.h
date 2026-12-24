#ifndef __STATIC_ARRAYS_H__
#define __STATIC_ARRAYS_H__
#pragma once

/* ---------- headers */

#include "core\corelib\cseries\cseries_asserts.h"

#pragma push_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\memory\\static_arrays.h"

/* ---------- constants */

/* ---------- definitions */

struct s_default_enum_string_resolver;

template<typename t_enum, typename t_storage, t_storage k_min, t_storage k_max_plus_one, typename t_string_resolver = s_default_enum_string_resolver>
class c_enum_no_init
{
public:
    enum
    {
        k_enum_min_value = k_min,
        k_enum_max_value_plus_one = k_max_plus_one
    };

    static int const k_minimum_value = k_min;
    static t_enum const k_maximum_value_plus_one = static_cast<t_enum>(k_max_plus_one);

    operator t_enum(void) const
    {
        return static_cast<t_enum>(m_value);
    }

    template<typename t_other>
    static t_enum cast_to_enum(t_other value)
    {
        return static_cast<t_enum>(value);
    }

    template<typename t_other>
    static t_storage cast_to_storage(t_other value)
    {
        return static_cast<t_storage>(value);
    }

    void set_raw_value(t_storage raw_value)
    {
        m_value = raw_value;
#line 566
        assert_tag_debug_untracked_jul_11_2011(566, in_range());
    }

    bool in_range(void) const
    {
        return (m_value >= k_min && m_value < k_max_plus_one);
    }

    bool operator==(t_enum rhs) const
    {
        return rhs == static_cast<t_enum>(m_value);
    }

    c_enum_no_init & operator=(t_enum rhs);

protected:
    t_storage m_value;
};


template<typename t_enum, typename t_storage, t_storage k_min, t_storage k_max_plus_one, typename t_string_resolver = s_default_enum_string_resolver>
class c_enum :
    public c_enum_no_init<t_enum, t_storage, k_min, k_max_plus_one, t_string_resolver>
{
public:
    c_enum(void) {}
    c_enum(t_enum value)
    {
        this->m_value = static_cast<t_storage>(value);
    }
};

template<typename t_enum, typename t_storage, t_storage k_max, typename t_string_resolver = s_default_enum_string_resolver>
class c_flags_no_init
{
public:
    enum { k_maximum_flag_count = k_max };
    static t_enum const k_maximum_count;

    void clear(void);
    void set_all(void);
    static c_flags_no_init make_flag(t_enum bit);
    static c_flags_no_init make_mask_from_range(t_enum first_bit, t_enum last_bit);
    bool test(t_enum bit) const;
    bool test_range(t_enum first_bit, t_enum last_bit) const;
    void set(t_enum bit, bool enable);
    t_storage get_unsafe(void) const;
    void set_unsafe(t_storage value);
    bool is_clear(void) const;
    static bool valid_bit(t_enum bit);
    bool valid(void) const;
    c_flags_no_init & operator|=(c_flags_no_init const & rhs);
    c_flags_no_init operator|(c_flags_no_init const & rhs) const;
    c_flags_no_init operator&(c_flags_no_init const & rhs) const;
    c_flags_no_init operator~(void) const;
    bool operator==(c_flags_no_init const & rsa) const;
    bool operator!=(c_flags_no_init const & rsa) const;

private:
    static t_storage flag_size_type(t_enum bit);
    static t_storage make_mask_with_all_valid_bits_on_size_type(void);
    static t_storage make_N_bit_mask_size_type(t_enum bit_count);

    t_storage m_flags;
};

template<typename t_enum, typename t_storage, t_storage k_max, typename t_string_resolver>
t_enum const c_flags_no_init<t_enum, t_storage, k_max, t_string_resolver>::k_maximum_count = static_cast<t_enum>(k_max);

template<typename t_enum, typename t_storage, t_storage k_max, typename t_string_resolver = s_default_enum_string_resolver>
class c_flags :
    public c_flags_no_init<t_enum, t_storage, k_max, t_string_resolver>
{
public:
    c_flags(void);
    c_flags(t_storage value)
    {
        this->set_unsafe(value);
    }
    c_flags(c_flags_no_init<t_enum, t_storage, k_max, t_string_resolver> other)
    {
        this->set_unsafe(other.get_unsafe());
    }
};

/* ---------- public code */

template<typename t_enum, typename t_storage, t_storage k_max, typename t_string_resolver>
c_flags_no_init<t_enum, t_storage, k_max, t_string_resolver> c_flags_no_init<t_enum, t_storage, k_max, t_string_resolver>::make_flag(t_enum bit)
{
    c_flags_no_init result;
    result.clear();
    result.set(bit, true);
    return result;
}

template<typename t_enum, typename t_storage, t_storage k_max, typename t_string_resolver>
c_flags_no_init<t_enum, t_storage, k_max, t_string_resolver> c_flags_no_init<t_enum, t_storage, k_max, t_string_resolver>::make_mask_from_range(t_enum first_bit, t_enum last_bit)
{
#line 2100
    assert_tag_debug_untracked_jul_11_2011(2100, valid_bit(first_bit) && valid_bit(last_bit) && (first_bit <= last_bit));
    t_storage base_mask = make_N_bit_mask_size_type(static_cast<t_enum>(last_bit - first_bit + 1));
    t_storage shifted_mask = base_mask << first_bit;
    c_flags_no_init result;
    result.set_unsafe(shifted_mask);
    return result;
}

template<typename t_enum, typename t_storage, t_storage k_max, typename t_string_resolver>
void c_flags_no_init<t_enum, t_storage, k_max, t_string_resolver>::set_all(void)
{
    *this = make_mask_from_range(static_cast<t_enum>(0), static_cast<t_enum>(k_max - 1));
}

template<typename t_enum, typename t_storage, t_storage k_max, typename t_string_resolver>
void c_flags_no_init<t_enum, t_storage, k_max, t_string_resolver>::clear(void)
{
    m_flags = 0;
}

template<typename t_enum, typename t_storage, t_storage k_max, typename t_string_resolver>
bool c_flags_no_init<t_enum, t_storage, k_max, t_string_resolver>::test(t_enum bit) const
{
#line 1704
    assert_tag_debug_untracked_jul_11_2011(1704, valid_bit(bit));
    bool result = (m_flags & flag_size_type(bit)) != 0;
    return result;
}

template<typename t_enum, typename t_storage, t_storage k_max, typename t_string_resolver>
bool c_flags_no_init<t_enum, t_storage, k_max, t_string_resolver>::test_range(t_enum first_bit, t_enum last_bit) const
{
#line 1736
    assert_tag_debug_untracked_jul_11_2011(1736, valid_bit(first_bit) && valid_bit(last_bit) && (first_bit <= last_bit));
    c_flags_no_init mask;
    c_flags_no_init masked;
    mask = make_mask_from_range(first_bit, last_bit);
    masked = *this & mask;
    return !masked.is_clear();
}

template<typename t_enum, typename t_storage, t_storage k_max, typename t_string_resolver>
void c_flags_no_init<t_enum, t_storage, k_max, t_string_resolver>::set(t_enum bit, bool enable)
{
#line 1715
    assert_tag_debug_untracked_jul_11_2011(1715, valid_bit(bit));
    if (enable)
    {
        m_flags |= flag_size_type(bit);
    }
    else
    {
        m_flags &= ~flag_size_type(bit);
    }
}

template<typename t_enum, typename t_storage, t_storage k_max, typename t_string_resolver>
t_storage c_flags_no_init<t_enum, t_storage, k_max, t_string_resolver>::get_unsafe(void) const
{
    return m_flags;
}

template<typename t_enum, typename t_storage, t_storage k_max, typename t_string_resolver>
void c_flags_no_init<t_enum, t_storage, k_max, t_string_resolver>::set_unsafe(t_storage value)
{
    m_flags = value;
#line 2143
    assert_tag_debug_untracked_jul_11_2011(2143, valid());
}

template<typename t_enum, typename t_storage, t_storage k_max, typename t_string_resolver>
bool c_flags_no_init<t_enum, t_storage, k_max, t_string_resolver>::is_clear(void) const
{
    return (m_flags & make_mask_with_all_valid_bits_on_size_type()) == 0;
}

template<typename t_enum, typename t_storage, t_storage k_max, typename t_string_resolver>
bool c_flags_no_init<t_enum, t_storage, k_max, t_string_resolver>::valid_bit(t_enum bit)
{
    bool result = (bit >= 0 && bit < static_cast<long>(k_max));
    return result;
}

template<typename t_enum, typename t_storage, t_storage k_max, typename t_string_resolver>
bool c_flags_no_init<t_enum, t_storage, k_max, t_string_resolver>::valid(void) const
{
    t_storage mask = make_mask_with_all_valid_bits_on_size_type();
    bool bad_mask = (m_flags & ~mask) != 0;
    bool ok = !bad_mask;
    return ok;
}

template<typename t_enum, typename t_storage, t_storage k_max, typename t_string_resolver>
c_flags_no_init<t_enum, t_storage, k_max, t_string_resolver> c_flags_no_init<t_enum, t_storage, k_max, t_string_resolver>::operator|(c_flags_no_init const & rhs) const
{
    c_flags_no_init result;
    result.set_unsafe(m_flags | rhs.m_flags);
    return result;
}

template<typename t_enum, typename t_storage, t_storage k_max, typename t_string_resolver>
c_flags_no_init<t_enum, t_storage, k_max, t_string_resolver> c_flags_no_init<t_enum, t_storage, k_max, t_string_resolver>::operator&(c_flags_no_init const & rhs) const
{
    c_flags_no_init result;
    result.set_unsafe(m_flags & rhs.m_flags);
    return result;
}

template<typename t_enum, typename t_storage, t_storage k_max, typename t_string_resolver>
c_flags_no_init<t_enum, t_storage, k_max, t_string_resolver> c_flags_no_init<t_enum, t_storage, k_max, t_string_resolver>::operator~(void) const
{
    c_flags_no_init result;
    result.set_unsafe(~m_flags & make_mask_with_all_valid_bits_on_size_type());
    return result;
}

template<typename t_enum, typename t_storage, t_storage k_max, typename t_string_resolver>
t_storage c_flags_no_init<t_enum, t_storage, k_max, t_string_resolver>::flag_size_type(t_enum bit)
{
    t_storage result = static_cast<t_storage>(1) << bit;
    return result;
}

template<typename t_enum, typename t_storage, t_storage k_max, typename t_string_resolver>
t_storage c_flags_no_init<t_enum, t_storage, k_max, t_string_resolver>::make_mask_with_all_valid_bits_on_size_type(void)
{
    t_storage mask = make_N_bit_mask_size_type(static_cast<t_enum>(k_max));
    return mask;
}

template<typename t_enum, typename t_storage, t_storage k_max, typename t_string_resolver>
t_storage c_flags_no_init<t_enum, t_storage, k_max, t_string_resolver>::make_N_bit_mask_size_type(t_enum bit_count)
{
    t_storage all_bits = static_cast<t_storage>(-1);
    t_storage mask = all_bits >> (8 * sizeof(t_storage) - bit_count);
    return mask;
}

template<typename t_enum, typename t_storage, t_storage k_max, typename t_string_resolver>
bool c_flags_no_init<t_enum, t_storage, k_max, t_string_resolver>::operator==(c_flags_no_init const & rsa) const
{
    return m_flags == rsa.m_flags;
}

template<typename t_enum, typename t_storage, t_storage k_max, typename t_string_resolver>
bool c_flags_no_init<t_enum, t_storage, k_max, t_string_resolver>::operator!=(c_flags_no_init const & rsa) const
{
    return m_flags != rsa.m_flags;
}

template<typename t_enum, typename t_storage, t_storage k_max, typename t_string_resolver>
c_flags_no_init<t_enum, t_storage, k_max, t_string_resolver> & c_flags_no_init<t_enum, t_storage, k_max, t_string_resolver>::operator|=(c_flags_no_init const & rhs)
{
    m_flags |= rhs.m_flags;
#line 1985
    assert_tag_debug_untracked_jul_11_2011(1985, valid());
    return *this;
}

template<typename t_enum, typename t_storage, t_storage k_max, typename t_string_resolver>
c_flags<t_enum, t_storage, k_max, t_string_resolver>::c_flags(void)
{
    this->clear();
#line 2301
    assert_tag_debug_untracked_jul_11_2011(2301, is_clear());
}

template<typename t_enum, long k_bit_count>
class c_big_flags_typed_no_init
{
public:
    enum { k_maximum_count = k_bit_count, k_flag_chunk_count = (k_bit_count + 31) / 32 };

    void clear(void);
    void set(t_enum bit_index, bool value);
    bool test(t_enum bit_index) const;
    bool is_clear(void) const;
    void invert(void);
    void set_range(t_enum first_bit, t_enum last_bit, bool enable);
    unsigned long const * get_bits_direct(void) const
    {
        return m_storage;
    }
    unsigned long * get_writeable_bits_direct(void)
    {
        return m_storage;
    }

protected:
    unsigned long m_storage[(k_bit_count + 31) >> 5];
};

template<typename t_enum, long k_bit_count>
class c_big_flags_typed :
    public c_big_flags_typed_no_init<t_enum, k_bit_count>
{
};

template<long k_bit_count>
class c_big_flags :
    public c_big_flags_typed<long, k_bit_count>
{
public:
    c_big_flags(void);
};

template<typename t_enum>
long required_encoding_bits_for_enum(void)
{
    return (t_enum::k_enum_max_value_plus_one - t_enum::k_enum_min_value) <= 2 ? 1 :
        (t_enum::k_enum_max_value_plus_one - t_enum::k_enum_min_value) <= 4 ? 2 :
        (t_enum::k_enum_max_value_plus_one - t_enum::k_enum_min_value) <= 8 ? 3 :
        (t_enum::k_enum_max_value_plus_one - t_enum::k_enum_min_value) <= 16 ? 4 :
        (t_enum::k_enum_max_value_plus_one - t_enum::k_enum_min_value) <= 32 ? 5 :
        (t_enum::k_enum_max_value_plus_one - t_enum::k_enum_min_value) <= 64 ? 6 :
        (t_enum::k_enum_max_value_plus_one - t_enum::k_enum_min_value) <= 128 ? 7 :
        (t_enum::k_enum_max_value_plus_one - t_enum::k_enum_min_value) <= 256 ? 8 : 16;
}

template<typename t_enum>
long required_encoding_bits_for_enum(t_enum enum_value)
{
    (void)enum_value;
    return (t_enum::k_enum_max_value_plus_one - t_enum::k_enum_min_value) <= 2 ? 1 :
        (t_enum::k_enum_max_value_plus_one - t_enum::k_enum_min_value) <= 4 ? 2 :
        (t_enum::k_enum_max_value_plus_one - t_enum::k_enum_min_value) <= 8 ? 3 :
        (t_enum::k_enum_max_value_plus_one - t_enum::k_enum_min_value) <= 16 ? 4 :
        (t_enum::k_enum_max_value_plus_one - t_enum::k_enum_min_value) <= 32 ? 5 :
        (t_enum::k_enum_max_value_plus_one - t_enum::k_enum_min_value) <= 64 ? 6 :
        (t_enum::k_enum_max_value_plus_one - t_enum::k_enum_min_value) <= 128 ? 7 :
        (t_enum::k_enum_max_value_plus_one - t_enum::k_enum_min_value) <= 256 ? 8 : 16;
}

#pragma pop_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")

#endif // __STATIC_ARRAYS_H__
