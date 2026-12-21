#pragma once
#ifndef __COLOR_MATH_H__
#define __COLOR_MATH_H__

/* ---------- headers */

#include "omaha\math\real_math.h"

/* ---------- constants */

enum
{
    k_color_math_fixed_one = 0x10000,
    k_fixed_one = 0x10000,
    k_real_rgb_lightprobe_term_count = 9,
    k_real_rgb_mini_lightprobe_term_count = 4,
};

/* ---------- definitions */

typedef unsigned short half;

union rgb_color
{
    real n[3];
    struct
    {
        real red;
        real green;
        real blue;
    };
};

typedef rgb_color real_rgb_color;

union argb_color
{
    real n[4];
    struct
    {
        real alpha;
        real red;
        real green;
        real blue;
    };
    struct
    {
        real a;
        rgb_color rgb;
    };
};

union hsv_color
{
    real n[3];
    struct
    {
        real hue;
        real saturation;
        real value;
    };
};

union word_rgb_color
{
    unsigned short n[3];
    struct
    {
        unsigned short red;
        unsigned short green;
        unsigned short blue;
    };
};

union word_hsv_color
{
    unsigned short n[3];
    struct
    {
        unsigned short hue;
        unsigned short saturation;
        unsigned short value;
    };
};

struct real_linear_rgb_color
{
    real red;
    real green;
    real blue;
};

struct real_linear_xyz_color
{
    real x;
    real y;
    real z;
};

struct real_rgb_radiance
{
    real red;
    real green;
    real blue;
};

struct real_xyz_radiance
{
    real x;
    real y;
    real z;
};

struct half_linear_rgb_color
{
    unsigned short red;
    unsigned short green;
    unsigned short blue;
};

struct real_ycbcr_color
{
    real y;
    real cb;
    real cr;
};

struct half_rgb_lightprobe;

struct real_rgb_lightprobe
{
    float red_sh_terms[9];
    float green_sh_terms[9];
    float blue_sh_terms[9];

    void convert(struct half_rgb_lightprobe const * source);
};

struct half_rgb_lightprobe
{
    unsigned short red_sh_terms[9];
    unsigned short green_sh_terms[9];
    unsigned short blue_sh_terms[9];

    void convert(struct real_rgb_lightprobe const * source);
};

struct real_rgb_mini_lightprobe
{
    float red_sh_terms[4];
    float green_sh_terms[4];
    float blue_sh_terms[4];
};

struct s_faux_logluv_lightprobe
{
    unsigned long sh_terms[9];
};

struct real_ycbcr_lightprobe
{
    real_ycbcr_color sh_terms[9];
};

/* ---------- prototypes */

