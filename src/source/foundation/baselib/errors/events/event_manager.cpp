/* ---------- headers */

#include "foundation\baselib\errors\events\event_manager.h"

#pragma push_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\foundation\\baselib\\errors\\events\\event_manager.cpp"

/* ---------- constants */

/* ---------- definitions */

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

void c_event_manager::initialize(e_event_log_index (* const log_create_proc)(char const *))
{
    m_events_enabled = true;
    m_spam_suppression_enabled = true;
    m_output_suppression_enabled = true;
    m_suppression_enabled = true;
    m_unknown_04 = true;
    m_logs_enabled = true;
    m_output_level = _event_message;
    m_log_level = _event_message;
    m_debug_level = _event_message;
    m_datamine_level = _event_message;
    m_last_event_time = 0;
    m_listeners.set_memory(0);
    m_spamming_events.set_memory(0);
    m_log_create_proc = log_create_proc;
    e_event_log_index invalid_log_index = k_event_log_invalid;
    m_event_log_indices.set_all(invalid_log_index);
    assert_tag_debug_untracked_jul_11_2011(73, m_categories.empty());
    s_event_category * root = m_categories.get(m_categories.push());
    csmemset(root, 0, sizeof(s_event_category));
    root->log_index = k_event_log_invalid;
    root->display_level = k_event_level_none;
    root->display_color.red = 1.0f;
    root->display_color.green = 1.0f;
    root->display_color.blue = 1.0f;
    root->log_level = k_event_level_none;
    root->remote_log_level = k_event_level_none;
    root->debugger_break_level = k_event_level_none;
    root->halt_level = k_event_level_none;
    root->force_display_level = k_event_level_none;
    root->datamine_level = k_event_level_none;
    root->parent_index = k_event_category_invalid;
    root->first_child_index = k_event_category_invalid;
    root->next_sibling_index = k_event_category_invalid;
    recalculate_minimum_category_level();
    recalculate_minimum_level();
}

void c_event_manager::dispose(void)
{
    m_categories.clear();
}

e_event_level c_event_manager::get_minimum_level(void) const
{
    return m_minimum_level;
}

s_event_category const * c_event_manager::get_category_const(e_event_category category_index) const
{
    return m_categories.get(category_index);
}

s_event_category * c_event_manager::get_category_writable(e_event_category category_index)
{
    return m_categories.get(category_index);
}

void c_event_manager::set_default_categories(long count, s_event_category_default_configuration const * configurations)
{
    for (long index = 0; index < count; index++)
    {
        s_event_category_default_configuration const * default_configuration = &configurations[index];
        e_event_category category_index = find_or_create_category_from_name_internal(default_configuration->name, _event_manager_allow_category_creation_true);
        s_event_category * category = get_category_writable(category_index);
        category->display_level = default_configuration->initial_display_level;
        category->display_color = default_configuration->initial_display_color;
        category->log_level = default_configuration->initial_log_level;
        category->log_flags = default_configuration->log_flags;
        category->debugger_break_level = default_configuration->initial_debugger_break_level;
        category->remote_log_level = default_configuration->initial_display_level;
        if (default_configuration->log_name != 0 && m_log_create_proc != 0)
        {
            category->log_index = m_log_create_proc(default_configuration->log_name);
            if (category->log_index != k_event_log_invalid)
            {
                category->log_name.set(default_configuration->log_name);
            }
            else
            {
                events_internal_error("events: initial category creation failed to create log file '%s'", default_configuration->log_name);
            }
        }
    }
    recalculate_minimum_category_level();
    recalculate_minimum_level();
}

void c_event_manager::set_output_level(e_event_level level)
{
    assert_tag_debug_untracked_jul_11_2011(174, VALID_INDEX(level, k_event_level_count));
    m_output_level = level;
    recalculate_minimum_level();
}

void c_event_manager::set_log_level(e_event_level level)
{
    assert_tag_debug_untracked_jul_11_2011(182, VALID_INDEX(level, k_event_level_count));
    m_log_level = level;
    recalculate_minimum_level();
}

void c_event_manager::set_debug_level(e_event_level level)
{
    assert_tag_debug_untracked_jul_11_2011(190, VALID_INDEX(level, k_event_level_count));
    m_debug_level = level;
    recalculate_minimum_level();
}

