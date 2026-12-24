#pragma once
#ifndef __CSERIES_ASSERTS_H__
#define __CSERIES_ASSERTS_H__

/* ---------- headers */

/* ---------- constants */

#define assert(expression) do { if(!(expression) && !assert_handle(#expression, __FILE__, __LINE__)) { do { if(assert_is_debugger_present()) { __debugbreak(); } else { assert_halt(); } } while(0); } } while(0)
#define assert_decomp(expression, file, line) do { if(!(expression) && !assert_handle(#expression, file, line)) { do { if(assert_is_debugger_present()) { __debugbreak(); } else { assert_halt(); } } while(0); } } while(0)
#define assert_tag_debug_untracked_jul_11_2011(LINE, ...) do { if(!(__VA_ARGS__) && !assert_handle(#__VA_ARGS__, __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, LINE)) { do { if(assert_is_debugger_present()) { __debugbreak(); } else { assert_halt(); } } while(0); } } while(0)
#define vassert_tag_debug_untracked_jul_11_2011(LINE, EXPRESSION, MESSAGE) do { if(!(EXPRESSION) && !assert_handle(MESSAGE, __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, LINE)) { do { if(assert_is_debugger_present()) { __debugbreak(); } else { assert_halt(); } } while(0); } } while(0)
#define halt_tag_debug_untracked_jul_11_2011(LINE, MESSAGE) do { if(!assert_handle(MESSAGE, __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, LINE)) { do { if(assert_is_debugger_present()) { __debugbreak(); } else { assert_halt(); } } while(0); } } while(0)

/* ---------- definitions */

struct s_slim_assert_info;
class c_assert_string
{
public:
    c_assert_string(char const * format, ...);
    operator char const *(void) const;

private:
    static long const k_maximum_size = 1024;
    char m_string[k_maximum_size];
};

/* ---------- prototypes */

extern long register_tracked_assert(char const * arg1, long arg2);
extern void log_tracked_assert(long arg1);
extern bool assert_handle(char const * expression, char const * file, long line);
extern void assert_halt(void);
extern bool assert_is_debugger_present(void);
extern void assert_handle_slim_constant(s_slim_assert_info const * info);
extern void assert_handle_slim_dynamic(s_slim_assert_info const * info, c_assert_string const & arg2);

/* ---------- globals */

/* ---------- public code */

#endif // __CSERIES_ASSERTS_H__
