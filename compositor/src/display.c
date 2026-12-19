#include "display.h"

Display* displays = NULL;

size_t display_count = 0;

inline void set_pixel(Display* display, unsigned int x, unsigned int y, uint32_t value) {
    if (!display || !display->fb) {
        return;
    }

    if (x >= display->width || y >= display->height) {
        return;
    }

    set_pixel_unsafe(display, x, y, value);
}

inline void set_pixel_unsafe(Display* display, unsigned int x, unsigned int y, uint32_t value) {
    display->fb[(y * display->width) + x] = value;
}