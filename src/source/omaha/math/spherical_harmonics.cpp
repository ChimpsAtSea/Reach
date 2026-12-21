/* ---------- headers */

#include <math.h>

#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\math\\spherical_harmonics.cpp"

#include "omaha\math\spherical_harmonics.h"
#include "core\corelib\cseries\cseries_asserts.h"

/* ---------- constants */

/* ---------- definitions */

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

float * sh_eval_direction(float * out, unsigned long order, vector3d const * dir)
{
    unsigned long local_order = order;
    float x = dir->i;
    float y = dir->j;
    float z = dir->k;
    float rt3_pi = sqrtf(k_pi);
    float inv_sqrt_pi = 1.0f / rt3_pi;
    float r_105 = sqrtf(3.0f);
    float inv_r_pi = r_105 * inv_sqrt_pi;

    out[0] = inv_sqrt_pi / 2.0f;
    out[1] = (-inv_r_pi * y) / 2.0f;
    out[2] = (inv_r_pi * z) / 2.0f;
    out[3] = (-inv_r_pi * x) / 2.0f;

    if (local_order > 2)
    {
        float rt_pi = sqrtf(15.0f);
        float diff_xy = rt_pi * inv_sqrt_pi;
        float z_poly = y * x;
        float sqrt3 = sqrtf(5.0f);
        float sq_z = z * z;
        float zp = (3.0f * sq_z) - 1.0f;
        float y_sq = x * z;
        float s15_pi = x * x;
        float yz_quad = y * y;
        float norm2 = s15_pi - yz_quad;

        out[4] = (diff_xy * z_poly) / 2.0f;
        out[5] = ((-diff_xy * y) * z) / 2.0f;
        out[6] = ((sqrt3 * zp) * inv_sqrt_pi) / 4.0f;
        out[7] = (-diff_xy * y_sq) / 2.0f;
        out[8] = ((rt_pi * norm2) * inv_sqrt_pi) / 4.0f;

        if (local_order > 3)
        {
            float sqrt_21 = sqrtf(2.0f);
            float s7_val = sqrtf(35.0f);
            float s105_7 = sqrt_21 * s7_val;
            float s2_21_val = (3.0f * s15_pi) - yz_quad;
            float zz3 = sqrtf(105.0f);
            float poly3_6 = sqrtf(21.0f);
            float norm3a = sqrt_21 * poly3_6;
            float p3_0 = 5.0f * sq_z;
            float zp3 = -1.0f + p3_0;
            float rt2_val = sqrtf(7.0f);
            float s2_21 = inv_sqrt_pi * x;
            float z_poly3 = inv_sqrt_pi * z;
            float poly3_0 = s15_pi - (3.0f * yz_quad);

            out[9] = (((-s105_7 * y) * s2_21_val) * inv_sqrt_pi) / 8.0f;
            out[10] = (((zz3 * inv_sqrt_pi) * z_poly) * z) / 2.0f;
            out[11] = (((-norm3a * inv_sqrt_pi) * y) * zp3) / 8.0f;
            out[12] = (((rt2_val * z) * (p3_0 - 3.0f)) * inv_sqrt_pi) / 4.0f;
            out[13] = ((-norm3a * s2_21) * zp3) / 8.0f;
            out[14] = ((zz3 * norm2) * z_poly3) / 4.0f;
            out[15] = (((-s105_7 * x) * poly3_0) * inv_sqrt_pi) / 8.0f;
        }
    }

    return out;
}

