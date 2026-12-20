#include "display.h"

Display* displays = NULL;

size_t display_count = 0;

void create_display_bitmap(Display* display, Bitmap* bitmap) {
    *bitmap = (Bitmap) {
        .width = display->width,
        .height = display->height,
        .data = display->fb
    };
}