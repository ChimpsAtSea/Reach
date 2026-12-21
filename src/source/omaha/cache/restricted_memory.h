#pragma once
#ifndef __RESTRICTED_MEMORY_H__
#define __RESTRICTED_MEMORY_H__

/* ---------- headers */

/* ---------- constants */

enum e_critical_sections;

/* ---------- definitions */

class c_restricted_section;
class c_restricted_memory;

class c_restricted_memory_callbacks
{
public:
    c_restricted_memory_callbacks(void);
    virtual long filter_base_offset(long offset);
    virtual unsigned int filter_size_request(unsigned int size);
    virtual void handle_allocation(c_restricted_memory const * memory, char const * name, char const * file, long line, void * address, unsigned int size);
    virtual void handle_release(c_restricted_memory const * memory, long index, void * address, unsigned int size);
};

class c_restricted_memory
{
public:
    c_restricted_memory(void);
    ~c_restricted_memory(void);

    long get_region_index(void) const;
    bool initialized(void) const;
    bool mirror_locked_for_current_thread(void) const;
    void initialize(long region_index, c_restricted_section * primary_section, e_critical_sections critical_section, c_restricted_memory_callbacks * callbacks);
    void add_mirror(c_restricted_section * mirror_section);
    void destroy(void);
    unsigned int total_size(void);
    unsigned int subsection_size(void);
    long mirror_count(void);
    bool mirror_contents(bool blocking);
    void reset_mirrors(void);
    long add_member(char const * name, char const * file, unsigned int size, long alignment_bits, void (* tls_update_callback)(void *), void (* a6)(void *), void (* a7)(void *));
    void free_member(long member_index);
    unsigned long get_member_offset(long member_index);
    void clear_membership(void);
    void * lock_primary(void);
    void * try_and_lock_primary(void);
    void * lock_primary_read_only(void);
    void * try_and_lock_primary_read_only(void);
    void unlock_primary_read_only(void);
    void * lock_mirror(void);
    void * try_and_lock_mirror(void);
    void unlock_primary(void);
    void allow_aliasing(void);
    void block_aliasing(void);
    void unlock_mirror(void);
    void * lock_mirror_read_only(void);
    void * try_and_lock_mirror_read_only(void);
    void unlock_mirror_read_only(void);
    void handle_gamestate_load(void);
    void handle_crash_of_current_thread(void);
    bool wait_for_available_mirror(unsigned long timeout_ms) const;
    bool wait_for_new_write_mirror(unsigned long timeout_ms) const;
    void begin_primary_aliasing(void);
    void begin_aliasing_unprotected(void);
    void end_primary_aliasing(void);
    void * add_primary_alias(void);
    void remove_primary_alias(void);
    void begin_mirror_aliasing(void);
    void begin_mirror_aliasing_unprotected(void);
    void end_mirror_aliasing(void);
    void * add_mirror_alias(void);
    void remove_mirror_alias(void);

    unsigned char m_pre_flags[0x70];
    unsigned long m_other_flags : 31;
    unsigned long m_initialized : 1;
    unsigned char m_storage[0xC9C - 0x74];
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __RESTRICTED_MEMORY_H__