float * sh_rotate(float * out, unsigned long order, matrix3x3 const * mat, float const * in)
{
    unsigned long order_count = order;
    float ptr = mat->n[0][0];
    float norm_len = mat->n[0][1];
    float band_l = mat->n[0][2];
    float cos_half = mat->n[1][0];
    float half_ang = mat->n[1][1];
    float out_ptr = mat->n[1][2];
    float sq_z = mat->n[2][0];
    float c_x = mat->n[2][1];
    float band_w = mat->n[2][2];

    out[0] = in[0];

    float rot[49];
    rot[0] = half_ang;
    rot[1] = -c_x;
    rot[2] = norm_len;
    rot[3] = -out_ptr;
    rot[4] = band_w;
    rot[5] = -band_l;
    rot[6] = cos_half;
    rot[7] = -sq_z;
    rot[8] = ptr;
    SH_MATH_UTILITY::simp_mat_mul(3, rot, &in[1], &out[1]);

    if (order_count > 2)
    {
        float r_pi;
        float row_ptr;
        float r1_f;
        float root_35;
        float dst;
        float r_7;
        float coef_base;
        float vec_x;
        float c_y;
        float ch_scale;
        float zp3;
        float vec_z;
        float inv_r_pi;
        float sq_x;
        float sin_half;
        float p_6;
        float rot_sh;
        float coef_m;
        r_7 = sqrtf(15.0f);
        vec_x = sqrtf(5.0f);
        dst = (r_7 * vec_x);
        r_pi = (cos_half * ptr);
        vec_z = (half_ang * norm_len);
        sq_x = (cos_half * sq_z);
        p_6 = (half_ang * c_x);
        sin_half = (sq_z * sq_z);
        coef_m = (band_w * band_w);
        zp3 = (c_x * c_x);
        ch_scale = (ptr * sq_z);
        c_y = (norm_len * c_x);
        coef_base = (ptr * ptr);
        row_ptr = (out_ptr * out_ptr);
        r1_f = (band_l * band_l);
        rot_sh = (norm_len * norm_len);
        inv_r_pi = (cos_half * cos_half);
        root_35 = (half_ang * half_ang);
        rot[0] = ((cos_half * norm_len) + (half_ang * ptr));
        rot[1] = ((-cos_half * c_x) - (half_ang * sq_z));
        rot[2] = (((dst * sq_z) * c_x) / 5.0f);
        rot[3] = ((-ptr * c_x) - (norm_len * sq_z));
        rot[4] = ((ptr * norm_len) - (cos_half * half_ang));
        rot[5] = ((-half_ang * band_l) - (out_ptr * norm_len));
        rot[6] = ((half_ang * band_w) + (out_ptr * c_x));
        rot[7] = (((-dst * c_x) * band_w) / 5.0f);
        rot[8] = ((norm_len * band_w) + (band_l * c_x));
        rot[9] = ((half_ang * out_ptr) - (norm_len * band_l));
        rot[10] = ((((-dst * r_pi) / 15.0f) + ((((2.0f / 15.0f) * dst) * out_ptr) * band_l)) - ((dst * vec_z) / 15.0f));
        rot[11] = ((((dst * sq_x) / 15.0f) - ((((2.0f / 15.0f) * dst) * out_ptr) * band_w)) + ((dst * p_6) / 15.0f));
        rot[12] = (((-sin_half / 2.0f) + coef_m) - (zp3 / 2.0f));
        rot[13] = ((((dst * ch_scale) / 15.0f) - ((((2.0f / 15.0f) * dst) * band_l) * band_w)) + ((dst * c_y) / 15.0f));
        rot[14] = (((((((-dst * coef_base) / 30.0f) - ((dst * row_ptr) / 15.0f)) + ((dst * r1_f) / 15.0f)) - ((dst * rot_sh) / 30.0f)) + ((dst * inv_r_pi) / 30.0f)) + ((dst * root_35) / 30.0f));
        rot[15] = ((-out_ptr * ptr) - (cos_half * band_l));
        rot[16] = ((out_ptr * sq_z) + (cos_half * band_w));
        rot[17] = (((-dst * sq_z) * band_w) / 5.0f);
        rot[18] = ((band_l * sq_z) + (ptr * band_w));
        rot[19] = ((cos_half * out_ptr) - (ptr * band_l));
        rot[20] = (r_pi - vec_z);
        rot[21] = (-sq_x + p_6);
        rot[22] = (((dst * sin_half) / 10.0f) - ((dst * zp3) / 10.0f));
        rot[23] = (-ch_scale + c_y);
        rot[24] = ((((coef_base / 2.0f) + (root_35 / 2.0f)) - (rot_sh / 2.0f)) - (inv_r_pi / 2.0f));
        SH_MATH_UTILITY::simp_mat_mul(5, rot, &in[4], &out[4]);

        if (order_count > 3)
        {
            float p3_0;
            float zz5;
            float col;
            float it;
            float w_1;
            float k_2;
            float b0;
            float band_end;
            float q3;
            float l1;
            float sqrt105;
            float sqrt_pi_val;
            float scale_b;
            float b_scale;
            float z_zz;
            float yy3;
            float k_4;
            float dy;
            float ny;
            float l0;
            float s7_y_xx;
            float w_0;
            float k_1;
            float coef_max;
            float mul_scale;
            float q0;
            float vec_y;
            float sh_rot;
            float sh_out;
            float rot_mat;
            float coef_count;
            float scale;
            float sqrt_5;
            float s105_7;
            float z_inv;
            float z_xx;
            float a1;
            float n_coefs;
            float coef_num;
            float r_2;
            float q_diag;
            float sqrt_pi;
            float s2_21;
            float norm0;
            float scale_g;
            float xx3;
            float base;
            float pz;
            float root_2;
            float r_21;
            float sqrt35;
            float sqrt7_pi;
            float zz3;
            float k_0;
            float dz;
            float c_pi;
            float l3;
            float root_105;
            float p_0;
            float zz3_s;
            float row;
            float step;
            float wt0;
            float wt2;
            float b2;
            float v_z;
            float k_pi_sqrt;
            float zp;
            float diag;
            float quad_z;
            float total_weight;
            float root_3;
            float root_5;
            float root_15;
            float sq_c;
            float sq_s;
            float basis;
            float offset;
            float stride;
            float sh_size;
            float f_val;
            float px;
            float q2;
            float r2;
            float r3_f;
            float root_21;
            float inv_sqrt_pi;
            float sqrt_105;
            float pi_sqrt;
            float rt_pi;
            float norm3a;
            float radius;
            float dot_y;
            float pi_val;
            float inv_k_pi;
            float sqrt_3_pi;
            float sqrt_5_pi;
            float g_scale;
            float x2_y2;
            float z_yy;
            float max_coef;
            float v_x;
            float root_pi;
            float r_5;
            float sum;
            float linear;
            float dist;
            float rad;
            float k_3;
            float t_val;
            float py;
            float nx;
            float root_7;
            float s7_yyy;
            float span;
            float wt1;
            float order_sq;
            float r0;
            float inv_root_pi;
            float r_3;
            float poly6;
            float c_z;
            float sqrt_3;
            float sqrt_7;
            float sqrt_21;
            float s7_pi;
            float inv_sin_sq;
            float s_val;
            float v_y;
            float nz;
            float r_35;
            float theta;
            float phi;
            float cos_2t;
            float ch;
            float w_2;
            float a2;
            float q1;
            float q4;
            float r_105;
            float pos;
            float a0;
            float b1;
            float sh_len;
            float dx;
            float l2;
            float r_15;
            float sq_y;
            float poly0;
            poly6 = (cos_half * cos_half);
            c_pi = (poly6 * half_ang);
            cos_2t = (cos_half * ptr);
            norm3a = (cos_2t * norm_len);
            l3 = (ptr * ptr);
            total_weight = (half_ang * l3);
            k_1 = (norm_len * norm_len);
            pos = (half_ang * k_1);
            step = (half_ang * half_ang);
            c_z = (step * half_ang);
            x2_y2 = sqrtf(2.0f);
            dy = sqrtf(35.0f);
            radius = (x2_y2 * dy);
            col = sqrtf(105.0f);
            root_105 = (radius * col);
            sum = (cos_half * norm_len);
            root_3 = (sum * sq_z);
            scale_g = (half_ang * norm_len);
            inv_sin_sq = (scale_g * c_x);
            ch = (half_ang * ptr);
            z_xx = (ch * sq_z);
            s_val = (cos_2t * c_x);
            xx3 = sqrtf(21.0f);
            wt0 = (dy * xx3);
            a0 = (sq_z * sq_z);
            b1 = (half_ang * a0);
            z_yy = (c_x * c_x);
            wt2 = (half_ang * z_yy);
            v_y = (cos_half * sq_z);
            dot_y = (v_y * c_x);
            p_0 = sqrtf(7.0f);
            w_2 = (p_0 * c_x);
            a2 = (w_2 * a0);
            coef_max = ((p_0 * z_yy) * c_x);
            it = (ptr * sq_z);
            pi_val = (it * c_x);
            max_coef = (norm_len * a0);
            r2 = (norm_len * z_yy);
            b2 = (cos_half * half_ang);
            root_5 = (b2 * sq_z);
            w_1 = (col * poly6);
            ny = (w_1 * c_x);
            v_z = (col * k_1);
            sh_len = (v_z * c_x);
            linear = (ptr * norm_len);
            inv_k_pi = (linear * sq_z);
            nz = (col * l3);
            q_diag = (nz * c_x);
            mul_scale = (col * step);
            q1 = (mul_scale * c_x);
            dist = (k_1 * norm_len);
            root_15 = (cos_2t * half_ang);
            q4 = (norm_len * step);
            r_35 = (l3 * norm_len);
            base = (norm_len * poly6);
            rad = (out_ptr * ptr);
            a1 = (half_ang * band_l);
            k_3 = (out_ptr * norm_len);
            k_pi_sqrt = (cos_half * band_l);
            q0 = (col * x2_y2);
            dx = (q0 * xx3);
            v_x = (half_ang * sq_z);
            s7_yyy = (out_ptr * sq_z);
            span = (col * p_0);
            zp = (norm_len * sq_z);
            l2 = (band_l * sq_z);
            sqrt_pi = (ptr * band_l);
            r_105 = (norm_len * band_l);
            s2_21 = (half_ang * out_ptr);
            wt1 = (cos_half * out_ptr);
            t_val = (band_l * band_l);
            sqrt35 = (out_ptr * out_ptr);
            pz = (out_ptr * band_l);
            r3_f = (band_w * band_w);
            k_2 = (x2_y2 * xx3);
            root_pi = (col * sqrt35);
            sqrt_pi_val = (col * t_val);
            b0 = (p_0 * x2_y2);
            py = (dy * out_ptr);
            sq_c = (py * k_1);
            sq_s = (b0 * dy);
            n_coefs = (cos_2t * band_l);
            nx = (scale_g * band_l);
            scale_b = ((dy * step) * out_ptr);
            b_scale = ((dy * poly6) * out_ptr);
            offset = (py * l3);
            order_sq = (cos_2t * band_w);
            l0 = (k_pi_sqrt * sq_z);
            root_2 = (rad * sq_z);
            p3_0 = (scale_g * band_w);
            r0 = (k_3 * c_x);
            root_21 = (a1 * c_x);
            root_7 = (b0 * xx3);
            band_end = (v_y * band_w);
            sqrt_3_pi = (xx3 * out_ptr);
            q3 = ((half_ang * c_x) * band_w);
            vec_y = (sqrt_3_pi * a0);
            r_15 = (sqrt_3_pi * z_yy);
            sq_y = (band_w * z_yy);
            stride = (band_w * a0);
            sqrt_3 = ((norm_len * c_x) * band_w);
            sh_size = (it * band_w);
            z_zz = (xx3 * band_l);
            sqrt_7 = (z_zz * a0);
            yy3 = (z_zz * z_yy);
            r_21 = (r_105 * c_x);
            diag = (poly6 * band_w);
            inv_root_pi = (wt1 * sq_z);
            coef_num = (l3 * band_w);
            basis = (step * band_w);
            sqrt_5_pi = (k_1 * band_w);
            sh_rot = (sqrt_pi * sq_z);
            sqrt7_pi = (s2_21 * c_x);
            r_5 = (dy * band_l);
            zz3 = (r_5 * poly6);
            f_val = (r_5 * step);
            sqrt_21 = (cos_2t * out_ptr);
            coef_count = ((dy * l3) * band_l);
            scale = ((dy * k_1) * band_l);
            zz5 = (scale_g * out_ptr);
            g_scale = (ch * norm_len);
            r_2 = (cos_half * step);
            poly0 = (cos_half * l3);
            k_0 = (poly6 * cos_half);
            inv_sqrt_pi = (cos_half * k_1);
            sqrt_105 = (cos_2t * sq_z);
            px = (scale_g * sq_z);
            sh_out = (sum * c_x);
            pi_sqrt = (ch * c_x);
            sqrt_5 = (cos_half * a0);
            r_3 = (v_x * c_x);
            s105_7 = (cos_half * z_yy);
            zz3_s = (p_0 * sq_z);
            s7_y_xx = (zz3_s * z_yy);
            w_0 = ((p_0 * a0) * sq_z);
            theta = (zp * c_x);
            rot_mat = (ptr * a0);
            rt_pi = (ptr * z_yy);
            s7_pi = (mul_scale * sq_z);
            q2 = (w_1 * sq_z);
            norm0 = (b2 * c_x);
            k_4 = (v_z * sq_z);
            dz = (nz * sq_z);
            sqrt105 = (linear * c_x);
            row = (sum * half_ang);
            l1 = (l3 * ptr);
            quad_z = (ptr * poly6);
            z_inv = (ptr * step);
            phi = (ptr * k_1);
            rot[0] = (((((-0.75f * c_pi) + (1.5f * norm3a)) + (0.75f * total_weight)) - (0.75f * pos)) + (c_z / 4.0f));
            rot[1] = (((((-root_105 * root_3) / 70.0f) + ((root_105 * inv_sin_sq) / 70.0f)) - ((root_105 * z_xx) / 70.0f)) - ((root_105 * s_val) / 70.0f));
            rot[2] = ((((wt0 * b1) / 28.0f) - ((wt0 * wt2) / 28.0f)) + ((wt0 * dot_y) / 14.0f));
            rot[3] = ((((-3.0f / 28.0f) * radius) * a2) + ((radius * coef_max) / 28.0f));
            rot[4] = ((((wt0 * pi_val) / 14.0f) + ((wt0 * max_coef) / 28.0f)) - ((wt0 * r2) / 28.0f));
            rot[5] = (((((((root_105 * root_5) / 70.0f) + ((radius * ny) / 140.0f)) + ((radius * sh_len) / 140.0f)) - ((root_105 * inv_k_pi) / 70.0f)) - ((radius * q_diag) / 140.0f)) - ((radius * q1) / 140.0f));
            rot[6] = (((((-dist / 4.0f) - (1.5f * root_15)) + (0.75f * q4)) + (0.75f * r_35)) - (0.75f * base));
            rot[7] = ((((((root_105 * b2) * out_ptr) / 70.0f) - (((root_105 * sum) * band_l) / 70.0f)) - (((root_105 * rad) * norm_len) / 70.0f)) - (((root_105 * ch) * band_l) / 70.0f));
            rot[8] = ((((((a1 * sq_z) + (k_3 * sq_z)) + (sum * band_w)) + (k_pi_sqrt * c_x)) + (rad * c_x)) + (ch * band_w));
            rot[9] = (((((-dx * v_x) * band_w) / 42.0f) - ((((dx * cos_half) * c_x) * band_w) / 42.0f)) - (((dx * s7_yyy) * c_x) / 42.0f));
            rot[10] = ((((span * sq_z) * c_x) * band_w) / 7.0f);
            rot[11] = (((((-dx * zp) * band_w) / 42.0f) - ((((dx * ptr) * c_x) * band_w) / 42.0f)) - (((dx * l2) * c_x) / 42.0f));
            rot[12] = ((((((linear * band_w) + (sqrt_pi * c_x)) + (r_105 * sq_z)) - (s2_21 * sq_z)) - (wt1 * c_x)) - (b2 * band_w));
            rot[13] = ((((((root_105 * sum) * out_ptr) / 70.0f) + (((root_105 * k_pi_sqrt) * half_ang) / 70.0f)) - (((root_105 * linear) * band_l) / 70.0f)) + (((root_105 * ch) * out_ptr) / 70.0f));
            rot[14] = (((((((((-wt0 * total_weight) / 140.0f) + (((wt0 * half_ang) * t_val) / 35.0f)) - (((3.0f / 140.0f) * wt0) * pos)) + ((((2.0f / 35.0f) * wt0) * k_3) * band_l)) + ((wt0 * c_pi) / 140.0f)) - (((wt0 * half_ang) * sqrt35) / 35.0f)) + ((wt0 * c_z) / 140.0f)) - ((wt0 * norm3a) / 70.0f));
            rot[15] = ((((((((((-2.0f / 105.0f) * dx) * k_3) * band_w) - ((((2.0f / 105.0f) * dx) * pz) * c_x)) + ((dx * z_xx) / 210.0f)) - ((((2.0f / 105.0f) * dx) * a1) * band_w)) + ((dx * s_val) / 210.0f)) + ((dx * inv_sin_sq) / 70.0f)) + ((dx * root_3) / 210.0f));
            rot[16] = (((((half_ang * r3_f) - (0.75f * wt2)) + (((2.0f * out_ptr) * c_x) * band_w)) - (dot_y / 2.0f)) - (b1 / 4.0f));
            rot[17] = ((((k_2 * coef_max) / 28.0f) + ((k_2 * a2) / 28.0f)) - (((k_2 * w_2) * r3_f) / 7.0f));
            rot[18] = (((((-max_coef / 4.0f) + (((2.0f * band_l) * c_x) * band_w)) - (0.75f * r2)) + (norm_len * r3_f)) - (pi_val / 2.0f));
            rot[19] = (((((((((((k_2 * sh_len) / 140.0f) + ((((2.0f / 105.0f) * dx) * s2_21) * band_w)) - ((k_2 * q1) / 140.0f)) + (((k_2 * root_pi) * c_x) / 105.0f)) - ((k_2 * ny) / 420.0f)) - ((((2.0f / 105.0f) * dx) * r_105) * band_w)) + ((dx * inv_k_pi) / 210.0f)) - (((k_2 * sqrt_pi_val) * c_x) / 105.0f)) - ((dx * root_5) / 210.0f)) + ((k_2 * q_diag) / 420.0f));
            rot[20] = (((((((((((-2.0f / 35.0f) * wt0) * a1) * out_ptr) + ((wt0 * base) / 140.0f)) + ((wt0 * root_15) / 70.0f)) - ((wt0 * r_35) / 140.0f)) + (((wt0 * norm_len) * t_val) / 35.0f)) + (((3.0f / 140.0f) * wt0) * q4)) - (((wt0 * norm_len) * sqrt35) / 35.0f)) - ((wt0 * dist) / 140.0f));
            rot[21] = ((((((((((3.0f / 140.0f) * b0) * sq_c) + (((3.0f / 70.0f) * sq_s) * n_coefs)) - ((((3.0f / 70.0f) * b0) * py) * t_val)) + (((3.0f / 70.0f) * sq_s) * nx)) - (((3.0f / 140.0f) * b0) * scale_b)) - (((3.0f / 140.0f) * b0) * b_scale)) + (((3.0f / 140.0f) * b0) * offset)) + ((((b0 * dy) * sqrt35) * out_ptr) / 70.0f));
            rot[22] = ((((((((((2.0f / 35.0f) * span) * pz) * band_w) - ((span * order_sq) / 35.0f)) - ((span * l0) / 35.0f)) - ((span * root_2) / 35.0f)) - ((span * p3_0) / 35.0f)) - ((span * r0) / 35.0f)) - ((span * root_21) / 35.0f));
            rot[23] = ((((((root_7 * band_end) / 14.0f) - (((b0 * sqrt_3_pi) * r3_f) / 14.0f)) + ((root_7 * q3) / 14.0f)) + ((b0 * vec_y) / 28.0f)) + ((b0 * r_15) / 28.0f));
            rot[24] = (((-1.5f * sq_y) - (1.5f * stride)) + (r3_f * band_w));
            rot[25] = ((((((root_7 * sqrt_3) / 14.0f) + ((root_7 * sh_size) / 14.0f)) + ((b0 * sqrt_7) / 28.0f)) + ((b0 * yy3) / 28.0f)) - (((b0 * z_zz) * r3_f) / 14.0f));
            rot[26] = (((((((((((-span * r_21) / 35.0f) + ((span * diag) / 70.0f)) + ((span * inv_root_pi) / 35.0f)) - ((span * coef_num) / 70.0f)) + ((span * basis) / 70.0f)) - ((span * sqrt_5_pi) / 70.0f)) - ((span * sh_rot) / 35.0f)) + ((span * sqrt7_pi) / 35.0f)) + (((span * t_val) * band_w) / 35.0f)) - (((span * sqrt35) * band_w) / 35.0f));
            rot[27] = (((((((((((-b0 * dy) * t_val) * band_l) / 70.0f) - (((3.0f / 140.0f) * b0) * zz3)) + ((((3.0f / 70.0f) * b0) * r_5) * sqrt35)) - (((3.0f / 140.0f) * b0) * f_val)) - (((3.0f / 70.0f) * sq_s) * sqrt_21)) + (((3.0f / 140.0f) * b0) * coef_count)) + (((3.0f / 140.0f) * b0) * scale)) - (((3.0f / 70.0f) * sq_s) * zz5));
            rot[28] = (((((((((-wt0 * g_scale) / 70.0f) - (((wt0 * cos_half) * sqrt35) / 35.0f)) + ((wt0 * r_2) / 140.0f)) - (((3.0f / 140.0f) * wt0) * poly0)) + (((wt0 * cos_half) * t_val) / 35.0f)) + ((wt0 * k_0) / 140.0f)) + ((((2.0f / 35.0f) * wt0) * rad) * band_l)) - ((wt0 * inv_sqrt_pi) / 140.0f));
            rot[29] = ((((((((dx * sqrt_105) / 70.0f) - ((((2.0f / 105.0f) * dx) * pz) * sq_z)) - ((((2.0f / 105.0f) * dx) * rad) * band_w)) + ((dx * px) / 210.0f)) + ((dx * sh_out) / 210.0f)) - ((((2.0f / 105.0f) * dx) * k_pi_sqrt) * band_w)) + ((dx * pi_sqrt) / 210.0f));
            rot[30] = ((((((2.0f * s7_yyy) * band_w) - (0.75f * sqrt_5)) - (r_3 / 2.0f)) - (s105_7 / 4.0f)) + (cos_half * r3_f));
            rot[31] = ((((k_2 * s7_y_xx) / 28.0f) + ((k_2 * w_0) / 28.0f)) - (((k_2 * zz3_s) * r3_f) / 7.0f));
            rot[32] = (((((-theta / 2.0f) + (ptr * r3_f)) - (0.75f * rot_mat)) - (rt_pi / 4.0f)) + ((2.0f * l2) * band_w));
            rot[33] = ((((((((((((-k_2 * sqrt_pi_val) * sq_z) / 105.0f) - ((k_2 * s7_pi) / 420.0f)) + ((((2.0f / 105.0f) * dx) * wt1) * band_w)) - ((k_2 * q2) / 140.0f)) - ((dx * norm0) / 210.0f)) + ((k_2 * k_4) / 420.0f)) - ((((2.0f / 105.0f) * dx) * sqrt_pi) * band_w)) + ((k_2 * dz) / 140.0f)) + ((dx * sqrt105) / 210.0f)) + (((k_2 * root_pi) * sq_z) / 105.0f));
            rot[34] = (((((((((wt0 * row) / 70.0f) - (((wt0 * ptr) * sqrt35) / 35.0f)) - ((wt0 * l1) / 140.0f)) + (((3.0f / 140.0f) * wt0) * quad_z)) + ((wt0 * z_inv) / 140.0f)) + (((wt0 * ptr) * t_val) / 35.0f)) - ((wt0 * phi) / 140.0f)) - ((((2.0f / 35.0f) * wt0) * k_pi_sqrt) * out_ptr));
            rot[35] = (((((((q0 * sq_c) / 140.0f) - ((q0 * offset) / 140.0f)) + ((q0 * b_scale) / 140.0f)) + ((root_105 * nx) / 70.0f)) - ((root_105 * n_coefs) / 70.0f)) - ((q0 * scale_b) / 140.0f));
            rot[36] = (((((order_sq + l0) + root_2) - p3_0) - root_21) - r0);
            rot[37] = (((((q0 * r_15) / 84.0f) - ((q0 * vec_y) / 84.0f)) - ((dx * band_end) / 42.0f)) + ((dx * q3) / 42.0f));
            rot[38] = (((span * stride) / 14.0f) - ((span * sq_y) / 14.0f));
            rot[39] = (((((-dx * sh_size) / 42.0f) + ((dx * sqrt_3) / 42.0f)) - ((q0 * sqrt_7) / 84.0f)) + ((q0 * yy3) / 84.0f));
            rot[40] = ((((((((-sqrt_5_pi / 2.0f) + (basis / 2.0f)) - (diag / 2.0f)) + (coef_num / 2.0f)) - inv_root_pi) - r_21) + sh_rot) + sqrt7_pi);
            rot[41] = (((((((-q0 * coef_count) / 140.0f) + ((q0 * zz3) / 140.0f)) + ((q0 * scale) / 140.0f)) + ((root_105 * sqrt_21) / 70.0f)) - ((q0 * f_val) / 140.0f)) - ((root_105 * zz5) / 70.0f));
            rot[42] = (((((0.75f * poly0) - (0.75f * inv_sqrt_pi)) - (1.5f * g_scale)) + (0.75f * r_2)) - (k_0 / 4.0f));
            rot[43] = (((((root_105 * px) / 70.0f) + ((root_105 * sh_out) / 70.0f)) - ((root_105 * sqrt_105) / 70.0f)) + ((root_105 * pi_sqrt) / 70.0f));
            rot[44] = ((((-wt0 * r_3) / 14.0f) + ((wt0 * sqrt_5) / 28.0f)) - ((wt0 * s105_7) / 28.0f));
            rot[45] = (((-radius * w_0) / 28.0f) + (((3.0f / 28.0f) * radius) * s7_y_xx));
            rot[46] = ((((-wt0 * theta) / 14.0f) - ((wt0 * rt_pi) / 28.0f)) + ((wt0 * rot_mat) / 28.0f));
            rot[47] = (((((((root_105 * sqrt105) / 70.0f) + ((radius * q2) / 140.0f)) - ((radius * dz) / 140.0f)) - ((radius * s7_pi) / 140.0f)) + ((radius * k_4) / 140.0f)) - ((root_105 * norm0) / 70.0f));
            rot[48] = (((((-0.75f * phi) + (0.75f * z_inv)) - (0.75f * quad_z)) + (1.5f * row)) + (l1 / 4.0f));
            SH_MATH_UTILITY::simp_mat_mul(7, rot, &in[9], &out[9]);
        }
    }

    return out;
}

