#pragma once
#ifndef __EVENT_MANAGER_H__
#define __EVENT_MANAGER_H__

/* ---------- headers */

#include "omaha\cseries\cseries.h"
#include "core\corelib\cseries\cseries_asserts.h"
#include "core\corelib\cseries\cseries_macros.h"
#include "core\corelib\cseries\cseries_string.h"
#include "core\corelib\cseries\cseries_events.h"
#include "baselib\system_time_xenon.h"
#include "foundation\baselib\datatypes\flags.h"
#include "foundation\baselib\datatypes\static_array.h"
#include "foundation\baselib\datatypes\static_stack.h"
#include "foundation\baselib\datatypes\static_string.h"
#include "foundation\baselib\errors\events\event_globals.h"
#include "foundation\baselib\errors\events\event_listener.h"
#include "foundation\baselib\errors\events\event_log_interface.h"

/* ---------- constants */

enum e_event_category
{
    k_event_category_invalid = -1,
    _event_category_root = 0,
    k_maximum_event_categories = 1024,
};

enum e_event_response_flags
{
    _event_response_display_bit = 0,
    _event_response_halt_bit = 1,
    _event_response_log_bit = 2,
    _event_response_remote_log_bit = 3,
    _event_response_category_remote_log_bit = 4,
    _event_response_debugger_break_bit = 5,
    _event_response_category_halt_bit = 6,
    _event_response_force_display_bit = 7,
    k_event_response_flags_count = 8,
};

enum e_event_generation_flags
{
    _event_generation_suppress_bit = 0,
    k_event_generation_flags_count = 1,
};

enum e_event_manager_tracked_log
{
    k_event_manager_tracked_log_count = 5,
};

enum e_event_manager_category_set_level
{
    _event_manager_category_set_display_level_bit = 0,
    _event_manager_category_set_datamine_level_bit = 1,
    _event_manager_category_set_log_level_bit = 2,
    _event_manager_category_set_remote_log_level_bit = 3,
    _event_manager_category_set_debugger_break_level_bit = 4,
    _event_manager_category_set_halt_level_bit = 5,
    _event_manager_category_set_force_display_level_bit = 6,
    k_event_manager_category_set_level_count = 7,
};

enum e_event_manager_allow_category_creation
{
    _event_manager_allow_category_creation_false = 0,
    _event_manager_allow_category_creation_true = 1,
    k_event_manager_allow_category_creation_count = 2,
};

enum e_event_manager_recurse_siblings
{
    _event_manager_recurse_siblings_false = 0,
    _event_manager_recurse_siblings_true = 1,
    k_event_manager_recurse_siblings_count = 2,
};

/* ---------- definitions */

struct s_event_display_color
{
    float red;
    float green;
    float blue;
};

class c_event_manager;

struct s_event_category
{
    long depth;
    s_static_string<64> name;
    e_event_level display_level;
    s_event_display_color display_color;
    unsigned long last_event_time;
    long recent_event_count;
    e_event_level log_level;
    s_static_string<256> log_name;
    unsigned long log_flags;
    e_event_log_index log_index;
    e_event_level remote_log_level;
    e_event_level debugger_break_level;
    e_event_level halt_level;
    e_event_level force_display_level;
    e_event_level datamine_level;
    unsigned long event_listener_mask;
    e_event_category parent_index;
    e_event_category first_child_index;
    e_event_category next_sibling_index;
};

class c_event_category_visitor
{
public:
    virtual void visit_category(c_event_manager const * manager, e_event_category category_index, s_event_category const * category) = 0;
};

struct s_event_category_default_configuration
{
    char const * name;
    e_event_level initial_display_level;
    s_event_display_color initial_display_color;
    e_event_level initial_log_level;
    char const * log_name;
    unsigned long log_flags;
    e_event_level initial_debugger_break_level;
};

struct s_event_response
{
    s_flags<e_event_response_flags, unsigned long, 8> flags;
    long event_id;
    unsigned long log_flags;
    e_event_log_index category_log_index;
    s_event_display_color display_color;
    s_static_array<e_event_log_index, 5> event_log_indices;
    unsigned long event_listener_mask;
    s_static_array<c_event_listener *, 8> event_listeners;
};

struct s_spamming_event
{
    long hit_count;
    unsigned long last_hit_time;
    s_static_string<2048> event_text;
};

struct s_event_spamming_list_add_result
{
    long hit_count;
    unsigned long last_hit_time;
};

