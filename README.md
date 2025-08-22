# Quite Okay Image (QOI) Library :sparkles:

Welcome to the Quite Okay Image (QOI) library! This is a simple and fast C implementation of the QOI image format — a cool lossless image compression format that’s easy to use and super quick to encode and decode. :floppy_disk:

_This library was written by me as a fun challenge in around 4 hours -- Time well spent!_

## Overview :mag:

The magic happens in `qoi.c` and `qoi.h`. These files let you load and save QOI images with support for both RGB and RGBA pixel formats. :art:

## Features :star2:

- Lossless image compression and decompression with the QOI format. :package:
- Works with images that have 3 channels (RGB) or 4 channels (RGBA). :rainbow:
- Simple and straightforward API for loading and saving images. :gear:
- Minimal dependencies — just plain old C. :computer:

## API Reference :file_folder:

This header file defines the main data structures and functions:

- `QOI_EResult`: Enum for error and status codes you might get back. :warning:
- `QOI_ImageStruct`: Holds your image data, dimensions, channels, and colorspace info. :frame_photo:
- Functions:
  - `qoi_load_from_file(const char *path, QOI_ImageStruct *image)`: Loads a QOI image from a file. :open_file_folder:
  - `qoi_store_to_file(const char *path, QOI_ImageStruct *image)`: Saves your image data to a QOI file. :floppy_disk:
  - `qoi_image_free(QOI_ImageStruct image)`: Frees the memory used by the image pixels. :wastebasket:

## How to Use :rocket:

1. Include `qoi.h` in your project. :page_with_curl:
2. Call `qoi_load_from_file` to load a QOI image. :open_file_folder:
3. Work with the raw pixel data via the `pixels` pointer in `QOI_ImageStruct`. :framed_picture:
4. Modify or use the image data however you want. :hammer_and_wrench:
5. Save your changes with `qoi_store_to_file`. :floppy_disk:
6. When you’re done, free the pixel data with `qoi_image_free`. :wastebasket:

## Example :computer:

```c
#include "qoi.h"
#include <stdio.h>

int main() {
    QOI_ImageStruct image;
    if (qoi_load_from_file("input.qoi", &image) != QOI_OK) {
        printf("Oops! Couldn’t load the image.\n");
        return 1;
    }

    // Do your image magic here :art:

    if (qoi_store_to_file("output.qoi", &image) != QOI_OK) {
        printf("Oops! Couldn’t save the image.\n");
    }

    qoi_image_free(image);
    return 0;
}
```

## Plans for the Future :rocket:

* Add load/store to memory functionality
* Add an ability to set custom callbacks for FS access

## License :scroll:

This project is under the MIT License. :balance_scale:

:warning: Software provided AS IS, without any warranties. :warning:

## References :link:

- Check out the QOI format spec here: https://qoiformat.org/ :globe_with_meridians:
