/* ---------- headers */

#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\foundation\\baselib\\memory\\debug_memory\\debug_memory_allocators.cpp"

#include "foundation\\baselib\\memory\\debug_memory\\debug_memory_allocators.h"
#include "foundation\\baselib\\memory\\debug_memory\\debug_memory_globals.h"
#include "core\\corelib\\cseries\\cseries_asserts.h"
#include "core\\corelib\\cseries\\cseries_events.h"
#include "core\\corelib\\cseries\\cseries_macros.h"
#include "core\\corelib\\cseries\\cseries_memory.h"

#define TEST_BIT(flags, bit) (((flags) & (1 << (bit))) != 0)

/* ---------- constants */

/* ---------- definitions */

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

void * debug_malloc(
    unsigned int size,
    enum e_debug_memory_flags flags,
    char const * file,
    long line,
    long a6,
    char const * a7,
    char const * a8,
    char const * a9)
{
    return debug_malloc_aligned(size, 0, flags, file, line, a6, a7, a8, a9);
}

void debug_free(void * pointer, char const * file, long line)
{
    debug_free_aligned(pointer, file, line);
}

void * debug_realloc(
    void * pointer,
    unsigned int size,
    enum e_debug_memory_flags flags,
    char const * file,
    long line,
    long a6,
    char const * a7,
    char const * a8,
    char const * a9)
{
    return debug_realloc_aligned(pointer, size, 0, flags, file, line, a6, a7, a8, a9);
}

void * debug_malloc_aligned(
    unsigned int size,
    long alignment_bits,
    enum e_debug_memory_flags flags,
    char const * file,
    long line,
    long a6,
    char const * a7,
    char const * a8,
    char const * a9)
{
    char const * debug_path = strip_source_directory(file);
    long line_index = line;
    long call_id = a6;
    char const * group_name = make_constant_string(a7);
    char const * debug_name = make_constant_string(a8);
    char const * sub_type = make_constant_string(a9);
    void * return_pointer = NULL;

    assert_tag_debug_untracked_jul_11_2011(99, size>=0 && size<k_maximum_pointer_size);
    assert_tag_debug_untracked_jul_11_2011(100, alignment_bits>=0 && alignment_bits<=k_maximum_alignment_bits);
    assert_tag_debug_untracked_jul_11_2011(101, !TEST_BIT(flags, _debug_memory_free_implicitly_on_exit_bit));

    check_debug_memory_manager(debug_path, line_index);

    unsigned long byte_alignment = 1 << alignment_bits;
    unsigned int buffer_size = (byte_alignment - 1) + sizeof(s_pointer_header) + size + sizeof(s_pointer_trailer);
    void * alloc_ptr = base_malloc(buffer_size);

    if (alloc_ptr != NULL)
    {
        unsigned long base_address = address_from_pointer(alloc_ptr);
        unsigned long user_address = (base_address + (byte_alignment - 1) + sizeof(s_pointer_header)) & ~(byte_alignment - 1);
        unsigned long header_address = user_address - sizeof(s_pointer_header);
        long alignment_offset = header_address - base_address;
        unsigned int actual_size = base_memory_get_used_memory_size(alloc_ptr);

        vassert_tag_debug_untracked_jul_11_2011(117, (user_address&(byte_alignment-1))==0, "(user_address&(alignment-1))==0");
        assert_tag_debug_untracked_jul_11_2011(118, base_address<=user_address-sizeof(s_pointer_header));
        vassert_tag_debug_untracked_jul_11_2011(119, user_address+size+sizeof(s_pointer_trailer)<=base_address+buffer_size, "user_address+size+sizeof(s_pointer_trailer)<=base_address+base_size");

        return_pointer = pointer_from_address(user_address);
        debug_initialize_memory(return_pointer, 0xCD, size);
        build_header_and_trailer(
            return_pointer,
            size,
            alignment_bits,
            alignment_offset,
            flags,
            debug_path,
            line_index,
            call_id,
            actual_size,
            group_name,
            debug_name,
            sub_type,
            NULL,
            false);
        track_heap_allocation_size(0, size);
    }
    else
    {
        debug_alloc_failed(
            size,
            0,
            _alloc_failed_heap,
            debug_path,
            line_index,
            call_id,
            group_name,
            debug_name,
            sub_type);
    }

    return return_pointer;
}