void c_event_manager::set_datamine_level(e_event_level level)
{
    assert_tag_debug_untracked_jul_11_2011(198, VALID_INDEX(level, k_event_level_count));
    m_datamine_level = level;
    recalculate_minimum_level();
}

void c_event_manager::register_event_log(e_event_manager_tracked_log tracked_log_index, e_event_log_index log_index)
{
    assert_tag_debug_untracked_jul_11_2011(207, m_event_log_indices[tracked_log_index]==k_event_log_invalid);
    m_event_log_indices[tracked_log_index] = log_index;
}

void c_event_manager::build_correct_category_name(char const * category, char * category_out, long category_out_max_size)
{
    assert_tag_debug_untracked_jul_11_2011(217, category);
    assert_tag_debug_untracked_jul_11_2011(218, category_out);
    assert_tag_debug_untracked_jul_11_2011(219, category_out_max_size>0);
    size_t category_length = strlen_debug(category);
    bool append_colon = false;
    if (category_length > 0)
    {
        append_colon = (category[category_length - 1] != ':');
    }
    csnzprintf(category_out, category_out_max_size, "%s%s", category, append_colon ? ":" : "");
}

void c_event_manager::visit_categories_recursive(e_event_category category_index, c_event_category_visitor * visitor) const
{
    e_event_category current_category = category_index;
    if (current_category == k_event_category_invalid)
    {
        assert_tag_debug_untracked_jul_11_2011(242, !m_categories.empty());
        current_category = _event_category_root;
    }
    visit_categories_recursive(current_category, visitor, _event_manager_recurse_siblings_false);
}

void c_event_manager::describe_category(e_event_category category_index, char * buffer, long buffer_length) const
{
    e_event_category current_category = category_index;
    e_event_category category_indices[8];
    long category_count = 0;
    assert_tag_debug_untracked_jul_11_2011(259, buffer_length>0);
    assert_tag_debug_untracked_jul_11_2011(260, buffer);
    while (current_category != k_event_category_invalid)
    {
        s_event_category const * category = get_category_const(current_category);
        if (category->depth == 0)
        {
            assert_tag_debug_untracked_jul_11_2011(270, category->parent_index==k_event_category_invalid);
            break;
        }
        else
        {
            assert_tag_debug_untracked_jul_11_2011(275, category_count<NUMBEROF(category_indices));
            category_indices[category_count++] = current_category;
            current_category = category->parent_index;
        }
    }
    csstrnzcpy(buffer, "", buffer_length);
    for (long index = category_count - 1; index >= 0; index--)
    {
        s_event_category const * category = get_category_const(category_indices[index]);
        csstrnzcat(buffer, category->name, buffer_length);
        if (index > 0)
        {
            csstrnzcat(buffer, ":", buffer_length);
        }
    }
}

e_event_category c_event_manager::find_category_from_name(char const * category_name) const
{
    c_event_manager * non_const_this = const_cast<c_event_manager *>(this);
    return non_const_this->find_or_create_category_from_name_internal(category_name, _event_manager_allow_category_creation_false);
}

e_event_category c_event_manager::create_category_from_name(char const * category_name)
{
    return find_or_create_category_from_name_internal(category_name, _event_manager_allow_category_creation_true);
}

void c_event_manager::set_category_level_by_name(char const * category_name, e_event_manager_category_set_level category_level, e_event_level level, c_event_category_visitor * visitor)
{
    e_event_category category_index = k_event_category_invalid;
    assert_tag_debug_untracked_jul_11_2011(327, VALID_INDEX(category_level, k_event_manager_category_set_level_count));
    s_static_string<256> corrected_name;
    build_correct_category_name(category_name, corrected_name.get_buffer(), s_static_string<256>::max_length());
    category_index = find_or_create_category_from_name_internal(corrected_name, _event_manager_allow_category_creation_true);
    if (category_index != k_event_category_invalid)
    {
        c_flags_zero_init<e_event_manager_category_set_level, unsigned long, 7> category_levels;
        category_levels.set(category_level, true);
        set_category_properties_recursive(category_index, level, category_levels, 0, 0, _event_manager_recurse_siblings_false, visitor);
        recalculate_minimum_category_level();
        recalculate_minimum_level();
    }
    else
    {
        events_internal_error("events: failed to set event category level, '%s' is not a valid category", category_name);
    }
}

