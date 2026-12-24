/* ---------- headers */

#include "omaha\networking\messages\network_message_handler.h"

#include <string.h>

#include "core\corelib\cseries\cseries_asserts.h"
#include "core\corelib\cseries\cseries_events.h"
#include "baselib\system_time_xenon.h"
#include "omaha\cseries\cseries.h"
#include "omaha\networking\network_memory.h"
#include "omaha\networking\network_time.h"
#include "omaha\networking\network_utilities.h"
#include "omaha\networking\delivery\network_channel.h"
#include "omaha\networking\delivery\network_channel_manager.h"
#include "omaha\networking\delivery\network_link.h"
#include "omaha\networking\logic\network_broadcast_search.h"
#include "omaha\networking\logic\network_life_cycle.h"
#include "omaha\networking\messages\network_message_queue.h"
#include "omaha\networking\messages\network_message_type_collection.h"
#include "omaha\networking\messages\network_messages_connect.h"
#include "omaha\networking\messages\network_messages_out_of_band.h"
#include "omaha\networking\messages\network_messages_session_membership.h"
#include "omaha\networking\messages\network_messages_session_parameters.h"
#include "omaha\networking\messages\network_messages_session_protocol.h"
#include "omaha\networking\messages\network_messages_simulation.h"
#include "omaha\networking\messages\network_messages_simulation_distributed.h"
#include "omaha\networking\messages\network_messages_simulation_synchronous.h"
#include "omaha\networking\messages\network_messages_test.h"
#include "omaha\networking\session\network_session.h"
#include "omaha\networking\session\network_session_manager.h"
#include "omaha\networking\session\network_session_parameter_types.h"
#include "omaha\game\player_rewards\player_grade_definitions.h"
#include "omaha\networking\session\network_session_parameters_matchmaking.h"
#include "omaha\units\units.h"
#include "omaha\game\player_control.h"
#include "omaha\sound\game_sound.h"
#include "omaha\simulation\simulation_queue.h"
#include "omaha\simulation\simulation_view.h"
#include "omaha\simulation\simulation_world.h"
#include "omaha\networking\test\network_test_messages.h"
#include "omaha\networking\transport\transport_address.h"
#include "omaha\networking\transport\transport_security.h"
#include "omaha\game\game_engine.h"

#pragma push_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\networking\\messages\\network_message_handler.cpp"

/* ---------- public code */

bool c_network_message_handler::initialize_handler(
    c_network_link * link,
    c_network_message_type_collection const * message_types,
    c_network_message_gateway * message_gateway)
{
    assert_tag_debug_untracked_jul_11_2011(51, !m_initialized);
    assert_tag_debug_untracked_jul_11_2011(52, link);
    assert_tag_debug_untracked_jul_11_2011(53, message_types);
    assert_tag_debug_untracked_jul_11_2011(54, message_gateway);

    m_link = link;
    m_message_types = message_types;
    m_message_gateway = message_gateway;
    m_message_gateway->attach_handler(this);
    m_channel_manager = NULL;
    m_session_manager = NULL;
    m_initialized = true;
    return m_initialized;
}

void c_network_message_handler::register_session_manager(c_network_session_manager * session_manager)
{
    assert_tag_debug_untracked_jul_11_2011(78, m_initialized);
    assert_tag_debug_untracked_jul_11_2011(80, session_manager);
    assert_tag_debug_untracked_jul_11_2011(81, m_session_manager==NULL);
    m_session_manager = session_manager;
}

void c_network_message_handler::register_channel_manager(c_network_channel_manager * channel_manager)
{
    assert_tag_debug_untracked_jul_11_2011(91, m_initialized);
    assert_tag_debug_untracked_jul_11_2011(92, channel_manager);
    assert_tag_debug_untracked_jul_11_2011(95, m_channel_manager==NULL);
    m_channel_manager = channel_manager;
}

void c_network_message_handler::destroy_handler(void)
{
    if (m_initialized)
    {
        if (m_message_gateway != NULL)
        {
            m_message_gateway->attach_handler(NULL);
            m_message_gateway = NULL;
        }
        m_session_manager = NULL;
        m_message_types = NULL;
        m_link = NULL;
        m_initialized = false;
    }
}

void c_network_message_handler::handle_out_of_band_message(
    transport_address const * incoming_address,
    unsigned long incoming_flags,
    e_network_message_type message_type,
    long message_storage_size,
    void const * message_storage)
{
    assert_tag_debug_untracked_jul_11_2011(132, m_initialized);

    generate_event(
        _event_verbose,
        "networking:messages:handler: %d/%s received out-of-band from '%s'",
        message_type,
        m_message_types->get_message_type_name(message_type),
        transport_address_get_string(incoming_address));

    switch (message_type)
    {
        case _network_message_type_ping:
            assert_tag_debug_untracked_jul_11_2011(147, message_storage_size==sizeof(s_network_message_ping));
            handle_ping(incoming_address, incoming_flags, static_cast<s_network_message_ping const *>(message_storage));
            break;

        case _network_message_type_pong:
            assert_tag_debug_untracked_jul_11_2011(148, message_storage_size==sizeof(s_network_message_pong));
            handle_pong(incoming_address, incoming_flags, static_cast<s_network_message_pong const *>(message_storage));
            break;

        case _network_message_type_broadcast_search:
            assert_tag_debug_untracked_jul_11_2011(149, message_storage_size==sizeof(s_network_message_broadcast_search));
            handle_broadcast_search(incoming_address, incoming_flags, static_cast<s_network_message_broadcast_search const *>(message_storage));
            break;

        case _network_message_type_broadcast_reply:
            assert_tag_debug_untracked_jul_11_2011(150, message_storage_size==sizeof(s_network_message_broadcast_reply));
            handle_broadcast_reply(incoming_address, incoming_flags, static_cast<s_network_message_broadcast_reply const *>(message_storage));
            break;

        case _network_message_type_connect_request:
            assert_tag_debug_untracked_jul_11_2011(151, message_storage_size==sizeof(s_network_message_connect_request));
            handle_connect_request(incoming_address, incoming_flags, static_cast<s_network_message_connect_request const *>(message_storage));
            break;

        case _network_message_type_join_request:
            assert_tag_debug_untracked_jul_11_2011(152, message_storage_size==sizeof(s_network_message_join_request));
            handle_join_request(incoming_address, incoming_flags, static_cast<s_network_message_join_request const *>(message_storage));
            break;

        case _network_message_type_peer_connect:
            assert_tag_debug_untracked_jul_11_2011(153, message_storage_size==sizeof(s_network_message_peer_connect));
            handle_peer_connect(incoming_address, incoming_flags, static_cast<s_network_message_peer_connect const *>(message_storage));
            break;

        case _network_message_type_join_abort:
            assert_tag_debug_untracked_jul_11_2011(154, message_storage_size==sizeof(s_network_message_join_abort));
            handle_join_abort(incoming_address, incoming_flags, static_cast<s_network_message_join_abort const *>(message_storage));
            break;

        case _network_message_type_join_refuse:
            assert_tag_debug_untracked_jul_11_2011(155, message_storage_size==sizeof(s_network_message_join_refuse));
            handle_join_refuse(incoming_address, incoming_flags, static_cast<s_network_message_join_refuse const *>(message_storage));
            break;

        case _network_message_type_leave_acknowledge:
            assert_tag_debug_untracked_jul_11_2011(156, message_storage_size==sizeof(s_network_message_leave_acknowledge));
            handle_leave_acknowledge(incoming_address, incoming_flags, static_cast<s_network_message_leave_acknowledge const *>(message_storage));
            break;

        case _network_message_type_session_disband:
            assert_tag_debug_untracked_jul_11_2011(157, message_storage_size==sizeof(s_network_message_session_disband));
            handle_session_disband(incoming_address, incoming_flags, static_cast<s_network_message_session_disband const *>(message_storage));
            break;

        case _network_message_type_session_boot:
            assert_tag_debug_untracked_jul_11_2011(158, message_storage_size==sizeof(s_network_message_session_boot));
            handle_session_boot(incoming_address, incoming_flags, static_cast<s_network_message_session_boot const *>(message_storage));
            break;

        case _network_message_type_election:
            assert_tag_debug_untracked_jul_11_2011(159, message_storage_size==sizeof(s_network_message_election));
            handle_election(incoming_address, incoming_flags, static_cast<s_network_message_election const *>(message_storage));
            break;

        case _network_message_type_election_refuse:
            assert_tag_debug_untracked_jul_11_2011(160, message_storage_size==sizeof(s_network_message_election_refuse));
            handle_election_refuse(incoming_address, incoming_flags, static_cast<s_network_message_election_refuse const *>(message_storage));
            break;

        case _network_message_type_time_synchronize:
            assert_tag_debug_untracked_jul_11_2011(161, message_storage_size==sizeof(s_network_message_time_synchronize));
            handle_time_synchronize(incoming_address, incoming_flags, static_cast<s_network_message_time_synchronize const *>(message_storage));
            break;

        case _network_message_type_host_reestablish:
            assert_tag_debug_untracked_jul_11_2011(162, message_storage_size==sizeof(s_network_message_host_reestablish));
            handle_host_reestablish(incoming_address, incoming_flags, static_cast<s_network_message_host_reestablish const *>(message_storage));
            break;

        case _network_message_type_leave_session:
            assert_tag_debug_untracked_jul_11_2011(163, message_storage_size==sizeof(s_network_message_leave_session));
            handle_leave_session(incoming_address, incoming_flags, static_cast<s_network_message_leave_session const *>(message_storage));
            break;

        case _network_message_type_connect_refuse:
        {
            c_network_channel * channel = c_network_link::get_associated_channel(incoming_address);
            if (channel != NULL)
            {
                assert_tag_debug_untracked_jul_11_2011(174, message_storage_size==sizeof(s_network_message_connect_refuse));
                handle_connect_refuse(channel, incoming_flags, static_cast<s_network_message_connect_refuse const *>(message_storage));
            }
            break;
        }

        case _network_message_type_connect_establish:
        {
            c_network_channel * channel = c_network_link::get_associated_channel(incoming_address);
            if (channel != NULL)
            {
                assert_tag_debug_untracked_jul_11_2011(186, message_storage_size==sizeof(s_network_message_connect_establish));
                handle_connect_establish(channel, incoming_flags, static_cast<s_network_message_connect_establish const *>(message_storage));
            }
            break;
        }

        case _network_message_type_connect_closed:
        {
            c_network_channel * channel = c_network_link::get_associated_channel(incoming_address);
            if (channel != NULL)
            {
                assert_tag_debug_untracked_jul_11_2011(198, message_storage_size==sizeof(s_network_message_connect_closed));
                handle_connect_closed(channel, incoming_flags, static_cast<s_network_message_connect_closed const *>(message_storage));
            }
            break;
        }

        default:
            generate_event(
                _event_warning,
                "networking:messages:handler: %d/%s from '%s' cannot be handled out-of-band, discarding",
                message_type,
                m_message_types->get_message_type_name(message_type),
                transport_address_get_string(incoming_address));
            break;
    }
}

