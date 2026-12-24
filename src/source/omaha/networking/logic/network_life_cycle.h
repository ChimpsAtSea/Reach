#pragma once
#ifndef __NETWORK_LIFE_CYCLE_H__
#define __NETWORK_LIFE_CYCLE_H__

/* ---------- headers */

/* ---------- constants */

enum e_life_cycle_session_type
{
    _life_cycle_session_type_squad = 0,
    _life_cycle_session_type_posse = 1,
    _life_cycle_session_type_group = 2,
    k_life_cycle_session_type_count = 3
};

enum e_life_cycle_state
{
    _life_cycle_state_none = 0,
    _life_cycle_state_in_game = 5,
    k_life_cycle_state_count
};

/* ---------- definitions */

class c_network_session;
class c_network_channel_manager;

struct s_network_session_status_data
{
    s_network_session_status_data(void);
    unsigned char m_data[4720];
};

/* ---------- prototypes */

extern bool network_initialized(void);
extern bool network_life_cycle_game_is_in_progress(void);
extern bool network_life_cycle_in_game(void);
extern bool network_life_cycle_in_group_session(c_network_session ** out_session);
extern bool network_life_cycle_in_squad_session(c_network_session ** out_session);
extern bool network_life_cycle_get_channel_manager(c_network_channel_manager ** out_channel_manager);
extern e_life_cycle_state network_life_cycle_get_state(void);
extern bool network_life_cycle_in_system_link_advertisable_session(c_network_session ** out_session);
extern bool squad_status_build(s_network_session_status_data * out_status, bool a2);
extern void network_force_host_by_machine_name_local_only(char const * machine_name);
extern void network_force_squad_host_by_machine_name_local_only(char const * machine_name);
extern void network_force_posse_host_by_machine_name_local_only(char const * machine_name);
extern void network_force_group_host_by_machine_name_local_only(char const * machine_name);

/* ---------- globals */

/* ---------- public code */

#endif // __NETWORK_LIFE_CYCLE_H__
