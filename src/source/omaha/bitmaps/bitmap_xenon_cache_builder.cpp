/* ---------- headers */

#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\bitmaps\\bitmap_xenon_cache_builder.cpp"

#include <xtl.h>
#include <xgraphics.h>
#include <math.h>

#include "omaha\cseries\cseries.h"
#include "core\corelib\cseries\cseries_macros.h"
#include "core\corelib\cseries\cseries_asserts.h"
#include "core\corelib\cseries\cseries_events.h"
#include "omaha\cseries\cseries_strings.h"
#include "omaha\math\color_math.h"
#include "omaha\bitmaps\bitmaps.h"
#include "omaha\bitmaps\bitmap_xenon_cache_builder.h"
#include "omaha\bitmaps\s3tc\s3tc.h"

/* ---------- constants */

/* ---------- definitions */

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

void const * bitmap_xenon_get_mipmap_buffer(void * texture_header, int mip_level, int slice)
{
    D3DBaseTexture * texture = (D3DBaseTexture *)texture_header;
    int const shift = 12;
    int mip_offset = XGGetMipLevelOffset(texture, slice, mip_level);
    if (mip_level == 0 || texture->Format.MipAddress == 0)
    {
        mip_offset += texture->Format.BaseAddress << shift;
    }
    else
    {
        mip_offset += texture->Format.MipAddress << shift;
    }
    return GPU_CONVERT_CPU_TO_CPU_CACHED_READONLY_ADDRESS((void *)mip_offset);
}

