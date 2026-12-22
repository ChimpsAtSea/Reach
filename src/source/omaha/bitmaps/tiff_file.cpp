/* ---------- headers */

#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\omaha\\bitmaps\\tiff_file.cpp"

#include <xtl.h>
#include <xgraphics.h>
#include <stdarg.h>
#include <string.h>

#include "omaha\cseries\cseries.h"
#include "core\corelib\cseries\cseries_macros.h"
#include "core\corelib\cseries\cseries_asserts.h"
#include "core\corelib\cseries\cseries_events.h"
#include "core\corelib\cseries\cseries_string.h"
#include "foundation\baselib\memory\debug_memory\debug_memory_allocators.h"
#include "omaha\tag_files\files.h"
#include "omaha\bitmaps\bitmaps.h"
#include "omaha\bitmaps\tiff_file.h"
#include "omaha\math\integer_math.h"
#include "omaha\rasterizer\rasterizer_surfaces.h"

/* ---------- constants */

enum
{
    TIFFTAG_IMAGEWIDTH = 256,
    TIFFTAG_IMAGELENGTH = 257,
    TIFFTAG_BITSPERSAMPLE = 258,
    TIFFTAG_COMPRESSION = 259,
    TIFFTAG_PHOTOMETRIC = 262,
    TIFFTAG_ORIENTATION = 274,
    TIFFTAG_SAMPLESPERPIXEL = 277,
    TIFFTAG_PLANARCONFIG = 284,
    TIFFTAG_SOFTWARE = 305,
    TIFFTAG_COPYRIGHT = 315,
    TIFFTAG_TILEWIDTH = 322,
    TIFFTAG_TILELENGTH = 323,
    TIFFTAG_EXTRASAMPLES = 339,

    COMPRESSION_LZW = 5,
    PHOTOMETRIC_MINISBLACK = 1,
    PHOTOMETRIC_RGB = 2,
    ORIENTATION_TOPLEFT = 1,
    PLANARCONFIG_CONTIG = 1,
    EXTRASAMPLE_UNSPECIFIED = 0,
    EXTRASAMPLE_ASSOCALPHA = 1,
    EXTRASAMPLE_UNASSALPHA = 2,
};

/* ---------- definitions */

struct tiff;
typedef struct tiff TIFF;
typedef void (*TIFFErrorHandler)(char const * module, char const * fmt, va_list ap);

/* ---------- prototypes */

extern "C"
{
    TIFF * TIFFOpen(char const * filename, char const * mode);
    void TIFFClose(TIFF * tif);
    int TIFFGetField(TIFF * tif, unsigned long tag, ...);
    int TIFFGetFieldDefaulted(TIFF * tif, unsigned long tag, ...);
    int TIFFSetField(TIFF * tif, unsigned long tag, ...);
    int TIFFIsTiled(TIFF * tif);
    int TIFFScanlineSize(TIFF * tif);
    int TIFFTileSize(TIFF * tif);
    unsigned long TIFFComputeStrip(TIFF * tif, unsigned long row, unsigned short sample);
    unsigned long TIFFComputeTile(TIFF * tif, unsigned long x, unsigned long y, unsigned long z, unsigned short sample);
    int TIFFReadRGBAImage(TIFF * tif, unsigned long width, unsigned long height, unsigned long * raster, int stop);
    int TIFFReadScanline(TIFF * tif, void * buf, unsigned long row, unsigned short sample);
    int TIFFWriteScanline(TIFF * tif, void * buf, unsigned long row, unsigned short sample);
    int TIFFWriteEncodedStrip(TIFF * tif, unsigned long strip, void * data, int cc);
    unsigned long TIFFWriteEncodedTile(TIFF * tif, unsigned long tile, void * data, int cc);
    TIFFErrorHandler TIFFSetErrorHandler(TIFFErrorHandler handler);
    TIFFErrorHandler TIFFSetWarningHandler(TIFFErrorHandler handler);
    void TIFFSwabLong(unsigned long * lp);
}

extern long cvsnzprintf(char * buffer, unsigned int size, char const * format, va_list list);

void tiff_error_handler(char const * module, char const * fmt, va_list ap);
void tiff_warning_handler(char const * module, char const * fmt, va_list ap);

/* ---------- globals */

/* ---------- public code */