void debug_free_aligned(void * pointer, char const * file, long line)
{
    if (pointer != NULL)
    {
        char const * stripped_file = strip_source_directory(file);
        s_pointer_header * header = get_header_from_user_pointer(pointer);

        check_debug_memory_manager(stripped_file, line);
        check_header(header, stripped_file, line);
        check_pointer(pointer, stripped_file, line);
        check_nonheap_resource(header, stripped_file, line);
        track_heap_allocation_size(header->size, 0);
        dequeue_header(header, stripped_file, line);
        debug_initialize_memory(pointer, 0xDD, header->size);
        base_free(get_base_pointer_from_header(header));
    }
}

void * debug_realloc_aligned(
    void * pointer,
    unsigned int new_size,
    long alignment_bits,
    enum e_debug_memory_flags flags,
    char const * file,
    long line,
    long a6,
    char const * a7,
    char const * a8,
    char const * a9)
{
    char const * debug_path = strip_source_directory(file);
    long tracking_line_num = line;
    long call_id = a6;
    char const * tag_id = make_constant_string(a7);
    char const * group_name = make_constant_string(a8);
    char const * sub_type = make_constant_string(a9);
    void * result_pointer = NULL;

    check_debug_memory_manager(debug_path, line);

    assert_tag_debug_untracked_jul_11_2011(195, new_size>=0 && new_size<k_maximum_pointer_size);
    assert_tag_debug_untracked_jul_11_2011(196, alignment_bits>=0 && alignment_bits<=k_maximum_alignment_bits);

    if (new_size > 0)
    {
        if (pointer != NULL)
        {
            s_pointer_header * hdr = get_header_from_user_pointer(pointer);

            check_header(hdr, debug_path, tracking_line_num);
            check_pointer(pointer, debug_path, tracking_line_num);
            check_nonheap_resource(hdr, debug_path, tracking_line_num);

            vassert_tag_debug_untracked_jul_11_2011(249, hdr->alignment_bits == alignment_bits, "what kind of a jackass tries to reallocate with a different alignment???");
            vassert_tag_debug_untracked_jul_11_2011(250, !hdr->free_implicitly_on_exit, "heap resource has implicit-free-on-exit set, which is disallowed");

            unsigned int prev_size_bytes = hdr->size;
            unsigned int prior_base_size = hdr->size + hdr->base_size_delta;
            long prior_align_off = hdr->alignment_offset;

            debug_path = hdr->tracking_info->file;
            tracking_line_num = hdr->tracking_info->line;
            tag_id = hdr->tracking_info->a7;
            group_name = hdr->tracking_info->a8;
            sub_type = hdr->tracking_info->a9;

            void * orig_ptr = get_base_pointer_from_header(hdr);
            dequeue_header(hdr, debug_path, tracking_line_num);

            unsigned long align_bytes = 1 << alignment_bits;
            unsigned int new_alloc_size = (align_bytes - 1) + sizeof(s_pointer_header) + new_size + sizeof(s_pointer_trailer);

            if (static_cast<long>(align_bytes) < prior_align_off && prior_align_off + prev_size_bytes < (align_bytes - 1) + new_size)
            {
                csmemmove(offset_pointer(orig_ptr, (align_bytes - 1) + sizeof(s_pointer_header)), pointer, prev_size_bytes);
                prior_align_off = align_bytes - 1;
            }

            void * new_raw_ptr = base_realloc(orig_ptr, new_alloc_size);
            if (new_raw_ptr != NULL)
            {
                unsigned long new_base_address = address_from_pointer(new_raw_ptr);
                unsigned long new_user_address = (new_base_address + (align_bytes - 1) + sizeof(s_pointer_header)) & ~(align_bytes - 1);
                unsigned long new_header_address = new_user_address - sizeof(s_pointer_header);
                unsigned int used_bytes = base_memory_get_used_memory_size(new_raw_ptr);
                long old_header_offset = new_header_address - new_base_address;

                vassert_tag_debug_untracked_jul_11_2011(291, (new_user_address&(align_bytes-1))==0, "(new_user_address&(alignment-1))==0");
                vassert_tag_debug_untracked_jul_11_2011(292, new_base_address<=new_user_address-sizeof(s_pointer_header), "new_base_address<=new_user_address-sizeof(s_pointer_header)");
                vassert_tag_debug_untracked_jul_11_2011(293, new_user_address+new_size+sizeof(s_pointer_trailer)<=new_base_address+new_alloc_size, "new_user_address+new_size+sizeof(s_pointer_trailer)<=new_base_address+new_base_size");

                result_pointer = pointer_from_address(new_user_address);

                if (old_header_offset != prior_align_off)
                {
                    unsigned long data_address = new_base_address + prior_align_off + sizeof(s_pointer_header);
                    unsigned int data_size = int_min(new_size, prev_size_bytes);

                    assert_tag_debug_untracked_jul_11_2011(305, new_base_address<=data_address-sizeof(s_pointer_header));
                    vassert_tag_debug_untracked_jul_11_2011(306, data_address+data_size<=new_base_address+new_alloc_size, "data_address+data_size<=new_base_address+new_base_size");

                    csmemmove(result_pointer, pointer_from_address(data_address), data_size);
                }

                if (new_size > prev_size_bytes)
                {
                    debug_initialize_memory(offset_pointer(result_pointer, prev_size_bytes), 0xCD, new_size - prev_size_bytes);
                }

                build_header_and_trailer(
                    result_pointer,
                    new_size,
                    alignment_bits,
                    old_header_offset,
                    flags,
                    debug_path,
                    tracking_line_num,
                    call_id,
                    used_bytes,
                    tag_id,
                    group_name,
                    sub_type,
                    NULL,
                    false);
                track_heap_allocation_size(prev_size_bytes, new_size);
            }
            else
            {
                if (pointer != offset_pointer(orig_ptr, prior_align_off + sizeof(s_pointer_header)))
                {
                    csmemmove(pointer, offset_pointer(orig_ptr, prior_align_off + sizeof(s_pointer_header)), prev_size_bytes);
                    prior_align_off = pointer_distance(orig_ptr, pointer) - sizeof(s_pointer_header);
                }

                build_header_and_trailer(
                    pointer,
                    prev_size_bytes,
                    alignment_bits,
                    prior_align_off,
                    flags,
                    debug_path,
                    tracking_line_num,
                    call_id,
                    prior_base_size,
                    tag_id,
                    group_name,
                    sub_type,
                    NULL,
                    false);
                debug_alloc_failed(
                    new_size,
                    prev_size_bytes,
                    _alloc_failed_heap,
                    debug_path,
                    tracking_line_num,
                    call_id,
                    tag_id,
                    group_name,
                    sub_type);
            }
        }
        else
        {
            result_pointer = debug_malloc_aligned(
                new_size,
                alignment_bits,
                flags,
                debug_path,
                tracking_line_num,
                call_id,
                tag_id,
                group_name,
                sub_type);
        }
    }
    else if (pointer != NULL)
    {
        debug_free_aligned(pointer, debug_path, tracking_line_num);
    }

    return result_pointer;
}