void c_network_message_handler::handle_channel_message(
    c_network_channel * channel,
    unsigned long incoming_flags,
    e_network_message_type message_type,
    long message_storage_size,
    void const * message_storage)
{
    assert_tag_debug_untracked_jul_11_2011(222, m_initialized);

    switch (message_type)
    {
        case _network_message_type_leave_session:
        {
            c_transport_address_list remote_addresses;
            if (channel->connected() && channel->get_remote_address_list(&remote_addresses))
            {
                c_transport_address_list_iterator addr_iterator;
                transport_address remote_address;
                remote_addresses.iterator_new(&addr_iterator);
                bool first_address_valid = remote_addresses.iterator_next(&addr_iterator, &remote_address);
                assert_tag_debug_untracked_jul_11_2011(268, first_address_valid);
                handle_leave_session(&remote_address, incoming_flags, static_cast<s_network_message_leave_session const *>(message_storage));
            }
            else
            {
                generate_event(
                    _event_warning,
                    "networking:messages:handler: %d/%s received over CLOSED channel '%s'",
                    _network_message_type_leave_session,
                    m_message_types->get_message_type_name(_network_message_type_leave_session),
                    channel->get_name());
            }
            break;
        }

        case _network_message_type_session_disband:
        {
            c_transport_address_list remote_addresses;
            if (channel->connected() && channel->get_remote_address_list(&remote_addresses))
            {
                c_transport_address_list_iterator addr_iterator;
                transport_address remote_address;
                remote_addresses.iterator_new(&addr_iterator);
                bool first_address_valid = remote_addresses.iterator_next(&addr_iterator, &remote_address);
                assert_tag_debug_untracked_jul_11_2011(269, first_address_valid);
                handle_session_disband(&remote_address, incoming_flags, static_cast<s_network_message_session_disband const *>(message_storage));
            }
            else
            {
                generate_event(
                    _event_warning,
                    "networking:messages:handler: %d/%s received over CLOSED channel '%s'",
                    _network_message_type_session_disband,
                    m_message_types->get_message_type_name(_network_message_type_session_disband),
                    channel->get_name());
            }
            break;
        }

        case _network_message_type_session_boot:
        {
            c_transport_address_list remote_addresses;
            if (channel->connected() && channel->get_remote_address_list(&remote_addresses))
            {
                c_transport_address_list_iterator addr_iterator;
                transport_address remote_address;
                remote_addresses.iterator_new(&addr_iterator);
                bool first_address_valid = remote_addresses.iterator_next(&addr_iterator, &remote_address);
                assert_tag_debug_untracked_jul_11_2011(270, first_address_valid);
                handle_session_boot(&remote_address, incoming_flags, static_cast<s_network_message_session_boot const *>(message_storage));
            }
            else
            {
                generate_event(
                    _event_warning,
                    "networking:messages:handler: %d/%s received over CLOSED channel '%s'",
                    _network_message_type_session_boot,
                    m_message_types->get_message_type_name(_network_message_type_session_boot),
                    channel->get_name());
            }
            break;
        }

        case _network_message_type_host_handoff:
            assert_tag_debug_untracked_jul_11_2011(271, message_storage_size==sizeof(s_network_message_host_handoff));
            if (channel->connected())
            {
                handle_host_handoff(channel, incoming_flags, static_cast<s_network_message_host_handoff const *>(message_storage));
            }
            else
            {
                generate_event(
                    _event_message,
                    "networking:message:handler: %d/%s received over a non-connected channel '%s', discarding",
                    _network_message_type_host_handoff,
                    m_message_types->get_message_type_name(_network_message_type_host_handoff),
                    channel->get_name());
            }
            break;

        case _network_message_type_peer_handoff:
            assert_tag_debug_untracked_jul_11_2011(272, message_storage_size==sizeof(s_network_message_peer_handoff));
            if (channel->connected())
            {
                handle_peer_handoff(channel, incoming_flags, static_cast<s_network_message_peer_handoff const *>(message_storage));
            }
            else
            {
                generate_event(
                    _event_message,
                    "networking:message:handler: %d/%s received over a non-connected channel '%s', discarding",
                    _network_message_type_peer_handoff,
                    m_message_types->get_message_type_name(_network_message_type_peer_handoff),
                    channel->get_name());
            }
            break;

        case _network_message_type_host_transition:
            assert_tag_debug_untracked_jul_11_2011(273, message_storage_size==sizeof(s_network_message_host_transition));
            if (channel->connected())
            {
                handle_host_transition(channel, incoming_flags, static_cast<s_network_message_host_transition const *>(message_storage));
            }
            else
            {
                generate_event(
                    _event_message,
                    "networking:message:handler: %d/%s received over a non-connected channel '%s', discarding",
                    _network_message_type_host_transition,
                    m_message_types->get_message_type_name(_network_message_type_host_transition),
                    channel->get_name());
            }
            break;

        case _network_message_type_host_reestablish:
        {
            c_transport_address_list remote_addresses;
            if (channel->connected() && channel->get_remote_address_list(&remote_addresses))
            {
                c_transport_address_list_iterator addr_iterator;
                transport_address remote_address;
                remote_addresses.iterator_new(&addr_iterator);
                bool first_address_valid = remote_addresses.iterator_next(&addr_iterator, &remote_address);
                assert_tag_debug_untracked_jul_11_2011(274, first_address_valid);
                handle_host_reestablish(&remote_address, incoming_flags, static_cast<s_network_message_host_reestablish const *>(message_storage));
            }
            else
            {
                generate_event(
                    _event_warning,
                    "networking:messages:handler: %d/%s received over CLOSED channel '%s'",
                    _network_message_type_host_reestablish,
                    m_message_types->get_message_type_name(_network_message_type_host_reestablish),
                    channel->get_name());
            }
            break;
        }

        case _network_message_type_host_decline:
            assert_tag_debug_untracked_jul_11_2011(275, message_storage_size==sizeof(s_network_message_host_decline));
            if (channel->connected())
            {
                handle_host_decline(channel, incoming_flags, static_cast<s_network_message_host_decline const *>(message_storage));
            }
            else
            {
                generate_event(
                    _event_message,
                    "networking:message:handler: %d/%s received over a non-connected channel '%s', discarding",
                    _network_message_type_host_decline,
                    m_message_types->get_message_type_name(_network_message_type_host_decline),
                    channel->get_name());
            }
            break;

        case _network_message_type_peer_reestablish:
            assert_tag_debug_untracked_jul_11_2011(276, message_storage_size==sizeof(s_network_message_peer_reestablish));
            if (channel->connected())
            {
                handle_peer_reestablish(channel, incoming_flags, static_cast<s_network_message_peer_reestablish const *>(message_storage));
            }
            else
            {
                generate_event(
                    _event_message,
                    "networking:message:handler: %d/%s received over a non-connected channel '%s', discarding",
                    _network_message_type_peer_reestablish,
                    m_message_types->get_message_type_name(_network_message_type_peer_reestablish),
                    channel->get_name());
            }
            break;

        case _network_message_type_peer_establish:
            assert_tag_debug_untracked_jul_11_2011(277, message_storage_size==sizeof(s_network_message_peer_establish));
            if (channel->connected())
            {
                handle_peer_establish(channel, incoming_flags, static_cast<s_network_message_peer_establish const *>(message_storage));
            }
            else
            {
                generate_event(
                    _event_message,
                    "networking:message:handler: %d/%s received over a non-connected channel '%s', discarding",
                    _network_message_type_peer_establish,
                    m_message_types->get_message_type_name(_network_message_type_peer_establish),
                    channel->get_name());
            }
            break;

        case _network_message_type_election:
        {
            c_transport_address_list remote_addresses;
            if (channel->connected() && channel->get_remote_address_list(&remote_addresses))
            {
                c_transport_address_list_iterator addr_iterator;
                transport_address remote_address;
                remote_addresses.iterator_new(&addr_iterator);
                bool first_address_valid = remote_addresses.iterator_next(&addr_iterator, &remote_address);
                assert_tag_debug_untracked_jul_11_2011(278, first_address_valid);
                handle_election(&remote_address, incoming_flags, static_cast<s_network_message_election const *>(message_storage));
            }
            else
            {
                generate_event(
                    _event_warning,
                    "networking:messages:handler: %d/%s received over CLOSED channel '%s'",
                    _network_message_type_election,
                    m_message_types->get_message_type_name(_network_message_type_election),
                    channel->get_name());
            }
            break;
        }

        case _network_message_type_election_refuse:
        {
            c_transport_address_list remote_addresses;
            if (channel->connected() && channel->get_remote_address_list(&remote_addresses))
            {
                c_transport_address_list_iterator addr_iterator;
                transport_address remote_address;
                remote_addresses.iterator_new(&addr_iterator);
                bool first_address_valid = remote_addresses.iterator_next(&addr_iterator, &remote_address);
                assert_tag_debug_untracked_jul_11_2011(279, first_address_valid);
                handle_election_refuse(&remote_address, incoming_flags, static_cast<s_network_message_election_refuse const *>(message_storage));
            }
            else
            {
                generate_event(
                    _event_warning,
                    "networking:messages:handler: %d/%s received over CLOSED channel '%s'",
                    _network_message_type_election_refuse,
                    m_message_types->get_message_type_name(_network_message_type_election_refuse),
                    channel->get_name());
            }
            break;
        }

        case _network_message_type_membership_update:
            assert_tag_debug_untracked_jul_11_2011(280, message_storage_size==sizeof(s_network_message_membership_update));
            if (channel->connected())
            {
                handle_membership_update(channel, incoming_flags, static_cast<s_network_message_membership_update const *>(message_storage));
            }
            else
            {
                generate_event(
                    _event_message,
                    "networking:message:handler: %d/%s received over a non-connected channel '%s', discarding",
                    _network_message_type_membership_update,
                    m_message_types->get_message_type_name(_network_message_type_membership_update),
                    channel->get_name());
            }
            break;

        case _network_message_type_peer_properties:
            assert_tag_debug_untracked_jul_11_2011(281, message_storage_size==sizeof(s_network_message_peer_properties));
            if (channel->connected())
            {
                handle_peer_properties(channel, incoming_flags, static_cast<s_network_message_peer_properties const *>(message_storage));
            }
            else
            {
                generate_event(
                    _event_message,
                    "networking:message:handler: %d/%s received over a non-connected channel '%s', discarding",
                    _network_message_type_peer_properties,
                    m_message_types->get_message_type_name(_network_message_type_peer_properties),
                    channel->get_name());
            }
            break;

        case _network_message_type_delegate_leadership:
            assert_tag_debug_untracked_jul_11_2011(282, message_storage_size==sizeof(s_network_message_delegate_leadership));
            if (channel->connected())
            {
                handle_delegate_leadership(channel, incoming_flags, static_cast<s_network_message_delegate_leadership const *>(message_storage));
            }
            else
            {
                generate_event(
                    _event_message,
                    "networking:message:handler: %d/%s received over a non-connected channel '%s', discarding",
                    _network_message_type_delegate_leadership,
                    m_message_types->get_message_type_name(_network_message_type_delegate_leadership),
                    channel->get_name());
            }
            break;

        case _network_message_type_boot_machine:
            assert_tag_debug_untracked_jul_11_2011(283, message_storage_size==sizeof(s_network_message_boot_machine));
            if (channel->connected())
            {
                handle_boot_machine(channel, incoming_flags, static_cast<s_network_message_boot_machine const *>(message_storage));
            }
            else
            {
                generate_event(
                    _event_message,
                    "networking:message:handler: %d/%s received over a non-connected channel '%s', discarding",
                    _network_message_type_boot_machine,
                    m_message_types->get_message_type_name(_network_message_type_boot_machine),
                    channel->get_name());
            }
            break;

        case _network_message_type_player_add:
            assert_tag_debug_untracked_jul_11_2011(284, message_storage_size==sizeof(s_network_message_player_add));
            if (channel->connected())
            {
                handle_player_add(channel, incoming_flags, static_cast<s_network_message_player_add const *>(message_storage));
            }
            else
            {
                generate_event(
                    _event_message,
                    "networking:message:handler: %d/%s received over a non-connected channel '%s', discarding",
                    _network_message_type_player_add,
                    m_message_types->get_message_type_name(_network_message_type_player_add),
                    channel->get_name());
            }
            break;

        case _network_message_type_player_refuse:
            assert_tag_debug_untracked_jul_11_2011(285, message_storage_size==sizeof(s_network_message_player_refuse));
            if (channel->connected())
            {
                handle_player_refuse(channel, incoming_flags, static_cast<s_network_message_player_refuse const *>(message_storage));
            }
            else
            {
                generate_event(
                    _event_message,
                    "networking:message:handler: %d/%s received over a non-connected channel '%s', discarding",
                    _network_message_type_player_refuse,
                    m_message_types->get_message_type_name(_network_message_type_player_refuse),
                    channel->get_name());
            }
            break;

        case _network_message_type_player_remove:
            assert_tag_debug_untracked_jul_11_2011(286, message_storage_size==sizeof(s_network_message_player_remove));
            if (channel->connected())
            {
                handle_player_remove(channel, incoming_flags, static_cast<s_network_message_player_remove const *>(message_storage));
            }
            else
            {
                generate_event(
                    _event_message,
                    "networking:message:handler: %d/%s received over a non-connected channel '%s', discarding",
                    _network_message_type_player_remove,
                    m_message_types->get_message_type_name(_network_message_type_player_remove),
                    channel->get_name());
            }
            break;

        case _network_message_type_player_properties:
            assert_tag_debug_untracked_jul_11_2011(287, message_storage_size==sizeof(s_network_message_player_properties));
            if (channel->connected())
            {
                handle_player_properties(channel, incoming_flags, static_cast<s_network_message_player_properties const *>(message_storage));
            }
            else
            {
                generate_event(
                    _event_message,
                    "networking:message:handler: %d/%s received over a non-connected channel '%s', discarding",
                    _network_message_type_player_properties,
                    m_message_types->get_message_type_name(_network_message_type_player_properties),
                    channel->get_name());
            }
            break;

        case _network_message_type_parameters_update:
            assert_tag_debug_untracked_jul_11_2011(288, message_storage_size==sizeof(s_network_message_parameters_update));
            if (channel->connected())
            {
                handle_parameters_update(channel, incoming_flags, static_cast<s_network_message_parameters_update const *>(message_storage));
            }
            else
            {
                generate_event(
                    _event_message,
                    "networking:message:handler: %d/%s received over a non-connected channel '%s', discarding",
                    _network_message_type_parameters_update,
                    m_message_types->get_message_type_name(_network_message_type_parameters_update),
                    channel->get_name());
            }
            break;

        case _network_message_type_parameters_request:
            assert_tag_debug_untracked_jul_11_2011(289, message_storage_size==sizeof(s_network_message_parameters_request));
            if (channel->connected())
            {
                handle_parameters_request(channel, incoming_flags, static_cast<s_network_message_parameters_request const *>(message_storage));
            }
            else
            {
                generate_event(
                    _event_message,
                    "networking:message:handler: %d/%s received over a non-connected channel '%s', discarding",
                    _network_message_type_parameters_request,
                    m_message_types->get_message_type_name(_network_message_type_parameters_request),
                    channel->get_name());
            }
            break;

        case _network_message_type_security:
            assert_tag_debug_untracked_jul_11_2011(290, message_storage_size==sizeof(s_network_message_security));
            if (channel->connected())
            {
                handle_security(channel, incoming_flags, static_cast<s_network_message_security const *>(message_storage));
            }
            else
            {
                generate_event(
                    _event_message,
                    "networking:message:handler: %d/%s received over a non-connected channel '%s', discarding",
                    _network_message_type_security,
                    m_message_types->get_message_type_name(_network_message_type_security),
                    channel->get_name());
            }
            break;

        case _network_message_type_view_establishment:
            assert_tag_debug_untracked_jul_11_2011(291, message_storage_size==sizeof(s_network_message_view_establishment));
            if (channel->connected())
            {
                handle_view_establishment(channel, incoming_flags, static_cast<s_network_message_view_establishment const *>(message_storage));
            }
            else
            {
                generate_event(
                    _event_message,
                    "networking:message:handler: %d/%s received over a non-connected channel '%s', discarding",
                    _network_message_type_view_establishment,
                    m_message_types->get_message_type_name(_network_message_type_view_establishment),
                    channel->get_name());
            }
            break;

        case _network_message_type_player_acknowledge:
            assert_tag_debug_untracked_jul_11_2011(292, message_storage_size==sizeof(s_network_message_player_acknowledge));
            if (channel->connected())
            {
                handle_player_acknowledge(channel, incoming_flags, static_cast<s_network_message_player_acknowledge const *>(message_storage));
            }
            else
            {
                generate_event(
                    _event_message,
                    "networking:message:handler: %d/%s received over a non-connected channel '%s', discarding",
                    _network_message_type_player_acknowledge,
                    m_message_types->get_message_type_name(_network_message_type_player_acknowledge),
                    channel->get_name());
            }
            break;

        case _network_message_type_synchronous_update:
            assert_tag_debug_untracked_jul_11_2011(293, message_storage_size==sizeof(s_network_message_synchronous_update));
            if (channel->connected())
            {
                handle_synchronous_update(channel, incoming_flags, static_cast<s_network_message_synchronous_update const *>(message_storage));
            }
            else
            {
                generate_event(
                    _event_message,
                    "networking:message:handler: %d/%s received over a non-connected channel '%s', discarding",
                    _network_message_type_synchronous_update,
                    m_message_types->get_message_type_name(_network_message_type_synchronous_update),
                    channel->get_name());
            }
            break;

        case _network_message_type_synchronous_playback_control:
            assert_tag_debug_untracked_jul_11_2011(294, message_storage_size==sizeof(s_network_message_synchronous_playback_control));
            if (channel->connected())
            {
                handle_synchronous_playback_control(channel, incoming_flags, static_cast<s_network_message_synchronous_playback_control const *>(message_storage));
            }
            else
            {
                generate_event(
                    _event_message,
                    "networking:message:handler: %d/%s received over a non-connected channel '%s', discarding",
                    _network_message_type_synchronous_playback_control,
                    m_message_types->get_message_type_name(_network_message_type_synchronous_playback_control),
                    channel->get_name());
            }
            break;

        case _network_message_type_synchronous_actions:
            assert_tag_debug_untracked_jul_11_2011(295, message_storage_size==sizeof(s_network_message_synchronous_actions));
            if (channel->connected())
            {
                handle_synchronous_actions(channel, incoming_flags, static_cast<s_network_message_synchronous_actions const *>(message_storage));
            }
            else
            {
                generate_event(
                    _event_message,
                    "networking:message:handler: %d/%s received over a non-connected channel '%s', discarding",
                    _network_message_type_synchronous_actions,
                    m_message_types->get_message_type_name(_network_message_type_synchronous_actions),
                    channel->get_name());
            }
            break;

        case _network_message_type_synchronous_acknowledge:
            assert_tag_debug_untracked_jul_11_2011(296, message_storage_size==sizeof(s_network_message_synchronous_acknowledge));
            if (channel->connected())
            {
                handle_synchronous_acknowledge(channel, incoming_flags, static_cast<s_network_message_synchronous_acknowledge const *>(message_storage));
            }
            else
            {
                generate_event(
                    _event_message,
                    "networking:message:handler: %d/%s received over a non-connected channel '%s', discarding",
                    _network_message_type_synchronous_acknowledge,
                    m_message_types->get_message_type_name(_network_message_type_synchronous_acknowledge),
                    channel->get_name());
            }
            break;

        case _network_message_type_synchronous_join_catchup:
            assert_tag_debug_untracked_jul_11_2011(297, message_storage_size==sizeof(s_network_message_synchronous_join_catchup));
            if (channel->connected())
            {
                handle_synchronous_join_catchup(channel, incoming_flags, static_cast<s_network_message_synchronous_join_catchup const *>(message_storage));
            }
            else
            {
                generate_event(
                    _event_message,
                    "networking:message:handler: %d/%s received over a non-connected channel '%s', discarding",
                    _network_message_type_synchronous_join_catchup,
                    m_message_types->get_message_type_name(_network_message_type_synchronous_join_catchup),
                    channel->get_name());
            }
            break;

        case _network_message_type_distributed_game_results:
            assert_tag_debug_untracked_jul_11_2011(298, message_storage_size==sizeof(s_network_message_distributed_game_results));
            if (channel->connected())
            {
                handle_distributed_game_results(channel, incoming_flags, static_cast<s_network_message_distributed_game_results const *>(message_storage));
            }
            else
            {
                generate_event(
                    _event_message,
                    "networking:message:handler: %d/%s received over a non-connected channel '%s', discarding",
                    _network_message_type_distributed_game_results,
                    m_message_types->get_message_type_name(_network_message_type_distributed_game_results),
                    channel->get_name());
            }
            break;

        case _network_message_type_test:
            assert_tag_debug_untracked_jul_11_2011(299, message_storage_size==sizeof(s_network_message_test));
            if (channel->connected())
            {
                handle_test(channel, incoming_flags, static_cast<s_network_message_test const *>(message_storage));
            }
            else
            {
                generate_event(
                    _event_message,
                    "networking:message:handler: %d/%s received over a non-connected channel '%s', discarding",
                    _network_message_type_test,
                    m_message_types->get_message_type_name(_network_message_type_test),
                    channel->get_name());
            }
            break;

        case _network_message_type_test_force_host_machine_name:
            assert_tag_debug_untracked_jul_11_2011(300, message_storage_size==sizeof(s_network_message_test_force_host_machine_name));
            if (channel->connected())
            {
                handle_test_force_host_machine_name(channel, incoming_flags, static_cast<s_network_message_test_force_host_machine_name const *>(message_storage));
            }
            else
            {
                generate_event(
                    _event_message,
                    "networking:message:handler: %d/%s received over a non-connected channel '%s', discarding",
                    _network_message_type_test_force_host_machine_name,
                    m_message_types->get_message_type_name(_network_message_type_test_force_host_machine_name),
                    channel->get_name());
            }
            break;

        case _network_message_type_client_wiped_game_engine_state:
            handle_client_wiped_game_engine_state(channel, incoming_flags);
            break;

        case _network_message_type_connect_establish:
            assert_tag_debug_untracked_jul_11_2011(311, message_storage_size==sizeof(s_network_message_connect_establish));
            handle_connect_establish(channel, incoming_flags, static_cast<s_network_message_connect_establish const *>(message_storage));
            break;

        case _network_message_type_update_queue_element:
            assert_tag_debug_untracked_jul_11_2011(317, message_storage_size>=sizeof(s_network_message_update_queue_element));
            if (channel->connected())
            {
                handle_update_queue_element(
                    channel,
                    incoming_flags,
                    static_cast<s_network_message_update_queue_element const *>(message_storage),
                    message_storage_size - sizeof(s_network_message_update_queue_element),
                    offset_pointer(message_storage, sizeof(s_network_message_update_queue_element)));
            }
            break;

        default:
            generate_event(
                _event_warning,
                "networking:messages:handler: type %d/%s not allowed over channel '%s', discarding",
                message_type,
                m_message_types->get_message_type_name(message_type),
                channel->get_name());
            break;
    }
}

