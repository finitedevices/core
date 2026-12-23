#include <unicode/ubidi.h>
#include <unicode/ubrk.h>
#include <hb.h>
#include <hb-ft.h>

#include "text.h"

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

Status generate_text_runs(const UChar* text, size_t length, TextStyle style, TextRuns* text_runs) {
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
        .full_text = malloc(sizeof(UChar) * length),
        .full_text_length = length
    };

    if (!text_runs->runs || !text_runs->full_text) {
        ubidi_close(bidi);

        free(text_runs->runs);
        free(text_runs->full_text);

        text_runs->count = 0;
        text_runs->full_text_length = 0;

        return status = ERR_MEMORY;
    }

    memcpy(text_runs->full_text, text, sizeof(UChar) * length);

    int32_t logical_position = 0;

    for (size_t i = 0; i < run_count; i++) {
        int32_t logical_limit;
        UBiDiLevel embedding_level;

        ubidi_getLogicalRun(
            bidi,
            logical_position,
            &logical_limit,
            &embedding_level
        );

        text_runs->runs[i] = (TextRun) {
            .start = logical_position,
            .length = logical_limit - logical_position,
            .style = style,
            .glyphs = NULL,
            .glyph_count = 0,
            .direction = (embedding_level & 1) ? TEXT_RTL : TEXT_LTR,
            .measured_width = 0
        };

        logical_position = logical_limit;
    }

    ubidi_close(bidi);

    return OK;
}

Status append_generated_text_runs(TextRuns* text_runs, TextRuns* additional_text_runs) {
    size_t old_count = text_runs->count;
    size_t new_count = text_runs->count + additional_text_runs->count;
    TextRun* new_runs = realloc(text_runs->runs, sizeof(TextRun) * new_count);

    if (!new_runs) {
        return status = ERR_MEMORY;
    }

    text_runs->runs = new_runs;

    size_t old_text_length = text_runs->full_text_length;
    size_t new_text_length = text_runs->full_text_length + additional_text_runs->full_text_length;
    UChar* new_full_text = realloc(text_runs->full_text, sizeof(UChar) * new_text_length);

    if (!new_full_text) {
        return status = ERR_MEMORY;
    }

    text_runs->count = new_count;
    text_runs->full_text = new_full_text;
    text_runs->full_text_length = new_text_length;

    for (size_t i = 0; i < additional_text_runs->count; i++) {
        text_runs->runs[old_count + i] = additional_text_runs->runs[i];
        text_runs->runs[old_count + i].start += old_text_length;
    }

    memcpy(
        text_runs->full_text + old_text_length,
        additional_text_runs->full_text,
        sizeof(UChar) * additional_text_runs->full_text_length
    );

    // Prevent double run ownership by clearing additional text runs

    free(additional_text_runs->full_text);
    free(additional_text_runs->runs);

    *additional_text_runs = (TextRuns) {
        .runs = NULL,
        .count = 0,
        .full_text = NULL,
        .full_text_length = 0
    };

    return OK;
}

Status append_text_runs(const UChar* text, size_t length, TextStyle style, TextRuns* text_runs) {
    TextRuns additional_text_runs;

    if (generate_text_runs(text, length, style, &additional_text_runs) < 0) {
        return status;
    }

    if (append_generated_text_runs(text_runs, &additional_text_runs) < 0) {
        free_text_runs(&additional_text_runs);

        return status;
    }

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
    free(text_runs->full_text);

    *text_runs = (TextRuns) {
        .runs = NULL,
        .count = 0,
        .full_text = NULL,
        .full_text_length = 0
    };
}

