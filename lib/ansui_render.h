#ifndef ANSUI_RENDER_H
#define ANSUI_RENDER_H

#include "ansui_init.h"

#include <stddef.h>
#include <stdint.h>

/* ANSI SGR colour codes. Plain integer typedefs so the library builds as
 * C11 (fixed-underlying enums are C23). */
typedef uint8_t ANSUI_PIXEL_CH_COLOR;
enum {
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
};

typedef uint8_t ANSUI_PIXEL_BG_COLOR;
enum {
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
};

typedef uint16_t ANSUI_LOAD_ATTR;
enum {
  ANSUI_LOAD_GLOBAL_ATTR = 0x0001u,
  ANSUI_LOAD_WINDOW_ATTR = 0x0002u,
  ANSUI_LOAD_OBJECT_ATTR = 0x0004u,
};

/* One terminal cell. Exactly 4 bytes so a whole pixel compares/copies as a
 * single 32-bit word (see ansuix86.s). `redraw` is bookkeeping for the
 * diff renderer and is not part of the visible pixel. A `c` of '\0' in an
 * object pixel means "transparent" when the object is stamped. */
typedef struct {
  uint8_t c;
  ANSUI_PIXEL_CH_COLOR char_color;
  ANSUI_PIXEL_BG_COLOR bg_color;
  uint8_t redraw;
} ANSUI_PIXEL;

typedef struct ANSUI_CONFIG {
  int16_t w, h;
  uint8_t c;
  ANSUI_PIXEL_CH_COLOR char_color;
  ANSUI_PIXEL_BG_COLOR bg_color;
} ANSUI_CONFIG;

typedef struct ANSUI_CONFIG_GLOBAL {
  uint32_t fps_max; /* 0 = unlimited */
  int vsync;
  ANSUI_PIXEL_BG_COLOR clear_color;
} ANSUI_CONFIG_GLOBAL;

/* Heap-allocated default config for the requested kind, or NULL on failure
 * / unknown attr. Ownership passes to ansuiCreateWindow/Object, which free
 * it in their destroy functions; a global config is owned by the caller. */
void *ansuiLoadDefaultConfig(ANSUI_LOAD_ATTR attr);

void ansuiSetFPS(ANSUI_CONFIG_GLOBAL *cfg, uint32_t fps);
void ansuiSetVSYNC(ANSUI_CONFIG_GLOBAL *cfg, int toggle);

typedef struct ANSUI_CANVAS ANSUI_CANVAS;
typedef struct ANSUI_WINDOW ANSUI_WINDOW;
typedef struct ANSUI_OBJECT ANSUI_OBJECT;

struct ANSUI_CANVAS {
  ANSUI_BACKEND_TYPE backend;
  ANSUI_WINDOW **win_arr;
  int win_amnt;
  int win_cap;
  ANSUI_OBJECT **obj_arr;
  int obj_amnt;
  int obj_cap;
  ANSUI_CONFIG_GLOBAL *global_cfg;
  /* Growable output buffer: a whole frame is emitted with one write(). */
  char *out_buf;
  size_t out_len;
  size_t out_cap;
};

ANSUI_CANVAS *ansuiCreateCanvas(void);
/* Frees the canvas and its registries, but not the windows/objects
 * themselves (destroy those separately). NULL-safe. */
ANSUI_STATUS ansuiDestroyCanvas(ANSUI_CANVAS *canvas);

struct ANSUI_OBJECT {
  int x, y;
  int prev_x, prev_y;
  ANSUI_PIXEL *pxa, *prev_pxa;
  ANSUI_CONFIG *cfg; /* owned by the object */
  char *buffer;
  int fb;
  int id;
};

/* Takes ownership of `cfg` (must be heap-allocated, e.g. from
 * ansuiLoadDefaultConfig). Returns NULL on invalid config / OOM, in which
 * case ownership of `cfg` stays with the caller. */
ANSUI_OBJECT *ansuiCreateObject(ANSUI_CONFIG *cfg);
/* Register the object with the canvas and stamp it into every window
 * already registered. Objects drawn before any window are stamped by the
 * next ansuiDrawWindow() call, so call order does not matter. */
ANSUI_STATUS ansuiDrawObject(ANSUI_CANVAS *canvas, ANSUI_OBJECT *obj);
ANSUI_STATUS ansuiDestroyObject(ANSUI_OBJECT *obj); /* NULL-safe */

typedef uint8_t ANSUI_WINDOW_FLAG;
enum {
  ANSUI_WINDOW_FLAG_NONE = 0x00u,
  ANSUI_WINDOW_FLAG_AUTO_RESIZE = 0x01u, /* clamp to the terminal size */
  ANSUI_WINDOW_FLAG_POS_CENTERED = 0x02u,
};

struct ANSUI_WINDOW {
  int x, y;
  int prev_x, prev_y;
  ANSUI_PIXEL *pxa, *prev_pxa;
  ANSUI_CONFIG *cfg; /* owned by the window */
  ANSUI_CANVAS *curnt_canvas;
  ANSUI_WINDOW_FLAG flags;
  int id;
};

/* Takes ownership of `cfg` on success (see ansuiCreateObject). */
ANSUI_WINDOW *ansuiCreateWindow(ANSUI_CONFIG *cfg, ANSUI_WINDOW_FLAG flag);
/* Register the window with the canvas and stamp every registered object
 * into it. */
ANSUI_STATUS ansuiDrawWindow(ANSUI_CANVAS *canvas, ANSUI_WINDOW *win);
ANSUI_STATUS ansuiDestroyWindow(ANSUI_WINDOW *win); /* NULL-safe */

/* Reset a window's pixels to its config char/colours, ready for a new
 * frame. Only cells that actually change are re-emitted by ansuiRender(). */
ANSUI_STATUS ansuiBeginFrame(ANSUI_WINDOW *win);

/* Emit one frame: diff each window against the previous frame and write
 * only the changed runs, in a single buffered write. Honours the canvas
 * global config's fps_max (frame pacing) and the debug flag (FPS +
 * changed-pixel overlay on the last terminal row). */
ANSUI_STATUS ansuiRender(ANSUI_CANVAS *canvas);

void ansuiClear(ANSUI_PIXEL_BG_COLOR c);

#endif /* ANSUI_RENDER_H */
