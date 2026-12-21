#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\math\\color_math.cpp"

/* ---------- headers */

#include <math.h>
#include "omaha\math\color_math.h"
#include "core\corelib\cseries\cseries_asserts.h"
#include "core\corelib\cseries\cseries_macros.h"
#include "omaha\cseries\cseries_strings.h"

/* ---------- constants */

#define PIN_RANGE(v, lo, hi) MIN(MAX(v, lo), hi)
#define COLOR_MIN(a, b) (((a) > (b)) ? (b) : (a))
#ifndef TEST_BIT
#define TEST_BIT(flags, bit) (((flags) & FLAG(bit)) != 0)
#endif

static const real k_radiance_epsilon = 1e-8f;
static const real k_logluv_white_u = 4.0f / 19.0f;
static const real k_logluv_white_v = 9.0f / 19.0f;
static const real k_logluv_scale = 410.0f;
static const real k_one_over_word_max = 1.0f / 65535.0f;
static const real k_ln2 = 0.6931471824645996f;
static const real k_rgbe_limit = 127.0f;

/* ---------- definitions */

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

float value_degamma(float value)
{
    float exponent = 2.2f;
    return pow(PIN_RANGE(value, 0.0f, 1.0f), exponent);
}

float value_regamma(float value)
{
    float exponent = 1.0f / 2.2f;
    return pow(PIN_RANGE(value, 0.0f, 1.0f), exponent);
}

void color_degamma(union rgb_color const * gamma_color, struct real_linear_rgb_color * linear_color)
{
    assert_tag_debug_untracked_jul_11_2011(75, gamma_color && gamma_color->red>=0.f && gamma_color->green>=0.f && gamma_color->blue>=0.f);
    linear_color->red = value_degamma(gamma_color->red);
    linear_color->green = value_degamma(gamma_color->green);
    linear_color->blue = value_degamma(gamma_color->blue);
}

void color_regamma(struct real_linear_rgb_color const * linear_color, union rgb_color * gamma_color)
{
    assert_tag_debug_untracked_jul_11_2011(89, linear_color && linear_color->red>=0.f && linear_color->green>=0.f && linear_color->blue>=0.f);
    gamma_color->red = value_regamma(linear_color->red);
    gamma_color->green = value_regamma(linear_color->green);
    gamma_color->blue = value_regamma(linear_color->blue);
}

void color_degamma_xRGB(union rgb_color const * gamma_color, struct real_linear_rgb_color * linear_color)
{
    assert_tag_debug_untracked_jul_11_2011(104, gamma_color && gamma_color->red>=0.f && gamma_color->green>=0.f && gamma_color->blue>=0.f);
    linear_color->red = value_degamma_xRGB(gamma_color->red);
    linear_color->green = value_degamma_xRGB(gamma_color->green);
    linear_color->blue = value_degamma_xRGB(gamma_color->blue);
}

float value_degamma_xRGB(float value)
{
    value = PIN_RANGE(value, 0.0f, 1.0f);
    return convert_xrgb_to_linear(value);
}

float convert_xrgb_to_linear(float x)
{
    float slope0 = (x - 0.0f) / 4.0000391f;
    float slope1 = (x - 0.124994121f) / 2.00003147f;
    float result = MAX(slope0, slope1);
    float val_2 = (x - 0.250003517f) / 1.00001574f;
    result = MAX(result, val_2);
    float slope3 = (x - 0.499992162f) / 0.500007808f;
    result = MAX(result, slope3);
    return result;
}

void color_regamma_xRGB(struct real_linear_rgb_color const * linear_color, union rgb_color * gamma_color)
{
    assert_tag_debug_untracked_jul_11_2011(118, linear_color && linear_color->red>=0.f && linear_color->green>=0.f && linear_color->blue>=0.f);
    gamma_color->red = value_regamma_xRGB(linear_color->red);
    gamma_color->green = value_regamma_xRGB(linear_color->green);
    gamma_color->blue = value_regamma_xRGB(linear_color->blue);
}

float value_regamma_xRGB(float value)
{
    value = PIN_RANGE(value, 0.0f, 1.0f);
    return convert_linear_to_xrgb(value);
}

float convert_linear_to_xrgb(float x)
{
    float slope0 = (x * 4.0000391f) + 0.0f;
    float slope1 = (x * 2.00003147f) + 0.124994121f;
    float result = COLOR_MIN(slope0, slope1);
    float val_2 = (x * 1.00001574f) + 0.250003517f;
    result = COLOR_MIN(result, val_2);
    float slope3 = (x * 0.500007808f) + 0.499992162f;
    result = COLOR_MIN(result, slope3);
    return result;
}

void rgb_radiance_to_xyz(struct real_rgb_radiance const * rgb, struct real_xyz_radiance * xyz)
{
    xyz->x = (rgb->red * 0.412453f) + (rgb->green * 0.35758f) + (rgb->blue * 0.180423f);
    xyz->y = (rgb->red * 0.212671f) + (rgb->green * 0.71516f) + (rgb->blue * 0.072169f);
    xyz->z = (rgb->red * 0.019334f) + (rgb->green * 0.119193f) + (rgb->blue * 0.950227f);
}

void xyz_radiance_to_rgb(struct real_xyz_radiance const * xyz, struct real_rgb_radiance * rgb)
{
    rgb->red = MAX((xyz->x * 3.240479f) + (xyz->y * -1.53715f) + (xyz->z * -0.498535f), 0.0f);
    rgb->green = MAX((xyz->x * -0.969256f) + (xyz->y * 1.875992f) + (xyz->z * 0.041556f), 0.0f);
    rgb->blue = MAX((xyz->x * 0.055648f) + (xyz->y * -0.204043f) + (xyz->z * 1.057311f), 0.0f);
}

void linear_rgb_to_xyz(struct real_linear_rgb_color const * rgb, struct real_linear_xyz_color * xyz)
{
    xyz->x = (rgb->red * 0.412453f) + (rgb->green * 0.35758f) + (rgb->blue * 0.180423f);
    xyz->y = (rgb->red * 0.212671f) + (rgb->green * 0.71516f) + (rgb->blue * 0.072169f);
    xyz->z = (rgb->red * 0.019334f) + (rgb->green * 0.119193f) + (rgb->blue * 0.950227f);
}