void SH_MATH_UTILITY::simp_mat_mul(unsigned long dim, float const * mat, float const * in, float * out)
{
    for (unsigned long row = 0; row < dim; ++row)
    {
        out[row] = mat[row * dim] * in[0];
        for (unsigned long col = 1; col < dim; ++col)
        {
            out[row] += mat[row * dim + col] * in[col];
        }
    }
}

float * sh_rotate_z(float * out, unsigned long order, float angle_in, float const * in)
{
    unsigned long local_order = order;
    float angle = angle_in;
    float c = cosf(angle);
    float s = sinf(angle);
    float rot[49];

    rot[0] = c;
    rot[1] = 0.0f;
    rot[2] = s;
    rot[3] = 0.0f;
    rot[4] = 1.0f;
    rot[5] = 0.0f;
    rot[6] = -s;
    rot[7] = 0.0f;
    rot[8] = c;

    out[0] = in[0];
    SH_MATH_UTILITY::simp_mat_mul(3, rot, &in[1], &out[1]);

    if (local_order > 2)
    {
        int pos;
        for (pos = 0; pos < 25; ++pos)
        {
            rot[pos] = 0.0f;
        }
        float cos_a = sinf(angle);
        float sin_sq = cos_a * cos_a;
        float s_2 = cosf(angle);
        float pi_val = s_2 * s_2;
        float zp = -sin_sq + pi_val;
        float cos2 = (2.0f * s_2) * cos_a;
        rot[0] = zp;
        rot[4] = cos2;
        rot[6] = s_2;
        rot[8] = cos_a;
        rot[12] = 1.0f;
        rot[16] = -cos_a;
        rot[18] = s_2;
        rot[20] = -cos2;
        rot[24] = zp;
        SH_MATH_UTILITY::simp_mat_mul(5, rot, &in[4], &out[4]);

        if (local_order > 3)
        {
            int j;
            for (j = 0; j < 49; ++j)
            {
                rot[j] = 0.0f;
            }
            float c_x = cosf(angle);
            float sin_sq = c_x * c_x;
            float pi_val = sinf(angle);
            float s_2 = pi_val * pi_val;
            float diff_xy = (sin_sq * c_x) - ((3.0f * c_x) * s_2);
            float zp = ((3.0f * pi_val) * sin_sq) - (s_2 * pi_val);
            float c3 = -s_2 + sin_sq;
            float cos2 = (2.0f * c_x) * pi_val;
            rot[0] = diff_xy;
            rot[6] = zp;
            rot[8] = c3;
            rot[12] = cos2;
            rot[16] = c_x;
            rot[18] = pi_val;
            rot[24] = 1.0f;
            rot[30] = -pi_val;
            rot[32] = c_x;
            rot[36] = -cos2;
            rot[40] = c3;
            rot[42] = -zp;
            rot[48] = diff_xy;
            SH_MATH_UTILITY::simp_mat_mul(7, rot, &in[9], &out[9]);
        }
    }

    return out;
}

