#ifndef __SIMULATION_WATCHER_H__
#define __SIMULATION_WATCHER_H__
#pragma once

/* ---------- headers */

#include "omaha\game\players.h"
#include "omaha\memory\static_arrays.h"
#include "omaha\networking\delivery\network_channel_manager.h"
#include "omaha\networking\logic\network_banhammer.h"
#include "omaha\networking\session\network_session.h"
#include "omaha\simulation\simulation_players.h"

/* ---------- constants */

enum e_simulation_status
{
    _simulation_status_0 = 0,
    _simulation_status_1 = 1,
    _simulation_status_2 = 2,
    _simulation_status_3 = 3,
    _simulation_status_4 = 4,
    _simulation_status_5 = 5,
    _simulation_status_6 = 6,
    _simulation_status_7 = 7,
    _simulation_status_8 = 8,
    _simulation_status_9 = 9,
    _simulation_status_10 = 10,
    _simulation_status_11 = 11,
    _simulation_status_12 = 12,
    _simulation_status_13 = 13,
    k_simulation_status_count = 14
};

/* ---------- definitions */

class c_simulation_world;
struct simulation_machine_update;
struct simulation_player_update;

class c_simulation_watcher :
    public c_network_channel_owner
{
public:
    virtual bool desire_channel_heartbeat(long channel_index) const;
    virtual e_network_channel_owner_state channel_get_state(long channel_index) const;
    virtual bool attempt_channel_reconnection(long channel_index, bool allow_reconnection) const;
    virtual void notify_channel_connection(long channel_index, unsigned long connection_identifier, bool connected);
    virtual void notify_channel_died(long channel_index);

    void initialize_watcher(c_simulation_world * world);
    void destroy_watcher(void);
    void reset_tracking_arrays(void);
    void setup_connection(void);
    bool maintain_connection(void);
    void handle_new_gamestate(unsigned long game_state_proc_flags);
    void handle_player_creation(void);
    void handle_player_leave_game(long player_index);
    bool need_to_generate_updates(void) const;
    void generate_machine_update(bool * out_valid, simulation_machine_update * machine_update);
    void generate_player_updates(long * player_update_count, long maximum_player_update_count, simulation_player_update * player_updates);
    void generate_player_updates_from_changed_session_membership(long * player_update_count, long maximum_player_update_count, simulation_player_update * player_updates);
    bool get_pending_acknowledgement(
        bool force_acknowledgement,
        c_flags<long, unsigned long, 16> * machine_valid_mask,
        s_machine_identifier * machine_identifiers,
        c_flags_no_init<long, unsigned long, 16> * player_valid_mask,
        c_flags_no_init<long, unsigned long, 16> * player_in_game_mask,
        s_player_identifier * player_identifiers);
    void log_acknowledgement_status(
        bool forced,
        c_flags<long, unsigned long, 16> machine_valid_mask,
        c_flags_no_init<long, unsigned long, 16> player_valid_mask,
        c_flags_no_init<long, unsigned long, 16> player_in_game_mask) const;
    long get_machine_index_by_identifier(s_machine_identifier const * remote_machine_identifier) const;
    c_flags_no_init<long, unsigned long, 16> get_player_in_game_mask(void) const;
    c_flags<long, unsigned long, 16> get_machine_valid_mask(void) const;
    bool boot_machine(s_machine_identifier const * identifier, e_network_session_boot_reason reason) const;
    void boot_machines(c_flags<long, unsigned long, 16> machine_mask, e_network_session_boot_reason reason) const;
    bool in_online_networked_session(long * out_peer_count) const;
    void notify_game_revert(void);
    c_flags<e_network_banhammer_ban_flags, unsigned short, 16> get_machine_ban_flags(long machine_index) const;
    long get_machine_RTT_latency_ms(long machine_index) const;
    bool get_player_is_in_game(long player_index, s_player_identifier const * player_identifier) const;
    bool get_machine_is_host(s_machine_identifier const * machine_identifier) const;
    bool get_machine_connectivity(s_machine_identifier const * machine_identifier) const;
    void describe_status(char * buffer, long buffer_length) const;
    e_simulation_status describe_status_simple(void) const;

private:
    static simulation_player_update * player_update_allocate(long * player_update_count, long maximum_player_update_count, simulation_player_update * player_updates);
    static bool player_update_must_leave_game(
        long player_index,
        s_player_collection_player const * player,
        c_flags<long, unsigned long, 16> peer_valid_flags,
        s_machine_identifier const * network_machine_identifiers,
        c_flags_no_init<long, unsigned long, 16> network_player_valid_flags,
        s_network_session_player const * network_players);
    static void player_update_find_swap_location(
        s_player_collection const * players,
        long add_player_index,
        s_player_identifier const * add_player_identifier,
        long * swap_player_index,
        bool * remove_existing_player);
    bool update_machines(
        s_transport_secure_address const * session_host_address,
        long local_peer_index,
        long session_local_update_number,
        long membership_update_number,
        c_flags<long, unsigned long, 16> peer_valid_flags,
        s_network_session_peer const * peers);
    void apply_machines_to_players(void);
    bool maintain_simulation_authority(
        c_network_session const * session,
        long local_peer_index,
        c_flags<long, unsigned long, 16> peer_valid_flags,
        s_network_session_peer const * peers);
    bool maintain_simulation_client(long local_peer_index);
    bool setup_view(long machine_index, s_network_session_peer const * session_peer, long channel_index);

    c_simulation_world * m_world;
    c_network_channel_manager * m_channel_manager;
    c_network_session * m_session;
    long m_machine_last_local_update_number;
    long m_machine_last_membership_update_number;
    long m_player_last_membership_update_number;
    c_flags<long, unsigned long, 16> m_machine_valid_mask;
    long m_local_machine_index;
    s_machine_identifier m_machine_identifiers[16];
    bool m_machine_update_valid;
    unsigned char m_pad_85[3];
    s_player_collection m_player_collection;
    c_flags_no_init<long, unsigned long, 16> m_player_collection_machine_valid_mask;
    s_machine_identifier m_player_collection_machine_identifiers[16];
    bool m_player_acknowledgement_pending;
    bool m_game_reverted;
    unsigned char m_pad_1176[2];
    long m_illegal_view_establishment_identifier;
};

/* ---------- prototypes */

extern unsigned __int64 player_identifier_extract_actual_player_identifier(s_player_identifier identifier);

/* ---------- globals */

/* ---------- public code */

#endif // __SIMULATION_WATCHER_H__