void debug_pretrack_nonheap_alloc_static(void const * pointer, unsigned int size)
{
    pretrack_nonheap_allocation_size(0, size);
}

void debug_track_nonheap_alloc(
    void const * nonheap_resource,
    unsigned int size,
    enum e_debug_memory_flags flags,
    char const * file,
    long line,
    long a6,
    char const * a7,
    char const * a8,
    char const * a9)
{
    char const * debug_path = strip_source_directory(file);
    long tracking_line_num = line;
    long call_id = a6;
    char const * tag_id = make_constant_string(a7);
    char const * group_name = make_constant_string(a8);
    char const * sub_type = make_constant_string(a9);

    assert_tag_debug_untracked_jul_11_2011(389, size>=0 && size<k_maximum_pointer_size);

    check_debug_memory_manager(debug_path, tracking_line_num);

    {
        static volatile long category_index = -1;
        s_event_properties event_info = { _event_status, 0, category_index };
        if (event_query(&event_info))
        {
            long log_event_id = event_process(
                &event_info,
                "memory:debug_memory: nonheap allocation %d bytes %s #%d %s(%d) %s %s",
                size,
                debug_path,
                tracking_line_num,
                tag_id ? tag_id : "",
                call_id,
                group_name ? group_name : "",
                sub_type ? sub_type : "");
            if (event_info.category_index == -1)
            {
                event_store_category(log_event_id, &category_index);
            }
        }
    }

    s_pointer_header * header_ptr = static_cast<s_pointer_header *>(base_malloc(sizeof(s_pointer_header) + sizeof(s_pointer_trailer)));
    if (header_ptr != NULL)
    {
        unsigned int total_used_size = size + base_memory_get_used_memory_size(header_ptr);
        bool auto_free = TEST_BIT(flags, _debug_memory_free_implicitly_on_exit_bit);

        if (!g_nonheap_hash_table.is_created())
        {
            auto_free = true;
        }

        if (nonheap_resource == NULL)
        {
            nonheap_resource = k_unspecified_nonheap_resource;
            auto_free = true;
        }

        build_header_and_trailer(
            get_user_pointer_from_header(header_ptr),
            size,
            0,
            0,
            flags,
            debug_path,
            tracking_line_num,
            -1,
            total_used_size,
            tag_id,
            group_name,
            sub_type,
            nonheap_resource,
            auto_free);

        if (!auto_free)
        {
            s_pointer_header * entry_header = NULL;
            void const * table_result = g_nonheap_hash_table.find(nonheap_resource, &entry_header);

            assert_tag_debug_untracked_jul_11_2011(427, nonheap_resource);

            if (table_result == NULL)
            {
                if (g_nonheap_hash_table.add(nonheap_resource, &header_ptr))
                {
                }
                else
                {
                    halt_tag_debug_untracked_jul_11_2011(436, "the debug memory nonheap hash table is full, increase k_maximum_nonheap_resources");
                }
            }
            else
            {
                halt_tag_debug_untracked_jul_11_2011(441, "duplicate nonheap resource address");
            }
        }

        if (TEST_BIT(flags, 2))
        {
            pretrack_nonheap_allocation_size(size, 0);
        }

        track_nonheap_allocation_size(0, size);
    }
    else
    {
        debug_alloc_failed(
            0,
            0,
            _alloc_failed_nonheap,
            debug_path,
            tracking_line_num,
            -1,
            tag_id,
            group_name,
            sub_type);
    }
}

