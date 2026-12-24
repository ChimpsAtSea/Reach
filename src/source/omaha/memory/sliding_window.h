#pragma once
#ifndef __SLIDING_WINDOW_H__
#define __SLIDING_WINDOW_H__

/* ---------- headers */

#include "omaha\cseries\cseries.h"
#include "omaha\memory\ring_buffer.h"

/* ---------- constants */

/* ---------- definitions */

class c_sliding_window
{
private:
    bool m_initialized;
    long m_size;
    long m_leading_sequence_number;
    long m_trailing_sequence_number;
    c_ring_buffer m_window;
public:
    c_sliding_window(long size);
    ~c_sliding_window(void);
    bool initialized(void) const;
    long current_size(void) const;
    bool full(void) const;
    bool empty(void) const;
    long newest_sequence_number(void) const;
    long oldest_sequence_number(void) const;
    long trailing_edge(void) const;
    long get_storage_index(long sequence_number) const;
    void reset(bool initialized, long initial_sequence_number);
    void close(long new_trailing_edge);
    void open(long new_leading_edge);
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __SLIDING_WINDOW_H__
