#ifndef ANSUI_INPUT_H
#define ANSUI_INPUT_H

/* Keys are reported as input events, not physical key positions: a terminal
 * cannot tell us when a key is released. Letters are always reported in
 * uppercase, digits and punctuation as their ASCII code, and special keys
 * (arrows, function keys, ...) as values above 1000. */
typedef enum ANSUI_KEY {
  ANSUI_KEY_NONE = 0,
  ANSUI_KEY_TAB = 9,
  ANSUI_KEY_ENTER = 13,
  ANSUI_KEY_ESCAPE = 27,
  ANSUI_KEY_SPACE = 32,

  ANSUI_KEY_A = 65,
  ANSUI_KEY_B = 66,
  ANSUI_KEY_C = 67,
  ANSUI_KEY_D = 68,
  ANSUI_KEY_E = 69,
  ANSUI_KEY_F = 70,
  ANSUI_KEY_G = 71,
  ANSUI_KEY_H = 72,
  ANSUI_KEY_I = 73,
  ANSUI_KEY_J = 74,
  ANSUI_KEY_K = 75,
  ANSUI_KEY_L = 76,
  ANSUI_KEY_M = 77,
  ANSUI_KEY_N = 78,
  ANSUI_KEY_O = 79,
  ANSUI_KEY_P = 80,
  ANSUI_KEY_Q = 81,
  ANSUI_KEY_R = 82,
  ANSUI_KEY_S = 83,
  ANSUI_KEY_T = 84,
  ANSUI_KEY_U = 85,
  ANSUI_KEY_V = 86,
  ANSUI_KEY_W = 87,
  ANSUI_KEY_X = 88,
  ANSUI_KEY_Y = 89,
  ANSUI_KEY_Z = 90,

  ANSUI_KEY_BACKSPACE = 127,

  ANSUI_KEY_UP = 1000,
  ANSUI_KEY_DOWN,
  ANSUI_KEY_RIGHT,
  ANSUI_KEY_LEFT,
  ANSUI_KEY_HOME,
  ANSUI_KEY_END,
  ANSUI_KEY_PAGE_UP,
  ANSUI_KEY_PAGE_DOWN,
  ANSUI_KEY_DELETE,
  ANSUI_KEY_INSERT,
  ANSUI_KEY_F1,
  ANSUI_KEY_F2,
  ANSUI_KEY_F3,
  ANSUI_KEY_F4,
  ANSUI_KEY_F5,
  ANSUI_KEY_F6,
  ANSUI_KEY_F7,
  ANSUI_KEY_F8,
  ANSUI_KEY_F9,
  ANSUI_KEY_F10,
  ANSUI_KEY_F11,
  ANSUI_KEY_F12,
} ANSUI_KEY;

/* Non-blocking: returns ANSUI_KEY_NONE when no key is waiting. Requires
 * ansuiInitFlag(ANSUI_INIT_FLAG_TERMINAL_INPUT). */
ANSUI_KEY ansuiGetKey(void);

#endif /* ANSUI_INPUT_H */