bool tiff_get_bounds(s_file_reference const * file, unsigned long * width, unsigned long * height)
{
    bool success = false;
    char path[256];
    TIFF * tif = TIFFOpen(file_reference_get_path(file, path), "r");

    if (tif)
    {
        TIFFGetField(tif, TIFFTAG_IMAGEWIDTH, width);
        TIFFGetField(tif, TIFFTAG_IMAGELENGTH, height);
        TIFFClose(tif);
        success = true;
    }

    return success;
}

char const * tiff_export(s_file_reference const * file, bitmap_data * bitmap)
{
    char const * error = NULL;
    bitmap_data * temp_bitmap = bitmap;
    short output_format;
    short photometric;
    short samples_per_pixel;
    short bits_per_sample;

    switch (temp_bitmap->format)
    {
    case _bitmap_format_a8:
    case _bitmap_format_y8:
    case _bitmap_format_ay8:
        output_format = _bitmap_format_a8;
        photometric = PHOTOMETRIC_MINISBLACK;
        samples_per_pixel = 1;
        bits_per_sample = 8;
        break;
    case _bitmap_format_r5g6b5:
    case _bitmap_format_a1r5g5b5:
    case _bitmap_format_a4r4g4b4:
    case _bitmap_format_x8r8g8b8:
    case _bitmap_format_a8r8g8b8:
        output_format = _bitmap_format_a8r8g8b8;
        photometric = PHOTOMETRIC_RGB;
        samples_per_pixel = 4;
        bits_per_sample = 8;
        break;
    default:
        output_format = -1;
        photometric = -1;
        samples_per_pixel = -1;
        bits_per_sample = -1;
        error = "invalid bitmap encoding for tiff export.";
        break;
    }

    if (!error)
    {
        char path[256];
        TIFF * tif = TIFFOpen(file_reference_get_path(file, path), "w");

        if (tif)
        {
            long line_bytes = temp_bitmap->width * bitmap_format_get_bits_per_pixel(output_format) / 8;
            unsigned char * buffer = (unsigned char *)debug_malloc(line_bytes, (e_debug_memory_flags)0, __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 134, -1, 0, 0, 0);

            if (buffer)
            {
                TIFFSetField(tif, TIFFTAG_IMAGEWIDTH, (int)temp_bitmap->width);
                TIFFSetField(tif, TIFFTAG_IMAGELENGTH, (int)temp_bitmap->height);
                TIFFSetField(tif, TIFFTAG_COMPRESSION, COMPRESSION_LZW);
                TIFFSetField(tif, TIFFTAG_PHOTOMETRIC, (int)photometric);
                TIFFSetField(tif, TIFFTAG_PLANARCONFIG, PLANARCONFIG_CONTIG);
                TIFFSetField(tif, TIFFTAG_SAMPLESPERPIXEL, (int)samples_per_pixel);
                TIFFSetField(tif, TIFFTAG_BITSPERSAMPLE, (int)bits_per_sample);
                TIFFSetField(tif, TIFFTAG_ORIENTATION, ORIENTATION_TOPLEFT);

                for (short y = 0; y < temp_bitmap->height; y++)
                {
                    void * row_pixels = bitmap_2d_address(temp_bitmap, 0, y, 0);

                    switch (temp_bitmap->format)
                    {
                    case _bitmap_format_a1r5g5b5:
                    {
                        for (short x = 0; x < temp_bitmap->width; x++)
                        {
                            unsigned short px = ((unsigned short const *)row_pixels)[x];
                            buffer[x * 4 + 3] = 0xFF;
                            buffer[x * 4 + 2] = (unsigned char)(((px & 0x1F) << 3) | ((px & 0x1F) << 2));
                            buffer[x * 4 + 1] = (unsigned char)((((px >> 5) & 0x1F) << 3) | (((px >> 5) & 0x1F) << 2));
                            buffer[x * 4 + 0] = (unsigned char)(((px >> 10) << 3) | ((px >> 10) << 2));
                        }
                        break;
                    }
                    case _bitmap_format_r5g6b5:
                    {
                        for (short x = 0; x < temp_bitmap->width; x++)
                        {
                            unsigned short px = ((unsigned short const *)row_pixels)[x];
                            buffer[x * 4 + 3] = 0xFF;
                            buffer[x * 4 + 2] = (unsigned char)(((px & 0x1F) << 3) | ((px & 0x1F) >> 2));
                            buffer[x * 4 + 1] = (unsigned char)((((px >> 5) & 0x3F) << 2) | (((px >> 5) & 0x3F) >> 4));
                            buffer[x * 4 + 0] = (unsigned char)(((px >> 11) << 3) | ((px >> 11) >> 2));
                        }
                        break;
                    }
                    case _bitmap_format_a4r4g4b4:
                    {
                        for (short x = 0; x < temp_bitmap->width; x++)
                        {
                            unsigned short px = ((unsigned short const *)row_pixels)[x];
                            buffer[x * 4 + 3] = (unsigned char)(((px >> 12) & 0xF) << 4 | ((px >> 12) & 0xF));
                            buffer[x * 4 + 2] = (unsigned char)(((px & 0xF) << 4) | (px & 0xF));
                            buffer[x * 4 + 1] = (unsigned char)((((px >> 4) & 0xF) << 4) | ((px >> 4) & 0xF));
                            buffer[x * 4 + 0] = (unsigned char)((((px >> 8) & 0xF) << 4) | ((px >> 8) & 0xF));
                        }
                        break;
                    }
                    case _bitmap_format_x8r8g8b8:
                    {
                        for (short x = 0; x < temp_bitmap->width; x++)
                        {
                            unsigned long px = ((unsigned long const *)row_pixels)[x];
                            buffer[x * 4 + 3] = 0xFF;
                            buffer[x * 4 + 2] = (unsigned char)(px & 0xFF);
                            buffer[x * 4 + 1] = (unsigned char)((px >> 8) & 0xFF);
                            buffer[x * 4 + 0] = (unsigned char)((px >> 16) & 0xFF);
                        }
                        break;
                    }
                    case _bitmap_format_a8r8g8b8:
                    {
                        for (short x = 0; x < temp_bitmap->width; x++)
                        {
                            unsigned long px = ((unsigned long const *)row_pixels)[x];
                            buffer[x * 4 + 3] = (unsigned char)(px >> 24);
                            buffer[x * 4 + 2] = (unsigned char)(px & 0xFF);
                            buffer[x * 4 + 1] = (unsigned char)((px >> 8) & 0xFF);
                            buffer[x * 4 + 0] = (unsigned char)((px >> 16) & 0xFF);
                        }
                        break;
                    }
                    default:
                        memcpy(buffer, row_pixels, line_bytes);
                        break;
                    }

                    if (TIFFWriteScanline(tif, buffer, y, 0) >= 0)
                    {
                    }
                    else
                    {
                        error = "failed to write scanline";
                        break;
                    }
                }

                debug_free(buffer, __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 258);
            }
            else
            {
                error = "out of memory";
            }

            TIFFClose(tif);
        }
        else
        {
            error = "failed to open tiff";
        }
    }

    if (temp_bitmap != bitmap)
    {
        bitmap_delete(temp_bitmap);
    }

    return error;
}