union argb_color bitmap_2d_xenon_get_real_pixel(
    struct bitmap_data const * bitmap,
    void * bitmap_hardware_format,
    union real_point2d const * point,
    long face_or_slice,
    long mipmap_index,
    bool clamp)
{
    assert_tag_debug_untracked_jul_11_2011(125, bitmap && point);
    vassert_tag_debug_untracked_jul_11_2011(126, valid_real_point2d(point), c_string_builder("%s: assert_valid_real_point2d(%f, %f)", "point", point->x, point->y));
    assert_tag_debug_untracked_jul_11_2011(127, bitmap_hardware_format);
    assert_tag_debug_untracked_jul_11_2011(129, TEST_BIT(bitmap->more_flags, _bitmap_xenon_pitch_bit));
    assert_tag_debug_untracked_jul_11_2011(130, TEST_BIT(bitmap->more_flags, _bitmap_xenon_byte_order_bit));

    argb_color color_out = { 1.0f, 0.0f, 0.0f, 0.0f };

    if (bitmap->type == _bitmap_type_3d)
    {
        static volatile long category = -1;
        s_event_properties properties = { _event_error, 0, category };
        c_event_wrapper event_wrapper(&properties);
        if (event_query(&properties))
        {
            long event_id = event_wrapper.process("bitmaps: attempting to sample from 3D bitmap (type %d)", bitmap->type);
            if (properties.category_index == -1)
            {
                event_store_category(event_id, &category);
            }
        }
        goto exit;
    }
    if (bitmap->type == _bitmap_type_2d && face_or_slice != 0)
    {
        goto exit;
    }
    else if (bitmap->type == _bitmap_type_cube_map && (face_or_slice < 0 || face_or_slice >= 6))
    {
        goto exit;
    }
    else if (bitmap->type == _bitmap_type_array && (face_or_slice < 0 || face_or_slice >= bitmap->depth))
    {
        goto exit;
    }

    D3DBaseTexture * tex_handle = (D3DBaseTexture *)bitmap_hardware_format;
    if (tex_handle->Format.BaseAddress == 0 && tex_handle->Format.MipAddress == 0)
    {
        goto exit;
    }

    long min_mip_idx = tex_handle->Format.MinMipLevel;
    long mip_end = tex_handle->Format.MaxMipLevel;
    mipmap_index = MIN(MAX(mipmap_index, min_mip_idx), mip_end);
    assert_tag_debug_untracked_jul_11_2011(167, mipmap_index >= 0);

    long scaled_w = MAX(bitmap->width >> mipmap_index, 1);
    long tex_height = MAX(bitmap->height >> mipmap_index, 1);

    long x = (long)floor(point->x * (real)scaled_w);
    long texel_row = (long)floor(point->y * (real)tex_height);

    if (clamp)
    {
        x = MIN(MAX(x, 0), scaled_w - 1);
        texel_row = MIN(MAX(texel_row, 0), tex_height - 1);
    }
    else
    {
        x -= (long)(floor((real)x / (real)scaled_w) * (real)scaled_w);
        texel_row -= (long)(floor((real)texel_row / (real)tex_height) * (real)tex_height);
    }

    XGTEXTURE_DESC xg_surface_desc;
    XGGetTextureDesc(tex_handle, mipmap_index, &xg_surface_desc);
    void const * level_bytes = bitmap_xenon_get_mipmap_buffer(tex_handle, mipmap_index, face_or_slice);
    DWORD format_gpu = XGGetGpuFormat(xg_surface_desc.Format);
    UINT block_width;
    UINT block_height;
    XGGetBlockDimensions(format_gpu, &block_width, &block_height);

    long byte_offset_in_mip;
    if (TEST_BIT(bitmap->more_flags, _bitmap_xenon_tiled_bit))
    {
        UINT mip_tail_base_level = XGIsPackedTexture(tex_handle)
            ? XGGetMipTailBaseLevel(bitmap->width, bitmap->height, XGIsBorderTexture(tex_handle))
            : -1;
        if (mip_tail_base_level <= (UINT)mipmap_index)
        {
            XGMIPTAIL_DESC mip_tail_info;
            XGGetMipTailDesc(tex_handle, &mip_tail_info);
            UINT tail_offset = XGGetMipTailLevelOffset(
                bitmap->width,
                bitmap->height,
                bitmap->depth,
                mipmap_index,
                format_gpu,
                TRUE,
                XGIsBorderTexture(tex_handle));
            level_bytes = (unsigned char const *)level_bytes - tail_offset;
            UINT tail_x = (tail_offset / mip_tail_info.BytesPerBlock) % mip_tail_info.WidthInBlocks;
            UINT tail_y = (tail_offset / mip_tail_info.BytesPerBlock) / mip_tail_info.WidthInBlocks;
            UINT block_u = (UINT)x / block_width;
            UINT blk_coord_y = (UINT)texel_row / block_height;
            UINT tiled_disp = XGAddress2DTiledOffset(
                tail_x + block_u,
                tail_y + blk_coord_y,
                mip_tail_info.RowPitch / mip_tail_info.BytesPerBlock,
                xg_surface_desc.BytesPerBlock);
            byte_offset_in_mip = tiled_disp * xg_surface_desc.BytesPerBlock;
        }
        else
        {
            UINT block_u = (UINT)x / block_width;
            UINT blk_coord_y = (UINT)texel_row / block_height;
            UINT tiled_disp = XGAddress2DTiledOffset(
                block_u,
                blk_coord_y,
                xg_surface_desc.RowPitch / xg_surface_desc.BytesPerBlock,
                xg_surface_desc.BytesPerBlock);
            byte_offset_in_mip = tiled_disp * xg_surface_desc.BytesPerBlock;
        }
    }
    else
    {
        UINT mip_tail_base_level = XGIsPackedTexture(tex_handle)
            ? XGGetMipTailBaseLevel(bitmap->width, bitmap->height, XGIsBorderTexture(tex_handle))
            : -1;
        if (mip_tail_base_level <= (UINT)mipmap_index)
        {
            XGMIPTAIL_DESC mip_tail_info;
            XGGetMipTailDesc(tex_handle, &mip_tail_info);
            UINT tail_offset = XGGetMipTailLevelOffset(
                bitmap->width,
                bitmap->height,
                bitmap->depth,
                mipmap_index,
                format_gpu,
                TRUE,
                XGIsBorderTexture(tex_handle));
            level_bytes = (unsigned char const *)level_bytes - tail_offset;
            UINT tail_x = (tail_offset / mip_tail_info.BytesPerBlock) % mip_tail_info.WidthInBlocks;
            UINT tail_y = (tail_offset / mip_tail_info.BytesPerBlock) / mip_tail_info.WidthInBlocks;
            UINT block_u = (UINT)x / block_width;
            UINT blk_coord_y = (UINT)texel_row / block_height;
            byte_offset_in_mip = xg_surface_desc.RowPitch * (tail_y + blk_coord_y) + (tail_x + block_u) * xg_surface_desc.BytesPerBlock;
        }
        else
        {
            UINT block_u = (UINT)x / block_width;
            UINT blk_coord_y = (UINT)texel_row / block_height;
            byte_offset_in_mip = xg_surface_desc.RowPitch * blk_coord_y + block_u * xg_surface_desc.BytesPerBlock;
        }
    }

    void const * pixel_address = (unsigned char const *)level_bytes + byte_offset_in_mip;

    switch (bitmap->format)
    {
        case _bitmap_format_a8:
        {
            unsigned char value = *(unsigned char const *)pixel_address;
            color_out.red = 0.0f;
            color_out.green = 0.0f;
            color_out.blue = 0.0f;
            color_out.alpha = (real)value / 255.0f;
        }
        break;

        case _bitmap_format_y8:
        {
            unsigned char value = *(unsigned char const *)pixel_address;
            color_out.red = (real)value / 255.0f;
            color_out.green = (real)value / 255.0f;
            color_out.blue = (real)value / 255.0f;
            color_out.alpha = 1.0f;
        }
        break;

        case _bitmap_format_ay8:
        {
            unsigned char value = *(unsigned char const *)pixel_address;
            color_out.red = (real)value / 255.0f;
            color_out.green = (real)value / 255.0f;
            color_out.blue = (real)value / 255.0f;
            color_out.alpha = (real)value / 255.0f;
        }
        break;

        case _bitmap_format_a8y8:
        {
            unsigned short value = *(unsigned short const *)pixel_address;
            color_out.red = (real)(value & 0xff) / 255.0f;
            color_out.green = (real)(value & 0xff) / 255.0f;
            color_out.blue = (real)(value & 0xff) / 255.0f;
            color_out.alpha = (real)(value >> 8) / 255.0f;
        }
        break;

        case _bitmap_format_r5g6b5:
        {
            unsigned short value = *(unsigned short const *)pixel_address;
            color_out.red = (real)(value >> 11) / 31.0f;
            color_out.green = (real)((value >> 5) & 0x3f) / 63.0f;
            color_out.blue = (real)(value & 0x1f) / 31.0f;
            color_out.alpha = 1.0f;
        }
        break;

        case _bitmap_format_a1r5g5b5:
        {
            unsigned short value = *(unsigned short const *)pixel_address;
            color_out.red = (real)((value >> 10) & 0x1f) / 31.0f;
            color_out.green = (real)((value >> 5) & 0x1f) / 31.0f;
            color_out.blue = (real)(value & 0x1f) / 31.0f;
            color_out.alpha = (real)((value >> 15) & 1) / 1.0f;
        }
        break;

        case _bitmap_format_a4r4g4b4:
        {
            unsigned short value = *(unsigned short const *)pixel_address;
            color_out.red = (real)((value >> 8) & 0xf) / 15.0f;
            color_out.green = (real)((value >> 4) & 0xf) / 15.0f;
            color_out.blue = (real)(value & 0xf) / 15.0f;
            color_out.alpha = (real)((value >> 12) & 0xf) / 15.0f;
        }
        break;

        case _bitmap_format_x8r8g8b8:
        {
            unsigned long value = *(unsigned long const *)pixel_address;
            color_out.red = (real)((value >> 16) & 0xff) / 255.0f;
            color_out.green = (real)((value >> 8) & 0xff) / 255.0f;
            color_out.blue = (real)(value & 0xff) / 255.0f;
            color_out.alpha = 1.0f;
        }
        break;

        case _bitmap_format_a8r8g8b8:
        {
            unsigned long value = *(unsigned long const *)pixel_address;
            color_out.red = (real)((value >> 16) & 0xff) / 255.0f;
            color_out.green = (real)((value >> 8) & 0xff) / 255.0f;
            color_out.blue = (real)(value & 0xff) / 255.0f;
            color_out.alpha = (real)(value >> 24) / 255.0f;
        }
        break;

        case _bitmap_format_g8b8:
        {
            unsigned short value = *(unsigned short const *)pixel_address;
            color_out.red = 0.0f;
            color_out.green = (real)(value >> 8) / 255.0f;
            color_out.blue = (real)(value & 0xff) / 255.0f;
            color_out.alpha = 1.0f;
        }
        break;

        case _bitmap_format_q8w8v8u8:
        {
            color_out.alpha = (real)((char const *)pixel_address)[0] / 127.0f;
            color_out.blue = (real)((char const *)pixel_address)[1] / 127.0f;
            color_out.green = (real)((char const *)pixel_address)[2] / 127.0f;
            color_out.red = (real)((char const *)pixel_address)[3] / 127.0f;
        }
        break;

        case _bitmap_format_v8u8:
        {
            color_out.green = (real)((char const *)pixel_address)[1] / 127.0f;
            color_out.red = (real)((char const *)pixel_address)[0] / 127.0f;
        }
        break;

        case _bitmap_format_software_rgbfp32:
        {
            color_out.red = ((real const *)pixel_address)[0];
            color_out.green = ((real const *)pixel_address)[1];
            color_out.blue = ((real const *)pixel_address)[2];
        }
        break;

        case _bitmap_format_abgrfp32:
        {
            color_out.alpha = ((real const *)pixel_address)[0];
            color_out.blue = ((real const *)pixel_address)[1];
            color_out.green = ((real const *)pixel_address)[2];
            color_out.red = ((real const *)pixel_address)[3];
        }
        break;

        case _bitmap_format_abgrfp16:
        {
            color_out.alpha = half_to_real_all_finite(((half const *)pixel_address)[0]);
            color_out.blue = half_to_real_all_finite(((half const *)pixel_address)[1]);
            color_out.green = half_to_real_all_finite(((half const *)pixel_address)[2]);
            color_out.red = half_to_real_all_finite(((half const *)pixel_address)[3]);
        }
        break;

        case _bitmap_format_dxt1:
        case _bitmap_format_dxt3:
        case _bitmap_format_dxt5:
        case _bitmap_format_dxt3a:
        case _bitmap_format_dxt5a:
        case _bitmap_format_dxt3a_1111:
        case _bitmap_format_dxn:
        case _bitmap_format_dxt3a_alpha:
        case _bitmap_format_dxt3a_mono:
        case _bitmap_format_dxt5a_alpha:
        case _bitmap_format_dxt5a_mono:
        case _bitmap_format_dxn_mono_alpha:
        {
            x &= 3;
            texel_row &= 3;
            HaloS3TC::S3TC_COLOR s3tc_color;

            switch (bitmap->format)
            {
                case _bitmap_format_dxt1:
                    HaloS3TC::DecodeBlockRGB__single_pixel((HaloS3TC::S3TCBlockRGB const *)pixel_address, &s3tc_color, (short)x, (short)texel_row, true);
                    break;
                case _bitmap_format_dxt3:
                    HaloS3TC::DecodeBlockAlpha4__single_pixel((HaloS3TC::S3TCBlockAlpha4 const *)pixel_address, &s3tc_color, (short)x, (short)texel_row);
                    break;
                case _bitmap_format_dxt3a:
                case _bitmap_format_dxt3a_1111:
                case _bitmap_format_dxt3a_alpha:
                case _bitmap_format_dxt3a_mono:
                {
                    long alpha = HaloS3TC::decode_xenon_dxt3a_block_single_pixel((HaloS3TC::S3TCBlockAlpha4 const *)pixel_address, (short)x, (short)texel_row);
                    if ((unsigned long)bitmap->format == _bitmap_format_dxt3a)
                    {
                        s3tc_color.b = s3tc_color.g = s3tc_color.r = s3tc_color.a = (unsigned char)alpha;
                    }
                    else if ((unsigned long)bitmap->format == _bitmap_format_dxt3a_alpha)
                    {
                        s3tc_color.b = s3tc_color.g = s3tc_color.r = 0;
                        s3tc_color.a = (unsigned char)alpha;
                    }
                    else if ((unsigned long)bitmap->format == _bitmap_format_dxt3a_mono)
                    {
                        s3tc_color.b = s3tc_color.g = s3tc_color.r = (unsigned char)alpha;
                        s3tc_color.a = 0;
                    }
                    else if ((unsigned long)bitmap->format == _bitmap_format_dxt3a_1111)
                    {
                        long alpha4 = (alpha & 0xf0) >> 4;
                        assert_tag_debug_untracked_jul_11_2011(418, alpha4 <= 0x0f);
                        s3tc_color.b = (unsigned char)(((alpha4 >> 0) & 1) * 255);
                        s3tc_color.g = (unsigned char)(((alpha4 >> 1) & 1) * 255);
                        s3tc_color.r = (unsigned char)(((alpha4 >> 2) & 1) * 255);
                        s3tc_color.a = (unsigned char)(((alpha4 >> 3) & 1) * 255);
                    }
                    else
                    {
                        assert_tag_debug_untracked_jul_11_2011(425, false);
                    }
                }
                break;
                case _bitmap_format_dxt5:
                    HaloS3TC::DecodeBlockAlpha3__single_pixel((HaloS3TC::S3TCBlockAlpha3 const *)pixel_address, &s3tc_color, (short)x, (short)texel_row);
                    break;
                case _bitmap_format_dxt5a:
                    s3tc_color.b = s3tc_color.g = s3tc_color.r = s3tc_color.a =
                        (unsigned char)HaloS3TC::decode_xenon_dxt5a_block_single_pixel((unsigned char *)pixel_address, x, texel_row);
                    break;
                case _bitmap_format_dxt5a_mono:
                    s3tc_color.b = s3tc_color.g = s3tc_color.r =
                        (unsigned char)HaloS3TC::decode_xenon_dxt5a_block_single_pixel((unsigned char *)pixel_address, x, texel_row);
                    s3tc_color.a = 255;
                    break;
                case _bitmap_format_dxt5a_alpha:
                    s3tc_color.b = s3tc_color.g = s3tc_color.r = 0;
                    s3tc_color.a =
                        (unsigned char)HaloS3TC::decode_xenon_dxt5a_block_single_pixel((unsigned char *)pixel_address, x, texel_row);
                    break;
                case _bitmap_format_dxn_mono_alpha:
                    s3tc_color.b = s3tc_color.g = s3tc_color.r =
                        (unsigned char)HaloS3TC::decode_xenon_dxt5a_block_single_pixel((unsigned char *)pixel_address, x, texel_row);
                    s3tc_color.a =
                        (unsigned char)HaloS3TC::decode_xenon_dxt5a_block_single_pixel((unsigned char *)pixel_address + 8, x, texel_row);
                    break;
                case _bitmap_format_dxn:
                    s3tc_color.b = s3tc_color.r =
                        (unsigned char)HaloS3TC::decode_xenon_dxt5a_block_single_pixel((unsigned char *)pixel_address, x, texel_row);
                    s3tc_color.g = s3tc_color.a =
                        (unsigned char)HaloS3TC::decode_xenon_dxt5a_block_single_pixel((unsigned char *)pixel_address + 8, x, texel_row);
                    break;
                default:
                    halt_tag_debug_untracked_jul_11_2011(469, "unreachable");
                    break;
            }

            color_out.red = (real)s3tc_color.r / 255.0f;
            color_out.green = (real)s3tc_color.g / 255.0f;
            color_out.blue = (real)s3tc_color.b / 255.0f;
            color_out.alpha = (real)s3tc_color.a / 255.0f;
        }
        break;

        case _bitmap_format_depth24:
        {
            unsigned char const * depth_bytes = (unsigned char const *)pixel_address;
            color_out.red = (real)(depth_bytes[2] + (depth_bytes[1] << 8) + (depth_bytes[0] << 16)) / 16777215.0f;
            color_out.green = color_out.blue = color_out.alpha = 0.0f;
        }
        break;

        default:
        {
            static volatile long category = -1;
            s_event_properties properties = { _event_error, 0, category };
            c_event_wrapper event_wrapper(&properties);
            if (event_query(&properties))
            {
                long event_id = event_wrapper.process("bitmaps: unsupported bitmap format (%d) in bitmap_2d_xenon_get_real_pixel", (short)bitmap->format);
                if (properties.category_index == -1)
                {
                    event_store_category(event_id, &category);
                }
            }
            color_out.red = color_out.green = color_out.blue = color_out.alpha = 0.0f;
        }
        break;
    }

    switch (bitmap->curve)
    {
        case _bitmap_curve_xrgb:
            color_out.red = convert_xrgb_to_linear(color_out.red);
            color_out.green = convert_xrgb_to_linear(color_out.green);
            color_out.blue = convert_xrgb_to_linear(color_out.blue);
            break;
        case _bitmap_curve_srgb:
            color_out.red = pow(color_out.red, 2.2f);
            color_out.green = pow(color_out.green, 2.2f);
            color_out.blue = pow(color_out.blue, 2.2f);
            break;
        case _bitmap_curve_gamma_2_0:
            color_out.red = fabs(color_out.red) * color_out.red;
            color_out.green = fabs(color_out.green) * color_out.green;
            color_out.blue = fabs(color_out.blue) * color_out.blue;
            break;
    }

    exit:
    return color_out;
}

