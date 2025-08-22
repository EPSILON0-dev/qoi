#define STB_IMAGE_IMPLEMENTATION
#include <stb/stb_image.h>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb/stb_image_write.h>

#include <stdio.h>
#include <string.h>
#include "qoi.h"

int main(int argc, char **argv)
{
    if (argc != 4)
    {
        printf("Usage:\n");
        printf(" ./example encode image.png image.qoi\n");
        printf(" ./example decode image.qoi image.png\n");
        return 1;
    }
    
    if (!strcmp(argv[1], "encode"))
    {
        QOI_ImageStruct image;
        image.pixels = stbi_load(argv[2], (int*)(&image.width), 
            (int*)(&image.height), (int*)(&image.channels), 0);
        qoi_store_to_file(argv[3], &image);
        qoi_image_free(image);
    }

    else if (!strcmp(argv[1], "decode"))
    {
        QOI_ImageStruct image;
        qoi_load_from_file(argv[2], &image);
        stbi_write_png(argv[3], image.width, image.height, image.channels, 
            image.pixels, 0);
        qoi_image_free(image);
    }

    else
    {
        printf("Unknown command: %s\n", argv[1]);
        return 1;
    }

    return 0;
}