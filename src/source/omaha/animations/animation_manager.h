#pragma once
#ifndef __ANIMATION_MANAGER_H__
#define __ANIMATION_MANAGER_H__

/* ---------- definitions */

class c_animation_manager
{
public:
    void clear_search_cache_function(void);
    long get_mixing_board_address(void) const;

private:
    unsigned char m_data[548];
};

#endif // __ANIMATION_MANAGER_H__