void c_network_message_handler::handle_ping(
    transport_address const * incoming_address,
    unsigned long incoming_flags,
    s_network_message_ping const * message)
{
    generate_event(
        _event_message,
        "networking:test:ping: ping #%d received from '%s' at local %dms",
        message->id,
        transport_address_get_string(incoming_address),
        network_time_get_exact());

    s_network_message_pong pong;
    pong.id = message->id;
    pong.timestamp = message->timestamp;
    pong.m_unknown_08 = 2;
    m_message_gateway->send_message_directed(incoming_address, _network_message_type_pong, sizeof(pong), &pong);
}

unsigned long network_time_get_exact(void)
{
    return system_milliseconds();
}

void c_network_message_handler::handle_pong(
    transport_address const * incoming_address,
    unsigned long incoming_flags,
    s_network_message_pong const * message)
{
    generate_event(
        _event_message,
        "networking:test:ping: ping #%d returned from '%s' at local %dms (latency %dms)",
        message->id,
        transport_address_get_string(incoming_address),
        network_time_get_exact(),
        network_time_since(message->timestamp));
}

long network_time_since(unsigned long timestamp)
{
    return network_time_difference_msec(timestamp, network_time_get());
}

unsigned long network_time_get(void)
{
    return network_time_globals.clock_paused ? network_time_globals.time : network_time_get_exact();
}

