#ifdef CORE_EVENT_SDL2

#include <SDL2/SDL.h>

#include "event.h"

bool poll_event(Event* event) {
    SDL_Event sdl_event;

    if (SDL_PollEvent(&sdl_event)) {
        if (sdl_event.type == SDL_QUIT) {
            event->type = EVENT_SHUTDOWN_REQ;

            return true;
        }
    }

    return false;
}

#endif