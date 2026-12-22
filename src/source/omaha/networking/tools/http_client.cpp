/* ---------- headers */

#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\networking\\tools\\http_client.cpp"

#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <ppcintrinsics.h>

#include "omaha\cseries\cseries.h"
#include "core\corelib\cseries\cseries_asserts.h"
#include "core\corelib\cseries\cseries_events.h"
#include "core\corelib\cseries\cseries_macros.h"
#include "omaha\networking\tools\http_client.h"

/* ---------- constants */

/* ---------- definitions */

/* ---------- prototypes */

/* ---------- globals */

float g_http_client_test_failure_ratio = 0.0f;

/* ---------- public code */

c_http_client::c_http_client(void)
{
    m_upload_stream = NULL;
    m_response_buffer_count = 0;
    m_response_content_length = 0;
    m_socket_count = 0;
    m_upstream_quota = NONE;
    m_quota_last_sent_time = 0;
    m_quota_current_time = 0;
    m_current_state = _upload_state_none;

    memset(m_endpoint_storage, 0, sizeof(m_endpoint_storage));
    m_endpoint = (transport_endpoint *)m_endpoint_storage;

    transport_register_transition_functions(NULL, transport_shutdown, NULL, this);
}

bool c_http_client::is_started(void) const
{
    return m_current_state != _upload_state_none;
}

bool c_http_client::is_connected(void) const
{
    return m_current_state == _upload_state_sending ||
           m_current_state == _upload_state_receiving_header ||
           m_current_state == _upload_state_receiving_content;
}

long c_http_client::get_upload_position(void) const
{
    return m_upload_stream->get_position();
}

long c_http_client::get_upload_length(void) const
{
    return m_upload_stream->get_length();
}

unsigned long c_http_client::get_ip_address(void) const
{
    unsigned long result = 0;
    if (is_started())
    {
        result = m_address.address.ipv4_address;
    }
    return result;
}

bool c_http_client::start(c_http_stream * stream, long ip_address, unsigned short port, char const * url, bool is_alpha)
{
    bool success = false;

    assert_tag_debug_untracked_jul_11_2011(92, stream);
    assert_tag_debug_untracked_jul_11_2011(93, url);
    assert_tag_debug_untracked_jul_11_2011(94, m_current_state == _upload_state_none);
    assert_tag_debug_untracked_jul_11_2011(95, m_socket_count == 0);
    assert_tag_debug_untracked_jul_11_2011(96, ip_address != 0);
    assert_tag_debug_untracked_jul_11_2011(97, port != 0);

    m_upload_stream = stream;
    m_address.address_length = sizeof(unsigned long);
    m_address.address.ipv4_address = ip_address;
    m_address.port = port;
    get_ip_address_string(ip_address, &m_ip_address_string);

    if (transport_address_valid(&m_address))
    {
        transport_endpoint_setup(m_endpoint, _transport_type_tcp, "http_client");
        if (is_alpha)
        {
            transport_endpoint_set_is_alpha(m_endpoint, true);
        }

        if (start_connect())
        {
            static long x_event_category_index = NONE;
            s_event_properties properties = { _event_message, 0, x_event_category_index };
            c_event_wrapper event_wrapper(&properties);
            if (event_query(&properties))
            {
                long event_id = event_wrapper.process("networking:http_client: request started to '%s'", url);
                if (properties.category_index == -1)
                {
                    event_store_category(event_id, &x_event_category_index);
                }
            }

            m_upload_stream->set_url(url);
            success = true;
        }
    }

    return success;
}

bool c_http_client::stop(void)
{
    bool success = true;

    if (m_current_state != _upload_state_none)
    {
        if (!m_upload_stream->reset())
        {
            success = false;
        }
        assert_tag_debug_untracked_jul_11_2011(142, m_socket_count == 1);
        transport_endpoint_disconnect(m_endpoint);
        m_socket_count--;
        m_current_state = _upload_state_none;
    }

    return success;
}