class c_event_manager
{
public:
    void initialize(e_event_log_index (* const log_create_proc)(char const *));
    void dispose(void);
    e_event_level get_minimum_level(void) const;
    s_event_category const * get_category_const(e_event_category category_index) const;
    s_event_category * get_category_writable(e_event_category category_index);
    void set_default_categories(long count, s_event_category_default_configuration const * configurations);
    void set_output_level(e_event_level level);
    void set_log_level(e_event_level level);
    void set_debug_level(e_event_level level);
    void set_datamine_level(e_event_level level);
    void register_event_log(e_event_manager_tracked_log tracked_log_index, e_event_log_index log_index);
    static void build_correct_category_name(char const * category, char * category_out, long category_out_max_size);
    void visit_categories_recursive(e_event_category category_index, c_event_category_visitor * visitor) const;
    void describe_category(e_event_category category_index, char * buffer, long buffer_length) const;
    e_event_category find_category_from_name(char const * category_name) const;
    e_event_category create_category_from_name(char const * category_name);
    void set_category_level_by_name(char const * category_name, e_event_manager_category_set_level category_level, e_event_level level, c_event_category_visitor * visitor);
    bool register_listener(c_event_listener * listener);
    void unregister_listener(c_event_listener * listener);
    s_flags<e_event_response_flags, unsigned long, 8> query_event(e_event_level level, e_event_category category_index, c_flags_zero_init<e_event_generation_flags, unsigned long, 1> flags) const;
    void finalize_event(e_event_level level, e_event_category category_index, s_flags<e_event_response_flags, unsigned long, 8> response_flags, s_static_string<2048> const * event_text, s_event_response * out_response);
    bool get_spam_suppression_enabled(void) const;
    bool get_output_suppression_enabled(void) const;
    bool get_current_desired_output(void) const;
    long update_spam_lines(long maximum_spam_lines, char const ** out_spam_lines) const;

private:
    void recalculate_minimum_level(void);
    void recalculate_minimum_category_level(void);
    void update_minimum_category_level(e_event_level level);
    void visit_categories_recursive(e_event_category category_index, c_event_category_visitor * visitor, e_event_manager_recurse_siblings recurse_siblings) const;
    void set_category_properties_recursive(
        e_event_category category_index,
        e_event_level level,
        c_flags_zero_init<e_event_manager_category_set_level, unsigned long, 7> category_levels,
        unsigned long event_listener_mask,
        unsigned long event_listener_value,
        e_event_manager_recurse_siblings recurse_siblings,
        c_event_category_visitor * visitor);
    e_event_category find_or_create_category_from_name_internal(char const * category_name, e_event_manager_allow_category_creation allow_creation);
    long parse_category_substrings(char const * category_name, long maximum_substring_count, long maximum_substring_length, char (* const substrings)[64]) const;
    e_event_category find_or_create_category_from_substrings_recursive(e_event_category parent_category_index, long category_count, char const (* const category_names)[64], e_event_manager_allow_category_creation allow_creation);
    bool query_event_spam_suppression(e_event_level level, e_event_category category_index, s_static_string<2048> const * event_text, unsigned long event_time);
    void add_event_to_spamming_list(s_static_string<2048> const * event_text, unsigned long event_time, s_event_spamming_list_add_result * out_result);

    bool m_events_enabled;
    bool m_suppression_enabled;
    bool m_spam_suppression_enabled;
    bool m_output_suppression_enabled;
    bool m_unknown_04;
    bool m_logs_enabled;
    e_event_level m_output_level;
    e_event_level m_log_level;
    e_event_level m_debug_level;
    e_event_level m_datamine_level;
    e_event_level m_minimum_level;
    e_event_level m_minimum_category_level;
    long m_next_event_id;
    unsigned long m_last_event_time;
    c_static_stack<s_event_category, 1024> m_categories;
    e_event_log_index (* m_log_create_proc)(char const *);
    s_static_array<e_event_log_index, 5> m_event_log_indices;
    s_static_array<c_event_listener *, 8> m_listeners;
    s_static_array<s_spamming_event, 64> m_spamming_events;
};

/* ---------- prototypes */

#ifndef strnlen
#define strnlen csstrnlen
#endif

extern "C" void * csmemset(void * buffer, int c, size_t size);

/* ---------- globals */

/* ---------- public code */

#endif // __EVENT_MANAGER_H__