bool c_event_manager::register_listener(c_event_listener * listener)
{
    e_event_listener listener_index = listener->get_listener_index();
    if (listener_index == k_event_listener_invalid)
    {
        for (long index = 0; index < s_static_array<c_event_listener *, 8>::get_count(); index++)
        {
            if (m_listeners[index] == 0)
            {
                listener_index = static_cast<e_event_listener>(index);
                m_listeners[index] = listener;
                listener->set_listener_index(listener_index);
                break;
            }
        }
        if (listener_index != k_event_listener_invalid)
        {
            char const * category_name = listener->get_category_name();
            e_event_category category_index = k_event_category_invalid;
            assert_tag_debug_untracked_jul_11_2011(373, listener->get_category_index()==k_event_category_invalid);
            s_static_string<256> corrected_name;
            build_correct_category_name(category_name, corrected_name.get_buffer(), s_static_string<256>::max_length());
            category_index = find_or_create_category_from_name_internal(corrected_name, _event_manager_allow_category_creation_true);
            if (category_index != k_event_category_invalid)
            {
                unsigned long const listener_mask = FLAG(listener_index);
                unsigned long const listener_value = listener_mask;
                c_flags_zero_init<e_event_manager_category_set_level, unsigned long, 7> category_levels;
                set_category_properties_recursive(category_index, k_event_level_none, category_levels, listener_mask, listener_value, _event_manager_recurse_siblings_false, 0);
                listener->set_category_index(category_index);
            }
            else
            {
                events_internal_error("events: failed to attach event listener, '%s' is not a valid category", category_name);
            }
        }
        else
        {
            events_internal_error("events: failed to register listener, too many listeners (max '%d')", s_static_array<c_event_listener *, 8>::get_count());
        }
    }
    else
    {
        assert_tag_debug_untracked_jul_11_2011(402, m_listeners[listener_index]==listener);
    }
    return listener_index != k_event_listener_invalid;
}

void c_event_manager::unregister_listener(c_event_listener * listener)
{
    e_event_listener listener_index = listener->get_listener_index();
    if (listener_index != k_event_listener_invalid)
    {
        e_event_category category_index = listener->get_category_index();
        assert_tag_debug_untracked_jul_11_2011(417, m_listeners[listener_index]==listener);
        if (category_index != k_event_category_invalid)
        {
            unsigned long const listener_mask = FLAG(listener_index);
            unsigned long const listener_value = 0;
            c_flags_zero_init<e_event_manager_category_set_level, unsigned long, 7> category_levels;
            set_category_properties_recursive(category_index, k_event_level_none, category_levels, listener_mask, listener_value, _event_manager_recurse_siblings_false, 0);
            listener->set_category_index(k_event_category_invalid);
        }
        m_listeners[listener_index] = 0;
        listener->set_listener_index(k_event_listener_invalid);
    }
    else
    {
        assert_tag_debug_untracked_jul_11_2011(437, m_listeners[listener_index]==listener);
    }
    assert_tag_debug_untracked_jul_11_2011(441, listener->get_listener_index()==k_event_listener_invalid);
    assert_tag_debug_untracked_jul_11_2011(442, listener->get_category_index()==k_event_category_invalid);
}

