#include <stdio.h>
#include <stdbool.h>

#include "display.h"
#include "event.h"
#include "text.h"

// #define TEXT_DEBUG

int main(int argc, char* argv[]) {
    TextRuns text_runs = {0};
    TextRenderingFragment first_fragment = {0};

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

    draw_rect(&display_bitmap, 0, 0, displays[0].width, displays[0].height, WHITE);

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

    #ifdef TEXT_DEBUG
        draw_rect(
            &display_bitmap,
            geometry.bound_x - 1,
            geometry.bound_y - 1,
            geometry.bound_width + 2,
            geometry.bound_height + 2,
            BLACK
        );

        draw_rect(
            &display_bitmap,
            geometry.bound_x,
            geometry.bound_y,
            geometry.bound_width,
            geometry.bound_height,
            WHITE
        );
    #endif

    #ifdef TEXT_DEBUG
        if (generate_text_rendering_fragments(&text_runs, &geometry, &first_fragment) < 0) {
            print_status("Cannot generate text rendering fragments");

            goto shutdown;
        }

        if (render_text_rendering_fragments(&text_runs, &first_fragment, NULL, &geometry, TEXT_RENDER_MONOCHROME) < 0) {
            print_status("Cannot measure text");

            goto shutdown;
        }

        TextRenderingFragment* current_fragment = &first_fragment;

        while (current_fragment) {
            draw_rect(
                &display_bitmap,
                current_fragment->measured_x - 1,
                current_fragment->measured_y - 1,
                current_fragment->measured_width + 2,
                current_fragment->measured_height + 2,
                BLACK
            );

            draw_rect(
                &display_bitmap,
                current_fragment->measured_x,
                current_fragment->measured_y,
                current_fragment->measured_width,
                current_fragment->measured_height,
                WHITE
            );

            current_fragment = current_fragment->next;
        }
    #endif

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
    free_text_rendering_fragments(&first_fragment);

    return -status;
}