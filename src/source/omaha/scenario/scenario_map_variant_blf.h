#ifndef __SCENARIO_MAP_VARIANT_BLF_H__
#define __SCENARIO_MAP_VARIANT_BLF_H__
#pragma once

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

class c_map_variant;

struct s_blffile_hopper_map_variant
{
    s_blffile_hopper_map_variant(void);

    unsigned char m_data[0x7070]; // 0xE5F0 - 30080 = 28784 = 0x7070
};

/* ---------- prototypes */

extern bool read_map_variant_blf_from_buffer(unsigned char * buffer, long buffer_size, s_blffile_hopper_map_variant * out_blf);
extern bool read_map_variant_from_blf(s_blffile_hopper_map_variant const * blf, c_map_variant * out_variant);

#endif // __SCENARIO_MAP_VARIANT_BLF_H__
