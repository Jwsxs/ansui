#include "ansui_render.h"

// These functions are to be -mostly- internal of ansui..
// Other ones are placed at the relative file and marked as extern

#ifndef ANSUI_X86_H
#define ANSUI_X86_H

// Comparing these is be dramatically improved on x86-side
// These are comparing:
//    on C: 8 bits + the size decided to go on with them, one at a time
//    on ASM: 32 bits in a single instruction, being ~88% faster
extern uint8_t _icmpPixels(ANSUI_PIXEL px1, ANSUI_PIXEL px2);

// 

#endif
