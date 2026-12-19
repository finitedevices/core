#include <stdio.h>
#include <stdbool.h>

#include "display.h"
#include "event.h"

int main(int argc, char* argv[]) {
    if (init_displays() < 0) {
        print_status("Cannot initialise displays");

        return -status;
    }

    if (display_count < 1) {
        fprintf(stderr, "No display to use\n");

        return -ERR;
    }

    for (unsigned int y = 16; y < 32; y++) {
        for (unsigned int x = 16; x < 32; x++) {
            set_pixel(&displays[0], x, y, WHITE);
        }
    }

    Event event;

    while (true) {
        update_displays();

        while (poll_event(&event)) {
            if (event.type == EVENT_SHUTDOWN_REQ) {
                close_displays();

                return 0;
            }
        }
    }
}