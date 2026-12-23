#ifndef __REPLICATION_CONTROL_VIEW_H__
#define __REPLICATION_CONTROL_VIEW_H__
#pragma once

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

struct s_player_motion;
struct s_player_prediction;

class c_replication_control_view
{
public:
    void send_motion(long index, s_player_motion const * motion);
    bool retrieve_motion(long index, s_player_motion * motion);
    void send_prediction(long index, s_player_prediction const * prediction);
    bool retrieve_prediction(long index, s_player_prediction * prediction);
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __REPLICATION_CONTROL_VIEW_H__