void linear_xyz_to_rgb(struct real_linear_xyz_color const * xyz, struct real_linear_rgb_color * rgb)
{
    rgb->red = MAX((xyz->x * 3.240479f) + (xyz->y * -1.53715f) + (xyz->z * -0.498535f), 0.0f);
    rgb->green = MAX((xyz->x * -0.969256f) + (xyz->y * 1.875992f) + (xyz->z * 0.041556f), 0.0f);
    rgb->blue = MAX((xyz->x * 0.055648f) + (xyz->y * -0.204043f) + (xyz->z * 1.057311f), 0.0f);
}

void set_real_linear_rgb_color(struct real_linear_rgb_color * color, float red, float green, float blue)
{
    color->red = red;
    color->green = green;
    color->blue = blue;
}

void linear_colors_add(struct real_linear_rgb_color const * a, struct real_linear_rgb_color const * b, struct real_linear_rgb_color * result)
{
    result->red = a->red + b->red;
    result->green = a->green + b->green;
    result->blue = a->blue + b->blue;
}

void linear_colors_multiply(struct real_linear_rgb_color const * a, struct real_linear_rgb_color const * b, struct real_linear_rgb_color * result)
{
    result->red = a->red * b->red;
    result->green = a->green * b->green;
    result->blue = a->blue * b->blue;
}

void linear_color_scale(struct real_linear_rgb_color const * color, float scale, struct real_linear_rgb_color * result)
{
    result->red = color->red * scale;
    result->green = color->green * scale;
    result->blue = color->blue * scale;
}

void linear_color_bias(struct real_linear_rgb_color const * color, float bias, struct real_linear_rgb_color * result)
{
    result->red = color->red + bias;
    result->green = color->green + bias;
    result->blue = color->blue + bias;
}

void linear_colors_blend(struct real_linear_rgb_color const * a, struct real_linear_rgb_color const * b, float weight, struct real_linear_rgb_color * result)
{
    float inv_weight = 1.0f - weight;
    result->red = (a->red * inv_weight) + (b->red * weight);
    result->green = (a->green * inv_weight) + (b->green * weight);
    result->blue = (a->blue * inv_weight) + (b->blue * weight);
}

void linear_colors_additive_blend(struct real_linear_rgb_color const * a, struct real_linear_rgb_color const * b, float weight, struct real_linear_rgb_color * result)
{
    real_linear_rgb_color scaled;
    linear_color_scale(b, weight, &scaled);
    linear_colors_add(a, &scaled, result);
}

float linear_color_luminance(struct real_linear_rgb_color const * color)
{
    return (color->red * 0.212671f) + (color->green * 0.71516f) + (color->blue * 0.072169f);
}

void scale_xyz_radiance(struct real_xyz_radiance * color, float target_luminance)
{
    float sum = (color->x + color->y) + color->z;
    float x_coord = color->x / sum;
    float y_coord = color->y / sum;
    float target_y = color->y * target_luminance;
    color->y = target_y;
    color->x = (x_coord / y_coord) * target_y;
    color->z = (((1.0f - x_coord) - y_coord) / y_coord) * target_y;
}

void scale_xyz_color(struct real_linear_xyz_color * color, float target_luminance)
{
    float xyz_sum = (color->x + color->y) + color->z;
    if (xyz_sum > k_real_epsilon)
    {
        float x_coord = color->x / xyz_sum;
        float y_coord = color->y / xyz_sum;
        float scaled_lum = color->y * target_luminance;
        if (y_coord > k_real_epsilon)
        {
            color->y = scaled_lum;
            color->x = (x_coord / y_coord) * scaled_lum;
            color->z = (((1.0f - x_coord) - y_coord) / y_coord) * scaled_lum;
        }
        else
        {
            color->y = 0.0f;
            color->x = 0.0f;
            color->z = 0.0f;
        }
    }
    else
    {
        color->y = 0.0f;
        color->x = 0.0f;
        color->z = 0.0f;
    }
}

void scale_rgb_color_xyz(struct real_linear_rgb_color * color, float target_luminance)
{
    real_linear_xyz_color xyz;
    linear_rgb_to_xyz(color, &xyz);
    scale_xyz_color(&xyz, target_luminance);
    linear_xyz_to_rgb(&xyz, color);
}

void scale_color_to_safe_rgb_boundaries(struct real_linear_rgb_color const * color, struct real_linear_rgb_color * result)
{
    float max_component = MAX(color->red, MAX(color->green, color->blue));
    if (max_component > k_real_epsilon)
    {
        *result = *color;
        scale_rgb_color_xyz(result, 1.0f / max_component);
        result->red = PIN_RANGE(result->red, 0.0f, 0.99f);
        result->green = PIN_RANGE(result->green, 0.0f, 0.99f);
        result->blue = PIN_RANGE(result->blue, 0.0f, 0.99f);
    }
    else
    {
        set_real_linear_rgb_color(result, 0.0f, 0.0f, 0.0f);
    }
}

void real_linear_rgb_color_to_half(struct real_linear_rgb_color const * color, struct half_linear_rgb_color * result)
{
    result->red = real_to_half(color->red);
    result->green = real_to_half(color->green);
    result->blue = real_to_half(color->blue);
    assert_tag_debug_untracked_jul_11_2011(395, !is_half_nan(result->red));
    assert_tag_debug_untracked_jul_11_2011(396, !is_half_nan(result->green));
    assert_tag_debug_untracked_jul_11_2011(397, !is_half_nan(result->blue));
}

void real_linear_rgb_color_from_half(struct half_linear_rgb_color const * color, struct real_linear_rgb_color * result)
{
    assert_tag_debug_untracked_jul_11_2011(406, !is_half_nan(color->red));
    assert_tag_debug_untracked_jul_11_2011(407, !is_half_nan(color->green));
    assert_tag_debug_untracked_jul_11_2011(408, !is_half_nan(color->blue));
    result->red = half_to_real_all_finite(color->red);
    result->green = half_to_real_all_finite(color->green);
    result->blue = half_to_real_all_finite(color->blue);
}

void real_rgb_lightprobe_to_half(struct real_rgb_lightprobe const * probe, struct half_rgb_lightprobe * result)
{
    long total = 27;
    long term_index;
    for (term_index = 0; term_index < 27; ++term_index)
    {
        ((unsigned short *)result)[term_index] = real_to_half(((float const *)probe)[term_index]);
        assert_tag_debug_untracked_jul_11_2011(430, !is_half_nan(((half *)result)[term_index]));
    }
}

void real_rgb_lightprobe_from_half(struct half_rgb_lightprobe const * probe, struct real_rgb_lightprobe * result)
{
    long total = 27;
    long term_index;
    for (term_index = 0; term_index < 27; ++term_index)
    {
        assert_tag_debug_untracked_jul_11_2011(445, !is_half_nan(((half *)probe)[term_index]));
        ((float *)result)[term_index] = half_to_real_all_finite(((unsigned short const *)probe)[term_index]);
    }
}