void debug_track_nonheap_free(void const * nonheap_resource, char const * file, long line)
{
    char const * stripped_file = strip_source_directory(file);
    s_pointer_header * header = NULL;

    assert_tag_debug_untracked_jul_11_2011(468, nonheap_resource!=NULL);
    assert_tag_debug_untracked_jul_11_2011(469, nonheap_resource!=k_unspecified_nonheap_resource);

    check_debug_memory_manager(stripped_file, line);

    if (g_nonheap_hash_table.is_created())
    {
        void const * found = g_nonheap_hash_table.find(nonheap_resource, &header);
        if (found != NULL)
        {
            assert_tag_debug_untracked_jul_11_2011(480, header!=NULL);
            assert_tag_debug_untracked_jul_11_2011(481, header->nonheap_resource==nonheap_resource);
        }
    }

    if (header != NULL)
    {
        force_release_header(header, stripped_file, line);
    }
    else
    {
        s_pointer_header * old_header = query_nonheap_header(nonheap_resource);
        if (old_header != NULL)
        {
            vassert_tag_debug_untracked_jul_11_2011(508, old_header->free_implicitly_on_exit, "nonheap resource must be implicitly-free-on-exit");
        }
        else
        {
            static volatile long category_index = -1;
            s_event_properties properties = { _event_error, 0, category_index };
            if (event_query(&properties))
            {
                long event_id = event_process(
                    &properties,
                    "memory:debug_memory: tracked free of unknown nonheap resource@%p (mismatched free?)",
                    nonheap_resource);
                if (properties.category_index == -1)
                {
                    event_store_category(event_id, &category_index);
                }
            }
        }
    }
}

void debug_begin_tracking_nonheap_allocation(struct s_base_memory_information * initial_memory)
{
    base_memory_information_get(initial_memory);
}

void debug_end_tracking_nonheap_allocation(
    struct s_base_memory_information const * initial_memory,
    struct s_base_memory_information const * final_memory,
    void const * nonheap_resource,
    char const * file,
    long line,
    long a6,
    char const * a7,
    char const * a8,
    char const * a9)
{
    assert_tag_debug_untracked_jul_11_2011(538, initial_memory);
    assert_tag_debug_untracked_jul_11_2011(539, final_memory);

    long tracked_bytes = initial_memory->free_bytes - final_memory->free_bytes;
    long overhead_1 = final_memory->unknown_08 - initial_memory->unknown_08;
    long overhead_2 = final_memory->unknown_0c - initial_memory->unknown_0c;

    tracked_bytes -= overhead_1;
    tracked_bytes -= overhead_2;

    if (tracked_bytes > 0)
    {
        if (nonheap_resource == NULL)
        {
            vassert_tag_debug_untracked_jul_11_2011(553, false, "tracking_nonheap_allocation needs to record a nonheap allocation but was not given a resource to associate it with");
        }

        if (nonheap_resource != NULL)
        {
            debug_track_nonheap_alloc(
                nonheap_resource,
                tracked_bytes,
                static_cast<e_debug_memory_flags>(FLAG(1)),
                file,
                line,
                a6,
                a7,
                a8,
                a9);
        }
    }
}

void debug_initialize_memory(void * pointer, long value, unsigned int size)
{
    csmemset(pointer, value, size);
}

/* ---------- private code */

/* ---------- reverse engineering */

