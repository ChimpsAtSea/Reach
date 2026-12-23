#pragma once
#ifndef __MAIN_GAME_H__
#define __MAIN_GAME_H__

/* ---------- headers */

#include "omaha\game\game_options.h"

/* ---------- constants */

enum e_simulation_abort_reason
{
    _simulation_abort_reason_0 = 0,
    _simulation_abort_reason_2 = 2,
    k_simulation_abort_reason_count
};

enum e_network_join_queue_mode
{
    _network_join_queue_mode_1 = 1,
    k_network_join_queue_mode_count
};

/* ---------- definitions */

class c_network_session_parameters;

/* ---------- prototypes */

extern bool main_game_change_in_progress(void);
extern void main_game_change(s_game_options const * options);
extern void main_save_and_exit_campaign_immediately(void);
extern void main_menu_launch(void);

extern bool game_in_progress(void);
extern bool game_is_campaign(void);
extern bool game_is_playback(void);
extern bool game_is_ui_shell(void);

extern bool simulation_aborted(void);
extern e_simulation_abort_reason simulation_get_aborted_reason(void);
extern void simulation_end(e_simulation_abort_reason reason);
extern void simulation_must_close_saved_film(void);

extern void network_join_set_join_queue_mode(e_network_join_queue_mode mode);
extern void network_banhammer_upload_network_statistics(void);
extern void player_rewards_notify_game_starting(void);
extern void utf8_string_to_wchar_string(utf8 const * source, wchar_t * destination, long max_chars, long * out_length);

extern t_network_session_parameter_mask user_interface_get_required_session_parameter_mask_for_ui_game_mode(e_gui_game_mode mode);
extern bool user_interface_session_parameters_are_valid_for_ui_game_mode(c_network_session_parameters const * parameters);

#endif // __MAIN_GAME_H__
