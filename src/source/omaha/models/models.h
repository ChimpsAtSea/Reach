#pragma once
#ifndef __MODELS_H__
#define __MODELS_H__

/* ---------- headers */

#include "omaha\memory\static_arrays.h"

/* ---------- definitions */

struct s_model_definition
{
    unsigned char pad0[356];
    c_big_flags_typed_no_init<long, 256> active_nodes;
};

#endif // __MODELS_H__
