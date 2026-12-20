#ifndef TEXT_H_
#define TEXT_H_

#include <stdint.h>
#include <stdbool.h>
#include <unicode/ustring.h>
#include <ft2build.h>
#include FT_FREETYPE_H

#include "status.h"

typedef enum {
    TEXT_LTR,
    TEXT_RTL
} TextDirection;

typedef struct FontFace {
    FT_Face ft_face;
} FontFace;

typedef struct TextStyle {
    FontFace* font;
    unsigned int size;
} TextStyle;

typedef struct TextRuns {
    struct TextRun* runs;
    size_t count;
    TextStyle style;
} TextRuns;

typedef struct TextRun {
    const UChar* full_text;
    size_t start;
    size_t length;
    TextDirection direction;

} TextRun;

extern FT_Library ft;
extern bool text_initialised;

Status init_text();
void deinit_text();

Status get_font_face(const char* path, FontFace* font);
Status generate_text_runs(UChar* text, size_t length, TextStyle style, TextRuns* text_runs);

#endif