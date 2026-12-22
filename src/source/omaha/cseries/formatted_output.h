#pragma once
#ifndef __FORMATTED_OUTPUT_H__
#define __FORMATTED_OUTPUT_H__

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

class c_formatted_output
{
public:
    virtual void printf(char const * format, ...) = 0;
    virtual void print_line(char const * format, ...) = 0;
    virtual void print_line_va(char const * format, char * args) = 0;
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __FORMATTED_OUTPUT_H__