Status shape_text_run(TextRuns* text_runs, size_t index) {
    if (index >= text_runs->count) {
        return status = ERR_ARG;
    }

    TextRun* text_run = &text_runs->runs[index];

    FT_Set_Pixel_Sizes(text_run->style.font->ft_face, 0, text_run->style.size);

    hb_font_t* hb_font = hb_ft_font_create_referenced(text_run->style.font->ft_face);
    hb_buffer_t* hb_buffer = hb_buffer_create();
    UErrorCode u_status = U_ZERO_ERROR;
    UBreakIterator* bi = ubrk_open(UBRK_LINE, NULL, text_runs->full_text, text_runs->full_text_length, &u_status);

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

        text_run->measured_width += hb_positions[i].x_advance >> 6;
    }

    hb_font_destroy(hb_font);
    hb_buffer_destroy(hb_buffer);

    return OK;
}

Status wrap_text_runs(TextRuns* text_runs, TextRenderingGeometry* geometry, TextRenderingFragment* first_fragment) {
    int x = (geometry->initial_x - geometry->bound_x) << 6;
    unsigned int lines = 1;
    int width = geometry->bound_width << 6;
    TextRenderingFragment* current_fragment = first_fragment;
    bool completed_first_fragment = false;

    if (width < 0) {
        width = TEXT_UNBOUNDED;
    }

    first_fragment->next = NULL;

    for (size_t i = 0; i < text_runs->count; i++) {
        TextRun* text_run = &text_runs->runs[i];

        size_t current_glyph_index = 0;
        bool attempted_first_word_on_own_line = false;

        while (current_glyph_index < text_run->glyph_count) {
            size_t last_breakable_index = 0;
            UChar first_character = 0;
            UChar last_breaking_character = 0;
            int last_valid_width = 0;
            int previous_glyph_width = 0;
            UChar previous_character = 0;
            int last_breaking_glyph_width = 0;
            WordBreakOpportunity current_word_break_strategy = WBO_SOFT_BREAK;
            bool fragment_split_to_new_line = true;

            while (last_valid_width == 0) {
                if (text_run->glyph_count == 0) {
                    break;
                }

                int current_width = 0;
                size_t test_glyph_index = current_glyph_index;

                for (; test_glyph_index < text_run->glyph_count; test_glyph_index++) {
                    size_t logical_glyph_index = test_glyph_index;

                    if (text_run->direction == TEXT_RTL) {
                        logical_glyph_index = text_run->glyph_count - test_glyph_index - 1;
                    }

                    TextGlyph* text_glyph = &text_run->glyphs[logical_glyph_index];
                    UChar glyph_character = text_runs->full_text[text_glyph->text_index];
                    WordBreakOpportunity break_opportunity = text_glyph->break_opportunity;

                    if (!first_character) {
                        first_character = glyph_character;
                    }

                    if (test_glyph_index > 0 && break_opportunity == current_word_break_strategy) {
                        last_breakable_index = test_glyph_index;
                        last_breaking_glyph_width = previous_glyph_width;
                        last_breaking_character = previous_character;
                        last_valid_width = current_width;
                    }

                    if (test_glyph_index == text_run->glyph_count - 1) {
                        last_breakable_index = text_run->glyph_count;
                        last_valid_width = current_width + text_glyph->x_advance;
                        last_breaking_glyph_width = text_glyph->x_advance;
                        last_breaking_character = glyph_character;
                        fragment_split_to_new_line = false;
                    }

                    previous_glyph_width = text_glyph->x_advance;
                    previous_character = glyph_character;

                    current_width += text_glyph->x_advance;

                    if (current_width + text_glyph->x_advance >= width - x) {
                        break;
                    }
                }

                /*
                    If the first word in the new text run can't fit on the
                    current line, try putting it on a new line. However, only do
                    so if this isn't the first run we're wrapping, and if the
                    word hasn't already been put on a new line and is still too
                    long such that it requires hyphenation.
                */
                if (i > 0 && current_glyph_index == 0 && !attempted_first_word_on_own_line) {
                    attempted_first_word_on_own_line = true;

                    break;
                }

                /*
                    Try splitting the text run by soft breaks to find the next
                    word. If that doesn't work, split anywhere inside words
                    where it is appropriate for there to be a hyphen.
                */
                if (current_word_break_strategy == WBO_SOFT_BREAK) {
                    current_word_break_strategy = WBO_HYPHEN_BREAK;
                } else if (
                    current_word_break_strategy == WBO_HYPHEN_BREAK &&
                    last_valid_width == 0
                ) {
                    break;
                }
            }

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

            size_t logical_glyph_index = current_glyph_index;
            size_t glyph_count = last_breakable_index - current_glyph_index;

            if (text_run->direction == TEXT_RTL) {
                logical_glyph_index = text_run->glyph_count - current_glyph_index;
                logical_glyph_index -= last_breakable_index - current_glyph_index;
            }

            if (text_run->direction == TEXT_LTR) {
                // Remove leading spaces at the start of lines
                if (geometry->direction == TEXT_RTL && fragment_split_to_new_line && u_isUWhiteSpace(first_character)) {
                    logical_glyph_index++;
                    glyph_count--;
                }

                // Remove trailing spaces at the end of lines
                if ((fragment_split_to_new_line || x == 0) && u_isUWhiteSpace(last_breaking_character)) {
                    glyph_count--;
                    last_valid_width -= last_breaking_glyph_width;
                }
            }

            *current_fragment = (TextRenderingFragment) {
                .text_run_index = i,
                .glyph_start = logical_glyph_index,
                .glyph_count = glyph_count,
                .graphical_width = last_valid_width,
                .break_required = fragment_split_to_new_line,
                .next = NULL
            };

            current_glyph_index = last_breakable_index;

            if (last_breakable_index == text_run->glyph_count) {
                x += last_valid_width;
            } else {
                x = 0;
                lines++;
            }
        }
    }

    if (!completed_first_fragment) {
        return status = ERR_ARG;
    }

    return OK;
}