char const * tiff_import(s_file_reference const * file, bitmap_data ** bitmap, short_rectangle2d const * bounds, short desired_format)
{
    char const * error = NULL;

    if (file_exists(file))
    {
        char path[256];
        TIFF * tif = TIFFOpen(file_reference_get_path(file, path), "r");

        if (tif)
        {
            int scanline_bytes = TIFFScanlineSize(tif);
            unsigned short bits_per_sample;
            unsigned short orientation;
            unsigned short samples_per_pixel;
            unsigned short planar_mode;
            unsigned short color_space;
            unsigned long tiff_width;
            unsigned long tiff_height;

            TIFFGetFieldDefaulted(tif, TIFFTAG_BITSPERSAMPLE, &bits_per_sample);
            TIFFGetFieldDefaulted(tif, TIFFTAG_ORIENTATION, &orientation);
            TIFFGetFieldDefaulted(tif, TIFFTAG_SAMPLESPERPIXEL, &samples_per_pixel);
            TIFFGetField(tif, TIFFTAG_PLANARCONFIG, &planar_mode);
            TIFFGetField(tif, TIFFTAG_PHOTOMETRIC, &color_space);
            TIFFGetField(tif, TIFFTAG_IMAGEWIDTH, &tiff_width);
            TIFFGetField(tif, TIFFTAG_IMAGELENGTH, &tiff_height);

            short_rectangle2d import_bounds;
            if (bounds)
            {
                import_bounds = *bounds;
            }
            else
            {
                import_bounds.x0 = import_bounds.y0 = 0;
                import_bounds.x1 = (short)tiff_width;
                import_bounds.y1 = (short)tiff_height;
            }

            if (orientation == ORIENTATION_TOPLEFT)
            {
                short format = NONE;

                if (bits_per_sample == 8 && samples_per_pixel == 4)
                {
                    format = _bitmap_format_a8r8g8b8;
                }
                if (bits_per_sample == 8 && samples_per_pixel == 3)
                {
                    format = _bitmap_format_a8r8g8b8;
                }
                if (bits_per_sample == 8 && samples_per_pixel == 2)
                {
                    format = _bitmap_format_a8r8g8b8;
                }
                if (bits_per_sample == 8 && samples_per_pixel == 1)
                {
                    format = _bitmap_format_a8r8g8b8;
                }

                if (format != NONE)
                {
                    if (desired_format == NONE || format == desired_format)
                    {
                        if (planar_mode == PLANARCONFIG_CONTIG)
                        {
                            short width = rectangle2d_width(&import_bounds);
                            short height = rectangle2d_height(&import_bounds);

                            if (width >= 0 && width <= 30000 && height >= 0 && height <= 30000)
                            {
                                bitmap_data * result_bitmap = bitmap_2d_new(width, height, 0, format, 0);

                                if (TIFFIsTiled(tif))
                                {
                                    if (TIFFSetField(tif, TIFFTAG_ORIENTATION, ORIENTATION_TOPLEFT) &&
                                        TIFFReadRGBAImage(tif, width, height, (unsigned long *)bitmap_2d_address(result_bitmap, 0, 0, 0), 0))
                                    {
                                        tiff_swizzle_bitmap_color(result_bitmap);
                                        *bitmap = result_bitmap;
                                    }
                                    else
                                    {
                                        error = "could not read in tiled TIFF";
                                    }
                                }
                                else
                                {
                                    unsigned char * scanline = (unsigned char *)debug_malloc(scanline_bytes, (e_debug_memory_flags)0, __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 368, -1, 0, 0, 0);

                                    if (result_bitmap && scanline)
                                    {
                                        *bitmap = result_bitmap;

                                        for (short y = import_bounds.y0; y < import_bounds.y1; y++)
                                        {
                                            if (TIFFReadScanline(tif, scanline, (unsigned long)(y > 0 ? y : 0) < (tiff_height - 1) ? (unsigned long)(y > 0 ? y : 0) : (tiff_height - 1), 0) >= 0)
                                            {
                                                switch (samples_per_pixel)
                                                {
                                                case 1:
                                                {
                                                    short x;
                                                    unsigned long * line = (unsigned long *)bitmap_2d_address(result_bitmap, 0, y - import_bounds.y0, 0);
                                                    for (x = import_bounds.x0; x < import_bounds.x1; x++)
                                                    {
                                                        short cx = (short)((unsigned long)(x > 0 ? x : 0) < (tiff_width - 1) ? (x > 0 ? x : 0) : (tiff_width - 1));
                                                        line[x - import_bounds.x0] =
                                                            0xFF000000 |
                                                            ((unsigned long)scanline[cx] << 16) |
                                                            ((unsigned long)scanline[cx] << 8) |
                                                            scanline[cx];
                                                    }
                                                    break;
                                                }
                                                case 2:
                                                {
                                                    short x;
                                                    unsigned long * line = (unsigned long *)bitmap_2d_address(result_bitmap, 0, y - import_bounds.y0, 0);
                                                    for (x = import_bounds.x0; x < import_bounds.x1; x++)
                                                    {
                                                        short cx = (short)((unsigned long)(x > 0 ? x : 0) < (tiff_width - 1) ? (x > 0 ? x : 0) : (tiff_width - 1));
                                                        line[x - import_bounds.x0] =
                                                            ((unsigned long)scanline[cx * 2 + 1] << 24) |
                                                            ((unsigned long)scanline[cx * 2] << 16) |
                                                            ((unsigned long)scanline[cx * 2] << 8) |
                                                            scanline[cx * 2];
                                                    }
                                                    break;
                                                }
                                                case 3:
                                                {
                                                    short x;
                                                    unsigned long * line = (unsigned long *)bitmap_2d_address(result_bitmap, 0, y - import_bounds.y0, 0);
                                                    for (x = import_bounds.x0; x < import_bounds.x1; x++)
                                                    {
                                                        short cx = (short)((unsigned long)(x > 0 ? x : 0) < (tiff_width - 1) ? (x > 0 ? x : 0) : (tiff_width - 1));
                                                        line[x - import_bounds.x0] =
                                                            0xFF000000 |
                                                            ((unsigned long)scanline[cx * 3] << 16) |
                                                            ((unsigned long)scanline[cx * 3 + 1] << 8) |
                                                            scanline[cx * 3 + 2];
                                                    }
                                                    break;
                                                }
                                                case 4:
                                                {
                                                    short x;
                                                    unsigned long * line = (unsigned long *)bitmap_2d_address(result_bitmap, 0, y - import_bounds.y0, 0);
                                                    for (x = import_bounds.x0; x < import_bounds.x1; x++)
                                                    {
                                                        short cx = (short)((unsigned long)(x > 0 ? x : 0) < (tiff_width - 1) ? (x > 0 ? x : 0) : (tiff_width - 1));
                                                        line[x - import_bounds.x0] =
                                                            ((unsigned long)scanline[cx * 4 + 3] << 24) |
                                                            ((unsigned long)scanline[cx * 4] << 16) |
                                                            ((unsigned long)scanline[cx * 4 + 1] << 8) |
                                                            scanline[cx * 4 + 2];
                                                    }
                                                    break;
                                                }
                                                default:
                                                    halt_tag_debug_untracked_jul_11_2011(455, "halt()");
                                                    break;
                                                }
                                            }
                                            else
                                            {
                                                error = "failed to read TIFF scan line";
                                                break;
                                            }
                                        }
                                    }
                                    else
                                    {
                                        error = "out of memory";
                                    }

                                    if (error && result_bitmap)
                                    {
                                        bitmap_delete(result_bitmap);
                                    }

                                    if (scanline)
                                    {
                                        debug_free(scanline, __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__, 471);
                                    }
                                }
                            }
                            else
                            {
                                error = "TIFF too large";
                            }
                        }
                        else
                        {
                            error = "unsupported TIFF photometric, planar configuration";
                        }
                    }
                    else
                    {
                        error = "unsupported format";
                    }
                }
                else
                {
                    static char error_text[512];
                    csnzprintf(error_text, 512, "unsupported bits per sample (%d) or sample count (%d)", bits_per_sample, samples_per_pixel);
                    error = error_text;
                }
            }
            else
            {
                error = "unsupported TIFF orientation (must be top left)";
            }

            TIFFClose(tif);
        }
        else
        {
            error = "not a TIFF file";
        }
    }
    else
    {
        error = "file does not exist";
    }

    return error;
}