void real_rgb_lightprobe_to_mini(struct real_rgb_lightprobe const * probe, struct real_rgb_mini_lightprobe * result)
{
    for (long term_index = 0; term_index < k_real_rgb_mini_lightprobe_term_count; ++term_index)
    {
        result->red_sh_terms[term_index] = probe->red_sh_terms[term_index];
        result->green_sh_terms[term_index] = probe->green_sh_terms[term_index];
        result->blue_sh_terms[term_index] = probe->blue_sh_terms[term_index];
    }
}

void real_rgb_lightprobe_from_mini(struct real_rgb_mini_lightprobe const * probe, struct real_rgb_lightprobe * result)
{
    long term_index;
    for (term_index = 0; term_index < k_real_rgb_mini_lightprobe_term_count; ++term_index)
    {
        result->red_sh_terms[term_index] = probe->red_sh_terms[term_index];
        result->green_sh_terms[term_index] = probe->green_sh_terms[term_index];
        result->blue_sh_terms[term_index] = probe->blue_sh_terms[term_index];
    }
    for (term_index = k_real_rgb_mini_lightprobe_term_count; term_index < k_real_rgb_lightprobe_term_count; ++term_index)
    {
        result->red_sh_terms[term_index] = 0.0f;
        result->green_sh_terms[term_index] = 0.0f;
        result->blue_sh_terms[term_index] = 0.0f;
    }
}

void real_rgb_colors_add(union rgb_color const * a, union rgb_color const * b, union rgb_color * result)
{
    result->red = a->red + b->red;
    result->green = a->green + b->green;
    result->blue = a->blue + b->blue;
}

void real_rgb_colors_multiply(union rgb_color const * a, union rgb_color const * b, union rgb_color * result)
{
    result->red = a->red * b->red;
    result->green = a->green * b->green;
    result->blue = a->blue * b->blue;
}

void real_rgb_color_scale(union rgb_color const * color, float scale, union rgb_color * result)
{
    result->red = color->red * scale;
    result->green = color->green * scale;
    result->blue = color->blue * scale;
}

void real_rgb_color_bias(union rgb_color const * color, float bias, union rgb_color * result)
{
    result->red = color->red + bias;
    result->green = color->green + bias;
    result->blue = color->blue + bias;
}

void real_argb_colors_add(union argb_color const * a, union argb_color const * b, union argb_color * result)
{
    real_rgb_colors_add(&a->rgb, &b->rgb, &result->rgb);
    result->alpha = a->alpha + b->alpha;
}

void real_argb_colors_multiply(union argb_color const * a, union argb_color const * b, union argb_color * result)
{
    real_rgb_colors_multiply(&a->rgb, &b->rgb, &result->rgb);
    result->alpha = a->alpha * b->alpha;
}

void real_argb_color_scale(union argb_color const * color, float scale, union argb_color * result)
{
    real_rgb_color_scale(&color->rgb, scale, &result->rgb);
    result->alpha = color->alpha * scale;
}

void real_argb_color_bias(union argb_color const * color, float bias, union argb_color * result)
{
    real_rgb_color_bias(&color->rgb, bias, &result->rgb);
    result->alpha = color->alpha + bias;
}

float brightness_to_luminance(float brightness, float max_luminance, float min_luminance, float shoulder)
{
    brightness = PIN_RANGE(brightness, 0.0f, 1.0f);
    float scaled = -brightness / (((brightness * shoulder) - brightness) - shoulder);
    return (scaled * (max_luminance - min_luminance)) + min_luminance;
}

float luminance_to_brightness(float luminance, float max_luminance, float min_luminance, float shoulder)
{
    float normalized = (luminance - min_luminance) / (max_luminance - min_luminance);
    float clamped_val = PIN_RANGE(normalized, 0.0f, 1.0f);
    float output = (float)((double)(shoulder * clamped_val) / (((double)((shoulder * clamped_val) - clamped_val)) + 1.0));
    return output;
}

void radiance_to_color(struct real_rgb_radiance const * radiance, struct real_linear_rgb_color * color, float min_luminance, float max_luminance, float shoulder)
{
    float scale;
    real_xyz_radiance xyz;
    rgb_radiance_to_xyz(radiance, &xyz);
    if (xyz.y > k_radiance_epsilon)
    {
        scale = luminance_to_brightness(xyz.y, min_luminance, max_luminance, shoulder) / xyz.y;
        scale_xyz_radiance(&xyz, scale);
        xyz_radiance_to_rgb(&xyz, (real_rgb_radiance *)color);
    }
    else
    {
        color->blue = 0.0f;
        color->green = 0.0f;
        color->red = 0.0f;
    }
}

void color_to_radiance(struct real_linear_rgb_color const * color, struct real_rgb_radiance * radiance, float min_luminance, float max_luminance, float shoulder)
{
    float scale;
    real_xyz_radiance xyz;
    rgb_radiance_to_xyz((real_rgb_radiance const *)color, &xyz);
    if (xyz.y > k_radiance_epsilon)
    {
        scale = brightness_to_luminance(xyz.y, min_luminance, max_luminance, shoulder) / xyz.y;
        scale_xyz_radiance(&xyz, scale);
        xyz_radiance_to_rgb(&xyz, radiance);
    }
    else
    {
        radiance->blue = 0.0f;
        radiance->green = 0.0f;
        radiance->red = 0.0f;
    }
}

float logluv_get_real_luminance(unsigned long logluv)
{
    return logluv_L16_to_Y((long)logluv >> 16);
}

unsigned long logluv_build(float luminance, long u, long v)
{
    long l16 = logluv_Y_to_L16(luminance);
    unsigned long result = ((unsigned long)l16 << 16) | ((unsigned long)u << 8) | (unsigned long)v;
    return result;
}

void logluv_extract(unsigned long logluv, float * luminance, long * u, long * v)
{
    *luminance = logluv_get_real_luminance(logluv);
    *u = (long)((logluv >> 8) & 0xFF);
    *v = (long)(logluv & 0xFF);
}

