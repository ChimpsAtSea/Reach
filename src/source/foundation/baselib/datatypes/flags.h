#ifndef __FLAGS_H__
#define __FLAGS_H__
#pragma once

/* ---------- headers */

#include "core\corelib\cseries\cseries_asserts.h"

#pragma push_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\foundation\\baselib/datatypes/flags.h"

/* ---------- constants */

/* ---------- definitions */

template<typename t_enum, typename t_storage, t_storage k_max>
class s_flags
{
public:
    void clear(void)
    {
        m_storage = 0;
    }

    bool test(t_enum bit) const
    {
        assert_tag_debug_untracked_jul_11_2011(130, valid_bit(bit));
        bool result = m_storage & flag_size_type(bit);
        return result;
    }

    void set(t_enum bit, bool enable)
    {
        assert_tag_debug_untracked_jul_11_2011(155, valid_bit(bit));
        if (enable)
        {
            m_storage |= flag_size_type(bit);
        }
        else
        {
            m_storage &= ~flag_size_type(bit);
        }
        assert_tag_debug_untracked_jul_11_2011(166, valid());
    }

    s_flags & operator|=(s_flags const & other)
    {
        m_storage |= other.m_storage;
        assert_tag_debug_untracked_jul_11_2011(354, valid());
        return *this;
    }

    static bool valid_bit(t_enum bit)
    {
        bool is_valid = (bit >= 0 && bit < static_cast<long>(k_max)) ? true : false;
        return is_valid;
    }

    bool valid(void) const
    {
        t_storage mask = make_mask_with_all_valid_bits_on_size_type();
        bool bad_mask = m_storage & ~mask;
        bool ok = bad_mask ? false : true;
        return ok;
    }

private:
    static t_storage flag_size_type(t_enum bit)
    {
        t_storage result = static_cast<t_storage>(1) << bit;
        return result;
    }

    static t_storage make_mask_with_all_valid_bits_on_size_type(void)
    {
        t_storage mask = make_N_bit_mask_size_type(static_cast<t_enum>(k_max));
        return mask;
    }

    static t_storage make_N_bit_mask_size_type(t_enum bit_count)
    {
        const t_storage all_bits = static_cast<t_storage>(-1);
        t_storage mask = all_bits >> (sizeof(t_storage) * 8 - bit_count);
        return mask;
    }

    t_storage m_storage;
};

template<typename t_enum, typename t_storage, t_storage k_max>
class c_flags_zero_init : public s_flags<t_enum, t_storage, k_max>
{
public:
    c_flags_zero_init(void)
    {
        this->clear();
    }
};

#pragma pop_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __FLAGS_H__

