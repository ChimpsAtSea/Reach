#pragma once
#ifndef __SYNCHRONIZED_VALUE_WINDOWS_H__
#define __SYNCHRONIZED_VALUE_WINDOWS_H__

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

class c_interlocked_int32
{
public:
    c_interlocked_int32(void);
    c_interlocked_int32(long initial_value);
    ~c_interlocked_int32(void);

    operator long(void) const;
    long peek(void) const volatile;
    long set(long value);
    long set_if_equal(long new_value, long comparand);
    static long set_if_equal_external(long volatile * destination, long new_value, long comparand);
    long add(long value) volatile;
    long increment(void) volatile;
    long decrement(void) volatile;
    long and(long value) volatile;
    long or(long value) volatile;
    long xor(long value) volatile;
    long set_bit(long bit_index, bool value) volatile;
    bool test_bit(long bit_index) const volatile;

private:
    long volatile m_value;
};

class __declspec(align(8)) c_interlocked_int64
{
public:
    c_interlocked_int64(void);

    __int64 peek(void) const volatile;
    __int64 set(__int64 value);
    __int64 set_if_equal(__int64 new_value, __int64 comparand);
    __int64 add(__int64 value) volatile;
    __int64 increment(void) volatile;
    __int64 decrement(void) volatile;
    __int64 and(__int64 value) volatile;
    __int64 or(__int64 value) volatile;
    __int64 xor(__int64 value) volatile;

private:
    __int64 volatile m_value;
};

class c_synchronized_int32
{
public:
    c_synchronized_int32(void);
    c_synchronized_int32(long initial_value);
    ~c_synchronized_int32(void);

    operator long(void) const;
    c_synchronized_int32 & operator=(bool value);
    long peek(void) const volatile;
    long set(long value);
    long set_if_equal(long new_value, long comparand);
    static long set_if_equal_external(long volatile * destination, long new_value, long comparand);
    long add(long value) volatile;
    long increment(void) volatile;
    long decrement(void) volatile;
    long and(long value) volatile;
    long or(long value) volatile;
    long xor(long value) volatile;
    long set_bit(long bit_index, bool value) volatile;
    bool test_bit(long bit_index) const volatile;

    long volatile m_value;
};

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

#endif // __SYNCHRONIZED_VALUE_WINDOWS_H__

