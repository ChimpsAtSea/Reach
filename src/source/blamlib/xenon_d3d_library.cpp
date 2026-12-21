#include <new>
#include "core/corelib/cseries/cseries_macros.h"
#include "core/corelib/cseries/cseries_asserts.h"
#include "core/corelib/cseries/cseries_events.h"
#include "blamlib/xenon_d3d_library.h"

#define XENON_D3D_FUNCTIONS_FILE "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\xenon_d3d\\xenon_d3d_functions.h"

extern void real_math_disable_fpu_exceptions(void);
extern void real_math_recover_fpu_exceptions(void);

namespace xenon_d3d
{

unsigned long GetTemporaryRegisterUsage(void const * shader_microcode)
{
    XGUCODE_DESCRIPTION desc;
    XGGetMicrocodeDescription(shader_microcode, &desc);
    unsigned long max_gpr = 0;
    for (unsigned long pass_index = 0; pass_index < desc.PassCount; pass_index++)
    {
        XGUCODE_PASS_DESCRIPTION * pass_desc = &desc.Pass[pass_index];
        if (desc.IsPixelShader)
        {
            max_gpr = MAX(max_gpr, static_cast<unsigned long>(pass_desc->ProgramControl.PsMaxReg));
        }
        else
        {
            max_gpr = MAX(max_gpr, static_cast<unsigned long>(pass_desc->ProgramControl.VsMaxReg));
        }
    }
    return max_gpr + 1;
}

long SaveUPDBFile(_D3DXSHADER_COMPILE_PARAMETERSA * params)
{
    HANDLE file_handle = INVALID_HANDLE_VALUE;
    HRESULT hr = E_FAIL;
    ID3DXBuffer * output_buffer = NULL;

    if (!params)
    {
        goto done;
    }

    output_buffer = params->pUPDBBuffer;
    if (output_buffer == NULL)
    {
        OutputDebugStringA("ERROR: No UPDB data was generated. UPDB file not saved.\n");
        goto done;
    }

    if (output_buffer->GetBufferSize() == 0)
    {
        OutputDebugStringA("ERROR: UPDB data was 0 bytes. UPDB file not saved.\n");
        goto done;
    }

    file_handle = CreateFileA(params->UPDBPath, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file_handle == INVALID_HANDLE_VALUE)
    {
        OutputDebugStringA("ERROR: Couldn't create UPDB file.\n");
        goto done;
    }

    {
        DWORD written_size = 0;
        DWORD buffer_size = output_buffer->GetBufferSize();
        if (!WriteFile(file_handle, output_buffer->GetBufferPointer(), buffer_size, &written_size, NULL) || written_size != buffer_size)
        {
            OutputDebugStringA("ERROR: Couldn't write UPDB file.\n");
            goto done;
        }
    }

    hr = S_OK;

done:
    if (file_handle != INVALID_HANDLE_VALUE)
    {
        CloseHandle(file_handle);
    }
    if (output_buffer != NULL)
    {
        output_buffer->Release();
        params->pUPDBBuffer = NULL;
    }
    return hr;
}

bool xenon_d3dx_shader_microcode_equal(void const * a, void const * b)
{
    long hr = -1;
    return hr == 0;
}

long xenon_d3dx_compile_shader(
    void * src_data,
    unsigned long src_data_len,
    D3DXMACRO const * defines,
    ID3DXInclude * include,
    char const * function_name,
    char const * profile,
    unsigned long flags,
    ID3DXBuffer ** shader,
    ID3DXBuffer ** error_msgs,
    ::ID3DXConstantTable ** constant_table,
    bool * out_updb_flag,
    unsigned long * out_updb_size,
    s_shader_compile_params_ex const * params_ex,
    char const * updb_path)
{
    return 0;
}

void estimate_ideal_shader_cost(void const * microcode, unsigned long pass, s_ideal_shader_cost * out_cost)
{
    XGEstimateIdealShaderCost(microcode, pass, reinterpret_cast<XGIDEALSHADERCOST *>(out_cost));
}

void create_constant_table(unsigned long const * microcode, ID3DXConstantTable ** out_table)
{
}

void release_constant_table(ID3DXConstantTable * table)
{
}

long copy_surface(
    void * dst, unsigned int dst_pitch, unsigned int width, unsigned int height,
    _D3DFORMAT dst_format, tagPOINT const * dst_point,
    void const * src, unsigned int src_pitch, _D3DFORMAT src_format,
    tagRECT const * src_rect, unsigned long filter, float threshold)
{
    real_math_disable_fpu_exceptions();
    HRESULT hr = XGCopySurface(dst, dst_pitch, width, height, dst_format, dst_point, src, src_pitch, src_format, src_rect, filter, threshold);
    real_math_recover_fpu_exceptions();
    return hr;
}

long compress_surface(
    void * dst, unsigned int dst_pitch, unsigned int width, unsigned int height,
    _D3DFORMAT dst_format, tagPOINT const * dst_point,
    void const * src, unsigned int src_pitch, _D3DFORMAT src_format,
    tagRECT const * src_rect, unsigned long filter, float threshold)
{
    real_math_disable_fpu_exceptions();
    HRESULT hr = XGCompressSurface(dst, dst_pitch, width, height, dst_format, dst_point, src, src_pitch, src_format, src_rect, filter, threshold);
    real_math_recover_fpu_exceptions();
    return hr;
}

long compress_volume(
    void * dst, unsigned int dst_row_pitch, unsigned int dst_slice_pitch,
    unsigned int width, unsigned int height, unsigned int depth,
    _D3DFORMAT dst_format, _XGPOINT3D const * dst_point,
    void const * src, unsigned int src_row_pitch, unsigned int src_slice_pitch,
    _D3DFORMAT src_format, _D3DBOX const * src_box, unsigned long filter, float threshold)
{
    real_math_disable_fpu_exceptions();
    HRESULT hr = XGCompressVolume(dst, dst_row_pitch, dst_slice_pitch, width, height, depth, dst_format, dst_point, src, src_row_pitch, src_slice_pitch, src_format, src_box, filter, threshold);
    real_math_recover_fpu_exceptions();
    return hr;
}

unsigned long query_2d_texture_layout(
    unsigned long width, unsigned long height, unsigned long mip_levels,
    _D3DFORMAT format, unsigned long * mip_offsets, unsigned long * mip_total_offsets)
{
    unsigned int bytes = 0;
    D3DTexture texture;
    GPUTEXTUREFORMAT gpu_format;
    XGTEXTURE_DESC mip_desc;
    unsigned int bytes_so_far;
    unsigned int packed_base_level;

    if (width <= 0 || height <= 0)
    {
        goto done;
    }

    bytes = XGSetTextureHeader(width, height, mip_levels, 0, format, static_cast<D3DPOOL>(0), 0, -1, 0, &texture, 0, 0);
    if (bytes == 0)
    {
        goto done;
    }

    packed_base_level = XGGetMipTailBaseLevel(width, height, 0);
    if (!texture.Format.PackedMips)
    {
        packed_base_level = 0xFFFF;
    }
    assert_decomp(texture.Format.PackedMips ^ (mip_levels == 1), XENON_D3D_FUNCTIONS_FILE, 761);

    gpu_format = static_cast<GPUTEXTUREFORMAT>(XGGetGpuFormat(format));
    bytes_so_far = 0;
    for (unsigned int mip_level = 0; mip_level < mip_levels; mip_level++)
    {
        XGGetTextureDesc(&texture, mip_level, &mip_desc);
        if (mip_desc.Format != MAKELINFMT(mip_desc.Format))
        {
            assert_decomp(mip_desc.Flags & XGTDESC_TILED, XENON_D3D_FUNCTIONS_FILE, 773);
            if (mip_level >= packed_base_level)
            {
                assert_decomp(mip_desc.Flags & XGTDESC_PACKED, XENON_D3D_FUNCTIONS_FILE, 776);
            }
        }
        else
        {
            assert_decomp(!(mip_desc.Flags & XGTDESC_TILED), XENON_D3D_FUNCTIONS_FILE, 781);
            if (mip_level >= packed_base_level)
            {
                assert_decomp(mip_desc.Flags & XGTDESC_PACKED, XENON_D3D_FUNCTIONS_FILE, 784);
            }
        }

        unsigned int mip_offset = XGGetMipLevelOffset(&texture, 0, mip_level);
        if (mip_level > 0 && texture.Format.MipAddress != 0)
        {
            mip_offset += texture.Format.MipAddress << 12;
        }
        unsigned int tail_offset = texture.Format.PackedMips
            ? XGGetMipTailLevelOffset(width, height, 1, mip_level, gpu_format, mip_desc.Flags & XGTDESC_TILED, 0)
            : 0;
        if (mip_level >= packed_base_level)
        {
            assert_decomp(tail_offset > 0, XENON_D3D_FUNCTIONS_FILE, 797);
        }
        unsigned int tile_start = mip_offset - tail_offset;
        assert_decomp(tile_start == bytes_so_far, XENON_D3D_FUNCTIONS_FILE, 800);

        if (mip_offsets)
        {
            mip_offsets[mip_level] = tile_start;
        }
        if (mip_total_offsets)
        {
            mip_total_offsets[mip_level] = mip_offset;
        }
        if (mip_level < packed_base_level || mip_level == mip_levels - 1)
        {
            bytes_so_far += mip_desc.SlicePitch;
        }
        assert_decomp(bytes_so_far <= bytes, XENON_D3D_FUNCTIONS_FILE, 815);
    }
    assert_decomp(bytes_so_far == bytes, XENON_D3D_FUNCTIONS_FILE, 817);

done:
    return bytes;
}

void get_texture_mipmap_info(
    void * texture_handle, long mip_level, bool * out_packed,
    unsigned int * out_gpu_format, unsigned int * out_block_width, unsigned int * out_block_height,
    unsigned int * out_width_in_blocks, unsigned int * out_height_in_blocks,
    unsigned int * out_bytes_per_block, unsigned int * out_row_pitch_in_blocks)
{
    XGTEXTURE_DESC desc;
    XGGetTextureDesc(static_cast<D3DBaseTexture *>(texture_handle), mip_level, &desc);
    *out_packed = (desc.Flags & XGTDESC_PACKED) != 0;
    *out_gpu_format = XGGetGpuFormat(desc.Format);
    XGGetBlockDimensions(static_cast<GPUTEXTUREFORMAT>(*out_gpu_format), out_block_width, out_block_height);
    *out_height_in_blocks = desc.HeightInBlocks;
    *out_width_in_blocks = desc.WidthInBlocks;
    *out_bytes_per_block = desc.BytesPerBlock;
    *out_row_pitch_in_blocks = desc.RowPitch / desc.BytesPerBlock;
}

unsigned int get_mipmap_offset(void * texture_handle, int mip_level, int slice_or_face)
{
    D3DBaseTexture * texture = static_cast<D3DBaseTexture *>(texture_handle);
    unsigned int offset = XGGetMipLevelOffset(texture, slice_or_face, mip_level);
    if (mip_level == 0 || texture->Format.MipAddress == 0)
    {
    }
    else
    {
        offset += (texture->Format.MipAddress - texture->Format.BaseAddress) << 12;
    }
    return offset;
}

void * get_mipmap_buffer(void * texture_handle, int mip_level, int slice_or_face)
{
    D3DBaseTexture * texture = static_cast<D3DBaseTexture *>(texture_handle);
    unsigned __int64 offset = XGGetMipLevelOffset(texture, slice_or_face, mip_level);
    if (mip_level == 0 || texture->Format.MipAddress == 0)
    {
        offset += static_cast<unsigned __int64>(texture->Format.BaseAddress << 12);
    }
    else
    {
        offset += static_cast<unsigned __int64>(texture->Format.MipAddress << 12);
    }
    return reinterpret_cast<void *>(static_cast<unsigned int>(offset));
}

bool for_every_block(
    void * texture_handle, long slice_index, long mip_level,
    void (*callback)(void *, unsigned long, void *, unsigned long, unsigned long), void * context)
{
    bool packed;
    unsigned int block_w;
    unsigned int block_height;
    unsigned int cols_in_blocks;
    unsigned int height_in_blocks;
    unsigned int elem_bytes;
    unsigned int gpu_format;
    unsigned int row_pitch_in_blocks;
    get_texture_mipmap_info(
        texture_handle, mip_level, &packed, &gpu_format,
        &block_w, &block_height, &cols_in_blocks, &height_in_blocks,
        &elem_bytes, &row_pitch_in_blocks);
    assert_decomp(!packed, XENON_D3D_FUNCTIONS_FILE, 911);

    void * mip_buffer = get_mipmap_buffer(texture_handle, mip_level, slice_index);
    for (unsigned int block_y = 0; block_y < height_in_blocks; block_y++)
    {
        unsigned int y = block_y * block_w;
        for (unsigned int block_x = 0; block_x < cols_in_blocks; block_x++)
        {
            unsigned int x = block_x * block_height;
            unsigned int tiled_offset = XGAddress2DTiledOffset(block_x, block_y, row_pitch_in_blocks, elem_bytes);
            unsigned int byte_offset = tiled_offset * elem_bytes;
            void * block_ptr = static_cast<unsigned char *>(mip_buffer) + byte_offset;
            callback(block_ptr, gpu_format, context, x, y);
        }
    }
    return true;
}

void * create_2d_texture(
    unsigned int width, unsigned int height, unsigned int levels,
    _D3DFORMAT format, unsigned int * out_bytes, void * pixel_buffer, unsigned int pixel_buffer_bytes)
{
    unsigned int base_bytes = 0;
    D3DTexture temp_texture;
    unsigned int mips_size = 0;
    unsigned int bytes = 0;
    bool missing_buffer = !(pixel_buffer_bytes > 0 && pixel_buffer != NULL);
    D3DTexture * texture = &temp_texture;
    if (!missing_buffer)
    {
        texture = new D3DTexture;
        if (!texture)
        {
            goto done;
        }
    }
    bytes = XGSetTextureHeader(width, height, levels, 0, format, static_cast<D3DPOOL>(0), 0, -1, 0, texture, &base_bytes, &mips_size);
    if (missing_buffer)
    {
        texture = NULL;
        goto done;
    }
    assert_decomp((pixel_buffer_bytes == (unsigned int) -1) || (pixel_buffer_bytes >= bytes), XENON_D3D_FUNCTIONS_FILE, 985);
    XGOffsetResourceAddress(texture, pixel_buffer);
done:
    if (out_bytes)
    {
        *out_bytes = bytes;
    }
    return texture;
}

void * create_cube_texture(
    unsigned int edge_length, unsigned int levels,
    _D3DFORMAT format, unsigned int * out_bytes, void * pixel_buffer, unsigned int pixel_buffer_bytes)
{
    unsigned int base_bytes = 0;
    D3DCubeTexture temp_texture;
    unsigned int mips_size = 0;
    unsigned int bytes = 0;
    bool missing_buffer = !(pixel_buffer_bytes > 0 && pixel_buffer != NULL);
    D3DCubeTexture * texture = &temp_texture;
    if (!missing_buffer)
    {
        texture = new D3DCubeTexture;
        if (!texture)
        {
            goto done;
        }
    }
    bytes = XGSetCubeTextureHeader(edge_length, levels, 0, format, static_cast<D3DPOOL>(0), 0, -1, texture, &base_bytes, &mips_size);
    if (missing_buffer)
    {
        texture = NULL;
        goto done;
    }
    assert_decomp((pixel_buffer_bytes == (unsigned int) -1) || (pixel_buffer_bytes >= bytes), XENON_D3D_FUNCTIONS_FILE, 1041);
    XGOffsetResourceAddress(texture, pixel_buffer);
done:
    if (out_bytes)
    {
        *out_bytes = bytes;
    }
    return texture;
}

void * create_3d_texture(
    unsigned int width, unsigned int height, unsigned int depth, unsigned int levels,
    _D3DFORMAT format, unsigned int * out_bytes, void * pixel_buffer, unsigned int pixel_buffer_bytes)
{
    unsigned int base_bytes = 0;
    D3DVolumeTexture temp_texture;
    unsigned int mips_size = 0;
    unsigned int bytes = 0;
    bool missing_buffer = !(pixel_buffer_bytes > 0 && pixel_buffer != NULL);
    D3DVolumeTexture * texture = &temp_texture;
    if (!missing_buffer)
    {
        texture = new D3DVolumeTexture;
        if (!texture)
        {
            goto done;
        }
    }
    bytes = XGSetVolumeTextureHeader(width, height, depth, levels, 0, format, static_cast<D3DPOOL>(0), 0, -1, texture, &base_bytes, &mips_size);
    if (missing_buffer)
    {
        texture = NULL;
        goto done;
    }
    assert_decomp((pixel_buffer_bytes == (unsigned int) -1) || (pixel_buffer_bytes >= bytes), XENON_D3D_FUNCTIONS_FILE, 1101);
    XGOffsetResourceAddress(texture, pixel_buffer);
done:
    if (out_bytes)
    {
        *out_bytes = bytes;
    }
    return texture;
}

void * create_array_texture(
    unsigned int width, unsigned int height, unsigned int array_size, unsigned int levels,
    _D3DFORMAT format, unsigned int * out_bytes, void * pixel_buffer, unsigned int pixel_buffer_bytes)
{
    unsigned int base_bytes = 0;
    D3DArrayTexture temp_texture;
    unsigned int mips_size = 0;
    unsigned int bytes = 0;
    bool missing_buffer = !(pixel_buffer_bytes > 0 && pixel_buffer != NULL);
    D3DArrayTexture * texture = &temp_texture;
    if (!missing_buffer)
    {
        texture = new D3DArrayTexture;
        if (!texture)
        {
            goto done;
        }
    }
    bytes = XGSetArrayTextureHeader(width, height, array_size, levels, 0, format, static_cast<D3DPOOL>(0), 0, -1, 0, texture, &base_bytes, &mips_size);
    if (missing_buffer)
    {
        texture = NULL;
        goto done;
    }
    assert_decomp((pixel_buffer_bytes == (unsigned int) -1) || (pixel_buffer_bytes >= bytes), XENON_D3D_FUNCTIONS_FILE, 1162);
    XGOffsetResourceAddress(texture, pixel_buffer);
done:
    if (out_bytes)
    {
        *out_bytes = bytes;
    }
    return texture;
}

void * create_texture(
    unsigned int dimension, unsigned int width, unsigned int height, unsigned int depth_or_array,
    unsigned int levels, _D3DFORMAT format, unsigned int * out_bytes,
    void * pixel_buffer, unsigned int pixel_buffer_bytes)
{
    void * texture = NULL;
    switch (dimension)
    {
    case 0:
        texture = create_2d_texture(width, height, levels, format, out_bytes, pixel_buffer, pixel_buffer_bytes);
        break;
    case 1:
        texture = create_3d_texture(width, height, depth_or_array, levels, format, out_bytes, pixel_buffer, pixel_buffer_bytes);
        break;
    case 2:
        texture = create_cube_texture(width, levels, format, out_bytes, pixel_buffer, pixel_buffer_bytes);
        break;
    case 3:
        texture = create_array_texture(width, height, depth_or_array, levels, format, out_bytes, pixel_buffer, pixel_buffer_bytes);
        break;
    }
    return texture;
}

void release_texture(void * texture_handle, bool is_static)
{
    D3DBaseTexture * texture = static_cast<D3DBaseTexture *>(texture_handle);
    if (texture)
    {
        if (is_static)
        {
            reinterpret_cast<IUnknown *>(texture)->Release();
        }
        else
        {
            delete texture;
        }
    }
}

bool fixup_source_texture_for_xg_compression(
    void * & source,
    int source_width,
    int source_height,
    int & source_row_pitch,
    _D3DFORMAT & source_format,
    _XGTEXTURE_DESC & dest_desc)
{
    bool fixed_up = false;
    unsigned int source_gpu_format = XGGetGpuFormat(source_format);
    unsigned int dest_gpu_format = XGGetGpuFormat(dest_desc.Format);

    switch (source_gpu_format)
    {
    case GPUTEXTUREFORMAT_8:
    {
        int new_row_pitch = source_row_pitch * 4;
        unsigned char * dest_buffer = new unsigned char[new_row_pitch * source_height];
        memset(dest_buffer, 0, new_row_pitch * source_height);
        unsigned char const * src_ptr = static_cast<unsigned char const *>(source);
        unsigned char * output_ptr = dest_buffer;
        for (int y = 0; y < source_height; y++)
        {
            unsigned char const * src_row = src_ptr;
            unsigned char * dst_row = output_ptr;
            for (int x = 0; x < source_width; x++)
            {
                dst_row[3] = *src_row;
                dst_row[2] = dst_row[3];
                dst_row[1] = dst_row[2];
                dst_row[0] = dst_row[1];
                src_row += 1;
                dst_row += 4;
            }
            src_ptr += source_row_pitch;
            output_ptr += new_row_pitch;
        }
        source_format = D3DFMT_LIN_A8R8G8B8;
        source_row_pitch = new_row_pitch;
        source = dest_buffer;
        fixed_up = true;
        break;
    }
    case GPUTEXTUREFORMAT_8_8:
    {
        assert_decomp((dest_gpu_format == GPUTEXTUREFORMAT_DXN) || (dest_gpu_format == GPUTEXTUREFORMAT_CTX1), XENON_D3D_FUNCTIONS_FILE, 1318);
        unsigned int dest_sign[2];
        dest_sign[0] = static_cast<int>(dest_desc.Format & D3DFORMAT_SIGNX_MASK) >> D3DFORMAT_SIGNX_SHIFT;
        dest_sign[1] = static_cast<int>(dest_desc.Format & D3DFORMAT_SIGNY_MASK) >> D3DFORMAT_SIGNY_SHIFT;
        assert_decomp(dest_sign[0] == dest_sign[1], XENON_D3D_FUNCTIONS_FILE, 1323);
        unsigned int source_sign[2];
        source_sign[0] = static_cast<int>(source_format & D3DFORMAT_SIGNX_MASK) >> D3DFORMAT_SIGNX_SHIFT;
        source_sign[1] = static_cast<int>(source_format & D3DFORMAT_SIGNY_MASK) >> D3DFORMAT_SIGNY_SHIFT;
        assert_decomp(source_sign[0] == source_sign[1], XENON_D3D_FUNCTIONS_FILE, 1328);

        if (dest_sign[0] != source_sign[0])
        {
            if (dest_sign[0] == GPUSIGN_BIAS && source_sign[0] == GPUSIGN_SIGNED)
            {
                unsigned char * converted = new unsigned char[source_row_pitch * source_height];
                memset(converted, 0, source_row_pitch * source_height);
                unsigned char const * input_ptr = static_cast<unsigned char const *>(source);
                unsigned char * dst = converted;
                for (int y = 0; y < source_height; y++)
                {
                    unsigned char const * src_row = input_ptr;
                    unsigned char * dst_row = dst;
                    for (int x = 0; x < source_width; x++)
                    {
                        dst_row[0] = static_cast<unsigned char>(static_cast<signed char>(src_row[0]) + 128);
                        dst_row[1] = static_cast<unsigned char>(static_cast<signed char>(src_row[1]) + 128);
                        src_row += 2;
                        dst_row += 2;
                    }
                    input_ptr += source_row_pitch;
                    dst += source_row_pitch;
                }
                source = converted;
                fixed_up = true;
            }
            else
            {
                assert_decomp(false && "bitmap:import: unsupported bitmap sign when compressing", XENON_D3D_FUNCTIONS_FILE, 1363);
            }
        }
        source_format = D3DFMT_LIN_G8R8;
        break;
    }
    case GPUTEXTUREFORMAT_32_32_32_32_FLOAT:
    {
        if ((dest_gpu_format == GPUTEXTUREFORMAT_DXN) || (dest_gpu_format == GPUTEXTUREFORMAT_CTX1))
        {
            unsigned int dest_sign[2];
            dest_sign[0] = static_cast<int>(dest_desc.Format & D3DFORMAT_SIGNX_MASK) >> D3DFORMAT_SIGNX_SHIFT;
            dest_sign[1] = static_cast<int>(dest_desc.Format & D3DFORMAT_SIGNY_MASK) >> D3DFORMAT_SIGNY_SHIFT;
            assert_decomp(dest_sign[0] == dest_sign[1], XENON_D3D_FUNCTIONS_FILE, 1381);

            unsigned char * converted = new unsigned char[(source_width * 2) * source_height];
            memset(converted, 0, (source_width * 2) * source_height);
            float const * src_ptr = static_cast<float const *>(source);
            unsigned char * destination_ptr = converted;
            for (int y = 0; y < source_height; y++)
            {
                switch (dest_sign[0])
                {
                case GPUSIGN_UNSIGNED:
                case GPUSIGN_GAMMA:
                {
                    float const * src_row = src_ptr;
                    unsigned char * dst_row = destination_ptr;
                    for (int x = 0; x < source_width; x++)
                    {
                        dst_row[0] = static_cast<unsigned char>(MIN(MAX(byteswap_xenon_float(src_row[0]), 0.0f), 1.0f) * 255.0f);
                        dst_row[1] = static_cast<unsigned char>(MIN(MAX(byteswap_xenon_float(src_row[1]), 0.0f), 1.0f) * 255.0f);
                        src_row += 4;
                        dst_row += 2;
                    }
                    break;
                }
                case GPUSIGN_SIGNED:
                {
                    float const * src_row = src_ptr;
                    unsigned char * dst_row = destination_ptr;
                    for (int x = 0; x < source_width; x++)
                    {
                        dst_row[0] = static_cast<signed char>(MIN(MAX(byteswap_xenon_float(src_row[0]), -1.0f), 1.0f) * 127.0f);
                        dst_row[1] = static_cast<signed char>(MIN(MAX(byteswap_xenon_float(src_row[1]), -1.0f), 1.0f) * 127.0f);
                        src_row += 4;
                        dst_row += 2;
                    }
                    break;
                }
                case GPUSIGN_BIAS:
                {
                    float const * src_row = src_ptr;
                    unsigned char * dst_row = destination_ptr;
                    for (int x = 0; x < source_width; x++)
                    {
                        dst_row[0] = static_cast<unsigned char>(MIN(MAX(byteswap_xenon_float(src_row[0]), -1.0f), 1.0f) * 127.0f + 128.0f);
                        dst_row[1] = static_cast<unsigned char>(MIN(MAX(byteswap_xenon_float(src_row[1]), -1.0f), 1.0f) * 127.0f + 128.0f);
                        src_row += 4;
                        dst_row += 2;
                    }
                    break;
                }
                default:
                    break;
                }
                src_ptr = reinterpret_cast<float const *>(reinterpret_cast<unsigned char const *>(src_ptr) + source_row_pitch);
                destination_ptr += source_width * 2;
            }
            source = converted;
            source_format = D3DFMT_LIN_G8R8;
            source_row_pitch = source_width * 2;
            fixed_up = true;
        }
        break;
    }
    }
    return fixed_up;
}

float byteswap_xenon_float(float value)
{
    return value;
}

void copy_to_2d_texture(
    void * destination_texture_handle,
    int dest_mip_level,
    unsigned int dest_bytes,
    void * source,
    int source_width,
    int source_height,
    int source_row_pitch_in_bytes,
    _D3DFORMAT source_format)
{
    assert_decomp(destination_texture_handle && source, XENON_D3D_FUNCTIONS_FILE, 1466);
    assert_decomp(dest_mip_level >= 0, XENON_D3D_FUNCTIONS_FILE, 1467);
    assert_decomp(MAKELINFMT(source_format) == source_format, XENON_D3D_FUNCTIONS_FILE, 1468);
    D3DBaseTexture * dest_texture = static_cast<D3DBaseTexture *>(destination_texture_handle);
    assert_decomp((unsigned int) dest_mip_level < dest_texture->GetLevelCount(), XENON_D3D_FUNCTIONS_FILE, 1471);
    assert_decomp(XGBytesPerPixelFromFormat(source_format) * source_width * (XGIsCompressedFormat(source_format) ? 4 : 1) <= (unsigned int) source_row_pitch_in_bytes, XENON_D3D_FUNCTIONS_FILE, 1472);

    XGTEXTURE_DESC dest_desc;
    memset(&dest_desc, 0, sizeof(dest_desc));
    XGGetTextureDesc(dest_texture, 0, &dest_desc);
    unsigned char * dest_base_bits = reinterpret_cast<unsigned char *>(dest_texture->Format.BaseAddress << 12);
    void * dest_mip_buffer = get_mipmap_buffer(dest_texture, dest_mip_level, 0);
    assert_decomp(dest_base_bits, XENON_D3D_FUNCTIONS_FILE, 1485);

    XGTEXTURE_DESC dest_mip_desc;
    memset(&dest_mip_desc, 0, sizeof(dest_mip_desc));
    XGGetTextureDesc(dest_texture, dest_mip_level, &dest_mip_desc);
    assert_decomp((UINT) source_width == dest_mip_desc.Width, XENON_D3D_FUNCTIONS_FILE, 1491);
    assert_decomp((UINT) source_height == dest_mip_desc.Height, XENON_D3D_FUNCTIONS_FILE, 1492);
    assert_decomp(dest_desc.WidthInBlocks * dest_desc.BytesPerBlock <= dest_desc.RowPitch, XENON_D3D_FUNCTIONS_FILE, 1493);

    GPUTEXTUREFORMAT dest_gpu_format = static_cast<GPUTEXTUREFORMAT>(XGGetGpuFormat(dest_desc.Format));
    bool tiled = dest_texture->Format.Tiled;
    bool mip_border_size = dest_texture->Format.BorderSize;
    assert_decomp(!tiled, XENON_D3D_FUNCTIONS_FILE, 1498);

    unsigned int dest_mip_tail_offset = XGGetMipTailLevelOffset(dest_desc.Width, dest_desc.Height, 1, dest_mip_level, dest_gpu_format, tiled, mip_border_size);
    unsigned int dest_mipmap_offset = get_mipmap_offset(dest_texture, dest_mip_level, 0);
    assert_decomp(dest_mipmap_offset + dest_mip_desc.SlicePitch <= dest_bytes + dest_mip_tail_offset, XENON_D3D_FUNCTIONS_FILE, 1515);

    tagRECT bounds;
    bounds.left = bounds.top = 0;
    bounds.right = dest_mip_desc.Width - 1;
    bounds.bottom = dest_mip_desc.Height - 1;
    unsigned int source_gpu_format = XGGetGpuFormat(source_format);

    if (MAKELINFMT(dest_desc.Format) == dest_desc.Format)
    {
        if (dest_desc.Format == source_format)
        {
            unsigned char * dst = static_cast<unsigned char *>(dest_mip_buffer);
            unsigned char const * src = static_cast<unsigned char const *>(source);
            unsigned int row_bytes = dest_mip_desc.WidthInBlocks * dest_mip_desc.BytesPerBlock;
            for (unsigned int row = 0; row < dest_mip_desc.HeightInBlocks; row++)
            {
                assert_decomp(dst + row_bytes <= dest_base_bits + dest_bytes, XENON_D3D_FUNCTIONS_FILE, 1535);
                memcpy(dst, src, row_bytes);
                dst += dest_mip_desc.RowPitch;
                src += source_row_pitch_in_bytes;
            }
        }
        else if ((dest_desc.Format & D3DFORMAT_TEXTUREFORMAT_MASK) == (source_format & D3DFORMAT_TEXTUREFORMAT_MASK))
        {
            unsigned char * dst = static_cast<unsigned char *>(dest_mip_buffer);
            unsigned char const * src = static_cast<unsigned char const *>(source);
            unsigned int row_bytes = dest_mip_desc.WidthInBlocks * dest_mip_desc.BytesPerBlock;
            for (unsigned int row = 0; row < dest_mip_desc.HeightInBlocks; row++)
            {
                assert_decomp(dst + row_bytes <= dest_base_bits + dest_bytes, XENON_D3D_FUNCTIONS_FILE, 1550);
                memcpy(dst, src, row_bytes);
                dst += dest_mip_desc.RowPitch;
                src += source_row_pitch_in_bytes;
            }
        }
        else if (XGIsCompressedFormat(dest_desc.Format) && !XGIsCompressedFormat(source_format) &&
            (source_gpu_format == GPUTEXTUREFORMAT_8 ||
             source_gpu_format == GPUTEXTUREFORMAT_8_8 ||
             source_format == D3DFMT_LIN_A8R8G8B8 ||
             source_format == D3DFMT_LIN_X8R8G8B8 ||
             source_format == D3DFMT_LIN_A32B32G32R32F))
        {
            bool fixed_up = fixup_source_texture_for_xg_compression(
                source, source_width, source_height, source_row_pitch_in_bytes, source_format, dest_mip_desc);
            real_math_disable_fpu_exceptions();
            HRESULT hr = XGCompressSurface(
                dest_mip_buffer, dest_mip_desc.RowPitch, dest_mip_desc.Width, dest_mip_desc.Height,
                dest_mip_desc.Format, NULL, source, source_row_pitch_in_bytes, source_format, NULL, 16, 0.5f);
            real_math_recover_fpu_exceptions();
            assert_decomp(hr == D3D_OK, XENON_D3D_FUNCTIONS_FILE, 1589);
            if (fixed_up)
            {
                delete static_cast<unsigned char *>(source);
            }
        }
        else
        {
            assert_decomp(false && "bitmap:import: unsupported bitmap compression", XENON_D3D_FUNCTIONS_FILE, 1599);
        }
    }
    else
    {
        if (MAKELINFMT(dest_desc.Format) == source_format)
        {
            GPUTEXTUREFORMAT tiled_gpu_format = static_cast<GPUTEXTUREFORMAT>(XGGetGpuFormat(dest_desc.Format));
            assert_decomp(false, XENON_D3D_FUNCTIONS_FILE, 1625);
            {
                static volatile long category = -1;
                s_event_properties properties = { _event_critical, 0, category };
                c_event_wrapper event_wrapper(&properties);
                if (event_query(&properties))
                {
                    long event_id = event_wrapper.process("copy from linear to tiled format may overrun buffer (bug in XGTileTextureLevel) - use tile_2d_texture instead");
                    if (properties.category_index == -1)
                    {
                        event_store_category(event_id, &category);
                    }
                }
            }
            XGTileTextureLevel(
                dest_desc.Width, dest_desc.Height, dest_mip_level, tiled_gpu_format, 0,
                dest_mip_buffer, NULL, source, source_row_pitch_in_bytes, NULL);
        }
        else
        {
            assert_decomp(false && "Cannot copy from tiled to untiled texture and change pixel format at the same time", XENON_D3D_FUNCTIONS_FILE, 1643);
        }
    }
}

void copy_to_array_texture(
    void * destination_texture_handle,
    int dest_image_index,
    int dest_mip_level,
    unsigned int dest_bytes,
    void * source,
    int source_width,
    int source_height,
    int source_row_pitch_in_bytes,
    _D3DFORMAT source_format,
    unsigned long flags)
{
    assert_decomp(destination_texture_handle && source, XENON_D3D_FUNCTIONS_FILE, 1660);
    assert_decomp(dest_mip_level >= 0, XENON_D3D_FUNCTIONS_FILE, 1661);
    assert_decomp(dest_image_index >= 0, XENON_D3D_FUNCTIONS_FILE, 1662);
    assert_decomp(MAKELINFMT(source_format) == source_format, XENON_D3D_FUNCTIONS_FILE, 1663);
    D3DBaseTexture * dest_texture = static_cast<D3DBaseTexture *>(destination_texture_handle);
    assert_decomp((unsigned int) dest_mip_level < dest_texture->GetLevelCount(), XENON_D3D_FUNCTIONS_FILE, 1666);
    assert_decomp(XGBytesPerPixelFromFormat(source_format) * source_width * (XGIsCompressedFormat(source_format) ? 4 : 1) <= (unsigned int) source_row_pitch_in_bytes, XENON_D3D_FUNCTIONS_FILE, 1667);

    XGTEXTURE_DESC dest_desc;
    memset(&dest_desc, dest_mip_level, sizeof(dest_desc));
    XGGetTextureDesc(dest_texture, 0, &dest_desc);
    unsigned char * dest_base_bits = reinterpret_cast<unsigned char *>(dest_texture->Format.BaseAddress << 12);
    void * dest_mip_buffer = get_mipmap_buffer(dest_texture, dest_mip_level, dest_image_index);
    assert_decomp(dest_base_bits, XENON_D3D_FUNCTIONS_FILE, 1677);

    XGTEXTURE_DESC dest_mip_desc;
    memset(&dest_mip_desc, 0, sizeof(dest_mip_desc));
    XGGetTextureDesc(dest_texture, dest_mip_level, &dest_mip_desc);
    assert_decomp((UINT) source_width == dest_mip_desc.Width, XENON_D3D_FUNCTIONS_FILE, 1683);
    assert_decomp((UINT) source_height == dest_mip_desc.Height, XENON_D3D_FUNCTIONS_FILE, 1684);
    assert_decomp(dest_desc.WidthInBlocks * dest_desc.BytesPerBlock <= dest_desc.RowPitch, XENON_D3D_FUNCTIONS_FILE, 1685);

    GPUTEXTUREFORMAT dest_gpu_format = static_cast<GPUTEXTUREFORMAT>(XGGetGpuFormat(dest_desc.Format));
    bool tiled = dest_texture->Format.Tiled;
    bool mip_border_size = dest_texture->Format.BorderSize;
    assert_decomp(!tiled, XENON_D3D_FUNCTIONS_FILE, 1690);

    unsigned int dest_mip_tail_offset = XGGetMipTailLevelOffset(dest_desc.Width, dest_desc.Height, dest_desc.Depth, dest_mip_level, dest_gpu_format, tiled, mip_border_size);
    unsigned int dest_mipmap_offset = get_mipmap_offset(dest_texture, dest_mip_level, dest_image_index);
    assert_decomp(dest_mipmap_offset + dest_mip_desc.SlicePitch <= dest_bytes + dest_mip_tail_offset, XENON_D3D_FUNCTIONS_FILE, 1707);

    tagRECT bounds;
    bounds.left = bounds.top = 0;
    bounds.right = dest_mip_desc.Width - 1;
    bounds.bottom = dest_mip_desc.Height - 1;
    unsigned int source_gpu_format = XGGetGpuFormat(source_format);

    if (MAKELINFMT(dest_desc.Format) == dest_desc.Format)
    {
        if (dest_desc.Format == source_format)
        {
            unsigned char * dst = static_cast<unsigned char *>(dest_mip_buffer);
            unsigned char const * src = static_cast<unsigned char const *>(source);
            unsigned int row_bytes = dest_mip_desc.WidthInBlocks * dest_mip_desc.BytesPerBlock;
            for (unsigned int row = 0; row < dest_mip_desc.HeightInBlocks; row++)
            {
                assert_decomp(dst + row_bytes <= dest_base_bits + dest_bytes, XENON_D3D_FUNCTIONS_FILE, 1727);
                memcpy(dst, src, row_bytes);
                dst += dest_mip_desc.RowPitch;
                src += source_row_pitch_in_bytes;
            }
        }
        else if (XGIsCompressedFormat(dest_desc.Format) && !XGIsCompressedFormat(source_format) &&
            (source_gpu_format == GPUTEXTUREFORMAT_8 ||
             source_gpu_format == GPUTEXTUREFORMAT_8_8 ||
             source_format == D3DFMT_LIN_A8R8G8B8 ||
             source_format == D3DFMT_LIN_X8R8G8B8 ||
             source_format == D3DFMT_LIN_A32B32G32R32F))
        {
            bool fixed_up = fixup_source_texture_for_xg_compression(
                source, source_width, source_height, source_row_pitch_in_bytes, source_format, dest_mip_desc);
            real_math_disable_fpu_exceptions();
            HRESULT hr = XGCompressSurface(
                dest_mip_buffer, dest_mip_desc.RowPitch, dest_mip_desc.Width, dest_mip_desc.Height,
                dest_mip_desc.Format, NULL, source, source_row_pitch_in_bytes, source_format, NULL, flags, 0.5f);
            real_math_recover_fpu_exceptions();
            assert_decomp(hr == D3D_OK, XENON_D3D_FUNCTIONS_FILE, 1769);
            if (fixed_up)
            {
                delete static_cast<unsigned char *>(source);
            }
        }
        else
        {
            HRESULT hr = XGCopySurface(
                dest_mip_buffer, dest_mip_desc.RowPitch, dest_mip_desc.Width, dest_mip_desc.Height,
                dest_mip_desc.Format, NULL, source, source_row_pitch_in_bytes, source_format, NULL, 0, 0.0f);
            assert_decomp(hr == D3D_OK, XENON_D3D_FUNCTIONS_FILE, 1800);
        }
    }
    else
    {
        if (MAKELINFMT(dest_desc.Format) == source_format)
        {
            GPUTEXTUREFORMAT tiled_gpu_format = static_cast<GPUTEXTUREFORMAT>(XGGetGpuFormat(dest_desc.Format));
            assert_decomp(false, XENON_D3D_FUNCTIONS_FILE, 1807);
            {
                static volatile long category = -1;
                s_event_properties properties = { _event_critical, 0, category };
                c_event_wrapper event_wrapper(&properties);
                if (event_query(&properties))
                {
                    long event_id = event_wrapper.process("copy from linear to tiled format may overrun buffer (bug in XGTileTextureLevel) - use tile_2d_texture instead");
                    if (properties.category_index == -1)
                    {
                        event_store_category(event_id, &category);
                    }
                }
            }
            XGTileTextureLevel(
                dest_desc.Width, dest_desc.Height, dest_mip_level, tiled_gpu_format, 0,
                dest_mip_buffer, NULL, source, source_row_pitch_in_bytes, NULL);
        }
        else
        {
            assert_decomp(false && "Cannot copy from tiled to untiled texture and change pixel format at the same time", XENON_D3D_FUNCTIONS_FILE, 1825);
        }
    }
}

void copy_to_cube_texture(
    void * destination_texture_handle,
    int dest_mip_level,
    int dest_face,
    unsigned int dest_bytes,
    void const * source,
    int source_width,
    int source_row_pitch_in_bytes,
    _D3DFORMAT source_format)
{
    assert_decomp(destination_texture_handle && source, XENON_D3D_FUNCTIONS_FILE, 1840);
    assert_decomp(dest_mip_level >= 0, XENON_D3D_FUNCTIONS_FILE, 1841);
    assert_decomp((dest_face >= 0) && (dest_face < 6), XENON_D3D_FUNCTIONS_FILE, 1842);
    assert_decomp(MAKELINFMT(source_format) == source_format, XENON_D3D_FUNCTIONS_FILE, 1843);
    D3DBaseTexture * dest_texture = static_cast<D3DBaseTexture *>(destination_texture_handle);

    XGTEXTURE_DESC dest_desc;
    memset(&dest_desc, 0, sizeof(dest_desc));
    XGGetTextureDesc(dest_texture, 0, &dest_desc);
    unsigned char * dest_base_bits = reinterpret_cast<unsigned char *>(dest_texture->Format.BaseAddress << 12);
    assert_decomp(dest_texture->Format.Dimension == GPUDIMENSION_CUBEMAP, XENON_D3D_FUNCTIONS_FILE, 1854);
    void * dest_mip_buffer = get_mipmap_buffer(dest_texture, dest_mip_level, dest_face);
    assert_decomp(dest_base_bits, XENON_D3D_FUNCTIONS_FILE, 1857);

    XGTEXTURE_DESC dest_mip_desc;
    memset(&dest_mip_desc, 0, sizeof(dest_mip_desc));
    XGGetTextureDesc(dest_texture, dest_mip_level, &dest_mip_desc);
    assert_decomp((UINT) source_width == dest_mip_desc.Width, XENON_D3D_FUNCTIONS_FILE, 1863);
    assert_decomp((UINT) source_width == dest_mip_desc.Height, XENON_D3D_FUNCTIONS_FILE, 1864);

    tagRECT bounds;
    bounds.left = bounds.top = 0;
    bounds.right = dest_mip_desc.Width;
    bounds.bottom = dest_mip_desc.Height;

    if (MAKELINFMT(dest_desc.Format) == dest_desc.Format)
    {
        if (dest_desc.Format == source_format)
        {
            unsigned char * dst = static_cast<unsigned char *>(dest_mip_buffer);
            unsigned char const * src = static_cast<unsigned char const *>(source);
            unsigned int row_bytes = dest_mip_desc.WidthInBlocks * dest_mip_desc.BytesPerBlock;
            for (unsigned int row = 0; row < dest_mip_desc.HeightInBlocks; row++)
            {
                assert_decomp(dst + row_bytes <= dest_base_bits + dest_bytes, XENON_D3D_FUNCTIONS_FILE, 1882);
                memcpy(dst, src, row_bytes);
                dst += dest_mip_desc.RowPitch;
                src += source_row_pitch_in_bytes;
            }
        }
        else if (XGIsCompressedFormat(dest_desc.Format) && !XGIsCompressedFormat(source_format) &&
            (source_format == D3DFMT_LIN_V8U8 ||
             source_format == D3DFMT_LIN_A8R8G8B8 ||
             source_format == D3DFMT_LIN_X8R8G8B8 ||
             source_format == D3DFMT_LIN_A32B32G32R32F))
        {
            real_math_disable_fpu_exceptions();
            HRESULT hr = XGCompressSurface(
                dest_mip_buffer, dest_mip_desc.RowPitch, dest_mip_desc.Width, dest_mip_desc.Height,
                dest_mip_desc.Format, NULL, source, source_row_pitch_in_bytes,
                (source_format == D3DFMT_LIN_V8U8) ? D3DFMT_LIN_G8R8 : source_format, NULL, 16, 0.5f);
            assert_decomp(hr == D3D_OK, XENON_D3D_FUNCTIONS_FILE, 1911);
            real_math_recover_fpu_exceptions();
        }
        else
        {
            static volatile long category = -1;
            s_event_properties properties = { _event_critical, 0, category };
            c_event_wrapper event_wrapper(&properties);
            if (event_query(&properties))
            {
                long event_id = event_wrapper.process("XGCopySurface may contain bugs - erratic behavior possible");
                if (properties.category_index == -1)
                {
                    event_store_category(event_id, &category);
                }
            }
        }
    }
    else
    {
        if (MAKELINFMT(dest_desc.Format) == source_format)
        {
            GPUTEXTUREFORMAT tiled_gpu_format = static_cast<GPUTEXTUREFORMAT>(XGGetGpuFormat(dest_desc.Format));
            assert_decomp(false, XENON_D3D_FUNCTIONS_FILE, 1940);
            {
                static volatile long category = -1;
                s_event_properties properties = { _event_critical, 0, category };
                c_event_wrapper event_wrapper(&properties);
                if (event_query(&properties))
                {
                    long event_id = event_wrapper.process("###WARNING: copy from linear to tiled format may overrun buffer (bug in XGTileTextureLevel) - use tile_2d_texture instead");
                    if (properties.category_index == -1)
                    {
                        event_store_category(event_id, &category);
                    }
                }
            }
            XGTileTextureLevel(
                dest_desc.Width, dest_desc.Height, dest_mip_level, tiled_gpu_format, 0,
                dest_mip_buffer, NULL, source, source_row_pitch_in_bytes, &bounds);
        }
        else
        {
            assert_decomp(false && "Cannot copy from tiled to untiled texture and change pixel format at the same time", XENON_D3D_FUNCTIONS_FILE, 1959);
        }
    }
}

void copy_to_3d_texture(
    void * destination_texture_handle,
    int dest_mip_level,
    unsigned int dest_bytes,
    void const * source,
    int source_width,
    int source_height,
    int source_depth,
    int source_row_pitch_in_bytes,
    int source_slice_pitch_in_bytes,
    _D3DFORMAT source_format)
{
    assert_decomp(destination_texture_handle && source, XENON_D3D_FUNCTIONS_FILE, 1980);
    assert_decomp(dest_mip_level >= 0, XENON_D3D_FUNCTIONS_FILE, 1981);
    assert_decomp(MAKELINFMT(source_format) == source_format, XENON_D3D_FUNCTIONS_FILE, 1982);
    D3DBaseTexture * dest_texture = static_cast<D3DBaseTexture *>(destination_texture_handle);
    assert_decomp(dest_mip_level < (int) dest_texture->GetLevelCount(), XENON_D3D_FUNCTIONS_FILE, 1985);
    assert_decomp(XGBytesPerPixelFromFormat(source_format) * source_width * (XGIsCompressedFormat(source_format) ? 4 : 1) <= (UINT) source_row_pitch_in_bytes, XENON_D3D_FUNCTIONS_FILE, 1986);

    XGTEXTURE_DESC dest_desc;
    memset(&dest_desc, 0, sizeof(dest_desc));
    XGGetTextureDesc(dest_texture, 0, &dest_desc);
    unsigned char * dest_base_bits = reinterpret_cast<unsigned char *>(dest_texture->Format.BaseAddress << 12);
    void * dest_mip_buffer = get_mipmap_buffer(dest_texture, dest_mip_level, 0);
    assert_decomp(dest_base_bits, XENON_D3D_FUNCTIONS_FILE, 1996);

    XGTEXTURE_DESC dest_mip_desc;
    memset(&dest_mip_desc, 0, sizeof(dest_mip_desc));
    XGGetTextureDesc(dest_texture, dest_mip_level, &dest_mip_desc);
    assert_decomp((UINT) source_width == dest_mip_desc.Width, XENON_D3D_FUNCTIONS_FILE, 2002);
    assert_decomp((UINT) source_height == dest_mip_desc.Height, XENON_D3D_FUNCTIONS_FILE, 2003);
    assert_decomp(dest_desc.WidthInBlocks * dest_desc.BytesPerBlock <= dest_desc.RowPitch, XENON_D3D_FUNCTIONS_FILE, 2004);

    GPUTEXTUREFORMAT dest_gpu_format = static_cast<GPUTEXTUREFORMAT>(XGGetGpuFormat(dest_desc.Format));
    bool tiled = dest_texture->Format.Tiled;
    bool mip_border_size = dest_texture->Format.BorderSize;
    unsigned int dest_mip_tail_offset = XGGetMipTailLevelOffset(dest_desc.Width, dest_desc.Height, 1, dest_mip_level, dest_gpu_format, tiled, mip_border_size);
    unsigned int dest_mipmap_offset = get_mipmap_offset(dest_texture, dest_mip_level, 0);
    assert_decomp(dest_mipmap_offset + dest_mip_desc.SlicePitch <= dest_bytes + dest_mip_tail_offset, XENON_D3D_FUNCTIONS_FILE, 2024);

    tagRECT bounds;
    bounds.left = bounds.top = 0;
    bounds.right = dest_mip_desc.Width - 1;
    bounds.bottom = dest_mip_desc.Height - 1;

    if (MAKELINFMT(dest_desc.Format) == dest_desc.Format)
    {
        if (dest_desc.Format == source_format)
        {
            unsigned int row_bytes = dest_mip_desc.WidthInBlocks * dest_mip_desc.BytesPerBlock;
            for (unsigned int slice = 0; slice < dest_mip_desc.DepthInBlocks; slice++)
            {
                unsigned char * dst = static_cast<unsigned char *>(dest_mip_buffer) + dest_mip_desc.SlicePitch * slice;
                unsigned char const * src = static_cast<unsigned char const *>(source) + source_slice_pitch_in_bytes * slice;
                for (unsigned int row = 0; row < dest_mip_desc.HeightInBlocks; row++)
                {
                    assert_decomp(dst + row_bytes <= dest_base_bits + dest_bytes, XENON_D3D_FUNCTIONS_FILE, 2045);
                    memcpy(dst, src, row_bytes);
                    dst += dest_mip_desc.RowPitch;
                    src += source_row_pitch_in_bytes;
                }
            }
        }
        else if (XGIsCompressedFormat(dest_desc.Format) && !XGIsCompressedFormat(source_format) &&
            (source_format == D3DFMT_LIN_V8U8 ||
             source_format == D3DFMT_LIN_A8R8G8B8 ||
             source_format == D3DFMT_LIN_X8R8G8B8 ||
             source_format == D3DFMT_LIN_A32B32G32R32F))
        {
            real_math_disable_fpu_exceptions();
            HRESULT hr = XGCompressVolume(
                dest_mip_buffer, dest_mip_desc.RowPitch, dest_mip_desc.SlicePitch,
                dest_mip_desc.Width, dest_mip_desc.Height, dest_mip_desc.Depth,
                dest_mip_desc.Format, NULL, source, source_row_pitch_in_bytes, source_slice_pitch_in_bytes,
                (source_format == D3DFMT_LIN_V8U8) ? D3DFMT_LIN_G8R8 : source_format, NULL, 16, 0.5f);
            real_math_recover_fpu_exceptions();
            assert_decomp(hr == D3D_OK, XENON_D3D_FUNCTIONS_FILE, 2078);
        }
        else
        {
            static volatile long category = -1;
            s_event_properties properties = { _event_critical, 0, category };
            c_event_wrapper event_wrapper(&properties);
            if (event_query(&properties))
            {
                long event_id = event_wrapper.process("XGCopyVolume may contain bugs - erratic behavior possible");
                if (properties.category_index == -1)
                {
                    event_store_category(event_id, &category);
                }
            }
        }
    }
    else
    {
        assert_decomp(false && "Cannot copy from tiled to untiled texture", XENON_D3D_FUNCTIONS_FILE, 2108);
    }
}

void tile_2d_texture(void * source_untiled_texture_handle, unsigned long source_bytes, void * destination_tiled_texture_handle, unsigned long destination_bytes)
{
    assert_decomp(source_untiled_texture_handle && destination_tiled_texture_handle, XENON_D3D_FUNCTIONS_FILE, 2119);
    D3DBaseTexture * source_texture = static_cast<D3DBaseTexture *>(source_untiled_texture_handle);
    D3DBaseTexture * destination_texture = static_cast<D3DBaseTexture *>(destination_tiled_texture_handle);
    unsigned int mip_count = source_texture->GetLevelCount();
    assert_decomp(mip_count == destination_texture->GetLevelCount(), XENON_D3D_FUNCTIONS_FILE, 2125);

    XGTEXTURE_DESC source_desc;
    XGTEXTURE_DESC destination_desc;
    memset(&source_desc, 0, sizeof(source_desc));
    memset(&destination_desc, 0, sizeof(destination_desc));
    XGGetTextureDesc(source_texture, 0, &source_desc);
    XGGetTextureDesc(destination_texture, 0, &destination_desc);
    assert_decomp(source_desc.Width == destination_desc.Width, XENON_D3D_FUNCTIONS_FILE, 2134);
    assert_decomp(source_desc.Height == destination_desc.Height, XENON_D3D_FUNCTIONS_FILE, 2135);
    assert_decomp(source_desc.Depth == destination_desc.Depth, XENON_D3D_FUNCTIONS_FILE, 2136);
    assert_decomp(source_desc.BitsPerPixel == destination_desc.BitsPerPixel, XENON_D3D_FUNCTIONS_FILE, 2137);
    assert_decomp(source_desc.BytesPerBlock == destination_desc.BytesPerBlock, XENON_D3D_FUNCTIONS_FILE, 2138);
    assert_decomp(source_texture->Format.Dimension == GPUDIMENSION_2D, XENON_D3D_FUNCTIONS_FILE, 2140);
    assert_decomp(destination_texture->Format.Dimension == GPUDIMENSION_2D, XENON_D3D_FUNCTIONS_FILE, 2141);
    assert_decomp(source_desc.Format == MAKELINFMT(destination_desc.Format), XENON_D3D_FUNCTIONS_FILE, 2143);
    assert_decomp(destination_desc.Format != MAKELINFMT(destination_desc.Format), XENON_D3D_FUNCTIONS_FILE, 2144);
    assert_decomp((source_desc.Flags & XGTDESC_TILED) == 0, XENON_D3D_FUNCTIONS_FILE, 2145);
    assert_decomp((destination_desc.Flags & XGTDESC_TILED) != 0, XENON_D3D_FUNCTIONS_FILE, 2146);
    assert_decomp(!source_texture->Format.Tiled, XENON_D3D_FUNCTIONS_FILE, 2147);
    assert_decomp(destination_texture->Format.Tiled, XENON_D3D_FUNCTIONS_FILE, 2148);
    assert_decomp(source_texture->Format.PackedMips == destination_texture->Format.PackedMips, XENON_D3D_FUNCTIONS_FILE, 2149);

    GPUTEXTUREFORMAT mip_gpu_format = static_cast<GPUTEXTUREFORMAT>(XGGetGpuFormat(destination_desc.Format));
    unsigned char * source_buffer = reinterpret_cast<unsigned char *>(source_texture->Format.BaseAddress << 12);
    unsigned char * destination_buffer = reinterpret_cast<unsigned char *>(destination_texture->Format.BaseAddress << 12);
    unsigned int source_packed_mip_start = XGGetMipTailBaseLevel(source_desc.Width, source_desc.Height, source_texture->Format.BorderSize);
    assert_decomp((mip_count == 1) || (source_packed_mip_start >= 0), XENON_D3D_FUNCTIONS_FILE, 2159);
    assert_decomp((mip_count == 1) || (source_texture->Format.PackedMips), XENON_D3D_FUNCTIONS_FILE, 2160);

    for (unsigned int mip_level = 0; mip_level < MIN(mip_count, source_packed_mip_start + 1); mip_level++)
    {
        XGTEXTURE_DESC source_mip_desc;
        XGTEXTURE_DESC dest_mip_desc;
        memset(&source_mip_desc, 0, sizeof(source_mip_desc));
        XGGetTextureDesc(source_texture, mip_level, &source_mip_desc);
        memset(&dest_mip_desc, 0, sizeof(dest_mip_desc));
        XGGetTextureDesc(destination_texture, mip_level, &dest_mip_desc);
        assert_decomp((source_mip_desc.Flags & XGTDESC_TILED) == 0, XENON_D3D_FUNCTIONS_FILE, 2172);
        assert_decomp((dest_mip_desc.Flags & XGTDESC_TILED) != 0, XENON_D3D_FUNCTIONS_FILE, 2173);

        void * dest_mip_buffer = get_mipmap_buffer(destination_texture, mip_level, 0);
        unsigned int dest_blocks_wide;
        void * source_mip_buffer = get_mipmap_buffer(source_texture, mip_level, 0);
        unsigned char * dest_mip_tile_buffer = static_cast<unsigned char *>(dest_mip_buffer);
        unsigned char * source_mip_tile_buffer = static_cast<unsigned char *>(source_mip_buffer);
        dest_blocks_wide = source_mip_desc.WidthInBlocks;
        unsigned int dest_height_blocks = source_mip_desc.HeightInBlocks;
        unsigned int dest_row_pitch_in_blocks = dest_mip_desc.RowPitch / dest_mip_desc.BytesPerBlock;
        unsigned int source_row_pitch_in_bytes = source_mip_desc.RowPitch;

        if (destination_texture->Format.PackedMips)
        {
            unsigned int tail_offset = XGGetMipTailLevelOffset(
                destination_desc.Width, destination_desc.Height, destination_desc.Depth,
                mip_level, mip_gpu_format, destination_texture->Format.Tiled, destination_texture->Format.BorderSize);
            dest_mip_tile_buffer -= tail_offset;
            if (mip_level == source_packed_mip_start)
            {
                XGMIPTAIL_DESC dest_mip_tail_desc;
                XGGetMipTailDesc(destination_texture, &dest_mip_tail_desc);
                dest_blocks_wide = dest_mip_tail_desc.WidthInBlocks;
                dest_height_blocks = dest_mip_tail_desc.HeightInBlocks;
                assert_decomp(dest_row_pitch_in_blocks == dest_mip_tail_desc.RowPitch / dest_mip_tail_desc.BytesPerBlock, XENON_D3D_FUNCTIONS_FILE, 2206);
            }
        }
        if (source_texture->Format.PackedMips)
        {
            unsigned int src_tail_offset = XGGetMipTailLevelOffset(
                source_desc.Width, source_desc.Height, source_desc.Depth,
                mip_level, mip_gpu_format, source_texture->Format.Tiled, source_texture->Format.BorderSize);
            source_mip_tile_buffer -= src_tail_offset;
            if (mip_level == source_packed_mip_start)
            {
                XGMIPTAIL_DESC source_mip_tail_desc;
                XGGetMipTailDesc(source_texture, &source_mip_tail_desc);
                assert_decomp(source_row_pitch_in_bytes == source_mip_tail_desc.RowPitch, XENON_D3D_FUNCTIONS_FILE, 2227);
            }
        }

        assert_decomp(dest_mip_tile_buffer >= destination_buffer, XENON_D3D_FUNCTIONS_FILE, 2231);
        assert_decomp(source_mip_tile_buffer >= source_buffer, XENON_D3D_FUNCTIONS_FILE, 2232);

        unsigned char const * src_scanline = source_mip_tile_buffer;
        for (unsigned int block_y = 0; block_y < dest_height_blocks; block_y++)
        {
            unsigned char const * source_block = src_scanline;
            for (unsigned int block_x = 0; block_x < dest_blocks_wide; block_x++)
            {
                unsigned int tiled_offset = XGAddress2DTiledOffset(block_x, block_y, dest_row_pitch_in_blocks, dest_mip_desc.BytesPerBlock);
                unsigned char * dest_block = dest_mip_tile_buffer + tiled_offset * dest_mip_desc.BytesPerBlock;
                assert_decomp(dest_block + dest_mip_desc.BytesPerBlock <= destination_buffer + destination_bytes, XENON_D3D_FUNCTIONS_FILE, 2243);
                assert_decomp(source_block + dest_mip_desc.BytesPerBlock <= source_buffer + source_bytes, XENON_D3D_FUNCTIONS_FILE, 2244);
                memcpy(dest_block, source_block, dest_mip_desc.BytesPerBlock);
                source_block += source_mip_desc.BytesPerBlock;
            }
            src_scanline += source_row_pitch_in_bytes;
        }
    }
}

void tile_cube_or_array_texture(void * source_untiled_texture_handle, unsigned long source_bytes, void * destination_tiled_texture_handle, unsigned long destination_bytes, long slice_count)
{
    assert_decomp(source_untiled_texture_handle && destination_tiled_texture_handle, XENON_D3D_FUNCTIONS_FILE, 2274);
    D3DBaseTexture * source_texture = static_cast<D3DBaseTexture *>(source_untiled_texture_handle);
    D3DBaseTexture * destination_texture = static_cast<D3DBaseTexture *>(destination_tiled_texture_handle);
    unsigned int mip_count = source_texture->GetLevelCount();
    assert_decomp(mip_count == destination_texture->GetLevelCount(), XENON_D3D_FUNCTIONS_FILE, 2280);

    XGTEXTURE_DESC source_desc;
    XGTEXTURE_DESC destination_desc;
    memset(&source_desc, 0, sizeof(source_desc));
    memset(&destination_desc, 0, sizeof(destination_desc));
    XGGetTextureDesc(source_texture, 0, &source_desc);
    XGGetTextureDesc(destination_texture, 0, &destination_desc);
    assert_decomp(source_desc.Width == destination_desc.Width, XENON_D3D_FUNCTIONS_FILE, 2289);
    assert_decomp(source_desc.Height == destination_desc.Height, XENON_D3D_FUNCTIONS_FILE, 2290);
    assert_decomp(source_desc.Depth == destination_desc.Depth, XENON_D3D_FUNCTIONS_FILE, 2291);
    assert_decomp(source_desc.Format == MAKELINFMT(destination_desc.Format), XENON_D3D_FUNCTIONS_FILE, 2292);
    assert_decomp(destination_desc.Format != MAKELINFMT(destination_desc.Format), XENON_D3D_FUNCTIONS_FILE, 2293);
    assert_decomp((source_desc.Flags & XGTDESC_TILED) == 0, XENON_D3D_FUNCTIONS_FILE, 2294);
    assert_decomp((destination_desc.Flags & XGTDESC_TILED) != 0, XENON_D3D_FUNCTIONS_FILE, 2295);
    assert_decomp(source_desc.BitsPerPixel == destination_desc.BitsPerPixel, XENON_D3D_FUNCTIONS_FILE, 2297);
    assert_decomp((source_texture->Format.Dimension == GPUDIMENSION_CUBEMAP) || (source_texture->Format.Dimension == GPUDIMENSION_2D), XENON_D3D_FUNCTIONS_FILE, 2299);
    assert_decomp((destination_texture->Format.Dimension == GPUDIMENSION_CUBEMAP) || (destination_texture->Format.Dimension == GPUDIMENSION_2D), XENON_D3D_FUNCTIONS_FILE, 2300);

    GPUTEXTUREFORMAT mip_gpu_format = static_cast<GPUTEXTUREFORMAT>(XGGetGpuFormat(destination_desc.Format));
    unsigned char * source_buffer = reinterpret_cast<unsigned char *>(source_texture->Format.BaseAddress << 12);
    unsigned char * destination_buffer = reinterpret_cast<unsigned char *>(destination_texture->Format.BaseAddress << 12);
    unsigned int source_packed_mip_start = XGGetMipTailBaseLevel(source_desc.Width, source_desc.Height, source_texture->Format.BorderSize);
    assert_decomp((mip_count == 1) || (source_packed_mip_start >= 0), XENON_D3D_FUNCTIONS_FILE, 2310);
    assert_decomp((mip_count == 1) || (source_texture->Format.PackedMips), XENON_D3D_FUNCTIONS_FILE, 2311);

    for (unsigned int mip_level = 0; mip_level < MIN(mip_count, source_packed_mip_start + 1); mip_level++)
    {
        XGTEXTURE_DESC source_mip_desc;
        XGTEXTURE_DESC dest_mip_desc;
        memset(&source_mip_desc, 0, sizeof(source_mip_desc));
        XGGetTextureDesc(source_texture, mip_level, &source_mip_desc);
        memset(&dest_mip_desc, 0, sizeof(dest_mip_desc));
        XGGetTextureDesc(destination_texture, mip_level, &dest_mip_desc);
        assert_decomp((source_mip_desc.Flags & XGTDESC_TILED) == 0, XENON_D3D_FUNCTIONS_FILE, 2323);
        assert_decomp((dest_mip_desc.Flags & XGTDESC_TILED) != 0, XENON_D3D_FUNCTIONS_FILE, 2324);

        for (int slice = 0; slice < slice_count; slice++)
        {
            void * dest_mip_buffer = get_mipmap_buffer(destination_texture, mip_level, slice);
            unsigned int dest_blocks_wide;
            void * source_mip_buffer = get_mipmap_buffer(source_texture, mip_level, slice);
            unsigned char * dest_mip_tile_buffer = static_cast<unsigned char *>(dest_mip_buffer);
            unsigned char * source_mip_tile_buffer = static_cast<unsigned char *>(source_mip_buffer);
            dest_blocks_wide = source_mip_desc.WidthInBlocks;
            unsigned int dest_height_blocks = source_mip_desc.HeightInBlocks;
            unsigned int dest_row_pitch_in_blocks = dest_mip_desc.RowPitch / dest_mip_desc.BytesPerBlock;
            unsigned int source_row_pitch_in_bytes = source_mip_desc.RowPitch;

            if (destination_texture->Format.PackedMips)
            {
                unsigned int tail_offset = XGGetMipTailLevelOffset(
                    destination_desc.Width, destination_desc.Height, 1,
                    mip_level, mip_gpu_format, destination_texture->Format.Tiled, destination_texture->Format.BorderSize);
                dest_mip_tile_buffer -= tail_offset;
                if (mip_level == source_packed_mip_start)
                {
                    XGMIPTAIL_DESC dest_mip_tail_desc;
                    XGGetMipTailDesc(destination_texture, &dest_mip_tail_desc);
                    dest_blocks_wide = dest_mip_tail_desc.WidthInBlocks;
                    dest_height_blocks = dest_mip_tail_desc.HeightInBlocks;
                    assert_decomp(dest_row_pitch_in_blocks == dest_mip_tail_desc.RowPitch / dest_mip_tail_desc.BytesPerBlock, XENON_D3D_FUNCTIONS_FILE, 2359);
                }
            }
            if (source_texture->Format.PackedMips)
            {
                unsigned int src_tail_offset = XGGetMipTailLevelOffset(
                    source_desc.Width, source_desc.Height, 1,
                    mip_level, mip_gpu_format, source_texture->Format.Tiled, source_texture->Format.BorderSize);
                source_mip_tile_buffer -= src_tail_offset;
                if (mip_level == source_packed_mip_start)
                {
                    XGMIPTAIL_DESC source_mip_tail_desc;
                    XGGetMipTailDesc(source_texture, &source_mip_tail_desc);
                    assert_decomp(source_row_pitch_in_bytes == source_mip_tail_desc.RowPitch, XENON_D3D_FUNCTIONS_FILE, 2380);
                }
            }

            assert_decomp(dest_mip_tile_buffer >= destination_buffer, XENON_D3D_FUNCTIONS_FILE, 2384);
            assert_decomp(source_mip_tile_buffer >= source_buffer, XENON_D3D_FUNCTIONS_FILE, 2385);

            unsigned char const * src_scanline = source_mip_tile_buffer;
            for (unsigned int block_y = 0; block_y < dest_height_blocks; block_y++)
            {
                unsigned char const * source_block = src_scanline;
                for (unsigned int block_x = 0; block_x < dest_blocks_wide; block_x++)
                {
                    unsigned int tiled_offset = XGAddress2DTiledOffset(block_x, block_y, dest_row_pitch_in_blocks, dest_mip_desc.BytesPerBlock);
                    unsigned char * dest_block = dest_mip_tile_buffer + tiled_offset * dest_mip_desc.BytesPerBlock;
                    assert_decomp(dest_block + dest_mip_desc.BytesPerBlock <= destination_buffer + destination_bytes, XENON_D3D_FUNCTIONS_FILE, 2396);
                    assert_decomp(source_block + dest_mip_desc.BytesPerBlock <= source_buffer + source_bytes, XENON_D3D_FUNCTIONS_FILE, 2397);
                    memcpy(dest_block, source_block, dest_mip_desc.BytesPerBlock);
                    source_block += source_mip_desc.BytesPerBlock;
                }
                src_scanline += source_row_pitch_in_bytes;
            }
        }
    }
}

void tile_3d_texture(void * source_untiled_texture_handle, unsigned long source_bytes, void * destination_tiled_texture_handle, unsigned long destination_bytes)
{
    assert_decomp(source_untiled_texture_handle && destination_tiled_texture_handle, XENON_D3D_FUNCTIONS_FILE, 2429);
    D3DBaseTexture * source_texture = static_cast<D3DBaseTexture *>(source_untiled_texture_handle);
    D3DBaseTexture * destination_texture = static_cast<D3DBaseTexture *>(destination_tiled_texture_handle);
    unsigned int mip_count = source_texture->GetLevelCount();
    assert_decomp(mip_count == destination_texture->GetLevelCount(), XENON_D3D_FUNCTIONS_FILE, 2435);

    XGTEXTURE_DESC source_desc;
    XGTEXTURE_DESC destination_desc;
    memset(&source_desc, 0, sizeof(source_desc));
    memset(&destination_desc, 0, sizeof(destination_desc));
    XGGetTextureDesc(source_texture, 0, &source_desc);
    XGGetTextureDesc(destination_texture, 0, &destination_desc);
    assert_decomp(source_desc.Width == destination_desc.Width, XENON_D3D_FUNCTIONS_FILE, 2444);
    assert_decomp(source_desc.Height == destination_desc.Height, XENON_D3D_FUNCTIONS_FILE, 2445);
    assert_decomp(source_desc.Depth == destination_desc.Depth, XENON_D3D_FUNCTIONS_FILE, 2446);
    assert_decomp(source_desc.Format == MAKELINFMT(destination_desc.Format), XENON_D3D_FUNCTIONS_FILE, 2447);
    assert_decomp(destination_desc.Format != MAKELINFMT(destination_desc.Format), XENON_D3D_FUNCTIONS_FILE, 2448);
    assert_decomp((source_desc.Flags & XGTDESC_TILED) == 0, XENON_D3D_FUNCTIONS_FILE, 2449);
    assert_decomp((destination_desc.Flags & XGTDESC_TILED) != 0, XENON_D3D_FUNCTIONS_FILE, 2450);
    assert_decomp(source_desc.BitsPerPixel == destination_desc.BitsPerPixel, XENON_D3D_FUNCTIONS_FILE, 2452);

    GPUTEXTUREFORMAT gpu_format = static_cast<GPUTEXTUREFORMAT>(XGGetGpuFormat(destination_desc.Format));
    unsigned char * source_buffer = static_cast<unsigned char *>(get_mipmap_buffer(source_texture, 0, 0));
    unsigned char * destination_buffer = static_cast<unsigned char *>(get_mipmap_buffer(destination_texture, 0, 0));

    for (unsigned int mip_level = 0; mip_level < mip_count; mip_level++)
    {
        XGTEXTURE_DESC source_mip_desc;
        XGTEXTURE_DESC dest_mip_desc;
        memset(&source_mip_desc, 0, sizeof(source_mip_desc));
        XGGetTextureDesc(source_texture, mip_level, &source_mip_desc);
        memset(&dest_mip_desc, 0, sizeof(dest_mip_desc));
        XGGetTextureDesc(destination_texture, mip_level, &dest_mip_desc);

        unsigned char * dest_mip_buffer = static_cast<unsigned char *>(get_mipmap_buffer(destination_texture, mip_level, 0));
        unsigned char * source_mip_buffer = static_cast<unsigned char *>(get_mipmap_buffer(source_texture, mip_level, 0));

        assert_decomp(
            source_mip_buffer +
            source_mip_desc.SlicePitch * (source_mip_desc.DepthInBlocks-1) +
            source_mip_desc.RowPitch * (source_mip_desc.HeightInBlocks-1) +
            source_mip_desc.WidthInBlocks * source_mip_desc.BytesPerBlock <= source_buffer + source_bytes,
            XENON_D3D_FUNCTIONS_FILE, 2496);
        assert_decomp(
            dest_mip_buffer +
            dest_mip_desc.SlicePitch * (dest_mip_desc.DepthInBlocks-1) +
            dest_mip_desc.RowPitch * (dest_mip_desc.HeightInBlocks-1) +
            dest_mip_desc.WidthInBlocks * dest_mip_desc.BytesPerBlock <= destination_buffer + destination_bytes,
            XENON_D3D_FUNCTIONS_FILE, 2501);

        XGTileVolumeTextureLevel(
            source_desc.Width, source_desc.Height, source_desc.Depth, mip_level, gpu_format, 0,
            dest_mip_buffer, NULL, source_mip_buffer, source_mip_desc.RowPitch, source_mip_desc.SlicePitch, NULL);
    }
}

}
