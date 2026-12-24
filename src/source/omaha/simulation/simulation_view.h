#ifndef __SIMULATION_VIEW_H__
#define __SIMULATION_VIEW_H__
#pragma once

/* ---------- headers */

#include "omaha\cseries\cseries.h"
#include "omaha\cseries\cseries_strings.h"
#include "omaha\game\players.h"
#include "omaha\memory\static_arrays.h"
#include "omaha\networking\messages\network_message_gateway.h"
#include "omaha\networking\transport\transport_security.h"

#pragma push_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\simulation\\simulation_view.h"

/* ---------- constants */

enum e_simulation_view_establishment_mode
{
    _simulation_view_establishment_mode_none = 0,
    k_simulation_view_establishment_mode_count
};

enum e_simulation_view_type
{
    _simulation_view_type_none = 0,
    _simulation_view_type_synchronous_to_remote_client = 1,
    _simulation_view_type_synchronous_to_remote_authority = 2,
    _simulation_view_type_distributed_to_remote_client = 3,
    _simulation_view_type_distributed_to_remote_authority = 4,
    k_simulation_view_type_count = 5
};

enum
{
    k_simulation_view_reason_count = 16
};

/* ---------- definitions */

class c_network_channel;
class c_network_channel_manager;
struct simulation_update;
struct s_simulation_update_metadata;
struct s_game_results_incremental_update;
struct s_network_message_synchronous_join_catchup;
enum e_network_synchronous_playback_control;
class c_replication_control_view;

class c_simulation_view
{
public:
    bool exists(void) const;
    bool client_in_game(void) const;
    c_flags_no_init<long, unsigned long, 16> get_acknowledged_player_mask(void) const;
    c_replication_control_view * get_control_view(void);

    long get_machine_index(void) const;
    long get_channel_index(void) const;
    char const * get_view_description(void) const;
    e_simulation_view_type view_type(void) const;
    void attach_channel(c_network_channel_manager * channel_manager, long channel_index, s_transport_secure_address const * secure_address);
    void no_longer_authority(void);
    bool observer_channel_backlogged(e_network_message_type message_type, bool a2) const;
    void observer_channel_set_waiting_on_backlog(e_network_message_type message_type, bool a2);
    bool is_client_view(void) const;
    bool is_synchronous(void) const;
    e_simulation_view_establishment_mode get_view_establishment_mode(void) const;
    long get_view_establishment_identifier(void) const;
    bool handle_remote_establishment(e_simulation_view_establishment_mode mode, long a2, long a3, unsigned char const * a4, bool a5, unsigned long a6);
    bool handle_player_acknowledge(c_flags_no_init<long, unsigned long, 16> a1, c_flags_no_init<long, unsigned long, 16> a2, s_player_identifier const * id);
    bool handle_synchronous_update(simulation_update const * update, s_simulation_update_metadata const * metadata, unsigned long a3, bool * a4);
    bool handle_synchronous_playback_control(e_network_synchronous_playback_control control, long a2, long a3, unsigned long a4);
    bool handle_synchronous_actions(long a1, long a2, unsigned long a3, s_static_array<s_player_action, 4> const & actions, unsigned long a5);
    bool handle_synchronous_acknowledge(long a1);
    bool handle_synchronous_join_catchup(s_network_message_synchronous_join_catchup const * message);
    bool handle_distributed_game_results(long a1, long a2, s_game_results_incremental_update const * update);

    bool is_distributed(void) const
    {
        assert_tag_debug_untracked_jul_11_2011(537, exists());
        return m_view_type == _simulation_view_type_distributed_to_remote_client || m_view_type == _simulation_view_type_distributed_to_remote_authority;
    }

    unsigned long get_connection_identifier(void) const
    {
        assert_tag_debug_untracked_jul_11_2011(580, exists());
        return m_connection_identifier;
    }

    long get_last_valid_view_establishment_identifier(void) const
    {
        assert_tag_debug_untracked_jul_11_2011(615, exists());
        assert_tag_debug_untracked_jul_11_2011(617, m_last_valid_view_establishment_identifier==NONE || m_last_valid_view_establishment_identifier>=0);
        return m_last_valid_view_establishment_identifier;
    }

    void set_illegal_view_establishment_identifier(long identifier)
    {
        assert_tag_debug_untracked_jul_11_2011(625, exists());
        assert_tag_debug_untracked_jul_11_2011(626, identifier==NONE || identifier>=0);
        m_illegal_view_establishment_identifier = identifier;
    }

    bool is_dead(long * out_reason) const
    {
        assert_tag_debug_untracked_jul_11_2011(655, exists());
        assert_tag_debug_untracked_jul_11_2011(656, m_view_death_reason>=0 && m_view_death_reason<k_simulation_view_reason_count);
        if (out_reason != NULL)
        {
            *out_reason = m_view_death_reason;
        }
        return m_view_death_reason != 0;
    }

    void get_machine_identifier(s_machine_identifier * identifier) const
    {
        assert_tag_debug_untracked_jul_11_2011(728, identifier);
        assert_tag_debug_untracked_jul_11_2011(729, exists());
        *identifier = m_machine_identifier;
    }

    void set_machine_index(long new_machine_index)
    {
        assert_tag_debug_untracked_jul_11_2011(748, exists());
        assert_tag_debug_untracked_jul_11_2011(749, new_machine_index>=0 && new_machine_index<k_network_maximum_machines_per_session);
        m_machine_index = new_machine_index;
    }

    void set_machine_name(char const * name)
    {
        assert_tag_debug_untracked_jul_11_2011(771, exists());
        csstrnzcpy(m_machine_name, name, sizeof(m_machine_name));
    }

    static char const * get_death_reason_string(long death_reason);

private:
    unsigned char m_pad_00[0x04];
    e_simulation_view_type m_view_type;
    unsigned char m_pad_08[0x18 - 0x08];
    s_machine_identifier m_machine_identifier;
    unsigned char m_pad_1E[0x20 - 0x1E];
    long m_machine_index;
    char m_machine_name[16];
    unsigned char m_pad_34[0x5C - 0x34];
    long m_view_death_reason;
    unsigned char m_pad_60[0x68 - 0x60];
    long m_last_valid_view_establishment_identifier;
    long m_illegal_view_establishment_identifier;
    unsigned char m_pad_70[0x7C - 0x70];
    unsigned long m_connection_identifier;
};

/* ---------- prototypes */

extern c_simulation_view * simulation_get_remote_view_by_channel(c_network_channel const * channel);
extern void simulation_destroy_update(simulation_update * update);

/* ---------- globals */

/* ---------- public code */

#pragma pop_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")

#endif // __SIMULATION_VIEW_H__
