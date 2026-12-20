#include "text.h"

#include <unicode/ubidi.h>

FT_Library ft = {0};
bool text_initialised = false;

Status init_text() {
    if (text_initialised) {
        return OK;
    }

    if (FT_Init_FreeType(&ft)) {
        return status = ERR_INIT;
    }

    text_initialised = true;

    return OK;
}

void deinit_text() {
    if (!text_initialised) {
        return;
    }

    FT_Done_FreeType(ft);

    text_initialised = false;
}

Status get_font_face(const char* path, FontFace* font) {
    init_text();

    if (FT_New_Face(ft, path, 0, &font->ft_face)) {
        return status = ERR_OPEN;
    }

    return OK;
}

Status generate_text_runs(UChar* text, size_t length, TextStyle style, TextRuns* text_runs) {
    UErrorCode u_status = U_ZERO_ERROR;
    UBiDi* bidi = ubidi_open();

    ubidi_setPara(bidi, text, length, UBIDI_DEFAULT_LTR, NULL, &u_status);

    if (U_FAILURE(u_status)) {
        ubidi_close(bidi);

        return status = ERR;
    }

    size_t run_count = ubidi_countRuns(bidi, &u_status);

    text_runs->runs = malloc(sizeof(TextRun) * run_count);
    text_runs->count = run_count;
    text_runs->style = style;

    if (!text_runs->runs) {
        ubidi_close(bidi);

        return status = ERR_MEMORY;
    }

    for (size_t i = 0; i < run_count; i++) {
        int32_t start;
        int32_t length;

        UBiDiDirection direction = ubidi_getVisualRun(bidi, i, &start, &length);

        text_runs->runs[i] = (TextRun) {
            .full_text = text,
            .start = start,
            .length = length,
            .direction = direction == UBIDI_RTL ? TEXT_RTL : TEXT_LTR
        };
    }

    ubidi_close(bidi);

    return OK;
}