unsigned long logluv_from_real_linear_rgb_color(struct real_linear_rgb_color const * color)
{
    unsigned long u_quantized = 0;
    unsigned long v_scaled = 0;
    float x_coord = (0.497f * color->red) + (0.339f * color->green) + (0.164f * color->blue);
    float luma = (0.256f * color->red) + (0.678f * color->green) + (0.066f * color->blue);
    float cie_z = (0.023f * color->red) + (0.113f * color->green) + (0.864f * color->blue);

    unsigned long l16 = logluv_Y_to_L16(luma);
    float xyz_factor = x_coord + (15.0f * luma) + (3.0f * cie_z);
    float u_prime;
    float v_quantized;
    if (l16 == 0 || xyz_factor <= 0.0f)
    {
        u_prime = k_logluv_white_u;
        v_quantized = k_logluv_white_v;
    }
    else
    {
        u_prime = (4.0f * x_coord) / xyz_factor;
        v_quantized = (9.0f * luma) / xyz_factor;
    }

    if (u_prime > 0.0f)
    {
        u_quantized = (unsigned long)(k_logluv_scale * u_prime);
    }
    u_quantized = COLOR_MIN(u_quantized, 255UL);

    if (v_quantized > 0.0f)
    {
        v_scaled = (unsigned long)(k_logluv_scale * v_quantized);
    }
    v_scaled = COLOR_MIN(v_scaled, 255UL);

    unsigned long packed_logluv = (l16 << 16) | (u_quantized << 8) | v_scaled;
    return packed_logluv;
}

void logluv_to_real_linear_rgb_color(unsigned long logluv, struct real_linear_rgb_color * color)
{
    float lum = logluv_get_real_luminance(logluv);
    real_xyz_radiance xyz;
    float u_value;
    float v_scaled;
    float uv_denom;
    float x;
    float y;
    if (lum <= 0.0f)
    {
        xyz.x = 0.0f;
        xyz.y = 0.0f;
        xyz.z = 0.0f;
    }
    else
    {
        u_value = ((1.0f / k_logluv_scale) * ((float)((logluv >> 8) & 0xFF) + 0.5f));
        v_scaled = ((1.0f / k_logluv_scale) * ((float)(logluv & 0xFF) + 0.5f));
        uv_denom = 1.0f / (((6.0f * u_value) - (16.0f * v_scaled)) + 12.0f);
        x = (9.0f * u_value) * uv_denom;
        y = (4.0f * v_scaled) * uv_denom;
        xyz.x = (lum * x) / y;
        xyz.y = lum;
        xyz.z = (lum * ((1.0f - x) - y)) / y;
    }
    color->red = (2.69f * xyz.x) + (-1.276f * xyz.y) + (-0.414f * xyz.z);
    color->green = (-1.022f * xyz.x) + (1.978f * xyz.y) + (0.044f * xyz.z);
    color->blue = (0.061f * xyz.x) + (-0.224f * xyz.y) + (1.163f * xyz.z);
}

void logluv_from_real_linear_rgb_color_array(struct real_linear_rgb_color const * source, unsigned long * dest, long count)
{
    assert_tag_debug_untracked_jul_11_2011(796, source);
    assert_tag_debug_untracked_jul_11_2011(797, dest);
    for (long index = 0; index < count; ++index)
    {
        dest[index] = logluv_from_real_linear_rgb_color(&source[index]);
    }
}

void logluv_to_real_linear_rgb_color_array(unsigned long const * source, struct real_linear_rgb_color * dest, long count)
{
    assert_tag_debug_untracked_jul_11_2011(814, source);
    assert_tag_debug_untracked_jul_11_2011(815, dest);
    for (long index = 0; index < count; ++index)
    {
        logluv_to_real_linear_rgb_color(source[index], &dest[index]);
    }
}

void logluv_probe_from_real_probe(struct real_rgb_lightprobe const * source, struct s_faux_logluv_lightprobe * dest)
{
    for (long term_index = 0; term_index < k_real_rgb_lightprobe_term_count; ++term_index)
    {
        real_linear_rgb_color rgb;
        set_real_linear_rgb_color(&rgb, source->red_sh_terms[term_index], source->green_sh_terms[term_index], source->blue_sh_terms[term_index]);
        dest->sh_terms[term_index] = logluv_from_real_linear_rgb_color(&rgb);
    }
}

void logluv_probe_to_real_probe(struct s_faux_logluv_lightprobe const * source, struct real_rgb_lightprobe * dest)
{
    for (long term_index = 0; term_index < k_real_rgb_lightprobe_term_count; ++term_index)
    {
        real_linear_rgb_color rgb;
        logluv_to_real_linear_rgb_color(source->sh_terms[term_index], &rgb);
        dest->red_sh_terms[term_index] = rgb.red;
        dest->green_sh_terms[term_index] = rgb.green;
        dest->blue_sh_terms[term_index] = rgb.blue;
    }
}

void real_linear_rgb_color_from_ycbcr(struct real_ycbcr_color const * ycbcr, struct real_linear_rgb_color * rgb)
{
    rgb->red = (1.0f * ycbcr->y) + (0.0f * ycbcr->cb) + (1.40199769f * ycbcr->cr);
    rgb->green = (1.0f * ycbcr->y) + (0.344133109f * ycbcr->cb) + (-0.714138031f * ycbcr->cr);
    rgb->blue = (1.0f * ycbcr->y) + (1.77200246f * ycbcr->cb) + (0.0f * ycbcr->cr);
}

void real_linear_rgb_color_to_ycbcr(struct real_linear_rgb_color const * rgb, struct real_ycbcr_color * ycbcr)
{
    ycbcr->y = (0.299f * rgb->red) + (0.587f * rgb->green) + (0.114f * rgb->blue);
    ycbcr->cb = (-0.16874f * rgb->red) - (0.33126f * rgb->green) + (0.5f * rgb->blue);
    ycbcr->cr = (0.5f * rgb->red) - (0.41869f * rgb->green) - (0.08131f * rgb->blue);
}

void real_rgb_probe_to_ycbcr(struct real_rgb_lightprobe const * source, struct real_ycbcr_lightprobe * dest)
{
    for (long term_index = 0; term_index < k_real_rgb_lightprobe_term_count; ++term_index)
    {
        real_linear_rgb_color rgb;
        set_real_linear_rgb_color(&rgb, source->red_sh_terms[term_index], source->green_sh_terms[term_index], source->blue_sh_terms[term_index]);
        real_linear_rgb_color_to_ycbcr(&rgb, &dest->sh_terms[term_index]);
    }
}

