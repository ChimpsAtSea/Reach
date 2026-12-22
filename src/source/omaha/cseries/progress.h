#ifndef __PROGRESS_H__
#define __PROGRESS_H__
#pragma once

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

/* ---------- prototypes */

extern void progress_new(char const * description);
extern long progress_update(long numerator, long denominator);
extern void progress_done(void);

/* ---------- globals */

/* ---------- public code */

#endif // __PROGRESS_H__