s_flags<e_event_response_flags, unsigned long, 8> c_event_manager::query_event(e_event_level level, e_event_category category_index, c_flags_zero_init<e_event_generation_flags, unsigned long, 1> flags) const
{
    s_flags<e_event_response_flags, unsigned long, 8> response_flags;
    response_flags.clear();
    if (m_output_level != k_event_level_none)
    {
        response_flags.set(_event_response_display_bit, level >= m_output_level);
    }
    if (m_log_level != k_event_level_none)
    {
        response_flags.set(_event_response_log_bit, level >= m_log_level);
        response_flags.set(_event_response_remote_log_bit, level >= m_log_level);
    }
    if (m_debug_level != k_event_level_none)
    {
        response_flags.set(_event_response_category_remote_log_bit, level >= m_debug_level);
    }
    if (m_datamine_level != k_event_level_none)
    {
        response_flags.set(_event_response_debugger_break_bit, level >= m_datamine_level);
    }
    if (category_index != k_event_category_invalid)
    {
        s_event_category const * category = get_category_const(category_index);
        if (category->display_level != k_event_level_none)
        {
            response_flags.set(_event_response_display_bit, level >= category->display_level);
        }
        if (category->log_level != k_event_level_none)
        {
            bool remote_log = response_flags.test(_event_response_remote_log_bit);
            response_flags.set(_event_response_log_bit, level >= category->log_level);
            response_flags.set(_event_response_remote_log_bit, level >= category->log_level && remote_log);
        }
        if (category->remote_log_level != k_event_level_none)
        {
            response_flags.set(_event_response_category_remote_log_bit, level >= category->remote_log_level);
        }
        if (category->debugger_break_level != k_event_level_none)
        {
            response_flags.set(_event_response_debugger_break_bit, level >= category->debugger_break_level);
        }
        if (category->halt_level != k_event_level_none)
        {
            response_flags.set(_event_response_category_halt_bit, level >= category->halt_level);
        }
        if (category->force_display_level != k_event_level_none)
        {
            response_flags.set(_event_response_force_display_bit, level >= category->force_display_level);
        }
        if (category->datamine_level != k_event_level_none)
        {
            response_flags.set(_event_response_halt_bit, level >= category->datamine_level);
        }
    }
    if (m_suppression_enabled && flags.test(_event_generation_suppress_bit))
    {
        response_flags.set(_event_response_display_bit, false);
    }
    if (!m_logs_enabled)
    {
        response_flags.set(_event_response_log_bit, false);
        response_flags.set(_event_response_remote_log_bit, false);
    }
    return response_flags;
}

void c_event_manager::finalize_event(e_event_level level, e_event_category category_index, s_flags<e_event_response_flags, unsigned long, 8> response_flags, s_static_string<2048> const * event_text, s_event_response * out_response)
{
    unsigned long current_milliseconds;
    bool suppressed;
    s_event_category const * category;
    assert_tag_debug_untracked_jul_11_2011(557, out_response);
    csmemset(out_response, 0, sizeof(s_event_response));
    out_response->flags = response_flags;
    out_response->event_id = m_next_event_id;
    m_next_event_id++;
    out_response->category_log_index = k_event_log_invalid;
    if (out_response->flags.test(_event_response_display_bit))
    {
        current_milliseconds = system_milliseconds();
        suppressed = false;
        m_last_event_time = current_milliseconds;
        if (get_spam_suppression_enabled() && !out_response->flags.test(_event_response_halt_bit) && level < _event_critical)
        {
            suppressed = query_event_spam_suppression(level, category_index, event_text, current_milliseconds);
        }
        if (suppressed)
        {
            out_response->flags.clear();
        }
        else if (get_output_suppression_enabled())
        {
            out_response->flags.set(_event_response_display_bit, false);
        }
    }
    category = get_category_const(category_index);
    out_response->display_color = category->display_color;
    out_response->event_listener_mask = category->event_listener_mask;
    if (out_response->flags.test(_event_response_log_bit))
    {
        out_response->log_flags = category->log_flags;
        out_response->category_log_index = category->log_index;
    }
    for (long index = 0; index < s_static_array<e_event_log_index, 5>::get_count(); index++)
    {
        out_response->event_log_indices[index] = m_event_log_indices[index];
    }
    for (long index = 0; index < s_static_array<c_event_listener *, 8>::get_count(); index++)
    {
        out_response->event_listeners[index] = m_listeners[index];
    }
}

bool c_event_manager::get_spam_suppression_enabled(void) const
{
    return m_spam_suppression_enabled;
}

bool c_event_manager::get_current_desired_output(void) const
{
    unsigned long current_time = system_milliseconds();
    bool result = ((current_time - m_last_event_time) <= 1000) ? true : false;
    return result;
}

long c_event_manager::update_spam_lines(long maximum_spam_lines, char const ** out_spam_lines) const
{
    unsigned long current_time = system_milliseconds();
    long spam_line_count = 0;
    assert_tag_debug_untracked_jul_11_2011(636, maximum_spam_lines>0);
    assert_tag_debug_untracked_jul_11_2011(637, out_spam_lines);
    for (long index = 0; index < s_static_array<s_spamming_event, 64>::get_count(); index++)
    {
        s_spamming_event const * spamming_event = &m_spamming_events[index];
        if (spamming_event->hit_count > 0 && current_time - spamming_event->last_hit_time < 3000 && spamming_event->hit_count >= 2)
        {
            if (spam_line_count < maximum_spam_lines)
            {
                out_spam_lines[spam_line_count++] = spamming_event->event_text.get_string();
            }
        }
    }
    assert_tag_debug_untracked_jul_11_2011(655, spam_line_count<=maximum_spam_lines);
    return spam_line_count;
}

