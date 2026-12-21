/* ---------- headers */

#include "omaha\memory\wide_data_array.h"
#include "core\corelib\cseries\cseries_asserts.h"
#include "omaha\cseries\cseries.h"
#include "omaha\cseries\cseries_strings.h"
#include "omaha\memory\byte_swapping.h"
#include "omaha\memory\data_debug.h"
#include "omaha\memory\data_persist.h"
#include "omaha\memory\persist.h"
#include "omaha\memory\wrapped_arrays.h"

#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\memory\\wide_data_array.cpp"

/* ---------- constants */

enum
{
    k_wide_data_signature = 'wide',
    k_wide_data_footer_signature = 'load',
};

/* ---------- globals */

template<>
long const c_byte_swap_traits<s_wide_data_array_header>::g_bs_codes_internal[] =
{
    _begin_bs_array,
    1,
    32,
    _4byte,
    _4byte,
    _4byte,
    _4byte,
    _end_bs_array,
};

template<>
byte_swap_definition c_byte_swap_traits<s_wide_data_array_header>::g_bs_definition_internal =
{
    "s_wide_data_array_header",
    sizeof(s_wide_data_array_header),
    c_byte_swap_traits<s_wide_data_array_header>::g_bs_codes_internal,
    __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__,
    375,
    'bysw',
    false,
};

template<>
byte_swap_definition * c_byte_swap_traits<s_wide_data_array_header>::g_bs_definition =
    c_byte_swap_traits<s_wide_data_array_header>::get_bs_definition();

/* ---------- public code */

void get_partition_set_name(char const * wide_data_name, c_static_string<32> * out_partition_set_name);

__int64 wide_data_partition_datum_new(s_wide_data_array * wide_data, long partition_index)
{
    __int64 wide_datum_index = NONE;
    s_wide_data_partition * data_partition = static_cast<s_wide_data_partition *>(datum_get(wide_data->partition_data, partition_index));
    assert_tag_debug_untracked_jul_11_2011(93, data_partition->data);
    long datum_index = datum_new(data_partition->data);
    if (datum_index != NONE)
    {
        wide_datum_index = wide_datum_index_from_partition_and_datum_index(partition_index, datum_index);
    }
    return wide_datum_index;
}

__int64 wide_datum_index_from_partition_and_datum_index(long partition_index, long datum_index)
{
    __int64 wide_datum_index = make_int64(datum_index, partition_index);
    assert_tag_debug_untracked_jul_11_2011(67, partition_index_from_wide_datum_index(wide_datum_index)==partition_index);
    assert_tag_debug_untracked_jul_11_2011(68, datum_index_from_wide_datum_index(wide_datum_index)==datum_index);
    return wide_datum_index;
}

long partition_index_from_wide_datum_index(__int64 wide_datum_index)
{
    return extract_high_long(wide_datum_index);
}

long datum_index_from_wide_datum_index(__int64 wide_datum_index)
{
    return extract_low_long(wide_datum_index);
}

bool wide_data_initialize_partition(s_wide_data_array * wide_data, s_wide_data_partition * partition)
{
    assert_tag_debug_untracked_jul_11_2011(109, wide_data);
    assert_tag_debug_untracked_jul_11_2011(110, partition);
    assert_tag_debug_untracked_jul_11_2011(111, partition->data==NULL);
    c_static_string<32> name;
    name.set(wide_data->name);
    partition->data = data_new(name, wide_data->partition_maximum_count, wide_data->datum_size, wide_data->alignment_bits, __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 116, wide_data->allocation);
    if (partition->data)
    {
        data_make_valid(partition->data);
    }
    return partition->data != NULL;
}

long wide_data_create_partition(s_wide_data_array * wide_data)
{
    assert_tag_debug_untracked_jul_11_2011(129, wide_data);
    assert_tag_debug_untracked_jul_11_2011(130, wide_data->partition_data);
    long partition_index = datum_new(wide_data->partition_data);
    if (partition_index != NONE)
    {
        s_wide_data_partition * partition = static_cast<s_wide_data_partition *>(datum_get(wide_data->partition_data, partition_index));
        if (wide_data_initialize_partition(wide_data, partition))
        {
        }
        else
        {
            datum_delete(wide_data->partition_data, partition_index);
            partition_index = NONE;
        }
    }
    return partition_index;
}

void wide_data_delete_all(s_wide_data_array * wide_data)
{
    assert_tag_debug_untracked_jul_11_2011(153, wide_data);
    c_data_iterator<s_wide_data_partition> iterator;
    iterator.begin(wide_data->partition_data);
    while (iterator.next())
    {
        if (iterator.get_datum()->data)
        {
            data_dispose(iterator.get_datum()->data, __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 162);
        }
    }
}