long network_time_difference_msec(unsigned long start_time, unsigned long end_time)
{
    return end_time - start_time;
}

void c_network_message_handler::handle_broadcast_search(
    transport_address const * incoming_address,
    unsigned long incoming_flags,
    s_network_message_broadcast_search const * message)
{
    if (message->protocol_version == get_network_protocol_version())
    {
        s_network_session_status_data status_data;
        c_network_session * session = NULL;
        unsigned __int64 nonce;
        s_transport_secure_address machine_address;
        bool skip_reply = false;

        if (!skip_reply && network_broadcast_search_active(&nonce))
        {
            skip_reply = transport_secure_nonce_compare(message->nonce, nonce);
        }
        if (!skip_reply && !network_life_cycle_in_system_link_advertisable_session(&session))
        {
            skip_reply = true;
        }
        if (!skip_reply && !squad_status_build(&status_data, true))
        {
            generate_event(_event_warning, "networking:messages:broadcast-search: unable to reply, cannot build local game status");
            skip_reply = true;
        }
        if (!skip_reply && !transport_secure_address_get(&machine_address))
        {
            generate_event(_event_warning, "networking:messages:broadcast-search: unable to reply, cannot get a secure local address to return");
            skip_reply = true;
        }
        if (!skip_reply)
        {
            s_network_message_broadcast_reply reply;
            memset(&reply, 0, sizeof(reply));
            reply.protocol_version = static_cast<unsigned short>(get_network_protocol_version());
            reply.nonce = message->nonce;
            memcpy(&reply.status, &status_data, sizeof(reply.status));
            m_message_gateway->send_message_broadcast(_network_message_type_broadcast_reply, sizeof(reply), &reply);
        }
    }
    else
    {
        generate_event(
            _event_message,
            "networking:messages:broadcast-search: received message with incorrect protocol version [%d!=%d]",
            message->protocol_version,
            get_network_protocol_version());
    }
}

void c_network_message_handler::handle_broadcast_reply(
    transport_address const * incoming_address,
    unsigned long incoming_flags,
    s_network_message_broadcast_reply const * message)
{
    if (message->protocol_version == get_network_protocol_version())
    {
        unsigned __int64 search_nonce;
        if (network_broadcast_search_active(&search_nonce) && transport_secure_nonce_compare(message->nonce, search_nonce))
        {
            network_broadcast_search_handle_reply(incoming_address, message);
        }
    }
    else
    {
        generate_event(
            _event_message,
            "networking:messages:broadcast-reply: received message with incorrect protocol version [%d!=%d]",
            message->protocol_version,
            get_network_protocol_version());
    }
}

void c_network_message_handler::handle_join_request(
    transport_address const * incoming_address,
    unsigned long incoming_flags,
    s_network_message_join_request const * message)
{
    if (message->protocol_version == get_network_protocol_version())
    {
        c_network_session * session = m_session_manager->get_session(&message->session_id);
        if (session != NULL && session->is_host())
        {
            if (!session->handle_join_request(incoming_address, message))
            {
                generate_event(
                    _event_warning,
                    "networking:messages:join-request: can't handle join-request for '%s' from '%s'",
                    transport_secure_identifier_get_string(&message->session_id),
                    transport_address_get_string(incoming_address));
                generate_event(_event_error, "networking:messages:join-request: failed to handle incomming join request");
            }
        }
    }
    else
    {
        generate_event(
            _event_error,
            "networking:messages:join-request: received message with incorrect protocol version [%d!=%d]",
            message->protocol_version,
            get_network_protocol_version());
    }
}

void c_network_message_handler::handle_peer_connect(
    transport_address const * incoming_address,
    unsigned long incoming_flags,
    s_network_message_peer_connect const * message)
{
    if (message->protocol_version == get_network_protocol_version())
    {
        c_network_session * session = m_session_manager->get_session(&message->session_id);
        if (session != NULL)
        {
            session->handle_peer_connect(incoming_address, message);
        }
        else
        {
            generate_event(
                _event_warning,
                "networking:messages:peer-connect: no session, ignoring peer connect from '%s'",
                transport_address_get_string(incoming_address));
        }
    }
    else
    {
        generate_event(
            _event_error,
            "networking:messages:peer-connect: received message with incorrect protocol version [%d!=%d]",
            message->protocol_version,
            get_network_protocol_version());
    }
}

