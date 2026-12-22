#pragma once
#ifndef __HTTP_CLIENT_H__
#define __HTTP_CLIENT_H__

/* ---------- headers */

#include "foundation\baselib\datatypes\static_string.h"
#include "omaha\networking\transport\transport_address.h"
#include "omaha\networking\transport\transport_endpoint_winsock.h"
#include "omaha\networking\tools\http_stream.h"

/* ---------- constants */

enum
{
    k_http_response_buffer_size = 4096,
};

/* ---------- definitions */

class c_http_client
{
public:
    enum e_upload_state
    {
        _upload_state_none = 0,
        _upload_state_connecting,
        _upload_state_sending,
        _upload_state_receiving_header,
        _upload_state_receiving_content,
        k_upload_state_count,
    };

    enum e_failure_reason
    {
        _failure_reason_none = 0,
        _failure_reason_connection_failed,
        _failure_reason_write_failed,
        _failure_reason_read_failed,
        _failure_reason_response_parse_failed,
        k_failure_reason_count,
    };

    c_http_client(void);

    bool is_started(void) const;
    bool is_connected(void) const;
    long get_upload_position(void) const;
    long get_upload_length(void) const;
    unsigned long get_ip_address(void) const;
    bool start(c_http_stream * stream, long ip_address, unsigned short port, char const * url, bool is_alpha);
    bool stop(void);
    bool do_work(bool * upload_complete, char * response_content_buffer, long * out_response_content_buffer_count, long * out_http_response_code, e_failure_reason * out_failure_reason);

    static void get_ip_address_string(long ip_address, c_static_string<16> * out_string);
    long get_upstream_quota(void) const;
    void set_upstream_quota(long upstream_quota);

private:
    bool start_connect(void);
    bool send_data(void);
    bool receive_data(bool * out_completed_successfully, char * response_content_buffer, long * out_response_content_buffer_count, long * out_http_response_code, e_failure_reason * out_failure_reason);
    bool parse_http_response(char const * buffer, long buffer_length, bool * out_completed_successfully, long * http_header_size, long * http_response_code, long * content_length);
    static void transport_shutdown(void * user_data);

protected:
    transport_address m_address;
    c_static_string<16> m_ip_address_string;
    unsigned char m_endpoint_storage[52];
    transport_endpoint * m_endpoint;
    c_http_stream * m_upload_stream;
    char m_response_buffer[k_http_response_buffer_size];
    long m_response_buffer_count;
    long m_response_content_length;
    long m_socket_count;
    long m_upstream_quota;
    __int64 m_quota_last_sent_time;
    __int64 m_quota_current_time;
    e_upload_state m_current_state;
};

class c_fake_http_client : public c_http_client
{
public:
    c_fake_http_client(void);

    bool start(c_http_stream * stream, long ip_address, unsigned short port, char const * url, bool is_alpha);
    bool do_work(bool * upload_complete, char * response_content_buffer, long * out_response_content_buffer_count, long * out_http_response_code);
    bool stop(void);
    bool is_started(void) const;
    bool is_connected(void) const;
    long get_upload_position(void) const;
    long get_upload_length(void) const;
    unsigned long get_ip_address(void) const;
    static void get_ip_address_string(long ip_address, c_static_string<16> * out_string);

private:
    bool m_fake_mode;
    bool m_fake_started;
    bool m_fake_success;
    long m_fake_countdown;
};

/* ---------- prototypes */

/* ---------- globals */

extern float g_http_client_test_failure_ratio;

/* ---------- public code */

#endif // __HTTP_CLIENT_H__