s_wide_data_array * wide_data_new(char const * name, long maximum_count, long partition_maximum_count, long datum_size, long alignment_bits, c_allocation_interface * allocation, char const * file, long line)
{
    assert_tag_debug_untracked_jul_11_2011(182, name);
    assert_tag_debug_untracked_jul_11_2011(183, allocation);
    s_wide_data_array * wide_data = NULL;
    unsigned long bytes = sizeof(s_wide_data_array) + data_allocation_size(maximum_count, sizeof(s_wide_data_partition), 0);
    wide_data = static_cast<s_wide_data_array *>(allocation->allocate(bytes, file, line, "wide data", 0, name));
    assert_tag_debug_untracked_jul_11_2011(190, wide_data);
    wide_data->name.set(name);
    wide_data->partition_maximum_count = partition_maximum_count;
    wide_data->datum_size = datum_size;
    wide_data->alignment_bits = alignment_bits;
    wide_data->allocation = allocation;
    wide_data->fixed_partition_count = false;
    wide_data->signature = k_wide_data_signature;
    c_static_string<32> name_string;
    get_partition_set_name(name, &name_string);
    s_data_array * partitions = reinterpret_cast<s_data_array *>(wide_data + 1);
    data_initialize(partitions, name_string, maximum_count, sizeof(s_wide_data_partition), 0, allocation);
    wide_data->partition_data = partitions;
    data_make_valid(wide_data->partition_data);
    return wide_data;
}

void get_partition_set_name(char const * wide_data_name, c_static_string<32> * out_partition_set_name)
{
    assert_tag_debug_untracked_jul_11_2011(77, wide_data_name);
    assert_tag_debug_untracked_jul_11_2011(78, out_partition_set_name);
    out_partition_set_name->set("partition set: ");
    out_partition_set_name->append(wide_data_name);
}

void wide_data_dispose(s_wide_data_array * wide_data, char const * file, long line)
{
    assert_tag_debug_untracked_jul_11_2011(220, wide_data);
    wide_data_delete_all(wide_data);
    data_verify(wide_data->partition_data);
    wide_data->allocation->deallocate(wide_data, file, line);
}

void * wide_datum_get(s_wide_data_array * wide_data, __int64 wide_index)
{
    assert_tag_debug_untracked_jul_11_2011(233, wide_index!=NONE);
    assert_tag_debug_untracked_jul_11_2011(234, wide_data);
    assert_tag_debug_untracked_jul_11_2011(235, wide_data->partition_data);
    long part_idx = partition_index_from_wide_datum_index(wide_index);
    s_wide_data_partition * data_partition = static_cast<s_wide_data_partition *>(datum_get(wide_data->partition_data, part_idx));
    assert_tag_debug_untracked_jul_11_2011(240, data_partition->data);
    long dat_idx = datum_index_from_wide_datum_index(wide_index);
    void * address = datum_get(data_partition->data, dat_idx);
    return address;
}

void * wide_datum_try_and_get(s_wide_data_array const * wide_data, __int64 wide_index)
{
    assert_tag_debug_untracked_jul_11_2011(252, wide_data);
    assert_tag_debug_untracked_jul_11_2011(253, wide_data->partition_data);
    void * result = NULL;
    if (wide_index != NONE)
    {
        long partition_index = partition_index_from_wide_datum_index(wide_index);
        s_wide_data_partition * data_partition = static_cast<s_wide_data_partition *>(datum_try_and_get(wide_data->partition_data, partition_index));
        if (data_partition)
        {
            assert_tag_debug_untracked_jul_11_2011(264, data_partition->data);
            long datum_index = datum_index_from_wide_datum_index(wide_index);
            result = datum_try_and_get(data_partition->data, datum_index);
        }
    }
    return result;
}

__int64 wide_datum_new(s_wide_data_array * wide_data)
{
    assert_tag_debug_untracked_jul_11_2011(276, wide_data);
    assert_tag_debug_untracked_jul_11_2011(277, wide_data->partition_data);
    __int64 result = NONE;
    if (!wide_data->fixed_partition_count)
    {
        for (long partition_index = data_previous_index(wide_data->partition_data, NONE); partition_index != NONE && result == NONE; partition_index = data_previous_index(wide_data->partition_data, partition_index))
        {
            result = wide_data_partition_datum_new(wide_data, partition_index);
        }
        if (result == NONE)
        {
            long new_partition_index = wide_data_create_partition(wide_data);
            if (new_partition_index != NONE)
            {
                result = wide_data_partition_datum_new(wide_data, new_partition_index);
            }
        }
    }
    return result;
}

