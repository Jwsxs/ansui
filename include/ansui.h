#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <sys/ioctl.h>

#ifndef ANSUI_H
#define ANSUI_H

#define ANSUI_TRUE 1
#define ANSUI_FALSE 0

typedef enum {
  ANSUI_STATUS_SUCCESS,
  ANSUI_STATUS_ERROR_TERMINAL_WINDOW_AMOUNT,

  ANSUI_STATUS_ERROR_MISSING_CANVAS,
  ANSUI_STATUS_ERROR_NULL_CANVAS,

  ANSUI_STATUS_ERROR_MISSING_WINDOW,
  ANSUI_STATUS_ERROR_NULL_WINARR,
} ANSUI_STATUS;

typedef enum {
  ANSUI_WARNING_WRONG_BACKEND,
  ANSUI_WARNING_NULL_OBJARR,
} ANSUI_WARNING;

#define ANSUI_INIT_H
#ifdef ANSUI_INIT_H

// NOTE: All flags are probably staying max 8 bits
//       Until I see any kind of possibility to have more than 8

// === BACKEND
typedef enum : uint8_t {
  ANSUI_TERMINAL_BACKEND = 0b0001u,
  ANSUI_SDL_BACKEND = 0b0010u,
} ANSUI_BACKEND_TYPE;

struct winsize *ansuiInit(ANSUI_BACKEND_TYPE backend);

typedef enum : uint16_t {
  ANSUI_FLAG_TERMINAL_NONE = 0x0000u,
  ANSUI_FLAG_TERMINAL_DEBUG = 0x0001u, // 0b0001
  ANSUI_FLAG_TERMINAL_INPUT = 0x0002u, // 0b0010
  ANSUI_FLAG_TERMINAL_VIDEO = 0x0004u, // TODO: texture mapping support // 0b0100

  ANSUI_FLAG_SDL_NONE = 0x0000u,
  ANSUI_FLAG_SDL_DEBUG = 0x0100u,
  ANSUI_FLAG_SDL_INPUT = 0x0200u,
  ANSUI_FLAG_SDL_VIDEO = 0x0400u, // TODO: texture mapping support
} ANSUI_FLAG;

void *ansuiInitFlag(ANSUI_FLAG flag);

#endif // ANSUI_INIT_H

// === KEYBOARD

// QT: One function to whole keys pressed and released (?)
// HACK: Check ansuiGetKey() => these are uppercase.
// 	In case of ch > 97 (lowercase a), then subtract 32 from it
typedef enum ANSUI_KEY {
  ANSUI_KEY_NONE = 00,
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
} ANSUI_KEY;

// NOTE: This could be used somehow
// typedef __KEYS ANSUI_KEY;

ANSUI_KEY ansuiGetKey();
// === PIXEL

// ANSUI_PIXEL_COLOR_X_YC
// X => BACKGROUND OR TEXT
// Y => REGULAR OR BOLD ( no high intensity )
// C => COLOR

// TODO: SET ALL COLORS AS ENUM. PULL FROM THEM AFTERWARDS
// NOTE: All ANSII code colors consists on: "ESCAPESEQUENCE[BOLD;COLORm"
// NOTE: For example: \e[0;97m; => Not bold high-intensity white

// ANSUI_SET_BG/CH_COLOR, BOLD/REGULAR, # (COLOR_RED/BLUE/GREEN)

// HACK: MAYBE THIS WOULD SET DIFFERENCE BETWEEN cfg->char_color AND
// cfg->bg_color; typedef const char* ANSUI_PIXEL_BG_COLOR; typedef const char*
// ANSUI_PIXEL_CH_COLOR;

typedef enum : uint8_t {
  CH_BLACK = 30,
  CH_RED = 31,
  CH_GREEN = 32,
  CH_YELLOW = 33,
  CH_BLUE = 34,
  CH_MAGENTA = 35,
  CH_CYAN = 36,
  CH_WHITE = 37,

  CH_BRIGHTBLACK = 90,
  CH_BRIGHTRED = 91,
  CH_BRIGHTGREEN = 92,
  CH_BRIGHTYELLOW = 93,
  CH_BRIGHTBLUE = 94,
  CH_BRIGHTMAGENTA = 95,
  CH_BRIGHTCYAN = 96,
  CH_BRIGHTWHITE = 97,
} ANSUI_PIXEL_CH_COLOR;

typedef enum : uint8_t {
  BG_BLACK = 40,
  BG_RED = 41,
  BG_GREEN = 42,
  BG_YELLOW = 43,
  BG_BLUE = 44,
  BG_MAGENTA = 45,
  BG_CYAN = 46,
  BG_WHITE = 47,

  BG_BRIGHTBLACK = 100,
  BG_BRIGHTRED = 101,
  BG_BRIGHTGREEN = 102,
  BG_BRIGHTYELLOW = 103,
  BG_BRIGHTBLUE = 104,
  BG_BRIGHTMAGENTA = 105,
  BG_BRIGHTCYAN = 106,
  BG_BRIGHTWHITE = 107,

  COLOR_RESET = 0,
} ANSUI_PIXEL_BG_COLOR;