float * sh_scale(float * out, unsigned long order, float const * in, float scale)
{
    unsigned long i;
    float s = scale;
    unsigned long total = order * order;
    for (i = 0; i < total; ++i)
    {
        out[i] = s * in[i];
    }
    return out;
}

float * sh_add(float * out, unsigned long order, float const * a, float const * b)
{
    unsigned long i;
    unsigned long total = order * order;
    for (i = 0; i < total; ++i)
    {
        out[i] = a[i] + b[i];
    }
    return out;
}

float * sh_scale_add(float * out, unsigned long order, float const * a, float scale, float const * b)
{
    unsigned long i;
    unsigned long total = order * order;
    for (i = 0; i < total; ++i)
    {
        out[i] = (a[i] * scale) + b[i];
    }
    return out;
}

float sh_dot(unsigned long order, float const * a, float const * b)
{
    unsigned long i;
    float acc = a[0] * b[0];
    unsigned long total = order * order;
    for (i = 1; i < total; ++i)
    {
        acc += a[i] * b[i];
    }
    return acc;
}

float sh_dot_order3(float const * a, float const * b)
{
    assert_tag_debug_untracked_jul_11_2011(554, false);
    float result = 0.0f;
    return result;
}

bool sh_eval_directional_light(unsigned long order, vector3d const * dir, float r, float g, float b, float * out_r, float * out_g, float * out_b)
{
    unsigned long i;
    float sh_size[16];
    sh_eval_direction(sh_size, order, dir);
    float wt = 3.1415929794311523f / SH_MATH_UTILITY::cos_wt_int(order);
    unsigned long coef_total = order;
    float c_g = wt * r;
    for (i = 0; i < coef_total * coef_total; ++i)
    {
        out_r[i] = sh_size[i] * c_g;
    }
    if (out_g != NULL)
    {
        float weight_sum = wt * g;
        for (i = 0; i < coef_total * coef_total; ++i)
        {
            out_g[i] = sh_size[i] * weight_sum;
        }
    }
    if (out_b != NULL)
    {
        float r_scale = wt * b;
        for (i = 0; i < coef_total * coef_total; ++i)
        {
            out_b[i] = sh_size[i] * r_scale;
        }
    }
    return true;
}

