#pragma once
#ifndef __CACHE_FILE_BULK_READER_H__
#define __CACHE_FILE_BULK_READER_H__

/* ---------- headers */

/* ---------- constants */

enum e_asynchronous_io_status
{
    _asynchronous_io_status_failure = 0,
    _asynchronous_io_status_success = 1,
};

enum e_indirect_cache_file_read_result
{
    _indirect_cache_file_read_result_ok = 0,
    _indirect_cache_file_read_result_pending = 5,
};

/* ---------- definitions */

struct s_indirect_cache_file_read_request;

class c_asynchronous_io_marker
{
public:
    enum e_asynchronous_io_status get_io_status(void) const;
    bool request_completed(void) const;

private:
    unsigned long m_storage[7];
};

class c_indirect_cache_file_bulk_read_iterator
{
public:
    c_indirect_cache_file_bulk_read_iterator(void) {}
    virtual void reset(void) = 0;
    virtual bool next(struct s_indirect_cache_file_read_request * out_request, unsigned long * out_request_identifier) = 0;
    virtual void finished(unsigned long request_identifier, enum e_indirect_cache_file_read_result result) = 0;
    virtual void read_progress(unsigned long bytes_read, bool unknown) = 0;
};

/* ---------- prototypes */

extern char const * indirect_cache_file_result_describe(enum e_indirect_cache_file_read_result result);

/* ---------- globals */

/* ---------- public code */

#endif // __CACHE_FILE_BULK_READER_H__