extern float value_degamma(float value);
extern float value_regamma(float value);
extern void color_degamma(union rgb_color const * gamma_color, struct real_linear_rgb_color * linear_color);
extern void color_regamma(struct real_linear_rgb_color const * linear_color, union rgb_color * gamma_color);
extern void color_degamma_xRGB(union rgb_color const * gamma_color, struct real_linear_rgb_color * linear_color);
extern float value_degamma_xRGB(float value);
extern float convert_xrgb_to_linear(float x);
extern void color_regamma_xRGB(struct real_linear_rgb_color const * linear_color, union rgb_color * gamma_color);
extern float value_regamma_xRGB(float value);
extern float convert_linear_to_xrgb(float x);
extern void rgb_radiance_to_xyz(struct real_rgb_radiance const * rgb, struct real_xyz_radiance * xyz);
extern void xyz_radiance_to_rgb(struct real_xyz_radiance const * xyz, struct real_rgb_radiance * rgb);
extern void linear_rgb_to_xyz(struct real_linear_rgb_color const * rgb, struct real_linear_xyz_color * xyz);
extern void linear_xyz_to_rgb(struct real_linear_xyz_color const * xyz, struct real_linear_rgb_color * rgb);
extern void set_real_linear_rgb_color(struct real_linear_rgb_color * color, float red, float green, float blue);
extern void linear_colors_add(struct real_linear_rgb_color const * a, struct real_linear_rgb_color const * b, struct real_linear_rgb_color * result);
extern void linear_colors_multiply(struct real_linear_rgb_color const * a, struct real_linear_rgb_color const * b, struct real_linear_rgb_color * result);
extern void linear_color_scale(struct real_linear_rgb_color const * color, float scale, struct real_linear_rgb_color * result);
extern void linear_color_bias(struct real_linear_rgb_color const * color, float bias, struct real_linear_rgb_color * result);
extern void linear_colors_blend(struct real_linear_rgb_color const * a, struct real_linear_rgb_color const * b, float weight, struct real_linear_rgb_color * result);
extern void linear_colors_additive_blend(struct real_linear_rgb_color const * a, struct real_linear_rgb_color const * b, float weight, struct real_linear_rgb_color * result);
extern float linear_color_luminance(struct real_linear_rgb_color const * color);
extern void scale_xyz_radiance(struct real_xyz_radiance * color, float target_luminance);
extern void scale_xyz_color(struct real_linear_xyz_color * color, float target_luminance);
extern void scale_rgb_color_xyz(struct real_linear_rgb_color * color, float target_luminance);
extern void scale_color_to_safe_rgb_boundaries(struct real_linear_rgb_color const * color, struct real_linear_rgb_color * result);
extern void real_linear_rgb_color_to_half(struct real_linear_rgb_color const * color, struct half_linear_rgb_color * result);
extern void real_linear_rgb_color_from_half(struct half_linear_rgb_color const * color, struct real_linear_rgb_color * result);
extern void real_rgb_lightprobe_to_half(struct real_rgb_lightprobe const * probe, struct half_rgb_lightprobe * result);
extern void real_rgb_lightprobe_from_half(struct half_rgb_lightprobe const * probe, struct real_rgb_lightprobe * result);
extern void real_rgb_lightprobe_to_mini(struct real_rgb_lightprobe const * probe, struct real_rgb_mini_lightprobe * result);
extern void real_rgb_lightprobe_from_mini(struct real_rgb_mini_lightprobe const * probe, struct real_rgb_lightprobe * result);
extern void real_rgb_colors_add(union rgb_color const * a, union rgb_color const * b, union rgb_color * result);
extern void real_rgb_colors_multiply(union rgb_color const * a, union rgb_color const * b, union rgb_color * result);
extern void real_rgb_color_scale(union rgb_color const * color, float scale, union rgb_color * result);
extern void real_rgb_color_bias(union rgb_color const * color, float bias, union rgb_color * result);
extern void real_argb_colors_add(union argb_color const * a, union argb_color const * b, union argb_color * result);
extern void real_argb_colors_multiply(union argb_color const * a, union argb_color const * b, union argb_color * result);
extern void real_argb_color_scale(union argb_color const * color, float scale, union argb_color * result);
extern void real_argb_color_bias(union argb_color const * color, float bias, union argb_color * result);
extern float brightness_to_luminance(float brightness, float min_luminance, float max_luminance, float shoulder);
extern float luminance_to_brightness(float luminance, float min_luminance, float max_luminance, float shoulder);
extern void radiance_to_color(struct real_rgb_radiance const * radiance, struct real_linear_rgb_color * color, float min_luminance, float max_luminance, float shoulder);
extern void color_to_radiance(struct real_linear_rgb_color const * color, struct real_rgb_radiance * radiance, float min_luminance, float max_luminance, float shoulder);
extern float logluv_get_real_luminance(unsigned long logluv);
extern unsigned long logluv_build(float luminance, long u, long v);
extern void logluv_extract(unsigned long logluv, float * luminance, long * u, long * v);
extern unsigned long logluv_from_real_linear_rgb_color(struct real_linear_rgb_color const * color);
extern void logluv_to_real_linear_rgb_color(unsigned long logluv, struct real_linear_rgb_color * color);
extern void logluv_from_real_linear_rgb_color_array(struct real_linear_rgb_color const * source, unsigned long * dest, long count);
extern void logluv_to_real_linear_rgb_color_array(unsigned long const * source, struct real_linear_rgb_color * dest, long count);
extern void logluv_probe_from_real_probe(struct real_rgb_lightprobe const * source, struct s_faux_logluv_lightprobe * dest);
extern void logluv_probe_to_real_probe(struct s_faux_logluv_lightprobe const * source, struct real_rgb_lightprobe * dest);
extern void real_linear_rgb_color_from_ycbcr(struct real_ycbcr_color const * ycbcr, struct real_linear_rgb_color * rgb);
extern void real_linear_rgb_color_to_ycbcr(struct real_linear_rgb_color const * rgb, struct real_ycbcr_color * ycbcr);
extern void real_rgb_probe_to_ycbcr(struct real_rgb_lightprobe const * source, struct real_ycbcr_lightprobe * dest);
extern void real_rgb_probe_from_ycbcr(struct real_ycbcr_lightprobe const * source, struct real_rgb_lightprobe * dest);
extern float real_rgb_color_brightness(union rgb_color const * color);
extern union word_hsv_color * word_rgb_color_to_word_hsv_color(union word_rgb_color const * rgb, union word_hsv_color * hsv);
extern union word_rgb_color * word_hsv_color_to_word_rgb_color(union word_hsv_color const * hsv, union word_rgb_color * rgb);
extern union hsv_color * real_rgb_color_to_real_hsv_color(union rgb_color const * rgb, union hsv_color * hsv);
extern union rgb_color * real_hsv_color_to_real_rgb_color(union hsv_color const * hsv, union rgb_color * rgb);
extern union argb_color * argb_color_to_real_argb_color(union argb_color const * src, union argb_color * dst);
extern union rgb_color * word_rgb_color_to_real_rgb_color(union word_rgb_color const * src, union rgb_color * dst);
extern union argb_color * pixel32_to_real_argb_color(unsigned long pixel, union argb_color * color);
extern union argb_color * pixel32_to_real_argb_color_signed(unsigned long pixel, union argb_color * color);
extern union rgb_color * pixel32_to_real_rgb_color(unsigned long pixel, union rgb_color * color);
extern union rgb_color * rgb_colors_interpolate(union rgb_color * rgb_result, unsigned long flags, union rgb_color const * rgb_lower_bound, union rgb_color const * rgb_upper_bound, float scale);
extern union rgb_color * rgb_colors_interpolate_and_scale(union rgb_color * rgb_result, unsigned long flags, union argb_color const * argb_lower_bound, union argb_color const * argb_upper_bound, union rgb_color const * rgb_scale, float scale);
extern union argb_color * real_argb_color_to_argb_color(union argb_color const * src, union argb_color * dst);
extern union word_rgb_color * real_rgb_color_to_word_rgb_color(union rgb_color const * src, union word_rgb_color * dst);
extern unsigned long scaled_real_argb_color_to_pixel32(union argb_color const * color);
extern unsigned long real_argb_color_to_pixel32(union argb_color const * color);
extern unsigned long real_rgb_color_to_pixel32(union rgb_color const * color);
extern unsigned long real_a_rgb_color_to_pixel32(float alpha, union rgb_color const * color);
extern unsigned long real_alpha_to_pixel32(float alpha);
extern unsigned long real_intensity_to_pixel32(float intensity);
extern unsigned long real_alpha_intensity_to_pixel32(float alpha, float intensity);
extern bool valid_real_rgb_color(union rgb_color const * color);
extern bool valid_real_argb_color(union argb_color const * color);
extern float logluv_L16_to_Y(long l16);
extern long logluv_Y_to_L16(float Y);
extern unsigned long pixel32_swizzle_ABGR(unsigned long pixel);
extern union rgb_color * pixel32_RGBE_to_real_rgb_color(unsigned long pixel, union rgb_color * color, bool signed_rgbe);
extern unsigned long real_rgb_color_to_pixel32_RGBE(union rgb_color const * color, bool signed_rgbe);
extern float half_to_real_all_finite(unsigned short h);
extern bool is_half_nan(unsigned short h);

/* ---------- globals */

/* ---------- public code */

#endif // __COLOR_MATH_H__