float SH_MATH_UTILITY::cos_wt_int(unsigned long order)
{
    float c0 = 0.25f;
    float c1 = 0.5f;
    float w2 = 0.3125f;
    float total = c0 + c1;
    if (order > 2)
    {
        total += w2;
    }
    return total;
}

bool sh_eval_spherical_light(unsigned long order, vector3d const * dir, float angle, float r, float g, float b, float * out_r, float * out_g, float * out_b)
{
    float norm_len = sqrtf(((dir->i * dir->i) + (dir->j * dir->j)) + (dir->k * dir->k));
    if (norm_len > angle)
    {
        unsigned long m;
        float wt;
        float theta = (norm_len <= angle) ? k_half_pi : asinf(angle / norm_len);
        vector3d y_z;
        y_z.i = dir->i / norm_len;
        y_z.j = dir->j / norm_len;
        y_z.k = dir->k / norm_len;
        wt = 1.0f;
        SH_MATH_UTILITY::matrix4x4 basis;
        basis.m[2][0] = y_z.i;
        basis.m[2][1] = y_z.j;
        basis.m[2][2] = y_z.k;
        vector3d sky_c;
        float coef_m;
        float dot_z;
        vector3d c_x;
        set_real_vector3d(&c_x, 1.0f, 0.0f, 0.0f);
        set_real_vector3d(&sky_c, 0.0f, 1.0f, 0.0f);
        coef_m = dot_product3d(&c_x, &y_z);
        dot_z = dot_product3d(&sky_c, &y_z);
        if (fabs(coef_m) < fabs(dot_z))
        {
            cross_product3d(&y_z, &c_x, &sky_c);
            scale_vector3d(&sky_c, 1.0f / magnitude3d(&sky_c), &sky_c);
            cross_product3d(&sky_c, &y_z, &c_x);
        }
        else
        {
            cross_product3d(&sky_c, &y_z, &sky_c);
            scale_vector3d(&sky_c, 1.0f / magnitude3d(&sky_c), &sky_c);
            cross_product3d(&sky_c, &y_z, &c_x);
        }
        basis.m[0][0] = c_x.i;
        basis.m[0][1] = c_x.j;
        basis.m[0][2] = c_x.k;
        basis.m[1][0] = sky_c.i;
        basis.m[1][1] = sky_c.j;
        basis.m[1][2] = sky_c.k;
        unsigned long order_count;
        float rot_sh[16];
        SH_MATH_UTILITY::build_light_rot_vec(order, &basis, rot_sh);
        float cap[4];
        SH_MATH_UTILITY::compute_cap_int(order, theta, cap);
        order_count = order;
        unsigned long l0;
        for (l0 = 0; l0 < order_count; ++l0)
        {
            unsigned long band_count = (l0 << 1) + 1;
            unsigned long coef_total = l0 * l0;
            float scale_factor = (cap[l0] * r) * wt;
            for (m = 0; m < band_count; ++m)
            {
                out_r[coef_total + m] = rot_sh[coef_total + m] * scale_factor;
            }
        }
        if (out_g != NULL)
        {
            for (l0 = 0; l0 < order_count; ++l0)
            {
                unsigned long band_count = (l0 << 1) + 1;
                unsigned long coef_total = l0 * l0;
                float scale_factor = (cap[l0] * g) * wt;
                for (m = 0; m < band_count; ++m)
                {
                    out_g[coef_total + m] = rot_sh[coef_total + m] * scale_factor;
                }
            }
        }
        if (out_b != NULL)
        {
            for (l0 = 0; l0 < order_count; ++l0)
            {
                unsigned long band_count = (l0 << 1) + 1;
                unsigned long coef_total = l0 * l0;
                float scale_factor = (cap[l0] * b) * wt;
                for (m = 0; m < band_count; ++m)
                {
                    out_b[coef_total + m] = rot_sh[coef_total + m] * scale_factor;
                }
            }
        }
        return true;
    }
    else
    {
        return false;
    }
}

