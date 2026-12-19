#ifdef CORE_DISP_SDL2

#include "display.h"

#ifndef CORE_DISP_SDL2_SCALE
    #define CORE_DISP_SDL2_SCALE 1
#endif

Status init_displays() {
    if (SDL_Init(SDL_INIT_VIDEO)) {
        return status = ERR_DISP_INIT;
    }

    unsigned int width = 400;
    unsigned int height = 240;

    SDL_Window* sdl_window = SDL_CreateWindow(
        "Finite CORE Compositor Display",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        width * CORE_DISP_SDL2_SCALE,
        height * CORE_DISP_SDL2_SCALE,
        SDL_WINDOW_SHOWN
    );

    if (!sdl_window) {
        return status = ERR_DISP_INIT;
    }

    SDL_Renderer* sdl_renderer = SDL_CreateRenderer(sdl_window, -1, SDL_RENDERER_ACCELERATED);

    if (!sdl_renderer) {
        return status = ERR_DISP_INIT;
    }

    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");

    SDL_Texture* sdl_texture = SDL_CreateTexture(
        sdl_renderer,
        SDL_PIXELFORMAT_RGBA8888,
        SDL_TEXTUREACCESS_STREAMING,
        width,
        height
    );

    if (!sdl_texture) {
        return status = ERR_DISP_INIT;
    }

    uint32_t* fb = calloc((size_t)width * (size_t)height, sizeof(uint32_t));
    uint32_t* internal_fb = calloc((size_t)width * (size_t)height, sizeof(uint32_t));

    if (!fb || !internal_fb) {
        return status = ERR_MEMORY;
    }

    displays = malloc(sizeof(Display));

    if (!displays) {
        return status = ERR_MEMORY;
    }

    displays[0] = (Display) {
        .is_primary = true,
        .colours = DISPLAY_COLOURS_MONO,
        .fb = fb,
        .internal_fb = internal_fb,
        .width = width,
        .height = height,
        .sdl_window = sdl_window,
        .sdl_renderer = sdl_renderer,
        .sdl_texture = sdl_texture
    };

    display_count = 1;

    return OK;
}

void update_displays() {
    for (size_t i = 0; i < display_count; i++) {
        Display* display = &displays[i];

        for (size_t j = 0; j < display->width * display->height; j++) {
            // SDL2 colours are RGBA but our format is 0RGB, so shift to convert
            display->internal_fb[j] = display->fb[j] << 8;
        }

        SDL_UpdateTexture(
            display->sdl_texture,
            NULL,
            display->internal_fb,
            display->width * sizeof(display->internal_fb[0])
        );

        SDL_RenderCopy(display->sdl_renderer, display->sdl_texture, NULL, NULL);

        SDL_RenderPresent(display->sdl_renderer);
    }
}

void close_displays() {
    for (size_t i = 0; i < display_count; i++) {
        Display* display = &displays[i];

        free(display->fb);

        SDL_DestroyTexture(display->sdl_texture);
        SDL_DestroyRenderer(display->sdl_renderer);
        SDL_DestroyWindow(display->sdl_window);
    }

    SDL_Quit();

    free(displays);

    displays = NULL;
    display_count = 0;
}

#endif