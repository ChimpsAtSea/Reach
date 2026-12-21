#pragma once
#ifndef __CACHE_FILE_RUNTIME_CODECS_H__
#define __CACHE_FILE_RUNTIME_CODECS_H__

/* ---------- headers */

#include "omaha\memory\wrapped_arrays.h"

/* ---------- constants */

/* ---------- definitions */

class c_cache_file_decompressor
{
public:
    virtual bool begin(c_basic_buffer<void> output_buffer) = 0;
    virtual bool decompress_buffer(c_basic_buffer<void const> input_buffer, c_basic_buffer<void const> * out_decompressed_buffer) = 0;
    virtual bool finish(c_basic_buffer<void const> * out_decompressed_buffer) = 0;
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __CACHE_FILE_RUNTIME_CODECS_H__