void SH_MATH_UTILITY::compute_cap_int(unsigned long order, float angle, float * out)
{
    float s7_pi = sqrtf(3.1415929794311523f);
    float cos_a = cosf(angle);
    float rt_pi = s7_pi * cos_a;
    float sqrt_3 = sqrtf(3.0f);
    float sin_a = sinf(angle);
    float s_sq = sin_a * sin_a;

    out[0] = -rt_pi + s7_pi;
    out[1] = ((sqrt_3 * s7_pi) * s_sq) / 2.0f;
    if (order > 2)
    {
        float sqrt_5 = sqrtf(5.0f);
        float cos_sq = cos_a * cos_a;
        out[2] = (((-sqrt_5 * s7_pi) * cos_a) * (cos_sq - 1.0f)) / 2.0f;
        if (order > 3)
        {
            float sqrt7 = sqrtf(7.0f);
            float sqrt_7_pi = sqrt7 * s7_pi;
            float c_quad = cos_sq * cos_sq;
            out[3] = (((-0.625f * sqrt_7_pi) * c_quad) + ((0.75f * sqrt_7_pi) * cos_sq)) - (sqrt_7_pi / 8.0f);
        }
    }
}

void SH_MATH_UTILITY::build_light_rot_vec(unsigned long order, matrix4x4 const * mat, float * out)
{
    float * ptr;
    float dir_x = mat->m[2][0];
    float dir_y = mat->m[2][1];
    float dir_z = mat->m[2][2];
    out[0] = 1.0f;
    ptr = &out[1];
    ptr[0] = -dir_y;
    ptr[1] = dir_z;
    ptr[2] = -dir_x;
    if (order > 2)
    {
        ptr = &out[4];
        float result = sqrtf(15.0f);
        float rt5 = sqrtf(5.0f);
        float intensity = result * rt5;
        float norm1 = dir_x * dir_x;
        float s_sq = dir_z * dir_z;
        float base = dir_y * dir_y;
        ptr[0] = ((intensity * dir_x) * dir_y) / 5.0f;
        ptr[1] = ((-intensity * dir_y) * dir_z) / 5.0f;
        ptr[2] = ((-norm1 / 2.0f) + s_sq) - (base / 2.0f);
        ptr[3] = ((-intensity * dir_x) * dir_z) / 5.0f;
        ptr[4] = ((intensity * norm1) / 10.0f) - ((intensity * base) / 10.0f);
        if (order > 3)
        {
            ptr = &out[9];
            float sqrt5 = sqrtf(2.0f);
            float rt_pi;
            float norm3a;
            float z_term;
            float s7_pi;
            float s2_35 = sqrtf(35.0f);
            float base = sqrt5 * s2_35;
            float r_15 = sqrtf(7.0f);
            float cos_angle = r_15 * dir_y;
            float step = dir_x * dir_x;
            float res = cos_angle * step;
            float col = dir_y * dir_y;
            float s_sq = (r_15 * col) * dir_y;
            float max_coef = sqrtf(105.0f);
            norm3a = max_coef * r_15;
            rt_pi = sqrtf(21.0f);
            float cap_int = sqrt5 * rt_pi;
            float r_105 = dir_z * dir_z;
            z_term = dir_z * col;
            float r_7 = dir_z * step;
            float p3_0 = r_15 * dir_x;
            float offset = p3_0 * col;
            s7_pi = (r_15 * step) * dir_x;
            ptr[0] = ((-3.0f / 28.0f) * base) * res + ((base * s_sq) / 28.0f);
            ptr[1] = (((norm3a * dir_x) * dir_y) * dir_z) / 7.0f;
            ptr[2] = (((cap_int * s_sq) / 28.0f) + ((cap_int * res) / 28.0f)) - (((cap_int * cos_angle) * r_105) / 7.0f);
            ptr[3] = ((-1.5f * z_term) - (1.5f * r_7)) + (r_105 * dir_z);
            ptr[4] = (((cap_int * offset) / 28.0f) + ((cap_int * s7_pi) / 28.0f)) - (((cap_int * p3_0) * r_105) / 7.0f);
            ptr[5] = ((norm3a * r_7) / 14.0f) - ((norm3a * z_term) / 14.0f);
            ptr[6] = ((-base * s7_pi) / 28.0f) + ((3.0f / 28.0f) * base) * offset;
        }
    }
}

