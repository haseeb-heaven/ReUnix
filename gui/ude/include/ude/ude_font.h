/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#ifndef UDE_FONT_H
#define UDE_FONT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define UDE_FONT_GLYPH_WIDTH 5
#define UDE_FONT_GLYPH_HEIGHT 7
#define UDE_FONT_FIRST_CHARACTER 32
#define UDE_FONT_LAST_CHARACTER 126

bool ude_font_get_glyph(char character, uint8_t rows[UDE_FONT_GLYPH_HEIGHT]);
int ude_font_text_width(const char *text, int scale);
int ude_font_text_height(int scale);
int ude_font_advance(int scale);

#endif