void c_network_message_handler::handle_join_abort(
    transport_address const * incoming_address,
    unsigned long incoming_flags,
    s_network_message_join_abort const * message)
{
    c_network_session * session = m_session_manager->get_session(&message->session_id);
    if (session != NULL && session->established() && session->is_host())
    {
        e_network_join_refuse_reason reason;
        if (session->join_abort(incoming_address, message->join_nonce, message->m_unknown_10))
        {
            reason = static_cast<e_network_join_refuse_reason>(14);
        }
        else
        {
            generate_event(
                _event_warning,
                "networking:messages:join-abort: ignoring unknown abort from '%s'",
                transport_address_get_string(incoming_address));
            reason = static_cast<e_network_join_refuse_reason>(15);
        }
        generate_event(
            _event_message,
            "networking:messages:join-abort: received abort, sending join-refusal (%s) to '%s'",
            network_message_join_refuse_get_reason_string(reason),
            transport_address_get_string(incoming_address));

        s_network_message_join_refuse refuse;
        memset(&refuse, 0, sizeof(refuse));
        refuse.session_id = message->session_id;
        refuse.reason = reason;
        m_message_gateway->send_message_directed(incoming_address, _network_message_type_join_refuse, sizeof(refuse), &refuse);
    }
    else
    {
        generate_event(
            _event_warning,
            "networking:messages:join-abort: no session, ignoring join abort from '%s'",
            transport_address_get_string(incoming_address));
    }
}

void c_network_message_handler::handle_join_refuse(
    transport_address const * incoming_address,
    unsigned long incoming_flags,
    s_network_message_join_refuse const * message)
{
    c_network_session * session = m_session_manager->get_session(&message->session_id);
    if (session != NULL && session->waiting_for_host_connection(incoming_address))
    {
        generate_event(
            _event_message,
            "networking:messages:join-refuse: host-connection received join refusal (%s) type %d/%s from '%s'",
            transport_secure_identifier_get_string(&message->session_id),
            message->reason,
            network_message_join_refuse_get_reason_string(message->reason),
            transport_address_get_string(incoming_address));
        session->host_connection_refused(incoming_address, static_cast<e_network_join_refuse_reason>(message->reason));
    }
    else if (session != NULL && session->join_abort_in_progress(incoming_address))
    {
        generate_event(
            _event_message,
            "networking:messages:join-refuse: join-abort received join refusal (%s) type %d/%s from '%s'",
            transport_secure_identifier_get_string(&message->session_id),
            message->reason,
            network_message_join_refuse_get_reason_string(message->reason),
            transport_address_get_string(incoming_address));
        session->join_abort_successful(incoming_address);
    }
    else
    {
        generate_event(
            _event_warning,
            "networking:messages:join-refuse: can't handle join refusal (%s) type %d/%s from '%s'",
            transport_secure_identifier_get_string(&message->session_id),
            message->reason,
            network_message_join_refuse_get_reason_string(message->reason),
            transport_address_get_string(incoming_address));
    }
}

void c_network_message_handler::handle_leave_session(
    transport_address const * incoming_address,
    unsigned long incoming_flags,
    s_network_message_leave_session const * message)
{
    c_network_session * session = m_session_manager->get_session(&message->session_id);
    if (session != NULL)
    {
        if (session->is_host())
        {
            if (session->handle_leave_request(incoming_address))
            {
            }
            else
            {
                generate_event(
                    _event_warning,
                    "networking:messages:leave-session: can't handle leave-session request (%s) from '%s'",
                    transport_secure_identifier_get_string(&message->session_id),
                    transport_address_get_string(incoming_address));
            }
        }
        else
        {
            generate_event(
                _event_warning,
                "networking:messages:leave-session: ignoring leave-session from '%s' (not hosting)",
                transport_address_get_string(incoming_address));
        }
    }
    else
    {
        generate_event(
            _event_warning,
            "networking:messages:leave-session: ignoring leave-session from '%s' (session not found)",
            transport_address_get_string(incoming_address));
    }
}

void c_network_message_handler::handle_leave_acknowledge(
    transport_address const * incoming_address,
    unsigned long incoming_flags,
    s_network_message_leave_acknowledge const * message)
{
    c_network_session * session = m_session_manager->get_session(&message->session_id);
    if (session != NULL && session->leaving_session())
    {
        session->handle_leave_acknowledgement(incoming_address);
    }
    else
    {
        generate_event(
            _event_warning,
            "networking:messages:leave-acknowledge: ignoring leave-session acknowledement (%s) from '%s' as we are not leaving (state=%s)",
            transport_secure_identifier_get_string(&message->session_id),
            transport_address_get_string(incoming_address),
            session == NULL ? "no-session" : session->get_state_string());
    }
}

void c_network_message_handler::handle_session_disband(
    transport_address const * incoming_address,
    unsigned long incoming_flags,
    s_network_message_session_disband const * message)
{
    c_network_session * session = m_session_manager->get_session(&message->session_id);
    if (session != NULL)
    {
        if (session->handle_session_disband(incoming_address, message))
        {
        }
        else
        {
            generate_event(
                _event_warning,
                "networking:messages:session-disband: session (%s) failed to handle session-disband from '%s'",
                transport_secure_identifier_get_string(&message->session_id),
                transport_address_get_string(incoming_address));
        }
    }
    else
    {
        generate_event(
            _event_warning,
            "networking:messages:session-disband: ignoring message from '%s' (no %s session)",
            transport_address_get_string(incoming_address),
            transport_secure_identifier_get_string(&message->session_id));
    }
}

void c_network_message_handler::handle_session_boot(
    transport_address const * incoming_address,
    unsigned long incoming_flags,
    s_network_message_session_boot const * message)
{
    c_network_session * session = m_session_manager->get_session(&message->session_id);
    if (session != NULL)
    {
        if (session->handle_session_boot(incoming_address, message))
        {
        }
        else
        {
            generate_event(
                _event_warning,
                "networking:messages:session-boot: session (%s) failed to handle session-boot from '%s'",
                transport_secure_identifier_get_string(&message->session_id),
                transport_address_get_string(incoming_address));
        }
    }
    else
    {
        generate_event(
            _event_warning,
            "networking:messages:session-boot: ignoring session-boot from '%s' (no %s session)",
            transport_address_get_string(incoming_address),
            transport_secure_identifier_get_string(&message->session_id));
    }
}

void c_network_message_handler::handle_host_handoff(
    c_network_channel * channel,
    unsigned long incoming_flags,
    s_network_message_host_handoff const * message)
{
    c_network_session * session = m_session_manager->get_session(&message->session_id);
    if (session != NULL && session->channel_is_authoritative(channel))
    {
        if (session->handle_host_handoff(message))
        {
        }
        else
        {
            generate_event(
                _event_warning,
                "networking:messages:host-handoff: session failed to handle host-handoff (%s to #%d) from '%s'",
                transport_secure_identifier_get_string(&message->session_id),
                message->m_unknown_2C,
                channel->get_name());
        }
    }
    else
    {
        generate_event(
            _event_warning,
            "networking:messages:host-handoff: channel '%s' ignoring host-handoff (%s to #%d) (channel is not authoritative)",
            channel->get_name(),
            transport_secure_identifier_get_string(&message->session_id),
            message->m_unknown_2C);
    }
}

void c_network_message_handler::handle_peer_handoff(
    c_network_channel * channel,
    unsigned long incoming_flags,
    s_network_message_peer_handoff const * message)
{
    c_network_session * session = m_session_manager->get_session(&message->session_id);
    if (session != NULL && session->established() && session->is_host())
    {
        if (session->handle_peer_handoff(channel, message))
        {
        }
        else
        {
            generate_event(
                _event_warning,
                "networking:messages:peer-handoff: session failed to handle peer-handoff (%s) from '%s'",
                transport_secure_identifier_get_string(&message->session_id),
                channel->get_name());
        }
    }
    else
    {
        generate_event(
            _event_warning,
            "networking:messages:peer-handoff: channel '%s' ignoring peer-handoff (%s) (we are not the host)",
            channel->get_name(),
            transport_secure_identifier_get_string(&message->session_id));
    }
}

void c_network_message_handler::handle_host_transition(
    c_network_channel * channel,
    unsigned long incoming_flags,
    s_network_message_host_transition const * message)
{
    c_network_session * session = m_session_manager->get_session(&message->session_id);
    if (session != NULL && session->channel_is_authoritative(channel))
    {
        if (session->handle_host_transition(message))
        {
        }
        else
        {
            generate_event(
                _event_warning,
                "networking:messages:host-transition: session failed to handle host-transition (%s) from '%s'",
                transport_secure_identifier_get_string(&message->session_id),
                channel->get_name());
        }
    }
    else
    {
        generate_event(
            _event_warning,
            "networking:messages:host-transition: channel '%s' ignoring host-transition (%s) (channel is not authoritative)",
            channel->get_name(),
            transport_secure_identifier_get_string(&message->session_id));
    }
}

void c_network_message_handler::handle_host_reestablish(
    transport_address const * incoming_address,
    unsigned long incoming_flags,
    s_network_message_host_reestablish const * message)
{
    c_network_session * session = m_session_manager->get_session(&message->session_id);
    if (session != NULL)
    {
        if (session->handle_host_reestablish(incoming_address, message))
        {
        }
        else
        {
            generate_event(
                _event_warning,
                "networking:messages:host-reestablish: session failed to handle host-reestablish from '%s'",
                transport_address_get_string(incoming_address));
        }
    }
    else
    {
        generate_event(
            _event_warning,
            "networking:messages:host-reestablish: ignoring host-reestablish from '%s' (can not find session)",
            transport_address_get_string(incoming_address));
    }
}

void c_network_message_handler::handle_host_decline(
    c_network_channel * channel,
    unsigned long incoming_flags,
    s_network_message_host_decline const * message)
{
    c_network_session * session = m_session_manager->get_session(&message->session_id);
    if (session != NULL)
    {
        if (session->handle_host_decline(channel, message))
        {
        }
        else
        {
            generate_event(
                _event_warning,
                "networking:messages:host-decline: session failed to handle host-decline (%s)",
                transport_secure_identifier_get_string(&message->session_id));
        }
    }
    else
    {
        generate_event(
            _event_warning,
            "networking:messages:host-decline: channel '%s' ignoring host-decline (%s) (can not find session)",
            channel->get_name(),
            transport_secure_identifier_get_string(&message->session_id));
    }
}

void c_network_message_handler::handle_peer_reestablish(
    c_network_channel * channel,
    unsigned long incoming_flags,
    s_network_message_peer_reestablish const * message)
{
    c_network_session * session = m_session_manager->get_session(&message->session_id);
    if (session != NULL && session->is_host())
    {
        if (session->handle_peer_reestablish(channel, message))
        {
        }
        else
        {
            generate_event(
                _event_warning,
                "networking:messages:peer-reestablish: session failed to handle peer-reestablish (%s) from '%s'",
                transport_secure_identifier_get_string(&message->session_id),
                channel->get_name());
        }
    }
    else
    {
        generate_event(
            _event_warning,
            "networking:messages:peer-reestablish: channel '%s' ignoring peer-reestablish (%s) (not host)",
            channel->get_name(),
            transport_secure_identifier_get_string(&message->session_id));
    }
}

