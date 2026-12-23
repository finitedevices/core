#include "bitmap.h"

inline void set_pixel(Bitmap* bitmap, int x, int y, uint32_t value) {
    if (!bitmap || !bitmap->data) {
        return;
    }

    if (x < 0 || y < 0 || x >= bitmap->width || y >= bitmap->height) {
        return;
    }

    set_pixel_unsafe(bitmap, x, y, value);
}

inline void set_pixel_unsafe(Bitmap* bitmap, int x, int y, uint32_t value) {
    bitmap->data[(y * bitmap->width) + x] = value;
}

void draw_rect(Bitmap* bitmap, int x, int y, int width, int height, uint32_t value) {
    if (!bitmap || !bitmap->data) {
        return;
    }

    if (x >= bitmap->width) {
        x = bitmap->width - 1;
    }

    if (y >= bitmap->height) {
        y = bitmap->height - 1;
    }

    if (x < 0) {
        x = 0;
    }

    if (y < 0) {
        y = 0;
    }

    if (x + width > bitmap->width) {
        width = bitmap->width - x;
    }

    if (y + height > bitmap->height) {
        height = bitmap->height - y;
    }

    for (int yi = y; yi < y + height; yi++) {
        for (int xi = x; xi < x + width; xi++) {
            set_pixel_unsafe(bitmap, xi, yi, value);
        }
    }
}