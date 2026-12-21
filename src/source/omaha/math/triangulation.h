#ifndef __TRIANGULATION_H__
#define __TRIANGULATION_H__
#pragma once

/* ---------- headers */

#include "omaha\math\real_math.h"

/* ---------- constants */

/* ---------- definitions */

template <long k_maximum_points>
class c_triangulation
{
public:
    bool calculate(real_point3d const * points, long count, vector3d const * normal);

protected:
    unsigned char m_storage[368];
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __TRIANGULATION_H__