void real_rgb_probe_from_ycbcr(struct real_ycbcr_lightprobe const * source, struct real_rgb_lightprobe * dest)
{
    for (long term_index = 0; term_index < k_real_rgb_lightprobe_term_count; ++term_index)
    {
        real_linear_rgb_color rgb;
        real_linear_rgb_color_from_ycbcr(&source->sh_terms[term_index], &rgb);
        dest->red_sh_terms[term_index] = rgb.red;
        dest->green_sh_terms[term_index] = rgb.green;
        dest->blue_sh_terms[term_index] = rgb.blue;
    }
}

float real_rgb_color_brightness(union rgb_color const * color)
{
    float coeff_r = 0.299f;
    float coeff_g = 0.587f;
    float coeff_b = 0.114f;
    return (coeff_r * color->red) + (coeff_g * color->green) + (coeff_b * color->blue);
}

union word_hsv_color * word_rgb_color_to_word_hsv_color(union word_rgb_color const * rgb, union word_hsv_color * hsv)
{
    float red_factor = (float)rgb->red / 65535.0f;
    float g = (float)rgb->green / 65535.0f;
    float blue_byte = (float)rgb->blue / 65535.0f;
    float max_channel = MAX(red_factor, MAX(g, blue_byte));
    float minimum = COLOR_MIN(red_factor, COLOR_MIN(g, blue_byte));
    float difference = max_channel - minimum;

    assert_tag_debug_untracked_jul_11_2011(944, rgb);
    assert_tag_debug_untracked_jul_11_2011(945, hsv);
    assert_tag_debug_untracked_jul_11_2011(946, rgb!=(word_rgb_color *)hsv);

    float value = max_channel;
    float s = (max_channel == 0.0f) ? 0.0f : (difference / max_channel);
    float hsv_hue;
    if (s == 0.0f)
    {
        hsv_hue = 0.0f;
    }
    else
    {
        if (red_factor == max_channel)
        {
            hsv_hue = 0.0f + ((g - blue_byte) / difference);
        }
        else if (g == max_channel)
        {
            hsv_hue = 2.0f + ((blue_byte - red_factor) / difference);
        }
        else
        {
            hsv_hue = 4.0f + ((red_factor - g) / difference);
        }
        hsv_hue = hsv_hue * (1.0f / 6.0f);
        if (hsv_hue < 0.0f)
        {
            hsv_hue = hsv_hue + 1.0f;
        }
    }

    hsv->hue = (unsigned short)(hsv_hue * 65536.0f);
    hsv->saturation = (unsigned short)(s * 65535.0f);
    hsv->value = (unsigned short)(value * 65535.0f);
    return hsv;
}

union word_rgb_color * word_hsv_color_to_word_rgb_color(union word_hsv_color const * hsv, union word_rgb_color * rgb)
{
    assert_tag_debug_untracked_jul_11_2011(992, rgb);
    assert_tag_debug_untracked_jul_11_2011(993, hsv);
    assert_tag_debug_untracked_jul_11_2011(994, rgb!=(word_rgb_color *)hsv);
    assert_tag_debug_untracked_jul_11_2011(995, hsv->hue < k_fixed_one);

    float h = 6.0f * ((float)hsv->hue / 65536.0f);
    float s = (float)hsv->saturation / 65535.0f;
    float v = (float)hsv->value / 65535.0f;
    float r;
    float g;
    float b;

    if (s == 0.0f)
    {
        r = g = b = v;
    }
    else
    {
        long hue_sector = ((float)(long)h > h) ? ((long)h - 1) : (long)h;
        float fraction = h - (float)hue_sector;
        float p = v * (1.0f - s);
        float chroma_q = v * (1.0f - (s * fraction));
        float t = v * (1.0f - (s * (1.0f - fraction)));
        switch (hue_sector)
        {
        case 0:
            r = v; g = t; b = p; break;
        case 1:
            r = chroma_q; g = v; b = p; break;
        case 2:
            r = p; g = v; b = t; break;
        case 3:
            r = p; g = chroma_q; b = v; break;
        case 4:
            r = t; g = p; b = v; break;
        default:
            halt_tag_debug_untracked_jul_11_2011(1023, "unreachable");
            break;
        case 5:
            r = v; g = p; b = chroma_q; break;
        }
    }

    rgb->red = (unsigned short)(r * 65535.0f);
    rgb->green = (unsigned short)(g * 65535.0f);
    rgb->blue = (unsigned short)(b * 65535.0f);
    return rgb;
}

union hsv_color * real_rgb_color_to_real_hsv_color(union rgb_color const * rgb, union hsv_color * hsv)
{
    float max_channel = MAX(rgb->red, MAX(rgb->green, rgb->blue));
    float min_channel = COLOR_MIN(rgb->red, COLOR_MIN(rgb->green, rgb->blue));
    float difference = max_channel - min_channel;

    assert_tag_debug_untracked_jul_11_2011(1043, rgb);
    assert_tag_debug_untracked_jul_11_2011(1044, hsv);
    assert_tag_debug_untracked_jul_11_2011(1045, rgb!=(real_rgb_color *)hsv);

    hsv->value = max_channel;
    hsv->saturation = (max_channel == 0.0f) ? 0.0f : (difference / max_channel);
    if (hsv->saturation == 0.0f)
    {
        hsv->hue = 0.0f;
    }
    else
    {
        if (rgb->red == max_channel)
        {
            hsv->hue = 0.0f + ((rgb->green - rgb->blue) / difference);
        }
        else if (rgb->green == max_channel)
        {
            hsv->hue = 2.0f + ((rgb->blue - rgb->red) / difference);
        }
        else
        {
            hsv->hue = 4.0f + ((rgb->red - rgb->green) / difference);
        }
        hsv->hue = hsv->hue / 6.0f;
        if (hsv->hue < 0.0f)
        {
            hsv->hue = hsv->hue + 1.0f;
        }
    }
    return hsv;
}

union rgb_color * real_hsv_color_to_real_rgb_color(union hsv_color const * hsv, union rgb_color * rgb)
{
    assert_tag_debug_untracked_jul_11_2011(1087, rgb);
    assert_tag_debug_untracked_jul_11_2011(1088, hsv);
    assert_tag_debug_untracked_jul_11_2011(1089, rgb!=(real_rgb_color *)hsv);

