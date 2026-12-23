#pragma once
#ifndef __GAME_TIME_H__
#define __GAME_TIME_H__

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

/* ---------- prototypes */

extern long game_time_get(void);
extern float game_ticks_to_seconds(float ticks);
extern bool game_time_initialized(void);
extern bool game_time_get_paused(void);
extern float game_time_get_speed(void);

/* ---------- globals */

/* ---------- public code */

#endif // __GAME_TIME_H__
