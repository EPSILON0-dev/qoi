#ifndef __QUITE_OKAY_IMAGE
#define __QUITE_OKAY_IMAGE

#include <stdint.h>

typedef enum : uint8_t
{
    QOI_OK,
    QOI_ERROR,
    QOI_UNIMPLEMENTED,
    QOI_FILE_READ_ERROR,
    QOI_FILE_OPEN_ERROR,
    QOI_FILE_MAGIC_ERROR,
    QOI_FILE_HEADER_ERROR,
    QOI_ALLOC_ERROR,
    QOI_PIXEL_OVERRUN_ERROR,
    QOI_UNEXPECTED_DATA_END_ERROR,
    QOI_END_SEQUENCE_MISMATCH_ERROR,
} QOI_EResult;

typedef struct
{
    uint8_t *pixels;
    uint32_t width;
    uint32_t height;
    uint8_t channels;
    uint8_t colorspace;
} QOI_ImageStruct;

QOI_EResult qoi_load_from_file(const char *path, QOI_ImageStruct *image);
QOI_EResult qoi_store_to_file(const char *path, QOI_ImageStruct *image);
void qoi_image_free(QOI_ImageStruct image);

#endif