/* ---------- private code */

void c_event_manager::recalculate_minimum_level(void)
{
    m_minimum_level = m_minimum_category_level;
    if (m_output_level != k_event_level_none)
    {
        m_minimum_level = int_min(m_minimum_level, m_output_level);
    }
    if (m_log_level != k_event_level_none)
    {
        m_minimum_level = int_min(m_minimum_level, m_log_level);
    }
    if (m_debug_level != k_event_level_none)
    {
        m_minimum_level = int_min(m_minimum_level, m_debug_level);
    }
    if (m_datamine_level != k_event_level_none)
    {
        m_minimum_level = int_min(m_minimum_level, m_datamine_level);
    }
}

void c_event_manager::recalculate_minimum_category_level(void)
{
    m_minimum_category_level = _event_critical;
    for (long index = 0; index < m_categories.count(); index++)
    {
        s_event_category * category = m_categories.get(index);
        update_minimum_category_level(category->display_level);
        update_minimum_category_level(category->log_level);
        update_minimum_category_level(category->remote_log_level);
        update_minimum_category_level(category->debugger_break_level);
        update_minimum_category_level(category->halt_level);
        update_minimum_category_level(category->force_display_level);
        update_minimum_category_level(category->datamine_level);
    }
}

void c_event_manager::update_minimum_category_level(e_event_level level)
{
    if (level != k_event_level_none)
    {
        m_minimum_category_level = int_min(m_minimum_category_level, level);
    }
}

void c_event_manager::visit_categories_recursive(e_event_category category_index, c_event_category_visitor * visitor, e_event_manager_recurse_siblings recurse_siblings) const
{
    e_event_category current_category = category_index;
    assert_tag_debug_untracked_jul_11_2011(725, visitor);
    assert_tag_debug_untracked_jul_11_2011(726, VALID_INDEX(recurse_siblings, k_event_manager_recurse_siblings_count));
    while (current_category != k_event_category_invalid)
    {
        s_event_category const * category = get_category_const(current_category);
        visitor->visit_category(this, current_category, category);
        visit_categories_recursive(category->first_child_index, visitor, _event_manager_recurse_siblings_true);
        if (recurse_siblings == _event_manager_recurse_siblings_true)
        {
            current_category = category->next_sibling_index;
        }
        else
        {
            current_category = k_event_category_invalid;
        }
    }
}

void c_event_manager::set_category_properties_recursive(
    e_event_category category_index,
    e_event_level level,
    c_flags_zero_init<e_event_manager_category_set_level, unsigned long, 7> category_levels,
    unsigned long event_listener_mask,
    unsigned long event_listener_value,
    e_event_manager_recurse_siblings recurse_siblings,
    c_event_category_visitor * visitor)
{
    e_event_category current_category = category_index;
    assert_tag_debug_untracked_jul_11_2011(758, VALID_INDEX(recurse_siblings, k_event_manager_recurse_siblings_count));
    while (current_category != k_event_category_invalid)
    {
        s_event_category * category = get_category_writable(current_category);
        if (category_levels.test(_event_manager_category_set_display_level_bit))
        {
            category->display_level = level;
        }
        if (category_levels.test(_event_manager_category_set_datamine_level_bit))
        {
            category->datamine_level = level;
        }
        if (category_levels.test(_event_manager_category_set_log_level_bit))
        {
            category->log_level = level;
        }
        if (category_levels.test(_event_manager_category_set_remote_log_level_bit))
        {
            category->remote_log_level = level;
        }
        if (category_levels.test(_event_manager_category_set_debugger_break_level_bit))
        {
            category->debugger_break_level = level;
        }
        if (category_levels.test(_event_manager_category_set_halt_level_bit))
        {
            category->halt_level = level;
        }
        if (category_levels.test(_event_manager_category_set_force_display_level_bit))
        {
            category->force_display_level = level;
        }
        if (event_listener_mask != 0)
        {
            assert_tag_debug_untracked_jul_11_2011(802, (event_listener_value&(~event_listener_mask))==0);
            category->event_listener_mask = (category->event_listener_mask & ~event_listener_mask) | event_listener_value;
        }
        if (visitor != 0)
        {
            visitor->visit_category(this, current_category, category);
        }
        set_category_properties_recursive(category->first_child_index, level, category_levels, event_listener_mask, event_listener_value, _event_manager_recurse_siblings_true, visitor);
        if (recurse_siblings == _event_manager_recurse_siblings_true)
        {
            current_category = category->next_sibling_index;
        }
        else
        {
            current_category = k_event_category_invalid;
        }
    }
}