void wide_datum_delete(s_wide_data_array * wide_data, __int64 wide_index)
{
    assert_tag_debug_untracked_jul_11_2011(307, wide_index!=NONE);
    assert_tag_debug_untracked_jul_11_2011(308, wide_data);
    assert_tag_debug_untracked_jul_11_2011(309, wide_data->partition_data);
    long part_idx = partition_index_from_wide_datum_index(wide_index);
    s_wide_data_partition * data_partition = static_cast<s_wide_data_partition *>(datum_get(wide_data->partition_data, part_idx));
    assert_tag_debug_untracked_jul_11_2011(313, data_partition->data);
    long dat_idx = datum_index_from_wide_datum_index(wide_index);
    datum_delete(data_partition->data, dat_idx);
}

__int64 wide_data_first_index(s_wide_data_array const * wide_data)
{
    __int64 first_index = wide_data_next_index(wide_data, NONE);
    return first_index;
}

__int64 wide_data_next_index(s_wide_data_array const * wide_data, __int64 wide_index)
{
    __int64 next_wide_index = NONE;
    long next_partition_index = partition_index_from_wide_datum_index(wide_index);
    long next_datum_index = datum_index_from_wide_datum_index(wide_index);
    do
    {
        if (next_datum_index == NONE)
        {
            next_partition_index = data_next_index(wide_data->partition_data, next_partition_index);
        }
        if (next_partition_index != NONE)
        {
            s_wide_data_partition * data_partition = static_cast<s_wide_data_partition *>(datum_get(wide_data->partition_data, next_partition_index));
            assert_tag_debug_untracked_jul_11_2011(349, data_partition->data);
            next_datum_index = data_next_index(data_partition->data, next_datum_index);
        }
    }
    while (next_partition_index != NONE && next_datum_index == NONE);
    assert_tag_debug_untracked_jul_11_2011(356, (next_datum_index==NONE)==(next_partition_index==NONE));
    next_wide_index = wide_datum_index_from_partition_and_datum_index(next_partition_index, next_datum_index);
    return next_wide_index;
}

s_wide_data_array_header::s_wide_data_array_header(void)
{
}

c_wide_data_partition_persister::c_wide_data_partition_persister(s_wide_data_array * wide_data, byte_swap_definition * definition, c_datum_persister * persister) :
    m_wide_data(wide_data),
    m_definition(definition),
    m_persister(persister)
{
}

bool c_wide_data_partition_persister::write_datum_for_save(c_basic_buffer<void const> const & datum, c_persist_stream * persist_stream)
{
    s_wide_data_partition const * data_partition = datum.checked_cast();
    assert_tag_debug_untracked_jul_11_2011(427, data_partition->data);
    bool result = data_persist(data_partition->data, persist_stream, m_definition, m_persister);
    return result;
}

c_wide_data_partition_restorer::c_wide_data_partition_restorer(s_wide_data_array * wide_data, byte_swap_definition * definition, c_datum_restorer * restorer) :
    m_wide_data(wide_data),
    m_definition(definition),
    m_restorer(restorer)
{
}

bool c_wide_data_partition_restorer::restore_datum_from_load(c_basic_buffer<void> & datum, c_persist_stream * persist_stream)
{
    s_wide_data_partition * data_partition = datum.checked_cast();
    wide_data_initialize_partition(m_wide_data, data_partition);
    bool result = data_restore(data_partition->data, persist_stream, m_definition, m_restorer);
    return result;
}

long wide_data_persist_compact_size(s_wide_data_array const * wide_data)
{
    assert_tag_debug_untracked_jul_11_2011(458, wide_data);
    assert_tag_debug_untracked_jul_11_2011(459, wide_data->partition_data);
    long total_size = sizeof(s_wide_data_array_header);
    total_size += data_persist_compact_size(wide_data->partition_data);
    c_data_iterator<s_wide_data_partition> iterator;
    iterator.begin(wide_data->partition_data);
    while (iterator.next())
    {
        total_size += data_persist_compact_size(iterator.get_datum()->data);
    }
    total_size += sizeof(unsigned long);
    return total_size;
}

bool wide_data_persist(s_wide_data_array const * wide_data, c_persist_stream * persist_stream, byte_swap_definition * definition, c_datum_persister * datum_persister)
{
    bool success = false;
    assert_tag_debug_untracked_jul_11_2011(486, persist_stream);
    if (persist_stream)
    {
        s_wide_data_array_header persist_header;
        persist_header.name.set(wide_data->name);
        persist_header.partition_maximum_count = wide_data->partition_data->actual_count;
        persist_header.datum_size = wide_data->datum_size;
        persist_header.alignment_bits = wide_data->alignment_bits;
        persist_header.signature = k_wide_data_signature;
        if (!persist_stream->write_typed(&persist_header, 1))
        {
            goto done;
        }
        c_wide_data_partition_persister persister(const_cast<s_wide_data_array *>(wide_data), definition, datum_persister);
        if (!data_persist(wide_data->partition_data, persist_stream, NULL, &persister))
        {
            goto done;
        }
        unsigned long footer_marker = k_wide_data_footer_signature;
        if (!persist_stream->write_typed(&footer_marker, 1))
        {
            goto done;
        }
        success = true;
    }
done:
    return success;
}

