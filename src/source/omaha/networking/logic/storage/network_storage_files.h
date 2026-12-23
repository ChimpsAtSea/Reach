#ifndef __NETWORK_STORAGE_FILES_H__
#define __NETWORK_STORAGE_FILES_H__
#pragma once

/* ---------- headers */

#include "core\corelib\cseries\cseries_asserts.h"

#pragma push_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\networking\\logic\\storage\\network_storage_files.h"

/* ---------- constants */

enum e_network_storage_file_state
{
    _network_storage_file_state_none = 0,
    _network_storage_file_state_ready_with_data = 1,
    _network_storage_file_state_2 = 2,
    _network_storage_file_state_failed = 3,
};

/* ---------- definitions */

struct s_network_configuration;

class c_network_storage_file_base
{
public:
    bool failed(void) const
    {
        return m_state == _network_storage_file_state_failed;
    }

    bool ready_with_data(void) const
    {
        return m_state == _network_storage_file_state_ready_with_data;
    }

protected:
    unsigned char m_pad_00[0x34];
    long m_state; // 0x34
};

template<typename t_type>
class c_blf_simple_network_storage_file :
    public c_network_storage_file_base
{
public:
    t_type const * get(void) const
    {
        assert_tag_debug_untracked_jul_11_2011(259, ready_with_data());
        return reinterpret_cast<t_type const *>(reinterpret_cast<unsigned char const *>(this) + 12752);
    }
};

struct s_network_storage_title_files
{
    unsigned char m_pad_00[0x10F84];
    c_blf_simple_network_storage_file<s_network_configuration> network_configuration;
};

/* ---------- prototypes */

extern s_network_storage_title_files * network_storage_files_get_title_files(void);
extern bool create_configuration_file(char const * filename, void const * buffer, long size);

/* ---------- globals */

/* ---------- public code */

#pragma pop_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")

#endif // __NETWORK_STORAGE_FILES_H__