char const * tiff_export_raw(s_file_reference const * file, bitmap_data * bitmap)
{
    vassert_tag_debug_untracked_jul_11_2011(519, (unsigned int)bitmap->format==_bitmap_format_a8r8g8b8 || (unsigned int)bitmap->format==_bitmap_format_x8r8g8b8, "bitmap->format==_bitmap_format_a8r8g8b8 || bitmap->format==_bitmap_format_x8r8g8b8");

    TIFFSetErrorHandler(tiff_error_handler);
    TIFFSetWarningHandler(tiff_warning_handler);

    char path[256];
    TIFF * tif = TIFFOpen(file_reference_get_path(file, path), "w");
    if (tif)
    {
        TIFFSetField(tif, TIFFTAG_IMAGEWIDTH, (int)bitmap->width);
        TIFFSetField(tif, TIFFTAG_IMAGELENGTH, (int)bitmap->height);
        TIFFSetField(tif, TIFFTAG_COMPRESSION, COMPRESSION_LZW);
        TIFFSetField(tif, TIFFTAG_PHOTOMETRIC, PHOTOMETRIC_RGB);
        TIFFSetField(tif, TIFFTAG_PLANARCONFIG, PLANARCONFIG_CONTIG);
        TIFFSetField(tif, TIFFTAG_SAMPLESPERPIXEL, 4);
        TIFFSetField(tif, TIFFTAG_BITSPERSAMPLE, 8);
        TIFFSetField(tif, TIFFTAG_ORIENTATION, ORIENTATION_TOPLEFT);

        tiff_swizzle_bitmap_color(bitmap);
        TIFFWriteEncodedStrip(tif, TIFFComputeStrip(tif, 0, 0), bitmap_2d_address(bitmap, 0, 0, 0), bitmap_get_pixel_data_size(bitmap));
        TIFFClose(tif);
    }

    return NULL;
}

