#pragma once
#ifndef __NETWORK_SESSION_PARAMETERS_BASE_H__
#define __NETWORK_SESSION_PARAMETERS_BASE_H__

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

struct s_network_session_parameter_quality_data
{
    long m_field_00;
    float m_field_04;
};

struct s_network_session_parameter_speculative_migration
{
    long m_field_00;
    float m_required_quality_improvement;
    unsigned char m_pad_08[8];
};

class c_network_session_parameter_base
{
public:
    bool get_allowed(void) const;
    virtual void vslot_00(void) {}
    virtual void vslot_01(void) {}
    virtual void vslot_02(void) {}
    virtual void vslot_03(void) {}
    virtual void vslot_04(void) {}
    virtual void vslot_05(void) {}
    virtual void vslot_06(void) {}
    virtual void vslot_07(void) {}
    virtual void vslot_08(void) {}
    virtual void vslot_09(void) {}
    virtual void vslot_10(void) {}
    virtual void vslot_11(void) {}
    virtual void vslot_12(void) {}
    virtual void vslot_13(void) {}
    virtual void vslot_14(void) {}
    virtual void vslot_15(void) {}
    virtual void vslot_16(void) {}
    virtual void vslot_17(void) {}
    virtual void vslot_18(void) {}
};

template<typename t_type>
class c_generic_network_session_parameter_data :
    public c_network_session_parameter_base
{
};

template<typename t_type>
class c_generic_network_session_parameter :
    public c_generic_network_session_parameter_data<t_type>
{
public:
    virtual t_type const * get(void) const { return 0; }
    virtual t_type const * get_request(void) const { return 0; }
    virtual bool set(t_type const * value) { return false; }
    virtual bool request_change(t_type const * value) { return false; }
};

class c_network_session_parameter_quality :
    public c_network_session_parameter_base
{
public:
    virtual s_network_session_parameter_quality_data const * get_value_internal(void) const { return 0; }
    virtual void vslot_20(void) {}
    virtual void set_speculative_migration(s_network_session_parameter_speculative_migration const * migration) {}
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __NETWORK_SESSION_PARAMETERS_BASE_H__