bool sh_eval_cone_light(unsigned long order, vector3d const * dir, float angle, float r, float g, float b, float * out_r, float * out_g, float * out_b)
{
    if (angle < k_real_epsilon)
    {
        return sh_eval_directional_light(order, dir, r, g, b, out_r, out_g, out_b);
    }
    else
    {
        unsigned long m;
        vector3d sky_c;
        float theta = angle;
        float sin_angle = (theta > k_half_pi) ? k_half_pi : theta;
        float coef_m = 1.0f / (sinf(sin_angle) * sinf(sin_angle));
        SH_MATH_UTILITY::matrix4x4 basis;
        basis.m[2][0] = dir->i;
        basis.m[2][1] = dir->j;
        basis.m[2][2] = dir->k;
        float forward;
        float norm_len;
        vector3d axis_z;
        set_real_vector3d(&axis_z, 1.0f, 0.0f, 0.0f);
        set_real_vector3d(&sky_c, 0.0f, 1.0f, 0.0f);
        forward = dot_product3d(&axis_z, dir);
        norm_len = dot_product3d(&sky_c, dir);
        if (fabs(forward) < fabs(norm_len))
        {
            cross_product3d(dir, &axis_z, &sky_c);
            scale_vector3d(&sky_c, 1.0f / magnitude3d(&sky_c), &sky_c);
            cross_product3d(&sky_c, dir, &axis_z);
        }
        else
        {
            cross_product3d(dir, &sky_c, &sky_c);
            scale_vector3d(&sky_c, 1.0f / magnitude3d(&sky_c), &sky_c);
            cross_product3d(&sky_c, dir, &axis_z);
        }
        basis.m[0][0] = axis_z.i;
        basis.m[0][1] = axis_z.j;
        basis.m[0][2] = axis_z.k;
        basis.m[1][0] = sky_c.i;
        basis.m[1][1] = sky_c.j;
        basis.m[1][2] = sky_c.k;
        unsigned long order_count;
        float rot_sh[16];
        SH_MATH_UTILITY::build_light_rot_vec(order, &basis, rot_sh);
        float cap[4];
        SH_MATH_UTILITY::compute_cap_int(order, theta, cap);
        order_count = order;
        unsigned long l0;
        for (l0 = 0; l0 < order_count; ++l0)
        {
            unsigned long band_count = (l0 << 1) + 1;
            unsigned long coef_total = l0 * l0;
            float scale_factor = (cap[l0] * r) * coef_m;
            for (m = 0; m < band_count; ++m)
            {
                out_r[coef_total + m] = rot_sh[coef_total + m] * scale_factor;
            }
        }
        if (out_g != NULL)
        {
            for (l0 = 0; l0 < order_count; ++l0)
            {
                unsigned long band_count = (l0 << 1) + 1;
                unsigned long coef_total = l0 * l0;
                float scale_factor = (cap[l0] * g) * coef_m;
                for (m = 0; m < band_count; ++m)
                {
                    out_g[coef_total + m] = rot_sh[coef_total + m] * scale_factor;
                }
            }
        }
        if (out_b != NULL)
        {
            for (l0 = 0; l0 < order_count; ++l0)
            {
                unsigned long band_count = (l0 << 1) + 1;
                unsigned long coef_total = l0 * l0;
                float scale_factor = (cap[l0] * b) * coef_m;
                for (m = 0; m < band_count; ++m)
                {
                    out_b[coef_total + m] = rot_sh[coef_total + m] * scale_factor;
                }
            }
        }
    }
    return true;
}