void c_network_message_handler::handle_peer_establish(
    c_network_channel * channel,
    unsigned long incoming_flags,
    s_network_message_peer_establish const * message)
{
    c_network_session * session = m_session_manager->get_session(&message->session_id);
    bool success = false;
    if (session != NULL)
    {
        success = session->handle_peer_establish(channel, message);
    }
    if (!success)
    {
        generate_event(
            _event_warning,
            "networking:messages:peer-establish: channel '%s' failed to handle peer-establish (%s)",
            channel->get_name(),
            transport_secure_identifier_get_string(&message->session_id));

        s_network_message_host_decline decline;
        memset(&decline, 0, sizeof(decline));
        decline.session_id = message->session_id;
        channel->send_message(_network_channel_message_queue_reliable, _network_message_type_host_decline, sizeof(decline), &decline);
    }
}

void c_network_message_handler::handle_election(
    transport_address const * incoming_address,
    unsigned long incoming_flags,
    s_network_message_election const * message)
{
    c_network_session * session = m_session_manager->get_session(&message->session_id);
    bool accepted = false;
    e_network_election_refuse_reason refuse_reason = _network_election_refuse_reason_none;
    bool has_alternate = false;
    s_transport_secure_address next_host_address;
    if (session != NULL)
    {
        if (session->handle_election(incoming_address, message, &refuse_reason, &has_alternate, &next_host_address))
        {
            assert_tag_debug_untracked_jul_11_2011(947, refuse_reason==_network_election_refuse_reason_none);
            accepted = true;
        }
        else
        {
            assert_tag_debug_untracked_jul_11_2011(954, refuse_reason!=_network_election_refuse_reason_none);
        }
    }
    else
    {
        refuse_reason = static_cast<e_network_election_refuse_reason>(1);
    }

    if (!accepted)
    {
        assert_tag_debug_untracked_jul_11_2011(967, refuse_reason!=_network_election_refuse_reason_none);
        generate_event(
            _event_message,
            "networking:messages:election: refusing host election from '%s' (%s) [%s host in reply]",
            transport_address_get_string(incoming_address),
            network_message_election_refuse_get_reason_string(refuse_reason),
            has_alternate ? "sending alternate" : "not sending");

        s_network_message_election_refuse refuse;
        memset(&refuse, 0, sizeof(refuse));
        refuse.session_id = message->session_id;
        refuse.reason = refuse_reason;
        refuse.has_alternate = has_alternate;
        if (has_alternate)
        {
            refuse.alternate = next_host_address;
        }
        m_message_gateway->send_message_directed(incoming_address, _network_message_type_election_refuse, sizeof(refuse), &refuse);
    }
}

void c_network_message_handler::handle_election_refuse(
    transport_address const * incoming_address,
    unsigned long incoming_flags,
    s_network_message_election_refuse const * message)
{
    c_network_session * session = m_session_manager->get_session(&message->session_id);
    if (session != NULL)
    {
        if (session->handle_election_refuse(incoming_address, message))
        {
        }
        else
        {
            generate_event(
                _event_warning,
                "networking:messages:election-refuse: failed to handle host election-refuse (%s %s) from '%s'",
                transport_secure_identifier_get_string(&message->session_id),
                network_message_election_refuse_get_reason_string(message->reason),
                transport_address_get_string(incoming_address));
        }
    }
    else
    {
        generate_event(
            _event_warning,
            "networking:messages:election-refuse: session doesn't exist to handle host election-refuse (%s %s) from '%s'",
            transport_secure_identifier_get_string(&message->session_id),
            network_message_election_refuse_get_reason_string(message->reason),
            transport_address_get_string(incoming_address));
    }
}

void c_network_message_handler::handle_time_synchronize(
    transport_address const * incoming_address,
    unsigned long incoming_flags,
    s_network_message_time_synchronize const * message)
{
    c_network_session * session = m_session_manager->get_session(&message->session_id);
    if (session != NULL)
    {
        if (session->handle_time_synchronize(incoming_address, message))
        {
        }
        else
        {
            generate_event(
                _event_warning,
                "networking:messages:time-synchronize: session failed to handle time-synchronize (%s %d) from '%s'",
                transport_secure_identifier_get_string(&message->session_id),
                message->m_unknown_18,
                transport_address_get_string(incoming_address));
        }
    }
    else
    {
        generate_event(
            _event_warning,
            "networking:messages:time-synchronize: session doesn't exist to handle time-synchronize (%s %d) from '%s'",
            transport_secure_identifier_get_string(&message->session_id),
            message->m_unknown_18,
            transport_address_get_string(incoming_address));
    }
}

void c_network_message_handler::handle_membership_update(
    c_network_channel * channel,
    unsigned long incoming_flags,
    s_network_message_membership_update const * message)
{
    c_network_session * session = m_session_manager->get_session(&message->session_id);
    if (session != NULL && session->channel_is_authoritative(channel))
    {
        if (session->handle_membership_update(message))
        {
        }
        else
        {
            generate_event(
                _event_warning,
                "networking:messages:membership-update: failed to handle authoritative membership-update (%s update %d) from '%s'",
                transport_secure_identifier_get_string(&message->session_id),
                message->update_number,
                channel->get_name());
        }
    }
    else
    {
        generate_event(
            _event_warning,
            "networking:messages:membership-update: channel '%s' ignoring membership-update (channel is not authoritative)",
            channel->get_name());
    }
}

void c_network_message_handler::handle_peer_properties(
    c_network_channel * channel,
    unsigned long incoming_flags,
    s_network_message_peer_properties const * message)
{
    c_network_session * session = m_session_manager->get_session(&message->session_id);
    if (session != NULL && session->is_host())
    {
        if (session->handle_peer_properties(channel, message))
        {
        }
        else
        {
            generate_event(
                _event_warning,
                "networking:messages:peer-properties: session failed to handle peer-properties (%s) from '%s'",
                transport_secure_identifier_get_string(&message->session_id),
                channel->get_name());
        }
    }
    else
    {
        generate_event(
            _event_warning,
            "networking:messages:peer-properties: channel '%s' ignoring peer-properties (%s) (not host)",
            channel->get_name(),
            transport_secure_identifier_get_string(&message->session_id));
    }
}

void c_network_message_handler::handle_delegate_leadership(
    c_network_channel * channel,
    unsigned long incoming_flags,
    s_network_message_delegate_leadership const * message)
{
    c_network_session * session = m_session_manager->get_session(&message->session_id);
    if (session != NULL && session->is_host())
    {
        if (session->handle_delegate_leadership(channel, message))
        {
        }
        else
        {
            generate_event(
                _event_warning,
                "networking:messages:delegate-leadership: session failed to handle delegate-leadership (%s) from '%s'",
                transport_secure_identifier_get_string(&message->session_id),
                channel->get_name());
        }
    }
    else
    {
        generate_event(
            _event_warning,
            "networking:messages:delegate-leadership: channel '%s' ignoring delegate-leadership (%s) (not host)",
            channel->get_name(),
            transport_secure_identifier_get_string(&message->session_id));
    }
}

void c_network_message_handler::handle_boot_machine(
    c_network_channel * channel,
    unsigned long incoming_flags,
    s_network_message_boot_machine const * message)
{
    c_network_session * session = m_session_manager->get_session(&message->session_id);
    if (session != NULL && session->is_host())
    {
        if (session->handle_boot_machine(channel, message))
        {
        }
        else
        {
            generate_event(
                _event_warning,
                "networking:messages:boot-machine: session failed to handle boot-machine (%s) from '%s'",
                transport_secure_identifier_get_string(&message->session_id),
                channel->get_name());
        }
    }
    else
    {
        generate_event(
            _event_warning,
            "networking:messages:boot-machine: channel '%s' ignoring boot-machine (%s) (not host)",
            channel->get_name(),
            transport_secure_identifier_get_string(&message->session_id));
    }
}

void c_network_message_handler::handle_player_add(
    c_network_channel * channel,
    unsigned long incoming_flags,
    s_network_message_player_add const * message)
{
    c_network_session * session = m_session_manager->get_session(&message->session_id);
    if (session != NULL && session->is_host())
    {
        if (session->handle_player_add(channel, message))
        {
        }
        else
        {
            generate_event(
                _event_warning,
                "networking:messages:player-add: session failed to handle player-add (%s) from '%s'",
                transport_secure_identifier_get_string(&message->session_id),
                channel->get_name());
        }
    }
    else
    {
        generate_event(
            _event_warning,
            "networking:messages:player-add: channel '%s' ignoring player-add (%s) (not host)",
            channel->get_name(),
            transport_secure_identifier_get_string(&message->session_id));
    }
}

void c_network_message_handler::handle_player_refuse(
    c_network_channel * channel,
    unsigned long incoming_flags,
    s_network_message_player_refuse const * message)
{
    c_network_session * session = m_session_manager->get_session(&message->session_id);
    if (session != NULL && session->channel_is_authoritative(channel))
    {
        if (session->handle_player_refuse(channel, message))
        {
        }
        else
        {
            generate_event(
                _event_warning,
                "networking:messages:player-refuse: session failed to handle player-refuse (%s) from '%s'",
                transport_secure_identifier_get_string(&message->session_id),
                channel->get_name());
        }
    }
    else
    {
        generate_event(
            _event_warning,
            "networking:messages:player-refuse: channel '%s' ignoring player-refuse (%s) (channel not authoritative)",
            channel->get_name(),
            transport_secure_identifier_get_string(&message->session_id));
    }
}

