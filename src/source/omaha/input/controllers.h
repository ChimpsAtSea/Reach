#ifndef __CONTROLLERS_H__
#define __CONTROLLERS_H__
#pragma once

/* ---------- headers */

/* ---------- constants */

enum e_input_user_index
{
    k_input_user_none = -1,
    _input_user_none = -1,
    _input_user_0 = 0,
    k_number_of_input_users = 4
};

enum e_controller_index
{
    k_no_controller = -1,
    _controller_0 = 0,
    k_number_of_controllers = 4
};

#define VALID_CONTROLLER(controller_index) ((controller_index) >= 0 && (controller_index) < k_number_of_controllers)

/* ---------- definitions */

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __CONTROLLERS_H__