void bitmap_xenon_copy_mipmap(struct bitmap_data const * source, struct bitmap_data const * dest, short mipmap)
{
    long width = source->width >> mipmap;
    long height = source->height >> mipmap;

    bitmap_data copy(*source);
    SET_FLAG(copy.more_flags, _bitmap_xenon_mips_in_separate_allocation_bit, false);

    D3DBaseTexture d3d_texture;
    c_rasterizer_texture_ref::initialize_xenon_texture_header(&copy, &d3d_texture);
    XGOffsetResourceAddress(&d3d_texture, offset_pointer(source->base_address, -source->pixels_offset));

    long num_slices;
    switch (source->type)
    {
        case _bitmap_type_2d:
            num_slices = 1;
            break;
        case _bitmap_type_cube_map:
            num_slices = 6;
            break;
        case _bitmap_type_array:
            num_slices = source->depth;
            break;
        default:
            halt_tag_debug_untracked_jul_11_2011(554, "unreachable");
            break;
    }

    for (long slice_index = 0; slice_index < num_slices; slice_index++)
    {
        for (long y = 0; y < height; y++)
        {
            for (long x = 0; x < width; x++)
            {
                real_point2d uv;
                uv.x = (real)x / (real)width;
                uv.y = (real)y / (real)height;

                argb_color color = bitmap_2d_xenon_get_real_pixel(source, &d3d_texture, &uv, slice_index, mipmap, true);

                switch (source->format)
                {
                    case _bitmap_format_q8w8v8u8:
                        color.alpha = (color.alpha + 1.0f) * 0.5f;
                    case _bitmap_format_v8u8:
                        color.red = (color.red + 1.0f) * 0.5f;
                        color.green = (color.green + 1.0f) * 0.5f;
                        color.blue = (color.blue + 1.0f) * 0.5f;
                        break;
                }

                void * pixel;
                switch (dest->type)
                {
                    case _bitmap_type_2d:
                        pixel = bitmap_2d_address(dest, (short)x, (short)y, 0);
                        break;
                    case _bitmap_type_cube_map:
                        pixel = bitmap_cube_map_address(dest, (short)x, (short)y, (short)slice_index, 0);
                        break;
                    case _bitmap_type_3d:
                        pixel = bitmap_3d_address(dest, (short)x, (short)y, (short)slice_index, 0);
                        break;
                }

                fRGBA rgba(color);
                *(unsigned long *)pixel = rgba.to_clamped_argb_32bit_with_curve(dest->curve);
            }
        }
    }
}

fRGBA::fRGBA(union argb_color color)
{
    r = color.red;
    g = color.green;
    b = color.blue;
    a = color.alpha;
}