void c_network_message_handler::handle_player_remove(
    c_network_channel * channel,
    unsigned long incoming_flags,
    s_network_message_player_remove const * message)
{
    c_network_session * session = m_session_manager->get_session(&message->session_id);
    if (session != NULL && session->is_host())
    {
        if (session->handle_player_remove(channel, message))
        {
        }
        else
        {
            generate_event(
                _event_warning,
                "networking:messages:player-remove: session failed to handle player-remove (%s) from '%s'",
                transport_secure_identifier_get_string(&message->session_id),
                channel->get_name());
        }
    }
    else
    {
        generate_event(
            _event_warning,
            "networking:messages:player-remove: channel '%s' ignoring player-remove (%s) (not host)",
            channel->get_name(),
            transport_secure_identifier_get_string(&message->session_id));
    }
}

void c_network_message_handler::handle_player_properties(
    c_network_channel * channel,
    unsigned long incoming_flags,
    s_network_message_player_properties const * message)
{
    c_network_session * session = m_session_manager->get_session(&message->session_id);
    if (session != NULL && session->is_host())
    {
        if (session->handle_player_properties(channel, message))
        {
        }
        else
        {
            generate_event(
                _event_warning,
                "networking:messages:player-properties: session failed to handle player-properties (%s) from '%s'",
                transport_secure_identifier_get_string(&message->session_id),
                channel->get_name());
        }
    }
    else
    {
        generate_event(
            _event_warning,
            "networking:messages:player-properties: channel '%s' ignoring player-properties (%s) (not host)",
            channel->get_name(),
            transport_secure_identifier_get_string(&message->session_id));
    }
}

void c_network_message_handler::handle_parameters_update(
    c_network_channel * channel,
    unsigned long incoming_flags,
    s_network_message_parameters_update const * message)
{
    c_network_session * session = m_session_manager->get_session(&message->session_id);
    if (session != NULL && session->channel_is_authoritative(channel))
    {
        if (session->handle_parameters_update(message))
        {
        }
        else
        {
            generate_event(
                _event_warning,
                "networking:messages:parameters-update-new: session failed to handle authoritative parameters-update (%s) from '%s'",
                transport_secure_identifier_get_string(&message->session_id),
                channel->get_name());
        }
    }
    else
    {
        generate_event(
            _event_warning,
            "networking:messages:parameters-update-new: channel '%s' ignoring parameters-update (channel is not authoritative)",
            channel->get_name());
    }
}

void c_network_message_handler::handle_parameters_request(
    c_network_channel * channel,
    unsigned long incoming_flags,
    s_network_message_parameters_request const * message)
{
    c_network_session * session = m_session_manager->get_session(&message->session_id);
    if (session != NULL && session->is_host())
    {
        if (session->handle_parameters_request(channel, message))
        {
        }
        else
        {
            generate_event(
                _event_warning,
                "networking:messages:parameters-request-new: session failed to handle parameters-request (%s) from '%s'",
                transport_secure_identifier_get_string(&message->session_id),
                channel->get_name());
        }
    }
    else
    {
        generate_event(
            _event_warning,
            "networking:messages:parameters-request-new: channel '%s' ignoring parameters-request (we are not the host)",
            channel->get_name());
    }
}

void c_network_message_handler::handle_security(
    c_network_channel * channel,
    unsigned long incoming_flags,
    s_network_message_security const * message)
{
    c_network_session * session = m_session_manager->get_session(&message->session_id);
    if (session != NULL)
    {
        if (session->handle_security(channel, message))
        {
        }
        else
        {
            generate_event(
                _event_warning,
                "networking:messages:security: session failed to handle security (%s) from '%s'",
                transport_secure_identifier_get_string(&message->session_id),
                channel->get_name());
        }
    }
    else
    {
        generate_event(
            _event_warning,
            "networking:messages:security: channel '%s' ignoring security (no session)",
            channel->get_name());
    }
}

void c_network_message_handler::handle_view_establishment(
    c_network_channel * channel,
    unsigned long incoming_flags,
    s_network_message_view_establishment const * message)
{
    c_simulation_view * view = simulation_get_remote_view_by_channel(channel);
    if (view != NULL)
    {
        if (view->handle_remote_establishment(
                static_cast<e_simulation_view_establishment_mode>(message->mode),
                message->identifier,
                message->has_remote ? message->remote_identifier : NONE,
                message->has_remote ? message->m_data_10 : NULL,
                message->m_unknown_4C,
                message->m_unknown_50))
        {
        }
        else
        {
            generate_event(
                _event_warning,
                "networking:messages:view-establishment: simulation view failed to handle view-establishment (%d/%d) over channel '%s'",
                message->mode,
                message->identifier,
                channel->get_name());
        }
    }
    else
    {
        if (message->identifier != NONE)
        {
            generate_event(
                _event_warning,
                "networking:messages:view-establishment: discarding ESTABLISHED view-establishment (%d/%d) over channel '%s' with no simulation view",
                message->mode,
                message->identifier,
                channel->get_name());
        }
        else
        {
            generate_event(
                _event_message,
                "networking:messages:view-establishment: discarding non-established view-establishment (%d/%d) over channel '%s' with no simulation view",
                message->mode,
                message->identifier,
                channel->get_name());
        }
    }
}

void c_network_message_handler::handle_player_acknowledge(
    c_network_channel * channel,
    unsigned long incoming_flags,
    s_network_message_player_acknowledge const * message)
{
    c_simulation_view * view = simulation_get_remote_view_by_channel(channel);
    if (view != NULL && view->is_client_view())
    {
        if (view->handle_player_acknowledge(message->m_unknown_00, message->m_unknown_04, &message->m_identifier))
        {
        }
        else
        {
            generate_event(
                _event_warning,
                "networking:messages:player-acknowledge: failed to handle (players 0x%04X 0x%04X) over channel '%s'",
                message->m_unknown_00,
                message->m_unknown_04,
                channel->get_name());
        }
    }
    else
    {
        generate_event(
            _event_warning,
            "networking:messages:player-acknowledge: received (players 0x%04X 0x%04X) over channel '%s' with no simulation client view",
            message->m_unknown_00,
            message->m_unknown_04,
            channel->get_name());
    }
}

void c_network_message_handler::handle_synchronous_update(
    c_network_channel * channel,
    unsigned long incoming_flags,
    s_network_message_synchronous_update const * message)
{
    c_simulation_view * view = simulation_get_remote_view_by_channel(channel);
    bool update_handled = false;
    bool destroy_update = false;
    if (view != NULL)
    {
        if (view->view_type() == _simulation_view_type_synchronous_to_remote_client)
        {
            if (view->handle_synchronous_update(
                    reinterpret_cast<simulation_update const *>(message->simulation_update_data),
                    reinterpret_cast<s_simulation_update_metadata const *>(message->metadata_data),
                    incoming_flags,
                    &destroy_update))
            {
                update_handled = true;
            }
            else
            {
                generate_event(
                    _event_warning,
                    "networking:messages:synchronous-update: failed to handle #%d over channel '%s' with view mode %d/%d",
                    *reinterpret_cast<long const *>(message->simulation_update_data),
                    channel->get_name(),
                    view->get_view_establishment_mode(),
                    view->get_view_establishment_identifier());
            }
        }
        else
        {
            generate_event(
                _event_warning,
                "networking:messages:synchronous-update: view not authority for #%d over channel '%s' with view of type #%d",
                *reinterpret_cast<long const *>(message->simulation_update_data),
                channel->get_name(),
                view->view_type());
        }
    }
    else
    {
        generate_event(
            _event_message,
            "networking:messages:synchronous-update: no simulation view for #%d over channel '%s'",
            *reinterpret_cast<long const *>(message->simulation_update_data),
            channel->get_name());
    }

    if (!update_handled)
    {
        generate_event(
            _event_warning,
            "networking:messages:synchronous-update: failed to handle update %d in handle_synchronous_update(), so we are destroying it",
            *reinterpret_cast<long const *>(message->simulation_update_data));
    }
    if (!update_handled || destroy_update)
    {
        simulation_destroy_update(const_cast<simulation_update *>(reinterpret_cast<simulation_update const *>(message->simulation_update_data)));
    }
}

void c_network_message_handler::handle_synchronous_playback_control(
    c_network_channel * channel,
    unsigned long incoming_flags,
    s_network_message_synchronous_playback_control const * message)
{
    c_simulation_view * view = simulation_get_remote_view_by_channel(channel);
    if (view != NULL)
    {
        if (view->view_type() == _simulation_view_type_synchronous_to_remote_client)
        {
            if (view->handle_synchronous_playback_control(message->type, message->identifier, message->update_number, incoming_flags))
            {
            }
            else
            {
                generate_event(
                    _event_warning,
                    "networking:messages:synchronous-playback-control: failed to handle playback-control type #%d identifier #%d update #%d over channel '%s' with view mode %d/%d",
                    message->type,
                    message->identifier,
                    message->update_number,
                    channel->get_name(),
                    view->get_view_establishment_mode(),
                    view->get_view_establishment_identifier());
            }
        }
        else
        {
            generate_event(
                _event_warning,
                "networking:messages:synchronous-playback-control: view not authority for playback-control type #%d identifier #%d update #%d over channel '%s' with view of type #%d",
                message->type,
                message->identifier,
                message->update_number,
                channel->get_name(),
                view->view_type());
        }
    }
    else
    {
        generate_event(
            _event_warning,
            "networking:messages:synchronous-playback-control: no simulation view for playback-control type #%d identifier #%d update #%d over channel '%s'",
            message->type,
            message->identifier,
            message->update_number,
            channel->get_name());
    }
}

void c_network_message_handler::handle_synchronous_actions(
    c_network_channel * channel,
    unsigned long incoming_flags,
    s_network_message_synchronous_actions const * message)
{
    c_simulation_view * view = simulation_get_remote_view_by_channel(channel);
    if (view != NULL)
    {
        if (view->view_type() == _simulation_view_type_synchronous_to_remote_authority)
        {
            if (view->handle_synchronous_actions(message->m_unknown_00, message->m_unknown_04, message->m_unknown_08, message->actions, incoming_flags))
            {
            }
            else
            {
                generate_event(
                    _event_warning,
                    "networking:messages:synchronous-actions: failed to handle #%d over channel '%s' with view mode %d/%d",
                    message->m_unknown_00,
                    channel->get_name(),
                    view->get_view_establishment_mode(),
                    view->get_view_establishment_identifier());
            }
        }
        else
        {
            generate_event(
                _event_warning,
                "networking:messages:synchronous-actions: view not a client for #%d over channel '%s' with view of type #%d",
                message->m_unknown_00,
                channel->get_name(),
                view->view_type());
        }
    }
    else
    {
        generate_event(
            _event_message,
            "networking:messages:synchronous-actions: no view for #%d over channel '%s'",
            message->m_unknown_00,
            channel->get_name());
    }
}