e_event_category c_event_manager::find_or_create_category_from_name_internal(char const * category_name, e_event_manager_allow_category_creation allow_creation)
{
    e_event_category category_index = k_event_category_invalid;
    assert_tag_debug_untracked_jul_11_2011(837, category_name);
    assert_tag_debug_untracked_jul_11_2011(838, VALID_INDEX(allow_creation, k_event_manager_allow_category_creation_count));
    char category_names[8][64];
    long parsed_count = parse_category_substrings(category_name, 8, 64, category_names);
    if (parsed_count > 0)
    {
        assert_tag_debug_untracked_jul_11_2011(850, !m_categories.empty());
        category_index = find_or_create_category_from_substrings_recursive(_event_category_root, parsed_count, category_names, allow_creation);
    }
    else
    {
        category_index = _event_category_root;
    }
    return category_index;
}

long c_event_manager::parse_category_substrings(char const * category_name, long maximum_substring_count, long maximum_substring_length, char (* const substrings)[64]) const
{
    char const * cursor = category_name;
    long substring_index = 0;
    long colon_count = 0;
    bool reached_end = false;
    bool bad_string = false;
    long substring_count = 0;
    do
    {
        char const * substring_start = cursor;
        long substring_length = 0;
        bool substring_done = false;
        do
        {
            char current_char = *cursor;
            if (substring_length >= maximum_substring_length)
            {
                events_internal_error("events: can't parse category '%s', substring #%d '%s' exceeded %d characters", category_name, substring_index, substring_start, maximum_substring_length);
                bad_string = true;
            }
            else if (ascii_isalnum(current_char) || current_char == '-' || current_char == '_')
            {
                cursor++;
                substring_length++;
            }
            else
            {
                substring_done = true;
                if (current_char == ':')
                {
                    cursor++;
                    colon_count++;
                }
            }
        }
        while (!substring_done && !bad_string);
        if (substring_done)
        {
            if (substring_length == 0)
            {
                reached_end = true;
            }
            else if (substring_index >= maximum_substring_count)
            {
                events_internal_error("events: can't parse category '%s', category #%d '%s' exceeded %d category substrings", category_name, substring_index, cursor, maximum_substring_count);
                bad_string = true;
            }
            else
            {
                csstrnzcpy(substrings[substring_index], substring_start, maximum_substring_length);
                substrings[substring_index][substring_length] = '\0';
                ascii_strnlwr(substrings[substring_index], substring_length);
                substring_index++;
            }
        }
    }
    while (!reached_end && !bad_string);
    if (bad_string)
    {
        events_internal_error("events: failed to parse category '%s'", category_name);
    }
    substring_count = int_min(substring_index, colon_count);
    return substring_count;
}