    float h = 6.0f * (hsv->hue - (float)floor(hsv->hue));
    if (hsv->saturation == 0.0f)
    {
        rgb->red = rgb->green = rgb->blue = hsv->value;
    }
    else
    {
        long hue_sector = (long)h;
        float fraction = h - (float)hue_sector;
        float p = hsv->value * (1.0f - hsv->saturation);
        float chroma_q = hsv->value * (1.0f - (hsv->saturation * fraction));
        float t = hsv->value * (1.0f - (hsv->saturation * (1.0f - fraction)));
        switch (hue_sector)
        {
        case 0:
            rgb->red = hsv->value; rgb->green = t; rgb->blue = p; break;
        case 1:
            rgb->red = chroma_q; rgb->green = hsv->value; rgb->blue = p; break;
        case 2:
            rgb->red = p; rgb->green = hsv->value; rgb->blue = t; break;
        case 3:
            rgb->red = p; rgb->green = chroma_q; rgb->blue = hsv->value; break;
        case 4:
            rgb->red = t; rgb->green = p; rgb->blue = hsv->value; break;
        default:
            halt_tag_debug_untracked_jul_11_2011(1114, "unreachable");
            break;
        case 5:
            rgb->red = hsv->value; rgb->green = p; rgb->blue = chroma_q; break;
        }
    }
    return rgb;
}

union argb_color * argb_color_to_real_argb_color(union argb_color const * src, union argb_color * dst)
{
    dst->alpha = k_one_over_word_max * src->alpha;
    dst->red = k_one_over_word_max * src->red;
    dst->green = k_one_over_word_max * src->green;
    dst->blue = k_one_over_word_max * src->blue;
    return dst;
}

union rgb_color * word_rgb_color_to_real_rgb_color(union word_rgb_color const * src, union rgb_color * dst)
{
    dst->red = k_one_over_word_max * (float)src->red;
    dst->green = k_one_over_word_max * (float)src->green;
    dst->blue = k_one_over_word_max * (float)src->blue;
    return dst;
}

union argb_color * pixel32_to_real_argb_color(unsigned long pixel, union argb_color * color)
{
    float scale = 1.0f / 255.0f;
    color->alpha = (float)(pixel >> 24) * scale;
    color->red = (float)((pixel >> 16) & 0xFF) * scale;
    color->green = (float)((pixel >> 8) & 0xFF) * scale;
    color->blue = (float)(pixel & 0xFF) * scale;
    return color;
}

union argb_color * pixel32_to_real_argb_color_signed(unsigned long pixel, union argb_color * color)
{
    float scale = 1.0f / 127.0f;
    color->alpha = (float)(char)(pixel >> 24) * scale;
    color->red = (float)(char)((pixel >> 16) & 0xFF) * scale;
    color->green = (float)(char)((pixel >> 8) & 0xFF) * scale;
    color->blue = (float)(char)(pixel & 0xFF) * scale;
    return color;
}

union rgb_color * pixel32_to_real_rgb_color(unsigned long pixel, union rgb_color * color)
{
    float scale = 1.0f / 255.0f;
    color->red = (float)((pixel >> 16) & 0xFF) * scale;
    color->green = (float)((pixel >> 8) & 0xFF) * scale;
    color->blue = (float)(pixel & 0xFF) * scale;
    return color;
}

union rgb_color * rgb_colors_interpolate(union rgb_color * rgb_result, unsigned long flags, union rgb_color const * rgb_lower_bound, union rgb_color const * rgb_upper_bound, float scale)
{
    float inv_scale = 1.0f - scale;
    vassert_tag_debug_untracked_jul_11_2011(
        1261,
        valid_real_rgb_color(rgb_lower_bound),
        c_string_builder("%s: assert_valid_real_rgb_color(%f, %f, %f)", "rgb_lower_bound", rgb_lower_bound->red, rgb_lower_bound->green, rgb_lower_bound->blue));
    vassert_tag_debug_untracked_jul_11_2011(
        1262,
        valid_real_rgb_color(rgb_upper_bound),
        c_string_builder("%s: assert_valid_real_rgb_color(%f, %f, %f)", "rgb_upper_bound", rgb_upper_bound->red, rgb_upper_bound->green, rgb_upper_bound->blue));

    if (TEST_BIT(flags, 0))
    {
        hsv_color start_hsv;
        hsv_color hi_hsv;
        hsv_color result_hsv;
        real_rgb_color_to_real_hsv_color(rgb_lower_bound, &start_hsv);
        real_rgb_color_to_real_hsv_color(rgb_upper_bound, &hi_hsv);
        if ((fabs(start_hsv.hue - hi_hsv.hue) > 0.5f) != TEST_BIT(flags, 1))
        {
            if (start_hsv.hue < hi_hsv.hue)
            {
                start_hsv.hue += 1.0f;
            }
            else
            {
                hi_hsv.hue += 1.0f;
            }
        }
        result_hsv.hue = (inv_scale * start_hsv.hue) + (scale * hi_hsv.hue);
        if (result_hsv.hue > 1.0f)
        {
            result_hsv.hue -= 1.0f;
        }
        result_hsv.saturation = (inv_scale * start_hsv.saturation) + (scale * hi_hsv.saturation);
        result_hsv.value = (inv_scale * start_hsv.value) + (scale * hi_hsv.value);
        real_hsv_color_to_real_rgb_color(&result_hsv, rgb_result);
    }
    else
    {
        rgb_result->red = (inv_scale * rgb_lower_bound->red) + (scale * rgb_upper_bound->red);
        rgb_result->green = (inv_scale * rgb_lower_bound->green) + (scale * rgb_upper_bound->green);
        rgb_result->blue = (inv_scale * rgb_lower_bound->blue) + (scale * rgb_upper_bound->blue);
    }

    vassert_tag_debug_untracked_jul_11_2011(
        1297,
        valid_real_rgb_color(rgb_result),
        c_string_builder("%s: assert_valid_real_rgb_color(%f, %f, %f)", "rgb_result", rgb_result->red, rgb_result->green, rgb_result->blue));
    return rgb_result;
}