Status generate_text_rendering_fragments(TextRuns* text_runs, TextRenderingGeometry* geometry, TextRenderingFragment* first_fragment) {
    for (size_t i = 0; i < text_runs->count; i++) {
        if (shape_text_run(text_runs, i) < 0) {
            return status;
        }
    }

    if (wrap_text_runs(text_runs, geometry, first_fragment) < 0) {
        return status;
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

Status render_text_rendering_fragments(TextRuns* text_runs, TextRenderingFragment* first_fragment, Bitmap* bitmap, TextRenderingGeometry* geometry, TextRenderMode render_mode) {
    int x = geometry->initial_x;
    int y = geometry->initial_y;
    int x1 = geometry->bound_x;
    int y1 = geometry->bound_y;
    int x2 = x1 + geometry->bound_width;
    int y2 = y1 + geometry->bound_height;

    if (x2 < x1) {
        x2 = x1;
    }

    if (y2 < y1) {
        y2 = y1;
    }

    geometry->measured_width = 0;
    geometry->measured_height = 0;

    TextRenderingFragment* current_fragment = first_fragment;

    int ft_load_target = FT_LOAD_TARGET_MONO;
    int ft_render_mode = FT_RENDER_MODE_MONO;

    if (render_mode == TEXT_RENDER_GREYSCALE) {
        ft_load_target = FT_LOAD_TARGET_LIGHT;
        ft_render_mode = FT_RENDER_MODE_LIGHT;
    }

    while (current_fragment) {
        TextRenderingFragment* forward_fragment = current_fragment;
        int line_width = 0;
        int line_height = 0;
        size_t fragments_on_line = 0;

        while (forward_fragment) {
            TextRun* forward_text_run = &text_runs->runs[forward_fragment->text_run_index];

            fragments_on_line++;
            line_width += forward_fragment->graphical_width >> 6;

            if (forward_text_run->style.size > line_height) {
                line_height = forward_text_run->style.size;
            }

            if (forward_fragment->break_required) {
                break;
            }

            forward_fragment = forward_fragment->next;
        }

        if (fragments_on_line == 0) {
            return status = ERR;
        }

        if (geometry->direction == TEXT_RTL) {
            if (geometry->alignment == TEXT_MIDDLE) {
                x = x1 + (geometry->bound_width / 2) + (line_width / 2);
            } else if (geometry->alignment == TEXT_END) {
                x = x1 + line_width;
            } else {
                x = x2;
            }
        } else {
            if (geometry->alignment == TEXT_MIDDLE) {
                x = x1 + (geometry->bound_width / 2) - (line_width / 2);
            } else if (geometry->alignment == TEXT_END) {
                x = x2 - line_width;
            } else {
                x = x1;
            }
        }

        y += line_height;

        if (y >= y2) {
            break;
        }

        if (line_width > geometry->measured_width) {
            geometry->measured_width = line_width;
        }

        geometry->measured_height = y;

        for (size_t i = 0; i < fragments_on_line; i++) {
            TextRun* text_run = &text_runs->runs[current_fragment->text_run_index];

            int fragment_x = x << 6;

            if (geometry->direction == TEXT_RTL) {
                fragment_x -= current_fragment->graphical_width;
            }

            if (bitmap) {
                for (size_t j = 0; j < current_fragment->glyph_count; j++) {
                    size_t k = current_fragment->glyph_start + j;

                    if (k >= text_run->glyph_count) {
                        return status = ERR;
                    }

                    TextGlyph* glyph = &text_run->glyphs[k];
                    FT_Face ft_face = text_run->style.font->ft_face;

                    if (FT_Load_Glyph(ft_face, glyph->index, ft_load_target)) {
                        return status = ERR;
                    }

                    if (FT_Render_Glyph(ft_face->glyph, ft_render_mode)) {
                        return status = ERR;
                    }

                    FT_Bitmap* ft_bitmap = &ft_face->glyph->bitmap;
                    int offset_x = (fragment_x >> 6) + (glyph->x_offset >> 6) + ft_face->glyph->bitmap_left;
                    int offset_y = y + (glyph->y_offset >> 6) - ft_face->glyph->bitmap_top;

                    for (unsigned int fy = 0; fy < ft_bitmap->rows; fy++) {
                        uint8_t* row = ft_bitmap->buffer + (fy * ft_bitmap->pitch);

                        for (unsigned int fx = 0; fx < ft_bitmap->width; fx++) {
                            uint32_t colour = BLACK;

                            if (render_mode == TEXT_RENDER_MONOCHROME) {
                                uint8_t byte = row[fx >> 3];

                                if (!(byte & (0x80 >> (fx & 7)))) {
                                    continue;
                                }
                            } else {
                                uint8_t level = 0xFF - row[fx];

                                colour = level << 24;
                            }

                            set_pixel(bitmap, offset_x + fx, offset_y + fy, colour);
                        }
                    }

                    fragment_x += glyph->x_advance;
                }
            }

            current_fragment->measured_x = x;
            current_fragment->measured_y = y - line_height;
            current_fragment->measured_width = current_fragment->graphical_width >> 6;
            current_fragment->measured_height = line_height;

            if (geometry->direction == TEXT_RTL) {
                x -= current_fragment->measured_width;

                current_fragment->measured_x -= current_fragment->measured_width;
            } else {
                x += current_fragment->measured_width;
            }

            current_fragment = current_fragment->next;
        }
    }

    return OK;
}

Status render_text_runs(TextRuns* text_runs, Bitmap* bitmap, TextRenderingGeometry* geometry, TextRenderMode render_mode) {
    TextRenderingFragment first_fragment = {0};

    for (size_t i = 0; i < text_runs->count; i++) {
        if (shape_text_run(text_runs, i) < 0) {
            return status;
        }
    }

    if (wrap_text_runs(text_runs, geometry, &first_fragment) < 0) {
        free_text_rendering_fragments(&first_fragment);

        return status;
    }

    if (render_text_rendering_fragments(text_runs, &first_fragment, bitmap, geometry, render_mode) < 0) {
        free_text_rendering_fragments(&first_fragment);

        return status;
    }

    free_text_rendering_fragments(&first_fragment);

    return OK;
}