e_event_category c_event_manager::find_or_create_category_from_substrings_recursive(e_event_category parent_category_index, long category_count, char const (* const category_names)[64], e_event_manager_allow_category_creation allow_creation)
{
    e_event_category category_index = k_event_category_invalid;
    assert_tag_debug_untracked_jul_11_2011(966, category_count>0);
    assert_tag_debug_untracked_jul_11_2011(967, strnlen(category_names[0], NUMBEROF(category_names[0]))>0);
    s_event_category const * parent_const = get_category_const(parent_category_index);
    e_event_category sibling_index = parent_const->first_child_index;
    while (sibling_index != k_event_category_invalid)
    {
        s_event_category const * sibling = get_category_const(sibling_index);
        if (strncmp_debug(sibling->name, category_names[0], s_static_string<64>::max_length()) == 0)
        {
            category_index = sibling_index;
            break;
        }
        sibling_index = sibling->next_sibling_index;
    }
    if (category_index == k_event_category_invalid && allow_creation == _event_manager_allow_category_creation_true)
    {
        s_event_category * parent_category = get_category_writable(parent_category_index);
        s_event_category * entry_category = 0;
        if (parent_category->depth + 1 < 8)
        {
            if (!m_categories.full())
            {
                category_index = static_cast<e_event_category>(m_categories.push());
                entry_category = m_categories.get(category_index);
            }
            else
            {
                events_internal_error("event_find_category_recursive: ran out of categories creating '%s'", category_names[0]);
            }
        }
        else
        {
            events_internal_error("event_find_category_recursive: exceeded maximum category depth '%d/%d'", parent_category->depth + 1, 8);
        }
        if (entry_category != 0)
        {
            csmemset(entry_category, 0, sizeof(s_event_category));
            entry_category->name.set(category_names[0]);
            entry_category->log_name.set(parent_category->log_name);
            entry_category->display_level = parent_category->display_level;
            entry_category->display_color = parent_category->display_color;
            entry_category->log_level = parent_category->log_level;
            entry_category->remote_log_level = parent_category->remote_log_level;
            entry_category->debugger_break_level = parent_category->debugger_break_level;
            entry_category->halt_level = parent_category->halt_level;
            entry_category->force_display_level = parent_category->force_display_level;
            entry_category->datamine_level = parent_category->datamine_level;
            entry_category->depth = parent_category->depth + 1;
            entry_category->parent_index = parent_category_index;
            entry_category->first_child_index = k_event_category_invalid;
            entry_category->next_sibling_index = parent_category->first_child_index;
            entry_category->log_index = parent_category->log_index;
            entry_category->log_flags = parent_category->log_flags;
            entry_category->event_listener_mask = parent_category->event_listener_mask;
            parent_category->first_child_index = category_index;
        }
    }
    if (category_index != k_event_category_invalid && category_count > 1)
    {
        category_index = find_or_create_category_from_substrings_recursive(category_index, category_count - 1, category_names + 1, allow_creation);
    }
    return category_index;
}

bool c_event_manager::query_event_spam_suppression(e_event_level level, e_event_category category_index, s_static_string<2048> const * event_text, unsigned long event_time)
{
    s_event_category * category = get_category_writable(category_index);
    bool suppress = false;
    if (event_time >= category->last_event_time + 10000)
    {
        category->recent_event_count = 0;
    }
    category->recent_event_count++;
    category->last_event_time = event_time;
    if (category->recent_event_count >= 5)
    {
        s_event_spamming_list_add_result add_result;
        add_event_to_spamming_list(event_text, event_time, &add_result);
        if (add_result.hit_count > 1)
        {
            suppress = true;
        }
    }
    return suppress;
}

void c_event_manager::add_event_to_spamming_list(s_static_string<2048> const * event_text, unsigned long event_time, s_event_spamming_list_add_result * out_result)
{
    long unused_index = -1;
    long empty_index = -1;
    assert_tag_debug_untracked_jul_11_2011(1088, event_text);
    assert_tag_debug_untracked_jul_11_2011(1089, out_result);
    csmemset(out_result, 0, sizeof(s_event_spamming_list_add_result));
    for (long index = 0; index < s_static_array<s_spamming_event, 64>::get_count(); index++)
    {
        s_spamming_event * entry = &m_spamming_events[index];
        if (entry->hit_count > 0)
        {
            if (event_text->is_equal(entry->event_text.get_string()))
            {
                out_result->hit_count = entry->hit_count;
                out_result->last_hit_time = entry->last_hit_time;
                entry->last_hit_time = event_time;
                entry->hit_count++;
                break;
            }
            else if (event_time - entry->last_hit_time > 3000)
            {
                csmemset(entry, 0, sizeof(s_spamming_event));
            }
        }
        if (entry->hit_count == 0 && empty_index == -1)
        {
            empty_index = index;
        }
    }
    if (out_result->hit_count == 0 && empty_index != -1)
    {
        s_spamming_event * spamming_event = &m_spamming_events[empty_index];
        assert_tag_debug_untracked_jul_11_2011(1132, spamming_event->hit_count==0);
        spamming_event->hit_count = 1;
        spamming_event->last_hit_time = event_time;
        spamming_event->event_text.set(event_text->get_string());
    }
}

#pragma pop_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
