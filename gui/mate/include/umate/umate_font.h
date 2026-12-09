/* ReUnix project code; not part of original AT&T / Bell Labs Unix. */

#ifndef UMATE_FONT_INCLUDED_H
#define UMATE_FONT_INCLUDED_H

#include <stdint.h>

#define UMATE_FONT_W 8
#define UMATE_FONT_H 16

/** Return pointer to 8 row bytes (each doubled vertically to 8x16) for ASCII ch. */
const uint8_t *umate_font_glyph8(unsigned char ch);

#endif
