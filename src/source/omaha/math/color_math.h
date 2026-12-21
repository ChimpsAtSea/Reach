#pragma once
#ifndef __COLOR_MATH_H__
#define __COLOR_MATH_H__

/* ---------- headers */

#include "omaha\math\real_math.h"

/* ---------- constants */

/* ---------- definitions */

union rgb_color
{
    real n[3];
    struct
    {
        real red;
        real green;
        real blue;
    };
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __COLOR_MATH_H__
