#ifndef __ASYNC_HELPERS_H__
#define __ASYNC_HELPERS_H__
#pragma once

/* ---------- headers */

#include "core\corelib\cseries\cseries_asserts.h"
#include "foundation\threadlib\async\async.h"

/* ---------- constants */

/* ---------- definitions */

template<typename t_result>
struct s_async_result_traits
{
    static e_async_completion get_completion(t_result result);
};

class c_async_task_base
{
public:
    c_async_task_base(void);
    ~c_async_task_base(void);

    bool is_valid(void) const;
    bool is_busy(void) const;
    bool is_complete(void) const;
    void yield_until_done(void);
    void reset(void);
    void set_priority(long priority);

    s_async_task_id m_task_id;
    c_async_completion_flag m_completion_flag;
};

template<typename t_result>
class c_async_task : public c_async_task_base
{
public:
    void set_result(t_result const & result);
};

template<typename t_class, typename t_arg0, typename t_arg1>
struct s_async_indirect_function2
{
    s_async_indirect_function2(t_class * in_function) :
        function(in_function)
    {
#pragma push_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\interface/async/async_helpers.h"
        assert_tag_debug_untracked_jul_11_2011(755, function);
#pragma pop_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
    }

    enum e_async_pending_bool operator()(t_arg0 arg0, t_arg1 arg1)
    {
        return (*function)(arg0, arg1);
    }

    t_class * function;
};

template<typename t_result, typename t_func, typename t_arg0, typename t_arg1>
class c_async_function2
{
public:
    c_async_function2(t_func function, t_arg0 arg0, t_arg1 arg1) :
        m_function(function),
        m_arg0(arg0),
        m_arg1(arg1)
    {
    }

    t_result operator()(void)
    {
        return m_function(m_arg0, m_arg1);
    }

    t_func m_function;
    t_arg0 m_arg0;
    t_arg1 m_arg1;
};

template<typename t_result, typename t_func>
struct s_async_callback_context
{
    s_async_callback_context(c_async_task<t_result> * task, t_func const & function) :
        m_task(task),
        m_function(function)
    {
    }

    static e_async_completion callback(void * context_ptr)
    {
        s_async_callback_context<t_result, t_func> * context = static_cast<s_async_callback_context<t_result, t_func> *>(context_ptr);
        t_result value = context->m_function();
        e_async_completion completion = s_async_result_traits<t_result>::get_completion(value);
        context->m_task->set_result(value);
        return completion;
    }

    c_async_task<t_result> * m_task;
    t_func m_function;
};

struct s_async_task_functions
{
    template<typename t_result, typename t_func>
    static bool submit(t_func const & function, long priority, long category, c_async_task<t_result> * out_task)
    {
#pragma push_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\interface/async/async_helpers.h"
        assert_tag_debug_untracked_jul_11_2011(248, out_task);
        assert_tag_debug_untracked_jul_11_2011(249, !out_task->is_valid() || out_task->is_complete());
#pragma pop_macro("__FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__")
        s_async_callback_context<t_result, t_func> callback_context(out_task, function);
        s_async_task_id async_task_id = async_task_add(priority, &callback_context, category, s_async_callback_context<t_result, t_func>::callback, &out_task->m_completion_flag);
        out_task->m_task_id = async_task_id;
        return async_task_id_is_valid(async_task_id);
    }
};

/* ---------- prototypes */

template<typename t_class, typename t_arg0, typename t_arg1>
c_async_function2<enum e_async_pending_bool, s_async_indirect_function2<t_class, t_arg0, t_arg1>, t_arg0, t_arg1> async_function_make(
    t_class * object,
    t_arg0 arg0,
    t_arg1 arg1)
{
    return c_async_function2<enum e_async_pending_bool, s_async_indirect_function2<t_class, t_arg0, t_arg1>, t_arg0, t_arg1>(
        s_async_indirect_function2<t_class, t_arg0, t_arg1>(object),
        arg0,
        arg1);
}

template<typename t_result, typename t_func>
bool async_function_submit(
    t_func const & function,
    long priority,
    long category,
    c_async_task<t_result> * out_task)
{
    return s_async_task_functions::submit(function, priority, category, out_task);
}

/* ---------- globals */

/* ---------- public code */

#endif // __ASYNC_HELPERS_H__
