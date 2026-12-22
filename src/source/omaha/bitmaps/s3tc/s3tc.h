#pragma once
#ifndef __S3TC_H__
#define __S3TC_H__

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

namespace HaloS3TC
{
    struct S3TC_COLOR
    {
        unsigned char b;
        unsigned char g;
        unsigned char r;
        unsigned char a;
    };

    struct S3TCBlockRGB
    {
        unsigned char data[8];
    };

    struct S3TCBlockAlpha4
    {
        unsigned char data[8];
    };

    struct S3TCBlockAlpha3
    {
        unsigned char data[8];
    };

    struct S3TCBlockDXT5A
    {
        unsigned char data[8];
    };

    extern void DecodeBlockRGB__single_pixel(S3TCBlockRGB const * block, S3TC_COLOR * pixel, short x, short y, bool xenon);
    extern void DecodeBlockAlpha4__single_pixel(S3TCBlockAlpha4 const * block, S3TC_COLOR * pixel, short x, short y);
    extern long decode_xenon_dxt3a_block_single_pixel(S3TCBlockAlpha4 const * block, short x, short y);
    extern void DecodeBlockAlpha3__single_pixel(S3TCBlockAlpha3 const * block, S3TC_COLOR * pixel, short x, short y);
    extern long decode_xenon_dxt5a_block_single_pixel(unsigned char * const block, long x, long y);
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __S3TC_H__