char const * tiff_export_begin_tiled(
    s_file_reference const * file,
    long width,
    long height,
    long tile_width,
    long tile_height,
    short samples_per_pixel,
    short bits_per_sample,
    bool has_alpha,
    void ** out_handle)
{
    vassert_tag_debug_untracked_jul_11_2011(557, tile_width % 16 == 0, "ERROR: TIFF tiles must be multiple of 16 pixels in width");

    char const * error_string = NULL;
    TIFFSetErrorHandler(tiff_error_handler);
    TIFFSetWarningHandler(tiff_warning_handler);

    char path[256];
    TIFF * tiff_handle = TIFFOpen(file_reference_get_path(file, path), "w");

    if (tiff_handle)
    {
        TIFFSetField(tiff_handle, TIFFTAG_IMAGEWIDTH, width);
        TIFFSetField(tiff_handle, TIFFTAG_IMAGELENGTH, height);
        TIFFSetField(tiff_handle, TIFFTAG_COMPRESSION, COMPRESSION_LZW);
        TIFFSetField(tiff_handle, TIFFTAG_PHOTOMETRIC, PHOTOMETRIC_RGB);
        TIFFSetField(tiff_handle, TIFFTAG_PLANARCONFIG, PLANARCONFIG_CONTIG);
        TIFFSetField(tiff_handle, TIFFTAG_SAMPLESPERPIXEL, (int)samples_per_pixel);
        TIFFSetField(tiff_handle, TIFFTAG_EXTRASAMPLES, has_alpha ? 3 : 1);
        TIFFSetField(tiff_handle, TIFFTAG_BITSPERSAMPLE, (int)bits_per_sample);
        TIFFSetField(tiff_handle, TIFFTAG_ORIENTATION, ORIENTATION_TOPLEFT);
        TIFFSetField(tiff_handle, TIFFTAG_TILEWIDTH, tile_width);
        TIFFSetField(tiff_handle, TIFFTAG_TILELENGTH, tile_height);
        TIFFSetField(tiff_handle, TIFFTAG_SOFTWARE, "Halo 3");

        char copyright[256];
        csnzprintf(copyright, 256, "Copyright, Bungie Studios, %d. All rights reserved.", 2006);
        TIFFSetField(tiff_handle, TIFFTAG_COPYRIGHT, copyright);

        vassert_tag_debug_untracked_jul_11_2011(589, out_handle, "handle");
        *out_handle = tiff_handle;
    }
    else
    {
        error_string = "failed to open tiff";
    }

    return error_string;
}