bool c_http_client::do_work(
    bool * upload_complete,
    char * response_content_buffer,
    long * out_response_content_buffer_count,
    long * out_http_response_code,
    e_failure_reason * out_failure_reason)
{
    bool success = false;
    e_failure_reason failure_reason = _failure_reason_none;

    assert_tag_debug_untracked_jul_11_2011(162, upload_complete);
    *upload_complete = false;

    m_quota_current_time = __mftb();

    if (m_current_state == _upload_state_connecting)
    {
        bool connected = false;
        if (out_response_content_buffer_count)
        {
            *out_response_content_buffer_count = 0;
        }

        if (transport_endpoint_async_is_connected(m_endpoint, &connected))
        {
            success = true;
            if (connected)
            {
                m_current_state = _upload_state_sending;
                m_quota_last_sent_time = m_quota_current_time;
            }
        }
        else
        {
            failure_reason = _failure_reason_connection_failed;
        }
    }
    else if (m_current_state == _upload_state_sending)
    {
        if (out_response_content_buffer_count)
        {
            *out_response_content_buffer_count = 0;
        }

        if (send_data())
        {
            success = true;
        }
        else
        {
            failure_reason = _failure_reason_write_failed;
        }
    }
    else if (m_current_state == _upload_state_receiving_header || m_current_state == _upload_state_receiving_content)
    {
        if (receive_data(upload_complete, response_content_buffer, out_response_content_buffer_count, out_http_response_code, &failure_reason))
        {
            success = true;
        }
    }
    else if (m_current_state == _upload_state_none)
    {
        static long x_event_category_index = NONE;
        s_event_properties properties = { _event_status, 0, x_event_category_index };
        c_event_wrapper event_wrapper(&properties);
        if (event_query(&properties))
        {
            long event_id = event_wrapper.process("networking:http_client: do_work called when http client was stopped");
            if (properties.category_index == -1)
            {
                event_store_category(event_id, &x_event_category_index);
            }
        }
    }
    else
    {
        vassert_tag_debug_untracked_jul_11_2011(222, false, "c_http_client::do_work: not in a valid state");
    }

    if (!success || *upload_complete)
    {
        stop();
        if (success && g_http_client_test_failure_ratio > 0.0f && (float)rand() < g_http_client_test_failure_ratio * 32768.0f)
        {
            success = false;
            *upload_complete = false;
        }

        if (*upload_complete)
        {
            static long x_event_category_index = NONE;
            s_event_properties properties = { _event_message, 0, x_event_category_index };
            c_event_wrapper event_wrapper(&properties);
            if (event_query(&properties))
            {
                long event_id = event_wrapper.process("networking:http_client: request completed successfully to '%s'", m_upload_stream->get_url());
                if (properties.category_index == -1)
                {
                    event_store_category(event_id, &x_event_category_index);
                }
            }
        }
        else
        {
            static long x_event_category_index = NONE;
            s_event_properties properties = { _event_message, 0, x_event_category_index };
            c_event_wrapper event_wrapper(&properties);
            if (event_query(&properties))
            {
                long event_id = event_wrapper.process("networking:http_client: request failed to '%s'", m_upload_stream->get_url());
                if (properties.category_index == -1)
                {
                    event_store_category(event_id, &x_event_category_index);
                }
            }
        }
    }

    if (*upload_complete)
    {
        vassert_tag_debug_untracked_jul_11_2011(251, success, "upload_complete should only be set on success.");
    }

    if (!success && out_failure_reason)
    {
        *out_failure_reason = failure_reason;
    }

    return success;
}

bool c_http_client::start_connect(void)
{
    bool success = false;

    assert_tag_debug_untracked_jul_11_2011(269, m_current_state == _upload_state_none);
    assert_tag_debug_untracked_jul_11_2011(270, m_address.address_length == sizeof(unsigned long));
    assert_tag_debug_untracked_jul_11_2011(271, m_address.address.ipv4_address != 0);
    assert_tag_debug_untracked_jul_11_2011(272, m_address.port != 0);
    assert_tag_debug_untracked_jul_11_2011(273, m_socket_count == 0);

    if (transport_endpoint_async_connect(m_endpoint, &m_address))
    {
        m_socket_count++;
        m_current_state = _upload_state_connecting;
        success = true;
    }
    else
    {
        transport_endpoint_disconnect(m_endpoint);
        static long x_event_category_index = NONE;
        s_event_properties properties = { _event_message, 0, x_event_category_index };
        c_event_wrapper event_wrapper(&properties);
        if (event_query(&properties))
        {
            long event_id = event_wrapper.process("networking:http_client: transport_endpoint_async_connect() failed to %s.", m_ip_address_string.get_string());
            if (properties.category_index == -1)
            {
                event_store_category(event_id, &x_event_category_index);
            }
        }
    }

    return success;
}