union rgb_color * rgb_colors_interpolate_and_scale(union rgb_color * rgb_result, unsigned long flags, union argb_color const * argb_lower_bound, union argb_color const * argb_upper_bound, union rgb_color const * rgb_scale, float scale)
{
    rgb_colors_interpolate(rgb_result, flags, &argb_lower_bound->rgb, &argb_upper_bound->rgb, scale);
    if (rgb_scale != NULL)
    {
        vassert_tag_debug_untracked_jul_11_2011(
            1314,
            valid_real_rgb_color(rgb_scale),
            c_string_builder("%s: assert_valid_real_rgb_color(%f, %f, %f)", "rgb_scale", rgb_scale->red, rgb_scale->green, rgb_scale->blue));
        if (argb_lower_bound->alpha > k_real_epsilon || argb_upper_bound->alpha > k_real_epsilon)
        {
            float alpha = ((1.0f - scale) * argb_lower_bound->alpha) + (scale * argb_upper_bound->alpha);
            float inv_alpha = 1.0f - alpha;
            rgb_result->red = (inv_alpha * rgb_scale->red) + (alpha * rgb_result->red);
            rgb_result->green = (inv_alpha * rgb_scale->green) + (alpha * rgb_result->green);
            rgb_result->blue = (inv_alpha * rgb_scale->blue) + (alpha * rgb_result->blue);
        }
        else
        {
            rgb_result->red = rgb_scale->red * rgb_result->red;
            rgb_result->green = rgb_scale->green * rgb_result->green;
            rgb_result->blue = rgb_scale->blue * rgb_result->blue;
        }
    }
    vassert_tag_debug_untracked_jul_11_2011(
        1334,
        valid_real_rgb_color(rgb_result),
        c_string_builder("%s: assert_valid_real_rgb_color(%f, %f, %f)", "rgb_result", rgb_result->red, rgb_result->green, rgb_result->blue));
    return rgb_result;
}

union argb_color * real_argb_color_to_argb_color(union argb_color const * src, union argb_color * dst)
{
    float scale = 65535.0f;
    dst->alpha = (float)(long)(src->alpha * scale);
    dst->red = (float)(long)(src->red * scale);
    dst->green = (float)(long)(src->green * scale);
    dst->blue = (float)(long)(src->blue * scale);
    return dst;
}

union word_rgb_color * real_rgb_color_to_word_rgb_color(union rgb_color const * src, union word_rgb_color * dst)
{
    dst->red = 0;
    dst->green = 0;
    dst->blue = 0;
    return dst;
}

unsigned long scaled_real_argb_color_to_pixel32(union argb_color const * color)
{
    argb_color scaled = *color;
    real_argb_color_scale(&scaled, 1.0f / 255.0f, &scaled);
    return real_argb_color_to_pixel32(&scaled);
}

unsigned long real_argb_color_to_pixel32(union argb_color const * color)
{
    unsigned long pixel = 0;
    pixel = real_a_rgb_color_to_pixel32(color->alpha, &color->rgb);
    return pixel;
}

unsigned long real_rgb_color_to_pixel32(union rgb_color const * color)
{
    unsigned long result = 0;
    float scale = 255.0f;
    vassert_tag_debug_untracked_jul_11_2011(
        1566,
        valid_real_rgb_color(color),
        c_string_builder("%s: assert_valid_real_rgb_color(%f, %f, %f)", "color", color->red, color->green, color->blue));
    result = 0xFF000000 | ((long)(color->red * scale) << 16) | ((long)(color->green * scale) << 8) | (long)(color->blue * scale);
    return result;
}

unsigned long real_a_rgb_color_to_pixel32(float alpha, union rgb_color const * color)
{
    unsigned long result = 0;
    float scale = 255.0f;
    assert_tag_debug_untracked_jul_11_2011(1612, alpha>=0.0f && alpha<=1.0f);
    vassert_tag_debug_untracked_jul_11_2011(
        1613,
        valid_real_rgb_color(color),
        c_string_builder("%s: assert_valid_real_rgb_color(%f, %f, %f)", "color", color->red, color->green, color->blue));
    result = ((long)(alpha * scale) << 24) | ((long)(color->red * scale) << 16) | ((long)(color->green * scale) << 8) | (long)(color->blue * scale);
    return result;
}

unsigned long real_alpha_to_pixel32(float alpha)
{
    unsigned long result = 0;
    float scale = 255.0f;
    assert_tag_debug_untracked_jul_11_2011(1665, alpha>=0.0f && alpha<=1.0f);
    result = ((long)(alpha * scale)) << 24;
    return result;
}

unsigned long real_intensity_to_pixel32(float intensity)
{
    unsigned long pixel = 0;
    assert_tag_debug_untracked_jul_11_2011(1695, intensity>=0.0f && intensity<=1.0f);
    rgb_color c;
    c.red = intensity;
    c.green = intensity;
    c.blue = intensity;
    pixel = real_rgb_color_to_pixel32(&c);
    return pixel;
}

unsigned long real_alpha_intensity_to_pixel32(float alpha, float intensity)
{
    unsigned long pixel = 0;
    assert_tag_debug_untracked_jul_11_2011(1712, alpha>=0.0f && alpha<=1.0f);
    assert_tag_debug_untracked_jul_11_2011(1713, intensity>=0.0f && intensity<=1.0f);
    argb_color c;
    c.alpha = alpha;
    c.red = intensity;
    c.green = intensity;
    c.blue = intensity;
    pixel = real_argb_color_to_pixel32(&c);
    return pixel;
}

bool valid_real_rgb_color(union rgb_color const * color)
{
    return valid_real(color->red) &&
        valid_real(color->green) &&
        valid_real(color->blue) &&
        color->red >= 0.0f && color->red <= 1.0f &&
        color->green >= 0.0f && color->green <= 1.0f &&
        color->blue >= 0.0f && color->blue <= 1.0f;
}

bool valid_real_argb_color(union argb_color const * color)
{
    return valid_real(color->alpha) &&
        color->alpha >= 0.0f && color->alpha <= 1.0f &&
        valid_real_rgb_color(&color->rgb);
}

float logluv_L16_to_Y(long l16)
{
    long magnitude = l16 & 0x7FFF;
    float lum = 0.0f;
    if (magnitude != 0)
    {
        lum = (float)exp(((k_ln2 / 256.0f) * ((float)magnitude + 0.5f)) - (k_ln2 * 64.0f));
        lum = (l16 & 0x8000) ? -lum : lum;
    }
    return lum;
}

long logluv_Y_to_L16(float Y)
{
    long l16 = 0;
    if (Y >= 1.8371976e+19)
    {
        l16 = 32767;
    }
    else if (Y <= -1.8371976e+19)
    {
        l16 = 0xFFFF;
    }
    else if (Y > 5.4136769e-20)
    {
        l16 = (long)((256.0 * (((1.0 / k_ln2) * log(Y)) + 64.0)));
    }
    else if (Y < -5.4136769e-20)
    {
        l16 = (long)((256.0 * (((1.0 / k_ln2) * log(-Y)) + 64.0))) | -32768;
    }
    return l16;
}

unsigned long pixel32_swizzle_ABGR(unsigned long pixel)
{
    unsigned char alpha = (unsigned char)(pixel >> 24);
    unsigned char b_byte = (unsigned char)(pixel & 0xFF);
    unsigned char g_byte = (unsigned char)((pixel >> 8) & 0xFF);
    unsigned char r_chan = (unsigned char)((pixel >> 16) & 0xFF);
    return ((unsigned long)alpha << 24) | ((unsigned long)b_byte << 16) | ((unsigned long)g_byte << 8) | r_chan;
}

