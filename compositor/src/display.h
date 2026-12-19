#ifndef DISPLAY_H_
#define DISPLAY_H_

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#ifdef CORE_DISP_SDL2
    #include <SDL2/SDL.h>
#endif

#include "status.h"

#define BLACK 0x00000000
#define WHITE 0x00FFFFFF

typedef enum {
    DISPLAY_COLOURS_MONO
} DisplayColours;

typedef struct Display {
    bool is_primary;
    DisplayColours colours;
    uint32_t* fb;
    uint32_t* internal_fb;
    unsigned int width;
    unsigned int height;

    #ifdef CORE_DISP_FB
        int fd;
        size_t internal_fb_size;
    #endif

    #ifdef CORE_DISP_SDL2
        SDL_Window* sdl_window;
        SDL_Renderer* sdl_renderer;
        SDL_Texture* sdl_texture;
    #endif
} Display;

extern Display* displays;
extern size_t display_count;

Status init_displays();
void update_displays();
void close_displays();

void set_pixel(Display* display, unsigned int x, unsigned int y, uint32_t value);
void set_pixel_unsafe(Display* display, unsigned int x, unsigned int y, uint32_t value);

#endif