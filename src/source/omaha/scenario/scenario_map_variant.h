#ifndef __SCENARIO_MAP_VARIANT_H__
#define __SCENARIO_MAP_VARIANT_H__
#pragma once

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

enum e_map_id;

class c_map_variant
{
public:
    c_map_variant(void);
    ~c_map_variant(void);
    bool validate(void);
    bool validate(e_map_id map_id);
    e_map_id get_map_id(void) const;

private:
    unsigned char m_data[0xD9AC];
};

#endif // __SCENARIO_MAP_VARIANT_H__
