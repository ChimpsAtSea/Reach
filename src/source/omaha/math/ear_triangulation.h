#ifndef __EAR_TRIANGULATION_H__
#define __EAR_TRIANGULATION_H__
#pragma once

/* ---------- headers */

#include "omaha\math\triangulation.h"

/* ---------- constants */

/* ---------- definitions */

struct s_ear_triangle
{
    long i0;
    long i1;
    long i2;
};

template <long k_maximum_points>
class c_ear_triangulation : public c_triangulation<k_maximum_points>
{
public:
    c_ear_triangulation(void);
    ~c_ear_triangulation(void);
    long get_data(s_ear_triangle * triangles, long max_triangles);
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __EAR_TRIANGULATION_H__

