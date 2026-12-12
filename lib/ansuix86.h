#ifndef ANSUI_X86_H
#define ANSUI_X86_H

#include "ansui_render.h"

#include <stddef.h>
#include <stdint.h>

/* x86-64 hot loops (ansuix86.s), in the FFmpeg spirit: hand-written
 * Assembly for the inner loops, portable C fallbacks elsewhere, selected
 * at compile time in ansui_render.c. Only link ansuix86.s on x86-64. */

/* 1 when two pixels are visibly equal (the `redraw` byte is ignored). */
uint8_t _icmpPixels(ANSUI_PIXEL px1, ANSUI_PIXEL px2);

/* Fill `count` pixels with the 32-bit pixel word (rep stosd). */
void _ifillPixels(ANSUI_PIXEL *dst, uint32_t pixel, size_t count);

/* Copy `count` pixels (rep movsd). Regions must not overlap. */
void _icopyPixels(ANSUI_PIXEL *dst, const ANSUI_PIXEL *src, size_t count);

/* Count visibly-different pixels between two frames (SSE2, 4 at a time). */
size_t _icountChangedPixels(const ANSUI_PIXEL *cur, const ANSUI_PIXEL *prev,
                             size_t count);

#endif /* ANSUI_X86_H */