bool c_http_client::send_data(void)
{
    bool success = true;
    long bytes_to_send = NONE;

    assert_tag_debug_untracked_jul_11_2011(299, m_current_state == _upload_state_sending);

    if (m_upstream_quota != NONE)
    {
        double elapsed_ms = (double)(m_quota_current_time - m_quota_last_sent_time) / 49875.0;
        bytes_to_send = (long)((double)m_upstream_quota * elapsed_ms / 1000.0);
        if (bytes_to_send > 0)
        {
            double consumed_seconds = (double)bytes_to_send / (double)m_upstream_quota;
            m_quota_last_sent_time += consumed_seconds * 49875000.0;
        }
    }

    while (success && (bytes_to_send == NONE || bytes_to_send > 0))
    {
        char send_buffer[4096];
        long current_position = m_upload_stream->get_position();
        long bytes_read = 0;
        success = false;

        if (transport_endpoint_writeable(m_endpoint))
        {
            long read_length = sizeof(send_buffer);
            if (bytes_to_send != NONE)
            {
                read_length = (bytes_to_send < 4096) ? bytes_to_send : 4096;
            }

            if (m_upload_stream->read(send_buffer, read_length, &bytes_read))
            {
                long bytes_written = 0;
                assert_tag_debug_untracked_jul_11_2011(341, IN_RANGE_INCLUSIVE(bytes_read, 0, LONG_MAX-1));
                if (bytes_read == 0)
                {
                    bytes_written = 0;
                }
                else
                {
                    bytes_written = transport_endpoint_write(m_endpoint, send_buffer, bytes_read);
                }

                if (bytes_written > 0)
                {
                    success = true;
                    if (bytes_to_send != NONE)
                    {
                        bytes_to_send -= bytes_written;
                    }

                    if (bytes_written < bytes_read)
                    {
                        m_upload_stream->set_position(current_position + bytes_written);
                        break;
                    }

                    if (m_upload_stream->at_end())
                    {
                        m_response_buffer_count = 0;
                        m_current_state = _upload_state_receiving_header;
                        break;
                    }
                }
                else if (bytes_written == -2)
                {
                    m_upload_stream->set_position(current_position);
                    success = true;
                    break;
                }
                else if (bytes_written == 0)
                {
                    static long x_event_category_index = NONE;
                    s_event_properties properties = { _event_message, 0, x_event_category_index };
                    c_event_wrapper event_wrapper(&properties);
                    if (event_query(&properties))
                    {
                        long event_id = event_wrapper.process("networking:http_client: transport_endpoint_write() failed because the endpoint was closed");
                        if (properties.category_index == -1)
                        {
                            event_store_category(event_id, &x_event_category_index);
                        }
                    }
                }
                else
                {
                    static long x_event_category_index = NONE;
                    s_event_properties properties = { _event_warning, 0, x_event_category_index };
                    c_event_wrapper event_wrapper(&properties);
                    if (event_query(&properties))
                    {
                        long event_id = event_wrapper.process("networking:http_client: transport_endpoint_write() failed with error code %d in async_upload_block()", bytes_written);
                        if (properties.category_index == -1)
                        {
                            event_store_category(event_id, &x_event_category_index);
                        }
                    }
                }
            }
            else
            {
                static long x_event_category_index = NONE;
                s_event_properties properties = { _event_warning, 0, x_event_category_index };
                c_event_wrapper event_wrapper(&properties);
                if (event_query(&properties))
                {
                    long event_id = event_wrapper.process("networking:http_client: m_upload_stream::read failed from %s", m_ip_address_string.get_string());
                    if (properties.category_index == -1)
                    {
                        event_store_category(event_id, &x_event_category_index);
                    }
                }
            }
        }
        else
        {
            success = true;
            break;
        }
    }

    return success;
}

