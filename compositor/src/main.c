#include <stdio.h>
#include <stdbool.h>

#include "display.h"
#include "event.h"
#include "text.h"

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

    if (generate_text_runs(u"Hello, world! Testing 123! שלום, עולם! This is a test!", 54, style, &text_runs) < 0) {
        print_status("Cannot get text runs");

        goto shutdown;
    }

    for (size_t i = 0; i < text_runs.count; i++) {
        TextRun* text_run = &text_runs.runs[i];

        printf(
            "Text run %d: %d + %d, %s\n",
            i,
            text_run->start,
            text_run->length,
            text_run->direction == TEXT_RTL ? "RTL" : "LTR"
        );

        if (shape_text_run(&text_runs, i) < 0) {
            print_status("Cannot shape text run");

            goto shutdown;
        }

        for (size_t j = 0; j < text_run->glyph_count; j++) {
            TextGlyph* glyph = &text_run->glyphs[j];

            printf(
                "%c[glyph %d: %04x (%d) %d %d + %d %d]",
                glyph->break_opportunity == WBO_SOFT_BREAK ? ':' : ' ',
                j,
                text_runs.full_text[glyph->text_index],
                glyph->index,
                glyph->x_offset,
                glyph->y_offset,
                glyph->x_advance,
                glyph->y_advance
            );
        }

        printf("\n");
    }

    TextRenderingGeometry geometry = {
        .bound_x = 0,
        .bound_y = 0,
        .bound_width = 100 * 64,
        .bound_height = 100 * 64,
        .line_height = 20 * 64,
        .direction = TEXT_LTR,
        .initial_x = 0,
        .initial_y = 0
    };

    if (wrap_text_runs(&text_runs, &geometry, &first_fragment) < 0) {
        print_status("Cannot wrap text runs");

        goto shutdown;
    }

    TextRenderingFragment* current_fragment = &first_fragment;
    size_t fragment_i = 0;

    while (current_fragment) {
        printf("Fragment %d: run %d (%d + %d), width %d\n",
            fragment_i++,
            current_fragment->text_run_index,
            current_fragment->glyph_start,
            current_fragment->glyph_count,
            current_fragment->graphical_length
        );

        current_fragment = current_fragment->next;
    }

    Bitmap display_bitmap;

    create_display_bitmap(&displays[0], &display_bitmap);

    for (unsigned int y = 16; y < 32; y++) {
        for (unsigned int x = 16; x < 32; x++) {
            set_pixel(&display_bitmap, x, y, WHITE);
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
    free_text_runs(&text_runs);
    free_text_rendering_fragments(&first_fragment);

    return -status;
}