bool tiff_export_add_tile_from_surface(
    void * handle,
    e_surface source_surface,
    e_surface dest_surface,
    long dest_left,
    long dest_top,
    long source_left,
    long source_top,
    long width,
    long height)
{
    bool result = false;

    vassert_tag_debug_untracked_jul_11_2011(613, (dest_left >= 0) && (dest_top >= 0), "(dest_left >= 0) && (dest_top >= 0)");
    vassert_tag_debug_untracked_jul_11_2011(614, (source_left >= 0) && (source_top >= 0), "(source_left >= 0) && (source_top >= 0)");

    long source_width = c_surface::get_surface_width(source_surface);
    long source_height = c_surface::get_surface_height(source_surface);

    vassert_tag_debug_untracked_jul_11_2011(618, (source_left + width <= source_width) && (source_top + height <= source_height), "(source_left + width <= source_width) && (source_top + height <= source_height)");

    D3DTexture * read_texture = c_render_surfaces_interface::get_render_surface(source_surface)->get_d3d_texture();
    D3DLOCKED_RECT locked_rect;
    short bits_per_sample;
    short samples_per_pixel;
    long bytes_per_pixel;
    unsigned long dest_width;
    unsigned long dest_height;
    unsigned long tile_width;
    unsigned long tile_height;
    D3DTexture * temp_texture;
    D3DLOCKED_RECT temp_lock;
    long temp_texture_max_bytes;
    D3DSURFACE_DESC description;
    XGTEXTURE_DESC texture_desc;
    long dest_byte_offset;
    long total_written_bytes;

    if (!read_texture || read_texture->LockRect(0, &locked_rect, NULL, D3DLOCK_READONLY) < 0)
        goto cleanup;

    bits_per_sample = 0;
    TIFFGetField((TIFF *)handle, TIFFTAG_BITSPERSAMPLE, &bits_per_sample);

    samples_per_pixel = 0;
    TIFFGetField((TIFF *)handle, TIFFTAG_SAMPLESPERPIXEL, &samples_per_pixel);

    bytes_per_pixel = (bits_per_sample * samples_per_pixel) / 8;

    dest_width = 0;
    TIFFGetField((TIFF *)handle, TIFFTAG_IMAGEWIDTH, &dest_width);

    dest_height = 0;
    TIFFGetField((TIFF *)handle, TIFFTAG_IMAGELENGTH, &dest_height);

    vassert_tag_debug_untracked_jul_11_2011(638, (unsigned long)dest_left < dest_width, "dest_left < dest_width");
    vassert_tag_debug_untracked_jul_11_2011(639, (unsigned long)dest_top < dest_height, "dest_top < dest_height");

    tile_width = 0;
    TIFFGetField((TIFF *)handle, TIFFTAG_TILEWIDTH, &tile_width);

    tile_height = 0;
    TIFFGetField((TIFF *)handle, TIFFTAG_TILELENGTH, &tile_height);

    vassert_tag_debug_untracked_jul_11_2011(645, tile_width == (DWORD)width, "tile_width == (dword) width");
    vassert_tag_debug_untracked_jul_11_2011(646, tile_height == (DWORD)height, "tile_height == (dword) height");
    vassert_tag_debug_untracked_jul_11_2011(647, (unsigned long)dest_left % tile_width == 0, "dest_left % tile_width == 0");
    vassert_tag_debug_untracked_jul_11_2011(648, (unsigned long)dest_top % tile_height == 0, "dest_top % tile_height == 0");

    temp_texture = c_render_surfaces_interface::get_render_surface(dest_surface)->get_d3d_texture();
    if (!temp_texture || temp_texture->LockRect(0, &temp_lock, NULL, 0) < 0)
    {
        read_texture->UnlockRect(0);
        goto cleanup;
    }

    temp_texture_max_bytes = c_surface::get_surface_height(dest_surface) * temp_lock.Pitch;

    read_texture->GetLevelDesc(0, &description);

    vassert_tag_debug_untracked_jul_11_2011(666, (description.Height == (UINT)source_height) && (description.Width == (UINT)source_width), "(description.Height == (UINT) source_height) && (description.Width == (UINT) source_width)");
    vassert_tag_debug_untracked_jul_11_2011(667, !XGIsCompressedFormat(description.Format), "!XGIsCompressedFormat(description.Format)");
    vassert_tag_debug_untracked_jul_11_2011(668, XGIsTiledFormat(description.Format), "XGIsTiledFormat(description.Format)");

    XGGetTextureDesc(read_texture, 0, &texture_desc);

    vassert_tag_debug_untracked_jul_11_2011(672, (texture_desc.BytesPerBlock == 4) || (texture_desc.BytesPerBlock == 8), "(texture_desc.BytesPerBlock == 4) || (texture_desc.BytesPerBlock == 8)");
    vassert_tag_debug_untracked_jul_11_2011(673, texture_desc.BytesPerBlock == (UINT)bytes_per_pixel, "texture_desc.BytesPerBlock == (UINT) bytes_per_pixel");
    vassert_tag_debug_untracked_jul_11_2011(674, TIFFTileSize((TIFF *)handle) == (width * height * bytes_per_pixel), "TIFFTileSize((struct tiff *)handle) == (width * height * bytes_per_pixel)");

    dest_byte_offset = 0;
    total_written_bytes = 0;

    for (long y = source_top; y < source_top + height; y++)
    {
        if (dest_byte_offset + width * bytes_per_pixel > temp_texture_max_bytes)
        {
            vassert_tag_debug_untracked_jul_11_2011(683, dest_byte_offset > 0, "dest_byte_offset > 0");
            result = -1 != TIFFWriteEncodedTile((TIFF *)handle, TIFFComputeTile((TIFF *)handle, dest_left, dest_top, 0, 0), temp_lock.pBits, dest_byte_offset);
            total_written_bytes += dest_byte_offset;
            dest_byte_offset = 0;
        }

        vassert_tag_debug_untracked_jul_11_2011(692, dest_byte_offset + width * bytes_per_pixel <= temp_texture_max_bytes, "dest_byte_offset + width * bytes_per_pixel <= temp_texture_max_bytes");

        if (bytes_per_pixel == 4)
        {
            unsigned long * dst = (unsigned long *)((unsigned char *)temp_lock.pBits + dest_byte_offset);
            for (long x = 0; x < width; x++)
            {
                unsigned long pixel_offset = XGAddress2DTiledOffset(x + source_left, y, locked_rect.Pitch / 4, 4);
                vassert_tag_debug_untracked_jul_11_2011(700, pixel_offset < (unsigned long)(locked_rect.Pitch * description.Height), "pixel_offset < (locked_rect.Pitch * description.Height)");
                unsigned long pixel = ((unsigned long *)locked_rect.pBits)[pixel_offset];
                TIFFSwabLong(&pixel);
                dst[x] = pixel;
            }
        }
        else
        {
            unsigned __int64 * dst = (unsigned __int64 *)((unsigned char *)temp_lock.pBits + dest_byte_offset);
            for (long x = 0; x < width; x++)
            {
                unsigned long pixel_offset = XGAddress2DTiledOffset(x + source_left, y, locked_rect.Pitch / 8, 8);
                vassert_tag_debug_untracked_jul_11_2011(713, pixel_offset < (unsigned long)(locked_rect.Pitch * description.Height), "pixel_offset < (locked_rect.Pitch * description.Height)");
                dst[x] = ((unsigned __int64 *)locked_rect.pBits)[pixel_offset];
            }
        }

        dest_byte_offset += width * bytes_per_pixel;
    }

    if (dest_byte_offset > 0)
    {
        result = -1 != TIFFWriteEncodedTile((TIFF *)handle, TIFFComputeTile((TIFF *)handle, dest_left, dest_top, 0, 0), temp_lock.pBits, dest_byte_offset);
        total_written_bytes += dest_byte_offset;
        dest_byte_offset = 0;
    }

    vassert_tag_debug_untracked_jul_11_2011(729, total_written_bytes == width * height * bytes_per_pixel, "total_written_bytes == width * height * bytes_per_pixel");

    locked_rect = temp_lock;
    read_texture->UnlockRect(0);
    temp_texture->UnlockRect(0);

cleanup:
    return result;
}

