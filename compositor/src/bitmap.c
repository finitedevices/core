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