// void * debug_malloc(unsigned int, enum e_debug_memory_flags, char const *, long, long, char const *, char const *, char const *);
// void debug_free(void *, char const *, long);
// void * debug_realloc(void *, unsigned int, enum e_debug_memory_flags, char const *, long, long, char const *, char const *, char const *);
// void * debug_malloc_aligned(unsigned int, long, enum e_debug_memory_flags, char const *, long, long, char const *, char const *, char const *);
// void debug_free_aligned(void *, char const *, long);
// void * debug_realloc_aligned(void *, unsigned int, long, enum e_debug_memory_flags, char const *, long, long, char const *, char const *, char const *);
// void debug_pretrack_nonheap_alloc_static(void const *, unsigned int);
// void debug_track_nonheap_alloc(void const *, unsigned int, enum e_debug_memory_flags, char const *, long, long, char const *, char const *, char const *);
// void debug_track_nonheap_free(void const *, char const *, long);
// void debug_begin_tracking_nonheap_allocation(struct s_base_memory_information *);
// void debug_end_tracking_nonheap_allocation(struct s_base_memory_information const *, struct s_base_memory_information const *, void const *, char const *, long, long, char const *, char const *, char const *);
// void debug_initialize_memory(void *, long, unsigned int);
// public: bool c_hash_table<struct s_pointer_header *, void>::add(void const *, struct s_pointer_header *const *);

//void * debug_malloc(unsigned int, enum e_debug_memory_flags, char const *, long, long, char const *, char const *, char const *)
//{
//    mangled_ppc("?debug_malloc@@YAPAXIW4e_debug_memory_flags@@PBDJJ111@Z");
//};

//void debug_free(void *, char const *, long)
//{
//    mangled_ppc("?debug_free@@YAXPAXPBDJ@Z");
//};

//void * debug_realloc(void *, unsigned int, enum e_debug_memory_flags, char const *, long, long, char const *, char const *, char const *)
//{
//    mangled_ppc("?debug_realloc@@YAPAXPAXIW4e_debug_memory_flags@@PBDJJ222@Z");
//};

//void * debug_malloc_aligned(unsigned int, long, enum e_debug_memory_flags, char const *, long, long, char const *, char const *, char const *)
//{
//    mangled_ppc("?debug_malloc_aligned@@YAPAXIJW4e_debug_memory_flags@@PBDJJ111@Z");
//};

//void debug_free_aligned(void *, char const *, long)
//{
//    mangled_ppc("?debug_free_aligned@@YAXPAXPBDJ@Z");
//};

//void * debug_realloc_aligned(void *, unsigned int, long, enum e_debug_memory_flags, char const *, long, long, char const *, char const *, char const *)
//{
//    mangled_ppc("?debug_realloc_aligned@@YAPAXPAXIJW4e_debug_memory_flags@@PBDJJ222@Z");
//};

//void debug_pretrack_nonheap_alloc_static(void const *, unsigned int)
//{
//    mangled_ppc("?debug_pretrack_nonheap_alloc_static@@YAXPBXI@Z");
//};

//void debug_track_nonheap_alloc(void const *, unsigned int, enum e_debug_memory_flags, char const *, long, long, char const *, char const *, char const *)
//{
//    mangled_ppc("?debug_track_nonheap_alloc@@YAXPBXIW4e_debug_memory_flags@@PBDJJ222@Z");
//};

//void debug_track_nonheap_free(void const *, char const *, long)
//{
//    mangled_ppc("?debug_track_nonheap_free@@YAXPBXPBDJ@Z");
//};

//void debug_begin_tracking_nonheap_allocation(struct s_base_memory_information *)
//{
//    mangled_ppc("?debug_begin_tracking_nonheap_allocation@@YAXPAUs_base_memory_information@@@Z");
//};

//void debug_end_tracking_nonheap_allocation(struct s_base_memory_information const *, struct s_base_memory_information const *, void const *, char const *, long, long, char const *, char const *, char const *)
//{
//    mangled_ppc("?debug_end_tracking_nonheap_allocation@@YAXPBUs_base_memory_information@@0PBXPBDJJ222@Z");
//};

//void debug_initialize_memory(void *, long, unsigned int)
//{
//    mangled_ppc("?debug_initialize_memory@@YAXPAXJI@Z");
//};

//public: bool c_hash_table<struct s_pointer_header *, void>::add(void const *, struct s_pointer_header *const *)
//{
//    mangled_ppc("?add@?$c_hash_table@PAUs_pointer_header@@X@@QAA_NPBXPBQAUs_pointer_header@@@Z");
//};

