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

typedef enum {
    WBO_NONE,
    WBO_SOFT_BREAK,
    WBO_SOFT_BREAK_REQ_RESHAPE,
    WBO_HYPHEN_BREAK
} WordBreakOpportunity;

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
    const UChar* full_text;
    size_t full_text_length;
    TextStyle style;
} TextRuns;

typedef struct TextRun {
    size_t start;
    size_t length;
    TextDirection direction;
} TextRun;

typedef struct TextGlyphs {
    struct TextGlyph* glyphs;
    size_t count;
} TextGlyphs;

typedef struct TextGlyph {
    uint32_t index;
    size_t text_index;
    int32_t x_offset;
    int32_t y_offset;
    int32_t x_advance;
    int32_t y_advance;
    WordBreakOpportunity break_opportunity;
} TextGlyph;

extern FT_Library ft;
extern bool text_initialised;

Status init_text();
void deinit_text();

Status get_font_face(const char* path, FontFace* font);

Status generate_text_runs(UChar* text, size_t length, TextStyle style, TextRuns* text_runs);
void free_text_runs(TextRuns* text_runs);

Status shape_text_run(TextRuns* text_runs, size_t index, TextGlyphs* text_glyphs);
void free_text_glyphs(TextGlyphs* text_glyphs);

#endif