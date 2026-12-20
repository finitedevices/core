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

    if (generate_text_runs(u"Hello, world! שלום, עולם! This is a test!", 41, style, &text_runs) < 0) {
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

        TextGlyphs text_glyphs;

        if (shape_text_run(&text_runs, i, &text_glyphs) < 0) {
            print_status("Cannot shape text run");

            goto shutdown;
        }

        for (size_t j = 0; j < text_glyphs.count; j++) {
            TextGlyph* glyph = &text_glyphs.glyphs[j];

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

        free_text_glyphs(&text_glyphs);
    }

    free_text_runs(&text_runs);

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