bool c_http_client::receive_data(
    bool * out_completed_successfully,
    char * response_content_buffer,
    long * out_response_content_buffer_count,
    long * out_http_response_code,
    e_failure_reason * out_failure_reason)
{
    bool success = false;
    e_failure_reason failure_reason = _failure_reason_read_failed;

    assert_tag_debug_untracked_jul_11_2011(420, out_completed_successfully);
    assert_tag_debug_untracked_jul_11_2011(421, m_current_state == _upload_state_receiving_header || m_current_state == _upload_state_receiving_content);

    long bytes_read = 0;
    long input_buffer_size = 0;
    *out_completed_successfully = false;
    if (out_response_content_buffer_count)
    {
        assert_tag_debug_untracked_jul_11_2011(429, *out_response_content_buffer_count > 0);
        input_buffer_size = *out_response_content_buffer_count;
        *out_response_content_buffer_count = 0;
    }

    if (k_http_response_buffer_size - m_response_buffer_count > 0 &&
        (m_current_state == _upload_state_receiving_header || m_response_content_length > 0))
    {
        bytes_read = transport_endpoint_read(
            m_endpoint,
            m_response_buffer + m_response_buffer_count,
            k_http_response_buffer_size - m_response_buffer_count);
        if (bytes_read > 0)
        {
            m_response_buffer_count += bytes_read;
            success = true;
        }
        else if (bytes_read == -2)
        {
            success = true;
            bytes_read = 0;
        }
        else if (bytes_read == 0)
        {
            static long x_event_category_index = NONE;
            s_event_properties properties = { _event_message, 0, x_event_category_index };
            c_event_wrapper event_wrapper(&properties);
            if (event_query(&properties))
            {
                long event_id = event_wrapper.process("networking:http_client: transport_endpoint_read() because %s closed the socket.", m_ip_address_string.get_string());
                if (properties.category_index == -1)
                {
                    event_store_category(event_id, &x_event_category_index);
                }
            }
        }
        else
        {
            static long x_event_category_index = NONE;
            s_event_properties properties = { _event_message, 0, x_event_category_index };
            c_event_wrapper event_wrapper(&properties);
            if (event_query(&properties))
            {
                long event_id = event_wrapper.process("networking:http_client: transport_endpoint_read() failed to %s with error code %d.", m_ip_address_string.get_string(), bytes_read);
                if (properties.category_index == -1)
                {
                    event_store_category(event_id, &x_event_category_index);
                }
            }
        }
    }
    else
    {
        success = true;
    }

    if (success)
    {
        assert_tag_debug_untracked_jul_11_2011(471, bytes_read >= 0);
        success = false;
        failure_reason = _failure_reason_response_parse_failed;

        if (m_current_state == _upload_state_receiving_header)
        {
            bool header_complete = false;
            long http_header_size = 0;
            long content_length = 0;
            long http_response_code = 0;

            if (parse_http_response(m_response_buffer, m_response_buffer_count, &header_complete, &http_header_size, &http_response_code, &content_length))
            {
                if (header_complete)
                {
                    if (out_http_response_code)
                    {
                        *out_http_response_code = http_response_code;
                    }

                    if (http_response_code == 200)
                    {
                        if (response_content_buffer && out_response_content_buffer_count)
                        {
                            assert_tag_debug_untracked_jul_11_2011(502, m_response_buffer_count>=http_header_size);
                            long bytes_of_content_ready = m_response_buffer_count - http_header_size;
                            assert_tag_debug_untracked_jul_11_2011(506, VALID_COUNT(bytes_of_content_ready, NUMBEROF(m_response_buffer)));
                            assert_tag_debug_untracked_jul_11_2011(507, http_header_size >= 0);

                            for (long i = 0; i < bytes_of_content_ready; i++)
                            {
                                m_response_buffer[i] = m_response_buffer[i + http_header_size];
                            }

                            m_response_buffer_count = bytes_of_content_ready;
                            m_response_content_length = content_length - bytes_of_content_ready;
                            m_current_state = _upload_state_receiving_content;
                            success = true;
                        }
                        else
                        {
                            success = true;
                            *out_completed_successfully = true;
                        }
                    }
                    else
                    {
                        e_event_level level = _event_warning;
                        if (http_response_code == 404)
                        {
                            level = _event_message;
                        }
                        static long x_event_category_index = NONE;
                        s_event_properties properties = { level, 0, x_event_category_index };
                        c_event_wrapper event_wrapper(&properties);
                        if (event_query(&properties))
                        {
                            long event_id = event_wrapper.process("networking:http_client: Received an unexpected '%d' response from %s.", http_response_code, m_ip_address_string.get_string());
                            if (properties.category_index == -1)
                            {
                                event_store_category(event_id, &x_event_category_index);
                            }
                        }
                    }
                }
                else
                {
                    success = true;
                }
            }
            else if (m_response_buffer_count >= k_http_response_buffer_size)
            {
                static long x_event_category_index = NONE;
                s_event_properties properties = { _event_error, 0, x_event_category_index };
                c_event_wrapper event_wrapper(&properties);
                if (event_query(&properties))
                {
                    long event_id = event_wrapper.process("networking:http_client: The response header from '%s' is too big to fit in the buffer.  This is probably a misconfiguration on the server.", m_ip_address_string.get_string());
                    if (properties.category_index == -1)
                    {
                        event_store_category(event_id, &x_event_category_index);
                    }
                }
            }
            else
            {
                success = true;
            }
        }
    else
    {
        m_response_content_length -= bytes_read;
        success = true;
    }
    }

    if (success && m_current_state == _upload_state_receiving_content && response_content_buffer && out_response_content_buffer_count)
    {
        assert_tag_debug_untracked_jul_11_2011(564, input_buffer_size > 0);
        assert_tag_debug_untracked_jul_11_2011(565, m_response_buffer_count >= 0);

        long copy_bytes = (input_buffer_size > m_response_buffer_count) ? m_response_buffer_count : input_buffer_size;
        memcpy(response_content_buffer, m_response_buffer, copy_bytes);
        *out_response_content_buffer_count = copy_bytes;

        for (long i = 0; i < m_response_buffer_count - copy_bytes; i++)
        {
            m_response_buffer[i] = m_response_buffer[i + copy_bytes];
        }

        m_response_buffer_count -= copy_bytes;
        if (m_response_content_length == 0 && m_response_buffer_count == 0)
        {
            *out_completed_successfully = true;
        }
    }

    if (!success)
    {
        *out_failure_reason = failure_reason;
    }

    return success;
}

