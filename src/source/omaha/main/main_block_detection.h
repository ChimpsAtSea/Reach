#pragma once
#ifndef __MAIN_BLOCK_DETECTION_H__
#define __MAIN_BLOCK_DETECTION_H__

/* ---------- headers */

/* ---------- constants */

enum e_block_detection_type
{
    _block_detection_type_0 = 0,
    _block_detection_type_1 = 1,
    k_block_detection_type_count = 2
};

/* ---------- definitions */

/* ---------- prototypes */

extern void block_detection_suspend(e_block_detection_type type);
extern void block_detection_resume(e_block_detection_type type);

/* ---------- globals */

/* ---------- public code */

#endif // __MAIN_BLOCK_DETECTION_H__

