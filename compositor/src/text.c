#include "text.h"

#include <unicode/ubidi.h>
#include <unicode/ubrk.h>
#include <hb.h>
#include <hb-ft.h>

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

    *text_runs = (TextRuns) {
        .runs = malloc(sizeof(TextRun) * run_count),
        .count = run_count,
        .full_text = text,
        .full_text_length = length,
        .style = style
    };

    if (!text_runs->runs) {
        ubidi_close(bidi);

        text_runs->count = 0;

        return status = ERR_MEMORY;
    }

    for (size_t i = 0; i < run_count; i++) {
        int32_t start;
        int32_t length;

        UBiDiDirection direction = ubidi_getVisualRun(bidi, i, &start, &length);

        text_runs->runs[i] = (TextRun) {
            .start = start,
            .length = length,
            .glyphs = NULL,
            .glyph_count = 0,
            .direction = direction == UBIDI_RTL ? TEXT_RTL : TEXT_LTR,
            .graphical_length = 0
        };
    }

    ubidi_close(bidi);

    return OK;
}

void free_text_runs(TextRuns* text_runs) {
    if (!text_runs) {
        return;
    }

    for (size_t i = 0; i < text_runs->count; i++) {
        free(text_runs->runs[i].glyphs);
    }

    free(text_runs->runs);

    text_runs->runs = NULL;
    text_runs->count = 0;
}

Status shape_text_run(TextRuns* text_runs, size_t index) {
    if (index >= text_runs->count) {
        return status = ERR_ARG;
    }

    TextRun* text_run = &text_runs->runs[index];

    FT_Set_Pixel_Sizes(
        text_runs->style.font->ft_face,
        text_runs->style.size >> 6,
        text_runs->style.size >> 6
    );

    hb_font_t* hb_font = hb_ft_font_create_referenced(text_runs->style.font->ft_face);
    hb_buffer_t* hb_buffer = hb_buffer_create();
    UErrorCode u_status = U_ZERO_ERROR;
    UBreakIterator* bi = ubrk_open(UBRK_LINE, NULL, text_runs->full_text, -1, &u_status);

    if (hb_font == hb_font_get_empty() || !hb_buffer_allocation_successful(hb_buffer) || U_FAILURE(u_status)) {
        hb_font_destroy(hb_font);
        hb_buffer_destroy(hb_buffer);
        ubrk_close(bi);

        return U_FAILURE(u_status) ? (status = ERR) : (status = ERR_MEMORY);
    }

    hb_buffer_add_utf16(
        hb_buffer,
        text_runs->full_text,
        text_runs->full_text_length,
        text_run->start,
        text_run->length
    );

    hb_buffer_set_direction(hb_buffer, text_run->direction == TEXT_RTL ? HB_DIRECTION_RTL : HB_DIRECTION_LTR);
    hb_buffer_guess_segment_properties(hb_buffer);

    hb_shape(hb_font, hb_buffer, NULL, 0);

    if (hb_buffer_get_content_type(hb_buffer) != HB_BUFFER_CONTENT_TYPE_GLYPHS) {
        return status = ERR;
    }

    unsigned int glyph_count = 0;

    hb_glyph_info_t* hb_infos = hb_buffer_get_glyph_infos(hb_buffer, &glyph_count);
    hb_glyph_position_t* hb_positions = hb_buffer_get_glyph_positions(hb_buffer, &glyph_count);

    text_run->glyphs = malloc(sizeof(TextGlyph) * glyph_count);
    text_run->glyph_count = glyph_count;

    if (!text_run->glyphs) {
        hb_font_destroy(hb_font);
        hb_buffer_destroy(hb_buffer);

        text_run->glyph_count = 0;

        return status = ERR_MEMORY;
    }

    for (size_t i = 0; i < glyph_count; i++) {
        hb_glyph_flags_t hb_flags = hb_glyph_info_get_glyph_flags(&hb_infos[i]);

        WordBreakOpportunity break_opportunity = WBO_NONE;
        bool hb_safe_to_break = !(hb_flags & HB_GLYPH_FLAG_UNSAFE_TO_BREAK);

        if (ubrk_isBoundary(bi, hb_infos[i].cluster)) {
            break_opportunity = hb_safe_to_break ? WBO_SOFT_BREAK : WBO_SOFT_BREAK_REQ_RESHAPE;
        } else if (hb_safe_to_break) {
            break_opportunity = WBO_HYPHEN_BREAK;
        }

        text_run->glyphs[i] = (TextGlyph) {
            .index = hb_infos[i].codepoint,
            .text_index = hb_infos[i].cluster,
            .x_offset = hb_positions[i].x_offset,
            .y_offset = hb_positions[i].y_offset,
            .x_advance = hb_positions[i].x_advance,
            .y_advance = hb_positions[i].y_advance,
            .break_opportunity = break_opportunity
        };

        text_run->graphical_length += hb_positions[i].x_advance;
    }

    hb_font_destroy(hb_font);
    hb_buffer_destroy(hb_buffer);

    return OK;
}

