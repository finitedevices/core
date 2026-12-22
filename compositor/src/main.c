#include <stdio.h>
#include <stdbool.h>

#include "display.h"
#include "event.h"
#include "text.h"

int main(int argc, char* argv[]) {
    TextRuns text_runs = {0};

    if (init_displays() < 0) {
        print_status("Cannot initialise displays");

        goto shutdown;
    }

    if (init_text() < 0) {
        print_status("Cannot initialise text renderer");

        goto shutdown;
    }

    if (display_count < 1) {
        fprintf(stderr, "No display to use\n");

        status = ERR;

        goto shutdown;
    }

    Bitmap display_bitmap;

    create_display_bitmap(&displays[0], &display_bitmap);

    for (unsigned int y = 0; y < displays[0].height; y++) {
        for (unsigned int x = 0; x < displays[0].width; x++) {
            set_pixel(&display_bitmap, x, y, WHITE);
        }
    }

    TextStyle style = {
        .font = malloc(sizeof(FontFace)),
        .size = 20
    };

    TextStyle bold_style = {
        .font = malloc(sizeof(FontFace)),
        .size = 30
    };

    if (!style.font) {
        fprintf(stderr, "Cannot reserve space for font face\n");

        status = ERR_MEMORY;

        goto shutdown;
    }

    if (!bold_style.font) {
        fprintf(stderr, "Cannot reserve space for bold font face\n");

        status = ERR_MEMORY;

        goto shutdown;
    }

    if (get_font_face("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", style.font) < 0) {
        print_status("Cannot open font face");

        goto shutdown;
    }

    if (get_font_face("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", bold_style.font) < 0) {
        print_status("Cannot open bold font face");

        goto shutdown;
    }

    if (generate_text_runs(u"Hello, world! Welcome to the Finite CORE compositing demo! مرحباً بالعالم! تجربة! This is a ", 92, style, &text_runs) < 0) {
        print_status("Cannot get text runs");

        goto shutdown;
    }

    if (append_text_runs(u"very big and exciting", 21, bold_style, &text_runs) < 0) {
        print_status("Cannot append text runs");

        goto shutdown;
    }

    if (append_text_runs(u" test of mixed-direction text! זהו מבחן של טקסט בעל כיווניות מעורבת!", 68, style, &text_runs) < 0) {
        print_status("Cannot append text runs");

        goto shutdown;
    }

    TextRenderingGeometry geometry = {
        .bound_x = 16,
        .bound_y = 16,
        .bound_width = displays[0].width - 32,
        .bound_height = displays[0].height - 32,
        .direction = TEXT_LTR,
        .alignment = TEXT_MIDDLE,
        .initial_x = 16,
        .initial_y = 16
    };

    if (render_text_runs(&text_runs, &display_bitmap, &geometry, TEXT_RENDER_MONOCHROME) < 0) {
        print_status("Cannot render text");

        goto shutdown;
    }

    printf("Measured width %d height %d\n", geometry.measured_width, geometry.measured_height);

    Event event;

    while (true) {
        update_displays();

        while (poll_event(&event)) {
            if (event.type == EVENT_SHUTDOWN_REQ) {
                goto shutdown;
            }
        }
    }

    shutdown:

    close_displays();
    deinit_text();
    free_text_runs(&text_runs);

    return -status;
}