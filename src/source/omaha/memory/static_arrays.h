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

template<typename t_enum, typename t_storage, t_storage k_max, typename t_string_resolver = s_default_enum_string_resolver>
class c_flags_no_init
{
public:
    void clear(void);
    bool test(t_enum bit) const;
    void set(t_enum bit, bool enable);
    t_storage get_unsafe(void) const;
    void set_unsafe(t_storage value);
    bool is_clear(void) const;
    static bool valid_bit(t_enum bit);
    bool valid(void) const;
    bool operator==(c_flags_no_init const & rsa) const;
    bool operator!=(c_flags_no_init const & rsa) const;

private:
    static t_storage flag_size_type(t_enum bit);
    static t_storage make_mask_with_all_valid_bits_on_size_type(void);
    static t_storage make_N_bit_mask_size_type(t_enum bit_count);

    t_storage m_flags;
};

template<typename t_enum, typename t_storage, t_storage k_max, typename t_string_resolver = s_default_enum_string_resolver>
class c_flags :
    public c_flags_no_init<t_enum, t_storage, k_max, t_string_resolver>
{
public:
    c_flags(void);
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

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
c_flags<t_enum, t_storage, k_max, t_string_resolver>::c_flags(void)
{
    this->clear();
#line 2301
    assert_tag_debug_untracked_jul_11_2011(2301, is_clear());
}

#pragma pop_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")

#endif // __STATIC_ARRAYS_H__
