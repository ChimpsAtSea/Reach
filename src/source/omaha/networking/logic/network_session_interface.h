#pragma once
#ifndef __NETWORK_SESSION_INTERFACE_H__
#define __NETWORK_SESSION_INTERFACE_H__

/* ---------- headers */

#include "omaha\game\game_options.h"
#include "omaha\networking\session\network_session.h"
#include "omaha\networking\session\network_session_parameters.h"

/* ---------- constants */

/* ---------- definitions */

class c_game_variant;
class c_map_variant;

/* ---------- prototypes */

extern bool network_squad_session_set_game_variant(c_game_variant const * game_variant);
extern bool network_squad_session_set_map_variant(c_map_variant const * map_variant);
extern e_gui_game_mode network_squad_session_get_ui_game_mode(void);
extern bool network_squad_session_set_closed_status(e_network_session_closed_status status);
extern bool network_squad_session_get_map(e_campaign_id * out_campaign_id, e_map_id * out_map_id);
extern e_network_session_map_status network_squad_session_get_map_precache_status(e_map_id map_id, long * out_progress, c_flags<long, unsigned long, 16> * out_mask);

#endif // __NETWORK_SESSION_INTERFACE_H__
