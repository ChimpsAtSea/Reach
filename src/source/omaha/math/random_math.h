#ifndef __RANDOM_MATH_H__
#define __RANDOM_MATH_H__
#pragma once

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

/* ---------- prototypes */

extern unsigned long * get_local_random_seed_address(void);
extern short _random_range(unsigned long * seed, char const * purpose, char const * file, unsigned long line, short min, short max);
extern float _real_random_range(unsigned long * seed, char const * purpose, char const * file, unsigned long line, float min, float max);

#endif // __RANDOM_MATH_H__
