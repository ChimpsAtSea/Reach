#pragma once
#ifndef __HTTP_STREAM_H__
#define __HTTP_STREAM_H__

/* ---------- headers */

#include "foundation\baselib\datatypes\static_string.h"

/* ---------- constants */

/* ---------- definitions */

class c_http_stream
{
public:
    virtual void build_headers(void) = 0;
    virtual bool verify_nescessary_state_is_set(void) = 0;
    virtual bool read(char * buffer, long buffer_length, long * out_bytes_read) = 0;
    virtual long get_length(void) = 0;
    virtual bool at_end(void) = 0;
    virtual bool reset(void) = 0;

    void set_url(char const * url);
    char const * get_url(void) const
    {
        return m_url.get_string();
    }
    long get_position(void) const;
    void set_position(long position);

protected:
    c_static_string<256> m_url;
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __HTTP_STREAM_H__
