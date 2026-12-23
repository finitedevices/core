#ifndef TEXT_H_
#define TEXT_H_

#include <stdint.h>
#include <stdbool.h>
#include <limits.h>
#include <unicode/ustring.h>
#include <ft2build.h>
#include FT_FREETYPE_H

#include "status.h"
#include "bitmap.h"

#define TEXT_UNBOUNDED (INT_MAX >> 6)

typedef enum {
    TEXT_LTR,
    TEXT_RTL
} TextDirection;

typedef enum {
    TEXT_START,
    TEXT_MIDDLE,
    TEXT_END
} TextAlignment;

typedef enum {
    WBO_NONE,
    WBO_SOFT_BREAK,
    WBO_SOFT_BREAK_REQ_RESHAPE,
    WBO_HYPHEN_BREAK
} WordBreakOpportunity;

typedef enum {
    TEXT_RENDER_MONOCHROME,
    TEXT_RENDER_GREYSCALE
} TextRenderMode;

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
    UChar* full_text;
    size_t full_text_length;
} TextRuns;

typedef struct TextRun {
    size_t start;
    size_t length;
    TextStyle style;
    struct TextGlyph* glyphs;
    size_t glyph_count;
    TextDirection direction;
    int measured_width;
} TextRun;

typedef struct TextGlyph {
    uint32_t index;
    size_t text_index;
    int x_offset;
    int y_offset;
    int x_advance;
    int y_advance;
    WordBreakOpportunity break_opportunity;
} TextGlyph;

typedef struct TextRenderingGeometry {
    int bound_x;
    int bound_y;
    unsigned int bound_width;
    unsigned int bound_height;
    TextDirection direction;
    TextAlignment alignment;
    int initial_x;
    int initial_y;
    int measured_width;
    int measured_height;
} TextRenderingGeometry;

typedef struct TextRenderingFragment {
    size_t text_run_index;
    size_t glyph_start;
    size_t glyph_count;
    int graphical_width;
    bool break_required;
    int measured_x;
    int measured_y;
    int measured_width;
    int measured_height;
    struct TextRenderingFragment* next;
} TextRenderingFragment;

extern FT_Library ft;
extern bool text_initialised;

Status init_text();
void deinit_text();

Status get_font_face(const char* path, FontFace* font);

Status generate_text_runs(const UChar* text, size_t length, TextStyle style, TextRuns* text_runs);
Status append_generated_text_runs(TextRuns* text_runs, TextRuns* additional_text_runs);
Status append_text_runs(const UChar* text, size_t length, TextStyle style, TextRuns* text_runs);
void free_text_runs(TextRuns* text_runs);
Status shape_text_run(TextRuns* text_runs, size_t index);

Status wrap_text_runs(TextRuns* text_runs, TextRenderingGeometry* geometry, TextRenderingFragment* first_fragment);
Status generate_text_rendering_fragments(TextRuns* text_runs, TextRenderingGeometry* geometry, TextRenderingFragment* first_fragment);
void free_text_rendering_fragments(TextRenderingFragment* first_fragment);

Status render_text_rendering_fragments(TextRuns* text_runs, TextRenderingFragment* first_fragment, Bitmap* bitmap, TextRenderingGeometry* geometry, TextRenderMode render_mode);
Status render_text_runs(TextRuns* text_runs, Bitmap* bitmap, TextRenderingGeometry* geometry, TextRenderMode render_mode);

#endif