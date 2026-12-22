#pragma once
#ifndef __RASTERIZER_XENON_D3D_HELPERS_H__
#define __RASTERIZER_XENON_D3D_HELPERS_H__

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

struct D3DDevice;
struct D3DResource;

/* ---------- prototypes */

extern bool d3d_resource_locked_direct(D3DDevice * device, D3DResource * resource);
extern bool d3d_resource_is_locked_volatile(D3DResource * resource);

/* ---------- globals */

/* ---------- public code */

#endif // __RASTERIZER_XENON_D3D_HELPERS_H__
