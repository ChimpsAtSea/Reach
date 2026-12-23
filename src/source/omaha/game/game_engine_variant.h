#ifndef __GAME_ENGINE_VARIANT_H__
#define __GAME_ENGINE_VARIANT_H__
#pragma once

/* ---------- headers */

/* ---------- constants */

enum e_game_engine_type
{
    _game_engine_type_none = 0,
    _game_engine_type_campaign = 1,
    _game_engine_type_forge = 2,
    _game_engine_type_megalo = 3,
    _game_engine_type_survival = 4,
    _game_engine_type_5 = 5,
    k_game_engine_type_count = 6
};

/* ---------- definitions */

class c_bitstream;

class c_game_variant
{
public:
    c_game_variant(void);
    void encode(c_bitstream * packet) const;
    bool decode(c_bitstream * packet);
    void copy_from_and_validate(c_game_variant const * source);
    e_game_engine_type get_game_engine_index(void) const;

private:
    unsigned char m_data[0xF804];
};

/* ---------- prototypes */

extern bool game_engine_variant_is_valid(c_game_variant const * variant);
extern bool game_engine_variant_has_teams(c_game_variant const * variant);

#endif // __GAME_ENGINE_VARIANT_H__
