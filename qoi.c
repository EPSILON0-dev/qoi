#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "qoi.h"

typedef struct {
    char magic[4];      // magic bytes "qoif"
    uint32_t width;     // image width in pixels (BE)
    uint32_t height;    // image height in pixels (BE)
    uint8_t channels;   // 3 = RGB, 4 = RGBA
    uint8_t colorspace; // 0 = sRGB with linear alpha
                        // 1 = all channels linear
} qoi_header;

typedef struct {
    uint8_t r;
    uint8_t g;
    uint8_t b;
} ColorRGB;

typedef struct {
    uint8_t r;
    uint8_t g;
    uint8_t b;
    uint8_t a;
} ColorRGBA;

static const uint8_t end_sequence[8] = { 0, 0, 0, 0, 0, 0, 0, 1 };

static inline uint32_t read_word_be(uint8_t *word)
{
    uint32_t res = 0;
    for (int i = 0; i < 4; i++)
        res = (res << 8) | *(word++);
    return res;
}

static int file_read(const char *path, uint8_t **data, size_t *size)
{
    FILE *f = fopen(path, "r");
    if (!f) return -1;

    fseek(f, 0, SEEK_END);
    *size = ftell(f);
    fseek(f, 0, SEEK_SET);

    *data = malloc(*size);
    fread(*data, *size, 1, f);

    fclose(f);
    return 0;
}

static int parse_header(uint8_t *data, qoi_header *header)
{
    memcpy(header, data, 4);
    if (memcmp(header, "qoif", 4))
        return -1;

    header->width = read_word_be(&data[4]);
    header->height = read_word_be(&data[8]);
    header->channels = data[12];
    header->colorspace = data[13];

    if (header->channels != 3 && header->channels != 4)
        return QOI_FILE_HEADER_ERROR;
    if (header->colorspace != 0 && header->colorspace != 1)
        return QOI_FILE_HEADER_ERROR;

    return 0;
}

static void store_header(FILE *f, QOI_ImageStruct *image)
{
    const char *magic = "qoif";
    uint32_t tmp;
    fwrite(magic, 4, 1, f);
    tmp = read_word_be((uint8_t*)(&image->width));  // Reverse endianness
    fwrite(&tmp, 4, 1, f);
    tmp = read_word_be((uint8_t*)(&image->height));  // Reverse endianness
    fwrite(&tmp, 4, 1, f);
    fwrite(&image->channels, 1, 1, f);
    fwrite(&image->colorspace, 1, 1, f);
}

static void create_image_struct(qoi_header *header, QOI_ImageStruct *image)
{
    image->width = header->width;
    image->height = header->height;
    image->channels = header->channels;
    image->colorspace = header->colorspace;
}

static inline void store_rgba(uint8_t *ptr, ColorRGBA rgba)
{
    ptr[0] = rgba.r;
    ptr[1] = rgba.g;
    ptr[2] = rgba.b;
    ptr[3] = rgba.a;
}

static inline void store_rgba_as_rgb(uint8_t *ptr, ColorRGBA rgba)
{
    ptr[0] = rgba.r;
    ptr[1] = rgba.g;
    ptr[2] = rgba.b;
}

static inline ColorRGBA load_rgba(uint8_t *ptr)
{
    return (ColorRGBA){ ptr[0], ptr[1], ptr[2], ptr[3] };
}

static inline ColorRGBA load_rgb_as_rgba(uint8_t *ptr)
{
    return (ColorRGBA){ ptr[0], ptr[1], ptr[2], 255 };
}

static void store_pixel(uint8_t **ptr, uint8_t channels, ColorRGBA rgba)
{
    if (channels == 3)
        store_rgba_as_rgb(*ptr, rgba);
    else
        store_rgba(*ptr, rgba);
    *ptr += channels;
}

static ColorRGBA load_pixel(uint8_t **ptr, uint8_t channels)
{
    ColorRGBA res;
    if (channels == 3)
        res = load_rgb_as_rgba(*ptr);
    else
        res = load_rgba(*ptr);
    *ptr += channels;
    return res;
}

static inline bool comp_pixel(ColorRGBA lhs, ColorRGBA rhs, uint8_t channels)
{
    if (lhs.r != rhs.r) return false;
    if (lhs.g != rhs.g) return false;
    if (lhs.b != rhs.b) return false;
    if (channels == 4 && lhs.a != rhs.a) return false;
    return true;
}

static inline uint8_t color_hash(ColorRGBA rgba)
{
    return (rgba.r * 3 + rgba.g * 5 + rgba.b * 7 + rgba.a * 11) % 64;
}

