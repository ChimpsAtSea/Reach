#ifndef __DATA_COMPRESS_H__
#define __DATA_COMPRESS_H__
#pragma once

/* ---------- headers */

/* ---------- constants */

enum e_zlib_compression_level
{
    _zlib_compression_level_default = -1,
    _zlib_compression_level_best = 9,
};

/* ---------- definitions */

/* ---------- prototypes */

extern bool runtime_data_compress(
    void const * input_buffer,
    unsigned long input_size_bytes,
    void * output_buffer,
    unsigned long * output_size_bytes,
    unsigned long output_buffer_size_bytes,
    e_zlib_compression_level compression_level,
    unsigned long scratch_size_bytes,
    void * scratch_buffer);

extern bool runtime_data_decompress(
    void const * input_buffer,
    unsigned long input_size_bytes,
    void * output_buffer,
    unsigned long * output_size_bytes,
    unsigned long output_buffer_size_bytes,
    unsigned long scratch_size_bytes,
    void * scratch_buffer);

#endif // __DATA_COMPRESS_H__