bool wide_data_restore(s_wide_data_array * wide_data, c_persist_stream * persist_stream, byte_swap_definition * definition, c_datum_restorer * datum_restorer)
{
    bool success = false;
    assert_tag_debug_untracked_jul_11_2011(535, persist_stream);
    if (persist_stream)
    {
        s_wide_data_array_header persist_header;
        if (!persist_stream->read_typed(&persist_header, 1))
        {
            goto done;
        }
        if (!persist_header.name.is_equal(wide_data->name))
        {
            goto done;
        }
        if (persist_header.partition_maximum_count > wide_data->partition_data->maximum_count)
        {
            goto done;
        }
        if (persist_header.datum_size != wide_data->datum_size && (!datum_restorer || !datum_restorer->is_supported_datum_size(persist_header.datum_size)))
        {
            goto done;
        }
        if (persist_header.signature != k_wide_data_signature)
        {
            goto done;
        }
        wide_data_delete_all(wide_data);
        c_wide_data_partition_restorer persister(wide_data, definition, datum_restorer);
        if (!data_restore(wide_data->partition_data, persist_stream, NULL, &persister))
        {
            goto done;
        }
        unsigned long footer_marker;
        if (!persist_stream->read_typed(&footer_marker, 1) || footer_marker != k_wide_data_footer_signature)
        {
            goto done;
        }
        success = true;
    }
done:
    return success;
}

c_wide_data_partition_recreater::c_wide_data_partition_recreater(s_wide_data_array * wide_data, byte_swap_definition * definition, c_datum_restorer * restorer) :
    m_wide_data(wide_data),
    m_definition(definition),
    m_restorer(restorer)
{
}

bool c_wide_data_partition_recreater::restore_datum_from_load(c_basic_buffer<void> & datum, c_persist_stream * persist_stream)
{
    s_wide_data_partition * data_partition = datum.checked_cast();
    bool result = data_recreate_from_stream(
        &data_partition->data,
        persist_stream,
        m_wide_data->name,
        m_wide_data->datum_size,
        m_wide_data->alignment_bits,
        m_wide_data->partition_maximum_count,
        m_wide_data->allocation,
        m_definition,
        m_restorer);
    return result;
}

bool wide_data_recreate_from_stream(s_wide_data_array * * out_wide_data, char const * name, long maximum_count, long partition_maximum_count, long datum_size, long alignment_bits, c_allocation_interface * allocation, c_persist_stream * persist_stream, byte_swap_definition * definition, c_datum_restorer * restorer)
{
    assert_tag_debug_untracked_jul_11_2011(648, persist_stream);
    bool success = false;
    s_wide_data_array * wide_data = NULL;
    if (persist_stream)
    {
        s_wide_data_array_header persist_header;
        if (!persist_stream->read_typed(&persist_header, 1))
        {
            goto done;
        }
        if (!persist_header.name.is_equal(name))
        {
            goto done;
        }
        if (persist_header.partition_maximum_count > maximum_count)
        {
            goto done;
        }
        if (persist_header.datum_size != datum_size)
        {
            goto done;
        }
        if (persist_header.signature != k_wide_data_signature)
        {
            goto done;
        }
        wide_data = wide_data_new(name, persist_header.partition_maximum_count, partition_maximum_count, datum_size, alignment_bits, allocation, __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 682);
        if (wide_data)
        {
            wide_data->fixed_partition_count = true;
            c_static_string<32> partition_set_name;
            get_partition_set_name(name, &partition_set_name);
            c_wide_data_partition_recreater partition_recreater(wide_data, definition, restorer);
            if (!data_restore(wide_data->partition_data, persist_stream, NULL, &partition_recreater))
            {
                goto done;
            }
            unsigned long footer_marker;
            if (!persist_stream->read_typed(&footer_marker, 1) || footer_marker != k_wide_data_footer_signature)
            {
                goto done;
            }
            success = true;
        }
    }
done:
    if (success)
    {
        *out_wide_data = wide_data;
    }
    else if (wide_data)
    {
        wide_data_dispose(wide_data, __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 722);
    }
    return success;
}