char const * tiff_export_end_tiled(void * handle)
{
    TIFFClose((TIFF *)handle);
    return NULL;
}

void tiff_swizzle_bitmap_color(bitmap_data const * bitmap)
{
    vassert_tag_debug_untracked_jul_11_2011(778, (unsigned int)bitmap->format==_bitmap_format_x8r8g8b8 || (unsigned int)bitmap->format==_bitmap_format_a8r8g8b8, "bitmap->format==_bitmap_format_x8r8g8b8 || bitmap->format==_bitmap_format_a8r8g8b8");

    unsigned long * base = (unsigned long *)bitmap_2d_address(bitmap, 0, 0, 0);
    long offset = 0;
    long pixel_count = bitmap_get_pixel_count(bitmap);

    for (; offset < pixel_count; offset++)
    {
        unsigned long * entry = &base[offset];
        unsigned char alpha_val = ((unsigned int)bitmap->format == _bitmap_format_x8r8g8b8) ? 0xFF : (*entry >> 24);
        *entry = ((unsigned long)alpha_val << 24) |
                 ((*entry & 0xFF) << 16) |
                 (((*entry >> 8) & 0xFF) << 8) |
                 ((*entry >> 16) & 0xFF);
    }
}

/* ---------- private code */

void tiff_error_handler(char const * module, char const * fmt, va_list ap)
{
    if (module)
    {
        char error_string[512];
        cvsnzprintf(error_string, 512, fmt, ap);

        static volatile long category = -1;
        s_event_properties properties = { _event_error, 0, category };
        c_event_wrapper event_wrapper(&properties);
        if (event_query(&properties))
        {
            long event_id = event_wrapper.process("tiff: module[%s] %s", module, error_string);
            if (properties.category_index == -1)
            {
                event_store_category(event_id, &category);
            }
        }
    }
    else
    {
        static volatile long category = -1;
        s_event_properties properties = { _event_error, 0, category };
        c_event_wrapper event_wrapper(&properties);
        if (event_query(&properties))
        {
            long event_id = event_wrapper.process("tiff: unknown error (CHECK THAT YOUR DIRECTORY IS NOT FULL (4000 files max) AND YOU HAVE ADEQUATE FREE HARD DRIVE SPACE)");
            if (properties.category_index == -1)
            {
                event_store_category(event_id, &category);
            }
        }
    }
}

void tiff_warning_handler(char const * module, char const * fmt, va_list ap)
{
    if (module)
    {
        char error_string[512];
        cvsnzprintf(error_string, 512, fmt, ap);

        static volatile long category = -1;
        s_event_properties properties = { _event_warning, 0, category };
        c_event_wrapper event_wrapper(&properties);
        if (event_query(&properties))
        {
            long event_id = event_wrapper.process("tiff: module[%s] %s", module, error_string);
            if (properties.category_index == -1)
            {
                event_store_category(event_id, &category);
            }
        }
    }
}
