#include <stdio.h>
#include <stdbool.h>

#include "display.h"
#include "event.h"
#include "text.h"

int main(int argc, char* argv[]) {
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

    TextStyle style = {
        .font = malloc(sizeof(FontFace)),
        .size = 16 * 64
    };

    if (!style.font) {
        fprintf(stderr, "Cannot reserve space for font face\n");

        status = ERR_MEMORY;

        goto shutdown;
    }

    if (get_font_face("/usr/share/fonts/truetype/arimo/Arimo-VariableFont_wght.ttf", style.font) < 0) {
        print_status("Cannot open font face");

        goto shutdown;
    }

    TextRuns text_runs;

    if (generate_text_runs(u"Hello, world! مرحبا بالعالم! This is a test!", 44, style, &text_runs) < 0) {
        print_status("Cannot get text runs");

        goto shutdown;
    }

    for (size_t i = 0; i < text_runs.count; i++) {
        TextRun* run = &text_runs.runs[i];

        printf(
            "Text run %d: %d + %d, %s\n", i,
            run->start,
            run->length,
            run->direction == TEXT_RTL ? "RTL" : "LTR"
        );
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
                goto shutdown;
            }
        }
    }

    shutdown:

    close_displays();
    deinit_text();

    return -status;
}