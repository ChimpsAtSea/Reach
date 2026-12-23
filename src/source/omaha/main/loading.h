#ifndef __LOADING_H__
#define __LOADING_H__
#pragma once

/* ---------- headers */

/* ---------- constants */

enum e_basic_loading_phase
{
    _basic_loading_phase_resources = 2,
};

/* ---------- definitions */

/* ---------- prototypes */

extern void loading_basic_progress_phase_begin(enum e_basic_loading_phase phase, unsigned long total_size);
extern void loading_basic_progress_phase_end(void);
extern bool main_blocking_load_in_progress(float * out_progress);

/* ---------- globals */

/* ---------- public code */

#endif // __LOADING_H__
