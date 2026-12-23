#pragma once
#ifndef __OBJECT_TYPES_H__
#define __OBJECT_TYPES_H__

/* ---------- headers */

#include "core\corelib\cseries\cseries_macros.h"

/* ---------- constants */

enum e_object_type
{
    _object_type_biped = 0,
    _object_type_vehicle = 1,
    _object_type_weapon = 2,
    _object_type_equipment = 3,
    _object_type_terminal = 4,
    _object_type_projectile = 5,
    _object_type_scenery = 6,
    _object_type_machine = 7,
    _object_type_control = 8,
    _object_type_sound_scenery = 9,
    _object_type_crate = 10,
    _object_type_creature = 11,
    _object_type_giant = 12,
    _object_type_effect_scenery = 13,
    _object_type_spawner = 14,
    k_object_type_count = 15,

    _object_type_mask_unit = FLAG(_object_type_biped) | FLAG(_object_type_vehicle) | FLAG(_object_type_giant),
    _object_type_mask_mover = _object_type_mask_unit | FLAG(_object_type_creature),
    _object_type_mask_weapon = FLAG(_object_type_weapon),
    _object_type_mask_equipment = FLAG(_object_type_equipment),
    _object_type_mask_biped = FLAG(_object_type_biped),
    _object_type_mask_vehicle = FLAG(_object_type_vehicle),
    _object_type_mask_giant = FLAG(_object_type_giant),
};

/* ---------- definitions */

class c_object_identifier
{
public:
    e_object_type get_type(void) const;

private:
    long m_unique_id;
    short m_origin_bsp_index;
    unsigned char m_type;
    unsigned char m_source;
};

/* ---------- prototypes */

extern short object_type_get_datum_size(e_object_type type);

#endif // __OBJECT_TYPES_H__