union rgb_color * pixel32_RGBE_to_real_rgb_color(unsigned long pixel, union rgb_color * color, bool signed_rgbe)
{
    const long bias_val = 2;
    argb_color temp;
    float multiplier;
    if (signed_rgbe)
    {
        float min_scale = 127.0f / pow(2.0f, bias_val);
        pixel32_to_real_argb_color_signed(pixel, &temp);
        multiplier = pow(2.0f, temp.alpha * min_scale);
    }
    else
    {
        float min_scale = 127.0f / pow(2.0f, bias_val);
        float base_scale = 255.0f / pow(2.0f, bias_val);
        pixel32_to_real_argb_color(pixel, &temp);
        multiplier = pow(2.0f, (temp.alpha * base_scale) - min_scale);
    }
    scale_vector3d((vector3d const *)&temp.n[1], multiplier, (vector3d *)&temp.n[1]);
    *color = temp.rgb;
    return color;
}

unsigned long real_rgb_color_to_pixel32_RGBE(union rgb_color const * color, bool signed_rgbe)
{
    long bias = 2;
    float rgbe_limit = 127.0f;
    rgb_color local_rgb = *color;
    local_rgb.red = fabs(color->red);
    local_rgb.green = fabs(color->green);
    local_rgb.blue = fabs(color->blue);
    float norm_value = MAX(local_rgb.red, MAX(local_rgb.green, local_rgb.blue));

    float red_weight;
    float green_value;
    float channel_b;
    float exp_byte;

    if (norm_value <= 1e-32)
    {
        red_weight = green_value = channel_b = exp_byte = 0.0f;
    }
    else
    {
        float scaled_lum = signed_rgbe ? 127.0f : 255.0f;
        int exponent_bias;
        frexp(norm_value, &exponent_bias);
        float power_of_two = pow(2.0f, exponent_bias);
        exponent_bias = exponent_bias * 4;
        static float quarter_root_half = pow(0.5f, 0.25f);
        while (power_of_two * quarter_root_half >= norm_value)
        {
            exponent_bias -= 1;
            power_of_two *= quarter_root_half;
        }
        power_of_two = pow(2.0f, (float)exponent_bias / 4.0f);
        float scale_multiplier = scaled_lum / power_of_two;
        float exp_value = 255.0f;
        red_weight = PIN_RANGE(local_rgb.red * scale_multiplier, 0.0f, scaled_lum);
        green_value = PIN_RANGE(local_rgb.green * scale_multiplier, 0.0f, scaled_lum);
        channel_b = PIN_RANGE(local_rgb.blue * scale_multiplier, 0.0f, scaled_lum);
        exp_byte = PIN_RANGE((float)exponent_bias + rgbe_limit, 0.0f, exp_value);
    }

    unsigned long out_bits;
    unsigned char exp_norm = (unsigned char)exp_byte;
    if (signed_rgbe)
    {
        char red_char = (char)floor(red_weight * (float)((color->red != 0.0f) ? (color->red < 0.0f ? -1 : 1) : 0) + 0.5f);
        char sg_byte = (char)floor(green_value * (float)((color->green != 0.0f) ? (color->green < 0.0f ? -1 : 1) : 0) + 0.5f);
        char sb_byte = (char)floor(channel_b * (float)((color->blue != 0.0f) ? (color->blue < 0.0f ? -1 : 1) : 0) + 0.5f);
        exp_norm = (unsigned char)(char)(exp_byte - rgbe_limit);
        out_bits = ((unsigned long)exp_norm << 24) | ((unsigned long)(unsigned char)red_char << 16) | ((unsigned long)(unsigned char)sg_byte << 8) | (unsigned char)sb_byte;
    }
    else
    {
        unsigned char ur_byte = (unsigned char)floor(red_weight + 0.5f);
        unsigned char ug_byte = (unsigned char)floor(green_value + 0.5f);
        unsigned char b_byte = (unsigned char)floor(channel_b + 0.5f);
        out_bits = ((unsigned long)exp_norm << 24) | ((unsigned long)ur_byte << 16) | ((unsigned long)ug_byte << 8) | b_byte;
    }
    return out_bits;
}

void real_rgb_lightprobe::convert(struct half_rgb_lightprobe const * source)
{
    for (long term_index = 0; term_index < k_real_rgb_lightprobe_term_count; ++term_index)
    {
        this->red_sh_terms[term_index] = half_to_real(source->red_sh_terms[term_index]);
        this->green_sh_terms[term_index] = half_to_real(source->green_sh_terms[term_index]);
        this->blue_sh_terms[term_index] = half_to_real(source->blue_sh_terms[term_index]);
    }
}

void half_rgb_lightprobe::convert(struct real_rgb_lightprobe const * source)
{
    for (long term_index = 0; term_index < k_real_rgb_lightprobe_term_count; ++term_index)
    {
        this->red_sh_terms[term_index] = real_to_half(source->red_sh_terms[term_index]);
        this->green_sh_terms[term_index] = real_to_half(source->green_sh_terms[term_index]);
        this->blue_sh_terms[term_index] = real_to_half(source->blue_sh_terms[term_index]);
    }
}

float half_to_real_all_finite(unsigned short h)
{
    long sign_value = (h >> 15) & 1;
    long exponent = (h >> 10) & 0x1F;
    long mant_part = h & 0x3FF;

    if (exponent == 0)
    {
        if (mant_part == 0)
        {
        }
        else
        {
            while ((mant_part & 0x400) == 0)
            {
                mant_part <<= 1;
                exponent -= 1;
            }
            exponent += 1;
            mant_part &= ~0x400;
            exponent += 112;
            mant_part <<= 13;
        }
    }
    else if (exponent == 31)
    {
        if (mant_part == 0)
        {
            exponent = 142;
            mant_part = 0x7FE000;
        }
        else
        {
            mant_part = 0;
            exponent = mant_part;
        }
    }
    else
    {
        exponent += 112;
        mant_part <<= 13;
    }

    long float_result = (sign_value << 31) | (exponent << 23) | mant_part;
    return *(float *)&float_result;
}

bool is_half_nan(unsigned short h)
{
    bool is_nan = false;
    long exponent = (h >> 10) & 0x1F;
    long mant_part = h & 0x3FF;
    is_nan = (exponent == 31 && mant_part != 0);
    return is_nan;
}
