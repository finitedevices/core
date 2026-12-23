#ifndef BITMAP_H_
#define BITMAP_H_

#include <stdint.h>

#define BLACK 0xFF000000
#define WHITE 0xFFFFFFFF

typedef struct Bitmap {
    unsigned int width;
    unsigned int height;
    uint32_t* data;
} Bitmap;

void set_pixel(Bitmap* bitmap, int x, int y, uint32_t value);
void set_pixel_unsafe(Bitmap* bitmap, int x, int y, uint32_t value);

void draw_rect(Bitmap* bitmap, int x, int y, int width, int height, uint32_t value);

#endif