static QOI_EResult decode_pixels(uint8_t *data, size_t data_size, QOI_ImageStruct *image)
{
    const int header_size = 14;
    data += header_size;
    int data_left = data_size - header_size - sizeof(end_sequence);
    uint8_t *pixel_ptr = image->pixels;
    size_t pixels_left = image->width * image->height;

    ColorRGBA curr_color = { 0, 0, 0, 255 };
    ColorRGBA prev_color_array[64];
    memset(prev_color_array, 0, sizeof(prev_color_array));

    while (data_left > 0 && pixels_left > 0)
    {
        // QOI_OP_RGB & QOI_OP_RGBA
        if ((*data & 0xfe) == 0xfe)
        {
            curr_color.r = data[1];
            curr_color.g = data[2];
            curr_color.b = data[3];
            if (*data & 1)
                curr_color.a = data[4];
            data_left -= 4 + (*data & 1);
            data += 4 + (*data & 1);
            prev_color_array[color_hash(curr_color)] = curr_color;
            store_pixel(&pixel_ptr, image->channels, curr_color);
            pixels_left --;
        }

        // QOI_OP_INDEX
        else if ((*data & 0xc0) == 0x00)
        {
            int index = *data & 0x3f;
            curr_color = prev_color_array[index];
            data += 1;
            data_left -= 1;
            store_pixel(&pixel_ptr, image->channels, curr_color);
            pixels_left --;
        }

        // QOI_OP_DIFF
        else if ((*data & 0xc0) == 0x40)
        {
            uint8_t dr = (*data >> 4) & 0x3;
            uint8_t dg = (*data >> 2) & 0x3;
            uint8_t db = (*data >> 0) & 0x3;
            curr_color.r += dr - 2;
            curr_color.g += dg - 2;
            curr_color.b += db - 2;
            data += 1;
            data_left -= 1;
            prev_color_array[color_hash(curr_color)] = curr_color;
            store_pixel(&pixel_ptr, image->channels, curr_color);
            pixels_left --;
        }

        // QOI_OP_LUMA
        else if ((*data & 0xc0) == 0x80)
        {
            uint8_t dg = (data[0] & 0x3f) - 32;
            uint8_t dr = ((data[1] & 0xf0) >> 4) + dg - 8;
            uint8_t db = ((data[1] & 0x0f) >> 0) + dg - 8;
            curr_color.r += dr;
            curr_color.g += dg;
            curr_color.b += db;
            data += 2;
            data_left -= 2;
            prev_color_array[color_hash(curr_color)] = curr_color;
            store_pixel(&pixel_ptr, image->channels, curr_color);
            pixels_left --;
        }

        // QOI_OP_RUN
        else if ((*data & 0xc0) == 0xc0)
        {
            uint8_t len = (*data & 0x3f) + 1;
            if (pixels_left < len)
                return QOI_PIXEL_OVERRUN_ERROR;
            for (uint8_t i = 0; i < len; i++)
                store_pixel(&pixel_ptr, image->channels, curr_color);
            data += 1;
            data_left -= 1;
            pixels_left -= len;
        }
    }

    if (pixels_left)
        return QOI_PIXEL_OVERRUN_ERROR;
    if (data_left)
        return QOI_UNEXPECTED_DATA_END_ERROR;
    if (memcmp(data, end_sequence, sizeof(end_sequence)))
        return QOI_END_SEQUENCE_MISMATCH_ERROR;
    
    return QOI_OK;
}