void c_network_message_handler::handle_synchronous_acknowledge(
    c_network_channel * channel,
    unsigned long incoming_flags,
    s_network_message_synchronous_acknowledge const * message)
{
    c_simulation_view * view = simulation_get_remote_view_by_channel(channel);
    if (view != NULL)
    {
        if (view->view_type() == _simulation_view_type_synchronous_to_remote_authority)
        {
            if (view->handle_synchronous_acknowledge(message->m_unknown_00))
            {
            }
            else
            {
                generate_event(
                    _event_warning,
                    "networking:messages:synchronous-acknowledge: failed to handle ack of #%d over channel '%s' with view mode %d/%d",
                    message->m_unknown_00,
                    channel->get_name(),
                    view->get_view_establishment_mode(),
                    view->get_view_establishment_identifier());
            }
        }
        else
        {
            generate_event(
                _event_warning,
                "networking:messages:synchronous-acknowledge: view not a client for ack of #%d over channel '%s' with view of type #%d",
                message->m_unknown_00,
                channel->get_name(),
                view->view_type());
        }
    }
    else
    {
        generate_event(
            _event_message,
            "networking:messages:synchronous-acknowledge: no view for ack of #%d over channel '%s'",
            message->m_unknown_00,
            channel->get_name());
    }
}

void c_network_message_handler::handle_synchronous_join_catchup(
    c_network_channel * channel,
    unsigned long incoming_flags,
    s_network_message_synchronous_join_catchup const * message)
{
    c_simulation_view * view = simulation_get_remote_view_by_channel(channel);
    if (view != NULL)
    {
        if (view->is_synchronous())
        {
            if (view->handle_synchronous_join_catchup(message))
            {
            }
            else
            {
                generate_event(
                    _event_warning,
                    "networking:messages:synchronous-join-catchup: failed to handle join catchup over channel '%s' with view mode %d/%d",
                    channel->get_name(),
                    view->get_view_establishment_mode(),
                    view->get_view_establishment_identifier());
            }
        }
        else
        {
            generate_event(
                _event_warning,
                "networking:messages:synchronous-join-catchup: view not sync over channel '%s' with view of type #%d",
                channel->get_name(),
                view->view_type());
        }
    }
    else
    {
        generate_event(
            _event_message,
            "networking:messages:synchronous-join-catchup: no view over channel '%s'",
            channel->get_name());
    }

    if (message->m_type == static_cast<e_network_message_synchronous_join_catchup_type>(5))
    {
        network_heap_free_block(__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 1672, 13, message->m_buffer);
    }
}

void c_network_message_handler::handle_distributed_game_results(
    c_network_channel * channel,
    unsigned long incoming_flags,
    s_network_message_distributed_game_results const * message)
{
    c_simulation_view * view = simulation_get_remote_view_by_channel(channel);
    if (view != NULL && view->view_type() == _simulation_view_type_distributed_to_remote_client)
    {
        if (view->handle_distributed_game_results(
                message->m_unknown_00,
                message->m_unknown_04,
                reinterpret_cast<s_game_results_incremental_update const *>(message->m_data_08)))
        {
        }
        else
        {
            generate_event(
                _event_warning,
                "networking:messages:game-results-update: failed to handle game results update over channel '%s'",
                channel->get_name());
        }
    }
    else
    {
        generate_event(
            _event_warning,
            "networking:messages:game-results-update: received game-results-update over channel '%s' when not viewing remote authority",
            channel->get_name());
    }
}

void c_network_message_handler::handle_update_queue_element(
    c_network_channel * channel,
    unsigned long incoming_flags,
    s_network_message_update_queue_element const * message,
    long payload_size,
    void const * payload)
{
    c_simulation_world * world = simulation_get_world_if_exists();
    if (world != NULL)
    {
        world->simulation_queue_handle_queue_element_message(
            message,
            static_cast<unsigned char *>(const_cast<void *>(payload)),
            payload_size);
    }
}

void c_network_message_handler::handle_client_wiped_game_engine_state(
    c_network_channel * channel,
    unsigned long incoming_flags)
{
    game_engine_handle_client_wiped_game_engine_state();
}

void c_network_message_handler::handle_connect_request(
    transport_address const * incoming_address,
    unsigned long incoming_flags,
    s_network_message_connect_request const * message)
{
    m_channel_manager->handle_connect_request(incoming_address, message);
}

void c_network_message_handler::handle_connect_refuse(
    c_network_channel * channel,
    unsigned long incoming_flags,
    s_network_message_connect_refuse const * message)
{
    if (!channel->closed() && !channel->connected())
    {
        if (channel->get_identifier() == message->identifier)
        {
            switch (message->reason)
            {
                case 0:
                case 1:
                case 2:
                case 5:
                case 6:
                    generate_event(
                        _event_message,
                        "networking:channel:connect: '%s' connection refusal was fatal (%s)",
                        channel->get_name(),
                        network_message_connect_refuse_get_reason_string(message->reason));
                    channel->close(_network_channel_closure_reason_5);
                    break;
                case 3:
                case 4:
                case 7:
                    generate_event(
                        _event_message,
                        "networking:channel:connect: '%s' connection temporarily refused (%s)",
                        channel->get_name(),
                        network_message_connect_refuse_get_reason_string(message->reason));
                    break;
                default:
                    halt_tag_debug_untracked_jul_11_2011(1776, "unreachable");
                    break;
            }
        }
        else
        {
            generate_event(
                _event_message,
                "networking:channel:connect: '%s' ignoring connect refusal (refused identifier %d != identifier %d)",
                channel->get_name(),
                message->identifier,
                channel->get_identifier());
        }
    }
    else
    {
        generate_event(
            _event_message,
            "networking:channel:connect: '%s' ignoring connect refusal (%s)",
            channel->get_name(),
            channel->closed() ? "already closed" : "currently connected");
    }
}

void c_network_message_handler::handle_connect_establish(
    c_network_channel * channel,
    unsigned long incoming_flags,
    s_network_message_connect_establish const * message)
{
    if (!channel->closed())
    {
        if (channel->get_identifier() == message->identifier)
        {
            if (channel->established() && channel->get_remote_identifier() != message->remote_identifier)
            {
                unsigned long connection_identifier = NONE;
                c_network_message_queue const * queue = channel->network_message_queue_get(_network_channel_message_queue_reliable);
                generate_event(
                    _event_warning,
                    "networking:channel:connect: received establishment from '%s'/%d but we are already established to %d",
                    channel->get_name(),
                    message->remote_identifier,
                    channel->get_remote_identifier());
                if (!queue->has_channel_been_used())
                {
                    connection_identifier = channel->get_identifier();
                }
                {
                    c_transport_address_list remote_addresses;
                    channel->get_remote_address_list(&remote_addresses);
                    channel->close(_network_channel_closure_reason_6);
                    channel->open(&remote_addresses, false, connection_identifier);
                }
            }
            if (!channel->closed())
            {
                generate_event(
                    _event_message,
                    "networking:channel:connect: received establishment from '%s'/%d for local %d",
                    channel->get_name(),
                    message->remote_identifier,
                    channel->get_identifier());
                channel->establish(message->remote_identifier);
            }
            else
            {
                generate_event(
                    _event_message,
                    "networking:channel:connect: received establishment from '%s'/%d for local %d but the channel closed before we could establish",
                    channel->get_name(),
                    message->remote_identifier,
                    channel->get_identifier());
            }
        }
        else
        {
            generate_event(
                _event_message,
                "networking:channel:connect: ignoring connect establish from '%s'/%d (establishment identifier %d != local identifier %d)",
                channel->get_name(),
                message->remote_identifier,
                message->identifier,
                channel->get_identifier());
        }
    }
    else
    {
        generate_event(
            _event_message,
            "networking:channel:connect: ignoring connect establish from '%s'/%d (currently closed)",
            channel->get_name(),
            message->remote_identifier);
    }
}

void c_network_message_handler::handle_connect_closed(
    c_network_channel * channel,
    unsigned long incoming_flags,
    s_network_message_connect_closed const * message)
{
    if (!channel->closed())
    {
        if (channel->get_identifier() == message->identifier)
        {
            generate_event(
                _event_message,
                "networking:channel:connect: '%s' remotely closed (reason #%d: '%s')",
                channel->get_name(),
                message->reason,
                c_network_channel::get_closure_reason_string(message->reason));
            channel->close(_network_channel_closure_reason_10);
        }
        else
        {
            generate_event(
                _event_message,
                "networking:channel:connect: '%s' ignoring remote closure (closed identifier %d != identifier %d)",
                channel->get_name(),
                message->identifier,
                channel->get_identifier());
        }
    }
    else
    {
        generate_event(
            _event_message,
            "networking:channel:connect: '%s' ignoring remote closure (already closed)",
            channel->get_name());
    }
}

void c_network_message_handler::handle_test(
    c_network_channel * channel,
    unsigned long incoming_flags,
    s_network_message_test const * message)
{
    network_test_messages_handle_message(channel, message->m_unknown_00, message->m_unknown_04);
}

void c_network_message_handler::handle_test_force_host_machine_name(
    c_network_channel * channel,
    unsigned long incoming_flags,
    s_network_message_test_force_host_machine_name const * message)
{
    if (message->m_flags.is_clear())
    {
        network_force_host_by_machine_name_local_only(message->m_machine_name);
    }
    else
    {
        if (message->m_flags.test(_life_cycle_session_type_squad))
        {
            network_force_squad_host_by_machine_name_local_only(message->m_machine_name);
        }
        if (message->m_flags.test(_life_cycle_session_type_posse))
        {
            network_force_posse_host_by_machine_name_local_only(message->m_machine_name);
        }
        if (message->m_flags.test(_life_cycle_session_type_group))
        {
            network_force_group_host_by_machine_name_local_only(message->m_machine_name);
        }
    }
}

#pragma pop_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
