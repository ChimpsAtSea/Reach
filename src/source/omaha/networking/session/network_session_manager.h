#pragma once
#ifndef __NETWORK_SESSION_MANAGER_H__
#define __NETWORK_SESSION_MANAGER_H__

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

class c_network_session;
struct s_transport_secure_identifier;

class c_network_session_manager
{
public:
    c_network_session * get_session(s_transport_secure_identifier const * id) const;
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __NETWORK_SESSION_MANAGER_H__
