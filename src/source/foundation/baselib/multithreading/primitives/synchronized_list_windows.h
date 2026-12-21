#pragma once
#ifndef __SYNCHRONIZED_LIST_WINDOWS_H__
#define __SYNCHRONIZED_LIST_WINDOWS_H__

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

struct s_synchronized_list_entry
{
    struct s_synchronized_list_entry * next;
};

struct __declspec(align(8)) s_synchronized_list_header
{
    __int64 storage;
};

/* ---------- prototypes */

void synchronized_list_initialize(struct s_synchronized_list_header * header);
void synchronized_list_entry_clear(struct s_synchronized_list_entry * entry);
struct s_synchronized_list_entry * synchronized_list_entry_next(struct s_synchronized_list_entry * entry);
struct s_synchronized_list_entry * synchronized_list_entry_set(struct s_synchronized_list_entry * entry, struct s_synchronized_list_entry * next);
void synchronized_list_push(struct s_synchronized_list_header * header, struct s_synchronized_list_entry * entry);
void synchronized_list_push_multiple(struct s_synchronized_list_header * header, long count, struct s_synchronized_list_entry ** entries);
struct s_synchronized_list_entry * synchronized_list_pop(struct s_synchronized_list_header * header);
struct s_synchronized_list_entry * synchronized_list_flush(struct s_synchronized_list_header * header);
long synchronized_list_get_count(struct s_synchronized_list_header * header);

/* ---------- globals */

/* ---------- public code */

#endif // __SYNCHRONIZED_LIST_WINDOWS_H__