bool sh_eval_hemisphere_light(unsigned long order, vector3d const * dir, rgb_color sky, rgb_color ground, float * out_r, float * out_g, float * out_b)
{
    unsigned long m;
    vector3d sky_c;
    float theta;
    float wt = 1.5f;
    SH_MATH_UTILITY::matrix4x4 basis;
    basis.m[2][0] = dir->i;
    basis.m[2][1] = dir->j;
    basis.m[2][2] = dir->k;
    float forward;
    float norm_len;
    vector3d axis_z;
    set_real_vector3d(&axis_z, 1.0f, 0.0f, 0.0f);
    set_real_vector3d(&sky_c, 0.0f, 1.0f, 0.0f);
    forward = dot_product3d(&axis_z, dir);
    norm_len = dot_product3d(&sky_c, dir);
    if (fabs(forward) < fabs(norm_len))
    {
        cross_product3d(dir, &axis_z, &sky_c);
        scale_vector3d(&sky_c, 1.0f / magnitude3d(&sky_c), &sky_c);
        cross_product3d(&sky_c, dir, &axis_z);
    }
    else
    {
        cross_product3d(dir, &sky_c, &sky_c);
        scale_vector3d(&sky_c, 1.0f / magnitude3d(&sky_c), &sky_c);
        cross_product3d(&sky_c, dir, &axis_z);
    }
    basis.m[0][0] = axis_z.i;
    basis.m[0][1] = axis_z.j;
    basis.m[0][2] = axis_z.k;
    basis.m[1][0] = sky_c.i;
    basis.m[1][1] = sky_c.j;
    basis.m[1][2] = sky_c.k;
    unsigned long order_count;
    float rot_sh[16];
    SH_MATH_UTILITY::build_light_rot_vec(2, &basis, rot_sh);
    order_count = order;
    unsigned long l0;
    float c_dc;
    float scale[2];
    c_dc = sky.red;
    theta = (sky.red + ground.red) * 0.5f;
    scale[0] = (theta * 2.0f) * sqrtf(k_pi);
    scale[1] = ((c_dc - theta) * 2.0f) * sqrtf(1.0471975803375244f);
    for (l0 = 0; l0 < 2; ++l0)
    {
        unsigned long band_count = (l0 << 1) + 1;
        unsigned long coef_total = l0 * l0;
        float scale_factor = scale[l0] * wt;
        for (m = 0; m < band_count; ++m)
        {
            out_r[coef_total + m] = rot_sh[coef_total + m] * scale_factor;
        }
    }
    for ( ; l0 < order_count; ++l0)
    {
        unsigned long band_count = (l0 << 1) + 1;
        unsigned long coef_total = l0 * l0;
        for (m = 0; m < band_count; ++m)
        {
            out_r[coef_total + m] = 0.0f;
        }
    }
    if (out_g != NULL)
    {
        c_dc = sky.green;
        theta = (sky.green + ground.green) * 0.5f;
        scale[0] = (theta * 2.0f) * sqrtf(k_pi);
        scale[1] = ((c_dc - theta) * 2.0f) * sqrtf(1.0471975803375244f);
        for (l0 = 0; l0 < 2; ++l0)
        {
            unsigned long band_count = (l0 << 1) + 1;
            unsigned long coef_total = l0 * l0;
            float scale_factor = scale[l0] * wt;
            for (m = 0; m < band_count; ++m)
            {
                out_g[coef_total + m] = rot_sh[coef_total + m] * scale_factor;
            }
        }
        for ( ; l0 < order_count; ++l0)
        {
            unsigned long band_count = (l0 << 1) + 1;
            unsigned long coef_total = l0 * l0;
            for (m = 0; m < band_count; ++m)
            {
                out_g[coef_total + m] = 0.0f;
            }
        }
    }
    if (out_b != NULL)
    {
        c_dc = sky.blue;
        theta = (sky.blue + ground.blue) * 0.5f;
        scale[0] = (theta * 2.0f) * sqrtf(k_pi);
        scale[1] = ((c_dc - theta) * 2.0f) * sqrtf(1.0471975803375244f);
        for (l0 = 0; l0 < 2; ++l0)
        {
            unsigned long band_count = (l0 << 1) + 1;
            unsigned long coef_total = l0 * l0;
            float scale_factor = scale[l0] * wt;
            for (m = 0; m < band_count; ++m)
            {
                out_b[coef_total + m] = rot_sh[coef_total + m] * scale_factor;
            }
        }
        for ( ; l0 < order_count; ++l0)
        {
            unsigned long band_count = (l0 << 1) + 1;
            unsigned long coef_total = l0 * l0;
            for (m = 0; m < band_count; ++m)
            {
                out_b[coef_total + m] = 0.0f;
            }
        }
    }
    return true;
}

float ravi_order_3(vector3d const * dir, float * sh)
{
    float c0;
    float y_z;
    float x = dir->i;
    float y = dir->j;
    float z = dir->k;
    float r_105 = sh[0];
    float const_2 = ((-x * sh[3]) - (y * sh[1])) + (z * sh[2]);
    float offset = x * y;
    float dot_z = y * z;
    float k_4 = x * z;
    float r_35 = (x * x) - (y * y);
    float base = ((3.0f * z) * z) - 1.0f;
    float b0 = ((offset * sh[4]) - (dot_z * sh[5])) - (k_4 * sh[7]);
    float sh_diag = base * sh[6];
    float dc = r_35 * sh[8];
    c0 = 0.2820949852466583f;
    float c_lin = 0.32573527097702026f;
    y_z = 0.2731369137763977f;
    float dot_y = 0.0788479745388031f;
    float k_lin = 0.13656845688819885f;
    return (((((c0 * r_105) + (c_lin * const_2)) + (y_z * b0)) + (dot_y * sh_diag)) + (k_lin * dc));
}

float sh_reconstruct_order_3(vector3d const * dir, float * sh)
{
    float c0;
    float y_z;
    float x = dir->i;
    float y = dir->j;
    float z = dir->k;
    float r_105 = sh[0];
    float const_2 = ((-x * sh[3]) - (y * sh[1])) + (z * sh[2]);
    float offset = x * y;
    float dot_z = y * z;
    float k_4 = x * z;
    float r_35 = (x * x) - (y * y);
    float base = ((3.0f * z) * z) - 1.0f;
    float b0 = ((offset * sh[4]) - (dot_z * sh[5])) - (k_4 * sh[7]);
    float sh_diag = base * sh[6];
    float dc = r_35 * sh[8];
    c0 = 0.0897936150431633f;
    float c_lin = 0.15552714467048645f;
    y_z = 0.34776878356933594f;
    float dot_y = 0.10039237886667252f;
    float k_lin = 0.17388439178466797f;
    return (((((c0 * r_105) + (c_lin * const_2)) + (y_z * b0)) + (dot_y * sh_diag)) + (k_lin * dc));
}

float ravi_order_1(float * sh)
{
    float k0 = 0.2820949852466583f;
    return k0 * sh[0];
}