Status wrap_text_runs(TextRuns* text_runs, TextRenderingGeometry* geometry, TextRenderingFragment* first_fragment) {
    int x = geometry->initial_x - geometry->bound_x;
    unsigned int lines = 1;
    int width = geometry->bound_width;
    TextRenderingFragment* current_fragment = first_fragment;
    bool completed_first_fragment = false;

    first_fragment->next = NULL;

    for (size_t i = 0; i < text_runs->count; i++) {
        TextRun* text_run = &text_runs->runs[i];

        size_t current_glyph_index = 0;

        while (current_glyph_index < text_run->glyph_count - 1) {
            size_t last_breakable_index = 0;
            int last_valid_graphical_length = 0;
            WordBreakOpportunity current_word_break_strategy = WBO_SOFT_BREAK;

            while (last_valid_graphical_length == 0) {
                if (text_run->glyph_count == 0) {
                    break;
                }

                int current_graphical_length = 0;
                size_t test_glyph_index = current_glyph_index;

                for (; test_glyph_index < text_run->glyph_count; test_glyph_index++) {
                    TextGlyph* text_glyph = &text_run->glyphs[test_glyph_index];

                    if (
                        test_glyph_index > 0 &&
                        (
                            text_glyph->break_opportunity == current_word_break_strategy ||
                            test_glyph_index == text_run->glyph_count - 1
                        )
                    ) {
                        last_breakable_index = test_glyph_index;
                        last_valid_graphical_length = current_graphical_length;
                    }

                    current_graphical_length += text_glyph->x_advance;

                    if (current_graphical_length >= width - x) {
                        break;
                    }
                }

                if (current_word_break_strategy == WBO_SOFT_BREAK) {
                    current_word_break_strategy = WBO_HYPHEN_BREAK;
                } else if (
                    current_word_break_strategy == WBO_HYPHEN_BREAK &&
                    last_valid_graphical_length == 0
                ) {
                    if (test_glyph_index == 0) {
                        break;
                    }

                    return status = ERR;
                }
            }

            if (last_breakable_index > 0) {
                if (completed_first_fragment) {
                    TextRenderingFragment* new_fragment = malloc(sizeof(TextRenderingFragment));

                    if (!new_fragment) {
                        return status = ERR_MEMORY;
                    }

                    current_fragment->next = new_fragment;

                    current_fragment = new_fragment;
                } else {
                    completed_first_fragment = true;
                }

                *current_fragment = (TextRenderingFragment) {
                    .text_run_index = i,
                    .glyph_start = current_glyph_index,
                    .glyph_count = last_breakable_index - current_glyph_index,
                    .graphical_length = last_valid_graphical_length,
                    .next = NULL
                };

                current_glyph_index = last_breakable_index;
            }

            if (last_breakable_index == text_run->glyph_count - 1) {
                x += last_valid_graphical_length;
            } else {
                x = geometry->bound_x;
                lines++;
            }
        }
    }

    if (!completed_first_fragment) {
        return status = ERR_ARG;
    }

    return OK;
}

void free_text_rendering_fragments(TextRenderingFragment* first_fragment) {
    TextRenderingFragment* current_fragment = first_fragment->next;

    while (current_fragment) {
        TextRenderingFragment* next_fragment = current_fragment->next;

        free(current_fragment);

        current_fragment = next_fragment;
    }

    first_fragment->next = NULL;
}