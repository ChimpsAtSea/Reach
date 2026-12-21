#pragma once
#ifndef __DETERMINISM_DEBUG_MANAGER_H__
#define __DETERMINISM_DEBUG_MANAGER_H__

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

class c_game_state_consumer_interface
{
public:
    virtual void vslot0(void) = 0;
    virtual void vslot1(void) = 0;
    virtual void vslot2(void) = 0;
    virtual void vslot3(void) = 0;
    virtual void vslot4(void) = 0;
    virtual void vslot5(void) = 0;
    virtual void vslot6(void) = 0;
    virtual bool compare_items(long item_index_1, long item_size_1, void const * item_data_1, long item_index_2, long item_size_2, void const * item_data_2) = 0;
};

struct s_determinism_debug_manager
{
    unsigned char pad0[0x22DE20];
    long mismatched_item_index;
    long mismatched_item_size;
    unsigned char mismatched_item_data[10240];
};

/* ---------- prototypes */

extern s_determinism_debug_manager * get_determinism_debug_manager(void);
extern bool determinism_debug_manager_consumer_index_valid(long consumer_index);
extern char const * determinism_debug_manager_consumer_get_name(long consumer_index);
extern c_game_state_consumer_interface * determinism_debug_manager_get_consumer_interface(long consumer_index);

/* ---------- globals */

extern long k_game_state_consumer_registration_list_count;

/* ---------- public code */

#endif // __DETERMINISM_DEBUG_MANAGER_H__