bool c_http_client::parse_http_response(
    char const * buffer,
    long buffer_length,
    bool * out_completed_successfully,
    long * http_header_size,
    long * http_response_code,
    long * content_length)
{
    assert_tag_debug_untracked_jul_11_2011(599, buffer);
    assert_tag_debug_untracked_jul_11_2011(600, out_completed_successfully);
    assert_tag_debug_untracked_jul_11_2011(601, m_current_state == _upload_state_receiving_header);
    assert_tag_debug_untracked_jul_11_2011(602, http_header_size);
    assert_tag_debug_untracked_jul_11_2011(603, http_response_code);
    assert_tag_debug_untracked_jul_11_2011(604, content_length);

    bool result = true;
    c_static_string<4096> response;
    response.set_bounded(buffer, buffer_length);

    *out_completed_successfully = false;
    *http_header_size = NONE;
    *content_length = NONE;

    if (response.length() > 9)
    {
        if (response.starts_with("HTTP/1.0 ") || response.starts_with("HTTP/1.1 "))
        {
            *http_response_code = atoi(response.get_string() + 9);
            long line_start = response.index_of("\r\n") + 2;
            while (line_start < response.length())
            {
                long line_end = response.next_index_of("\r\n", line_start);
                if (line_start == line_end)
                {
                    *http_header_size = line_end + 2;
                    break;
                }
                else
                {
                    c_static_string<4096> line;
                    if (response.substring(line_start, line_end - line_start, &line))
                    {
                        char const * k_content_length_prefix = "Content-Length: ";
                        if (line.starts_with(k_content_length_prefix))
                        {
                            *content_length = atoi(line.get_string() + strlen(k_content_length_prefix));
                        }
                    }
                }
                line_start = line_end + 2;
            }

            if (*http_header_size > 0)
            {
                if (*content_length >= 0)
                {
                    *out_completed_successfully = true;
                }
                else
                {
                    result = false;
                }
            }
        }
        else
        {
            result = false;
        }
    }

    return result;
}

