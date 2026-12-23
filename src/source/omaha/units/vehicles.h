#pragma once
#ifndef __VEHICLES_H__
#define __VEHICLES_H__

/* ---------- constants */

static float const k_vehicle_suspension_ray_test_overcast_factor = 2.0f;
static float const k_vehicle_suspension_inverse_ray_test_overcast_factor = 1.0f / k_vehicle_suspension_ray_test_overcast_factor;

/* ---------- definitions */

struct s_vehicle_physics_cache
{
    unsigned char pad[32];
};

#endif // __VEHICLES_H__
