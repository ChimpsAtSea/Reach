#pragma once
#ifndef __CSERIES_XENON_H__
#define __CSERIES_XENON_H__

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

/* ---------- prototypes */

extern void * allocate_contiguous_memory_untracked(unsigned long size, void const * unknown1, long unknown2, unsigned long alignment_bits);
extern void free_contiguous_memory_untracked(void * memory);
extern void * allocate_contiguous_memory_tracked_verbose(
    unsigned long size,
    void const * unknown1,
    long unknown2,
    unsigned long flags,
    unsigned long alignment_bits,
    char const * file,
    long line,
    char const * tag,
    char const * description,
    char const * unknown3);
extern void free_contiguous_memory_tracked_verbose(void * memory, char const * file, long line);

/* ---------- globals */

/* ---------- public code */

#endif // __CSERIES_XENON_H__
