#pragma once
#ifndef __INTEGER_MATH_H__
#define __INTEGER_MATH_H__

/* ---------- headers */

/* ---------- constants */

enum
{
    k_number_of_directions = 9,
};

/* ---------- definitions */

union short_rectangle2d
{
    short n[4];
    struct
    {
        short y0;
        short x0;
        short y1;
        short x1;
    };
};

union int16_point2d
{
    short n[2];
    struct
    {
        short x;
        short y;
    };
};

class c_bit_range
{
public:
    c_bit_range(long first_index, long one_past_last_index, long bit_count);
    long get_first_long_index(void) const;
    long get_one_past_last_long_index(void) const;
    long get_first_long_bit_index(void) const;
    long get_one_past_last_long_bit_index(void) const;

private:
    long m_first_long_index;
    long m_one_past_last_long_index;
    long m_first_long_bit_index;
    long m_one_past_last_long_bit_index;
};

/* ---------- prototypes */

extern short_rectangle2d * set_rectangle2d(short_rectangle2d * rectangle, short x0, short x1, short y0, short y1);
extern int16_point2d * set_point2d(int16_point2d * point, short x, short y);
extern int16_point2d * offset_point2d(int16_point2d * point, short dx, short dy);
extern short rectangle2d_width(short_rectangle2d const * rectangle);
extern short rectangle2d_height(short_rectangle2d const * rectangle);
extern short_rectangle2d * scale_rectangle2d(short_rectangle2d const * bounds, short_rectangle2d const * source, short_rectangle2d * destination, short scale);
extern long short_fixed_to_long(short fixed);
extern short_rectangle2d * inset_rectangle2d(short_rectangle2d * rectangle, short dx, short dy);
extern short_rectangle2d * offset_rectangle2d(short_rectangle2d * rectangle, short dx, short dy);
extern short_rectangle2d * adjust_rectangle2d(short_rectangle2d const * bounds, short_rectangle2d const * source, short_rectangle2d * destination, short mode);
extern short_rectangle2d * center_rectangle2d_horizontal(short_rectangle2d * rectangle, short_rectangle2d const * bounds);
extern short_rectangle2d * center_rectangle2d_vertical(short_rectangle2d * rectangle, short_rectangle2d const * bounds);
extern short_rectangle2d * center_rectangle2d(short_rectangle2d * rectangle, short_rectangle2d const * bounds);
extern bool intersect_rectangles2d(short_rectangle2d const * r1, short_rectangle2d const * r2, short_rectangle2d * intersection);
extern short_rectangle2d * rectangle2d_hull_from_rectangles2d(short_rectangle2d const * r1, short_rectangle2d const * r2, short_rectangle2d * hull);
extern bool point2d_in_rectangle2d(short_rectangle2d const * rectangle, int16_point2d const * point);
extern bool interior_rectangle2d(short_rectangle2d const * outer, short_rectangle2d const * inner);
extern bool equal_rectangle2d(short_rectangle2d const * r1, short_rectangle2d const * r2);
extern bool equal_point2d(int16_point2d const * p1, int16_point2d const * p2);
extern bool is_power_of_2(unsigned long value);
extern short floor_log2(unsigned long value);
extern short ceiling_log2(unsigned long value);
extern unsigned long floor_power2(unsigned long value);
extern unsigned long ceiling_power2(unsigned long value);
extern unsigned long integer_square_root(unsigned long value);
extern bool bit_vector_and(long count, unsigned long const * v0, unsigned long const * v1, unsigned long * result);
extern void bit_vector_or(long count, unsigned long const * v0, unsigned long const * v1, unsigned long * result);
extern void bit_vector_not_and(long count, unsigned long const * v0, unsigned long const * v1, unsigned long * result);
extern void bit_vector_not(long count, unsigned long const * vector, unsigned long * result);
extern long bit_vector_count_bits(unsigned long const * vector, long count);
extern long bit_vector_lowest_bit_set(unsigned long const * vector, long count);
extern long bit_vector_highest_bit_set(unsigned long const * vector, long count);
extern void bit_vector_set_range_to_true(long bit_count, unsigned long * bit_vector, long start_index, long set_count);
extern void bit_vector_set_range_to_false(long bit_count, unsigned long * bit_vector, long start_index, long set_count);
extern long required_encoding_bits_for_count(long count);
extern long required_encoding_bits_for_max_value(long max_value);

/* ---------- globals */

extern short direction_delta_x[k_number_of_directions];
extern short direction_delta_y[k_number_of_directions];
extern short reversed_directions[k_number_of_directions];
extern int16_point2d * global_integer_origin2d;

/* ---------- public code */

#endif // __INTEGER_MATH_H__