void c_http_client::get_ip_address_string(long ip_address, c_static_string<16> * out_string)
{
    out_string->clear();
    out_string->print(
        "%d.%d.%d.%d",
        (unsigned char)(ip_address >> 24),
        (unsigned char)(ip_address >> 16),
        (unsigned char)(ip_address >> 8),
        (unsigned char)ip_address);
}

void c_http_client::transport_shutdown(void * user_data)
{
    c_http_client * client = (c_http_client *)user_data;
    assert_tag_debug_untracked_jul_11_2011(686, client);
    client->stop();
}

long c_http_client::get_upstream_quota(void) const
{
    return m_upstream_quota;
}

void c_http_client::set_upstream_quota(long upstream_quota)
{
    m_upstream_quota = upstream_quota;
}

c_fake_http_client::c_fake_http_client(void)
{
    m_fake_mode = false;
    m_fake_countdown = NONE;
}

bool c_fake_http_client::start(c_http_stream * stream, long ip_address, unsigned short port, char const * url, bool is_alpha)
{
    bool complete = false;
    c_static_string<256> url_string(url);
    if (url_string.starts_with("success:"))
    {
        m_fake_countdown = atoi(url_string.get_string() + strlen("success:"));
        if (m_fake_countdown > 0)
        {
            m_fake_mode = true;
            m_fake_started = true;
            m_fake_success = true;
            complete = true;
        }
        else
        {
            m_fake_countdown = NONE;
            complete = true;
        }
    }
    else if (url_string.starts_with("failure:"))
    {
        m_fake_countdown = atoi(url_string.get_string() + strlen("failure:"));
        if (m_fake_countdown > 0)
        {
            m_fake_mode = true;
            m_fake_started = true;
            m_fake_success = false;
            complete = true;
        }
        else
        {
            m_fake_countdown = NONE;
        }
    }
    else
    {
        complete = c_http_client::start(stream, ip_address, port, url, is_alpha);
        m_fake_mode = false;
    }

    return complete;
}

bool c_fake_http_client::do_work(bool * upload_complete, char * response_content_buffer, long * out_response_content_buffer_count, long * out_http_response_code)
{
    bool success = false;
    if (m_fake_mode)
    {
        *out_response_content_buffer_count = 0;
        if (m_fake_countdown == 0)
        {
            if (m_fake_success)
            {
                *upload_complete = true;
                success = true;
            }
            m_fake_started = false;
        }
        else
        {
            m_fake_countdown--;
            success = true;
        }
    }
    else
    {
        success = c_http_client::do_work(upload_complete, response_content_buffer, out_response_content_buffer_count, out_http_response_code, NULL);
    }

    return success;
}

bool c_fake_http_client::stop(void)
{
    bool result = false;
    if (m_fake_mode)
    {
        m_fake_mode = false;
        result = true;
    }
    else
    {
        result = c_http_client::stop();
    }
    return result;
}

bool c_fake_http_client::is_started(void) const
{
    bool result = false;
    if (m_fake_mode)
    {
        result = m_fake_started;
    }
    else
    {
        result = c_http_client::is_started();
    }
    return result;
}

bool c_fake_http_client::is_connected(void) const
{
    bool result = false;
    if (m_fake_mode)
    {
        result = m_fake_started;
    }
    else
    {
        result = c_http_client::is_connected();
    }
    return result;
}

long c_fake_http_client::get_upload_position(void) const
{
    long result = 0;
    if (m_fake_mode)
    {
        result = 0;
    }
    else
    {
        result = c_http_client::get_upload_position();
    }
    return result;
}

long c_fake_http_client::get_upload_length(void) const
{
    long result = 0;
    if (m_fake_mode)
    {
        result = 1024;
    }
    else
    {
        result = c_http_client::get_upload_length();
    }
    return result;
}

unsigned long c_fake_http_client::get_ip_address(void) const
{
    unsigned long result = 0;
    if (m_fake_mode)
    {
        result = 1;
    }
    else
    {
        result = c_http_client::get_ip_address();
    }
    return result;
}

void c_fake_http_client::get_ip_address_string(long ip_address, c_static_string<16> * out_string)
{
    c_http_client::get_ip_address_string(ip_address, out_string);
}