// typedef const char* ANSUI_PIXEL_COLOR;

// NOTE:
// This could also be: typedef struct __attribute__((packed)) {} ANSUI_PIXEL;
typedef struct {
  uint8_t c;
  ANSUI_PIXEL_CH_COLOR char_color;
  ANSUI_PIXEL_BG_COLOR bg_color;
  uint8_t redraw;
} ANSUI_PIXEL;

// === ATTRIBUTES
// NOTE: These attributes are like flags, not variables to be handled but
// something that's used as a way of giving it the life it deserves.

// NOTE: Which config attribute to load to
typedef enum {
  ANSUI_LOAD_GLOBAL_ATTR = 0x0001u,
  ANSUI_LOAD_WINDOW_ATTR = 0x0002u,
  ANSUI_LOAD_OBJECT_ATTR = 0x0004u,
} ANSUI_LOAD_ATTR; // god bless this font keeping them text all on the same size

void *ansuiLoadDefaultConfig(ANSUI_LOAD_ATTR attr);

// === CONFIG

// NOTE: First create a config, later on apply it on a window or object
typedef struct ANSUI_CONFIG {
  int16_t w, h;
  int8_t c;
  ANSUI_PIXEL_CH_COLOR char_color; // = ANSUI_PIXEL_RESET_COLOR;
  ANSUI_PIXEL_BG_COLOR bg_color;   // = ANSUI_PIXEL_COLOR_BG_BRED;
} ANSUI_CONFIG;

typedef struct ANSUI_CONFIG_GLOBAL {
  struct {
    uint32_t fps_max : 31;
    uint32_t vsync : 1;
  };
  ANSUI_PIXEL_BG_COLOR clear_color;
} ANSUI_CONFIG_GLOBAL;

void ansuiSetFPS(ANSUI_CONFIG_GLOBAL *cfg, uint32_t fps);
void ansuiSetVSYNC(ANSUI_CONFIG_GLOBAL *cfg, int toggle);

// === OBJECT
typedef struct ANSUI_CANVAS ANSUI_CANVAS;

typedef struct ANSUI_OBJECT {
  int x, y;
  int prev_x, prev_y;
  ANSUI_CONFIG *cfg;
  ANSUI_PIXEL *pxa;
  ANSUI_PIXEL *prev_pxa;
  char *buffer;
  int fb;
  ANSUI_CANVAS *curnt_canvas;
  int index;
} ANSUI_OBJECT;

/// Draw your object on a ANSUI_CANVAS, for later on renderization of it.

// === WINDOW

typedef struct __attribute__((packed)) ANSUI_WINDOW {
  int x, y;
  ANSUI_CONFIG *cfg;
  ANSUI_PIXEL *pxa;
  ANSUI_PIXEL *prev_pxa;
  char *buffer;
  int fb;
  ANSUI_CANVAS *curnt_canvas;
} ANSUI_WINDOW;

typedef enum {
  ANSUI_WINDOW_FLAG_NONE = 0b0000u,

  ANSUI_WINDOW_FLAG_AUTO_RESIZE = 0b0001u,
  ANSUI_WINDOW_FLAG_POS_CENTERED = 0b0010u,
} ANSUI_WINDOW_FLAG;

typedef struct __attribute__((packed)) ANSUI_CANVAS {
  ANSUI_BACKEND_TYPE backend;
  ANSUI_WINDOW **win_arr;
  int win_amnt;
  ANSUI_OBJECT **obj_arr;
  int obj_amnt;
} ANSUI_CANVAS;

ANSUI_STATUS ansuiBeginFrame(ANSUI_WINDOW* win);

ANSUI_CANVAS *ansuiCreateCanvas();
ANSUI_STATUS ansuiCanvasDestroy(ANSUI_CANVAS *canvas);

/// Draw your windows on a ANSUI_CANVAS, for later on renderization of it.
/// New patch update: windows don't have x and y anymore.
/// Windows should be in a fixed position.
ANSUI_WINDOW *ansuiCreateWindow(ANSUI_CONFIG *cfg, ANSUI_WINDOW_FLAG flag);
ANSUI_STATUS ansuiDrawWindow(ANSUI_CANVAS *canvas, ANSUI_WINDOW *win);
ANSUI_STATUS ansuiWinDestroy(ANSUI_WINDOW *win);

ANSUI_OBJECT *ansuiCreateObject(ANSUI_CONFIG *cfg);
ANSUI_STATUS ansuiDrawObject(ANSUI_CANVAS *canvas, ANSUI_OBJECT *obj);
ANSUI_STATUS ansuiObjDestroy(ANSUI_OBJECT *obj);

ANSUI_STATUS
ansuiQuit();

// === X86

// === RENDER

// First draw everything needed, basically clearing the path for
uint8_t ansuiDrawLine(int8_t init_pos[2], int8_t end_pos[2]);

uint8_t ansuiRender(ANSUI_CANVAS *canvas);

void ansuiClear(ANSUI_PIXEL_BG_COLOR c); // clear whole terminal

#endif // ANSUI_H
