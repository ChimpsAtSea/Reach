#ifndef __SIMPLE_PACKET_PIPE_H__
#define __SIMPLE_PACKET_PIPE_H__
#pragma once

/* ---------- headers */

#include "omaha\cseries\cseries.h"
#include "core\corelib\cseries\cseries_asserts.h"
#include "core\corelib\cseries\cseries_macros.h"
#include "foundation\baselib\datatypes\static_array.h"
#include "omaha\math\integer_math.h"
#include "omaha\memory\static_arrays.h"

extern long lowest_bit_set(unsigned long value);

#pragma push_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\toolbox\\simple_packet_pipe.h"

/* ---------- constants */

/* ---------- definitions */

template<typename t_packet, unsigned long k_maximum_packet_count>
class c_simple_packet_pipe
{
public:
    enum
    {
        k_first_sequence_id = 0,
    };

    c_simple_packet_pipe(void) :
        m_next_read_id(k_first_sequence_id),
        m_next_write_id(k_first_sequence_id),
        m_used_packets(k_maximum_packet_count)
    {
        m_free_packets.set_all();
        m_valid_packets.clear();
    }

    unsigned long total_packet_count(void) const
    {
        return k_maximum_packet_count;
    }

    bool input_available(void) const
    {
        return lowest_bit_set(m_free_packets.get_unsafe()) != NONE;
    }

    t_packet * prepare_input(void)
    {
        long first_free_packet_index = lowest_bit_set(m_free_packets.get_unsafe());
#line 57
        assert_tag_debug_untracked_jul_11_2011(57, first_free_packet_index!=NONE);
        assert_tag_debug_untracked_jul_11_2011(58, !m_valid_packets.test(first_free_packet_index));
        assert_tag_debug_untracked_jul_11_2011(59, first_free_packet_index < m_used_packets);

        m_free_packets.set(first_free_packet_index, false);
        m_packet_identifiers[first_free_packet_index] = m_next_read_id;
        advance_read_identifier();
        return &m_packets[first_free_packet_index];
    }

    void commit_input(t_packet const * packet)
    {
        unsigned long input_identifier = get_packet_identifier_from_packet(packet);
#line 81
        assert_tag_debug_untracked_jul_11_2011(81, !m_valid_packets.test(input_identifier));
        assert_tag_debug_untracked_jul_11_2011(82, !m_free_packets.test(input_identifier));
        assert_tag_debug_untracked_jul_11_2011(83, input_identifier < m_used_packets);
#line 86
        assert_tag_debug_untracked_jul_11_2011(86, &m_packets[input_identifier]==packet);

        m_valid_packets.set(input_identifier, true);
    }

    bool output_available(void) const
    {
        bool available = find_next_output_packet_index() != NONE;
        return available;
    }

    t_packet const * acquire_output(void)
    {
        long next_packet_index = find_next_output_packet_index();
#line 111
        assert_tag_debug_untracked_jul_11_2011(111, next_packet_index!=NONE);
        assert_tag_debug_untracked_jul_11_2011(112, !m_free_packets.test(next_packet_index));
        assert_tag_debug_untracked_jul_11_2011(113, m_valid_packets.test(next_packet_index));
        assert_tag_debug_untracked_jul_11_2011(114, next_packet_index < m_used_packets);

        m_valid_packets.set(next_packet_index, false);
        advance_write_identifier();
        return &m_packets[next_packet_index];
    }

    void release_output(t_packet const * packet)
    {
        unsigned long output_identifier = get_packet_identifier_from_packet(packet);
#line 131
        assert_tag_debug_untracked_jul_11_2011(131, !m_valid_packets.test(output_identifier));
        assert_tag_debug_untracked_jul_11_2011(132, !m_free_packets.test(output_identifier));
        assert_tag_debug_untracked_jul_11_2011(133, output_identifier < m_used_packets);
#line 138
        assert_tag_debug_untracked_jul_11_2011(138, &m_packets[output_identifier]==packet);

        m_valid_packets.set(output_identifier, false);
        m_free_packets.set(output_identifier, true);
    }

protected:
    t_packet * get_raw_packet(unsigned long index)
    {
        return &m_packets[index];
    }

private:
    unsigned long get_packet_identifier_from_packet(t_packet const * packet) const
    {
#line 160
        assert_tag_debug_untracked_jul_11_2011(160, ITERATOR_IN_RANGE(packet, m_packets.begin(), m_packets.end()));
        unsigned long packet_index = packet - m_packets.begin();
        return packet_index;
    }

    long find_next_output_packet_index(void) const
    {
        long next_packet_index = NONE;
        for (long packet_index = 0; packet_index < k_maximum_packet_count; packet_index++)
        {
            if (m_valid_packets.test(packet_index) && m_packet_identifiers[packet_index] == m_next_write_id)
            {
                next_packet_index = packet_index;
                break;
            }
        }
        return next_packet_index;
    }

    void advance_read_identifier(void)
    {
        m_next_read_id++;
#line 190
        assert_tag_debug_untracked_jul_11_2011(190, m_next_read_id!=k_first_sequence_id);
    }

    void advance_write_identifier(void)
    {
        m_next_write_id++;
#line 199
        assert_tag_debug_untracked_jul_11_2011(199, m_next_write_id!=k_first_sequence_id);
    }

    unsigned long m_next_read_id;
    unsigned long m_next_write_id;
    unsigned char m_used_packets;
    c_flags<unsigned long, unsigned char, k_maximum_packet_count> m_free_packets;
    c_flags<unsigned long, unsigned char, k_maximum_packet_count> m_valid_packets;
    s_static_array<t_packet, k_maximum_packet_count> m_packets;
    s_static_array<unsigned long, k_maximum_packet_count> m_packet_identifiers;
};

#pragma pop_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __SIMPLE_PACKET_PIPE_H__