static QOI_EResult encode_pixels(FILE *f, QOI_ImageStruct *image)
{
    size_t pixels_left = image->width * image->height;
    uint8_t *pixel_ptr = image->pixels;
    uint8_t cmd_buffer[8];

    ColorRGBA curr_color = { 0, 0, 0, 255 };
    ColorRGBA prev_color_array[64];
    memset(prev_color_array, 0, sizeof(prev_color_array));

    // Next pixel is loaded at the end (or during) the previous instruction
    ColorRGBA next_pixel = load_pixel(&pixel_ptr, image->channels);
    while (pixels_left > 0)
    {
        // QOI_OP_RUN
        uint8_t run_length = 0;
        while (run_length < 62 && comp_pixel(curr_color, next_pixel, image->channels))
        {
            run_length ++;
            pixels_left --;
            curr_color = next_pixel;
            prev_color_array[color_hash(curr_color)] = curr_color;
            next_pixel = load_pixel(&pixel_ptr, image->channels);
        }

        if (run_length)
        {
            const int run_length_bias = -1;
            const int qoi_op_run_bits = 0xc0;
            cmd_buffer[0] = qoi_op_run_bits | (run_length + run_length_bias);
            fwrite(cmd_buffer, 1, 1, f);
            continue;
        }

        // QOI_OP_INDEX
        uint8_t next_hash = color_hash(next_pixel);
        if (comp_pixel(prev_color_array[next_hash], next_pixel, image->channels))
        {
            pixels_left --;
            curr_color = next_pixel;
            next_pixel = load_pixel(&pixel_ptr, image->channels);

            const int qoi_op_index_bits = 0x00;
            cmd_buffer[0] = qoi_op_index_bits | next_hash;
            fwrite(cmd_buffer, 1, 1, f);
            continue;
        }

        // Skip diff and luma if there's difference in alpha
        if (image->channels == 4 && next_pixel.a != curr_color.a)
            goto diff_luma_skip;
        
        // Compute the deltas for QOI_OP_DIFF
        uint8_t dr = next_pixel.r - curr_color.r;
        uint8_t dg = next_pixel.g - curr_color.g;
        uint8_t db = next_pixel.b - curr_color.b;
        
        // QOI_OP_DIFF
        const uint8_t diff_encode_bias = 2;
        if ((uint8_t)(dr + diff_encode_bias) < 4 && 
            (uint8_t)(dg + diff_encode_bias) < 4 &&
            (uint8_t)(db + diff_encode_bias) < 4) 
        {
            const int qoi_op_diff_bits = 0x40;
            cmd_buffer[0] = qoi_op_diff_bits |
                (dr + diff_encode_bias) << 4 |
                (dg + diff_encode_bias) << 2 |
                (db + diff_encode_bias) << 0;

            fwrite(cmd_buffer, 1, 1, f);
            curr_color = next_pixel;
            prev_color_array[color_hash(curr_color)] = curr_color;
            next_pixel = load_pixel(&pixel_ptr, image->channels);
            pixels_left --;
            continue;
        }

        // Compute the deltas for QOI_OP_LUMA
        uint8_t dr_dg = next_pixel.r - curr_color.r - dg;
        uint8_t db_dg = next_pixel.b - curr_color.b - dg;

        // QOI_OP_LUMA
        const uint8_t luma_rb_encode_bias = 8;
        const uint8_t luma_g_encode_bias = 32;
        if ((uint8_t)(dg + luma_g_encode_bias) < 64 && 
            (uint8_t)(dr_dg + luma_rb_encode_bias) < 16 &&
            (uint8_t)(db_dg + luma_rb_encode_bias) < 16) 
        {
            const int qoi_op_luma_bits = 0x80;
            cmd_buffer[0] = qoi_op_luma_bits | (dg + luma_g_encode_bias);
            cmd_buffer[1] = ((dr_dg + luma_rb_encode_bias) << 4) | 
                (db_dg + luma_rb_encode_bias);

            fwrite(cmd_buffer, 2, 1, f);
            curr_color = next_pixel;
            prev_color_array[color_hash(curr_color)] = curr_color;
            next_pixel = load_pixel(&pixel_ptr, image->channels);
            pixels_left --;
            continue;
        }

        // QOI_OP_RGB & QOI_OP_RGBA
        diff_luma_skip:
        if (image->channels == 4 && next_pixel.a != curr_color.a)
        {
            cmd_buffer[0] = 0xff;
            cmd_buffer[1] = next_pixel.r;
            cmd_buffer[2] = next_pixel.g;
            cmd_buffer[3] = next_pixel.b;
            cmd_buffer[4] = next_pixel.a;
            fwrite(cmd_buffer, 5, 1, f);
            curr_color = next_pixel;
            prev_color_array[color_hash(curr_color)] = curr_color;
            next_pixel = load_pixel(&pixel_ptr, image->channels);
            pixels_left --;
        }
        else
        {
            cmd_buffer[0] = 0xfe;
            cmd_buffer[1] = next_pixel.r;
            cmd_buffer[2] = next_pixel.g;
            cmd_buffer[3] = next_pixel.b;
            fwrite(cmd_buffer, 4, 1, f);
            curr_color = next_pixel;
            prev_color_array[color_hash(curr_color)] = curr_color;
            next_pixel = load_pixel(&pixel_ptr, image->channels);
            pixels_left --;
        }
    }

    fwrite(end_sequence, sizeof(end_sequence), 1, f);
    return QOI_OK;
}

QOI_EResult qoi_load_from_file(const char *path, QOI_ImageStruct *image)
{
    QOI_EResult res;
    uint8_t *data;
    size_t data_size;
    if (file_read(path, &data, &data_size))
        return QOI_FILE_READ_ERROR;

    qoi_header header;
    if ((res = parse_header(data, &header)))
        return res;

    create_image_struct(&header, image);
    image->pixels = malloc(image->width * image->height * image->channels);
    if (!image->pixels)
        return QOI_ALLOC_ERROR;

    return decode_pixels(data, data_size, image);
}

QOI_EResult qoi_store_to_file(const char *path, QOI_ImageStruct *image)
{
    FILE *f = fopen(path, "w");
    if (!f) return QOI_FILE_OPEN_ERROR;

    store_header(f, image);

    QOI_EResult res = encode_pixels(f, image);

    fclose(f);
    return res;
}

void qoi_image_free(QOI_ImageStruct image)
{
    free(image.pixels);
}