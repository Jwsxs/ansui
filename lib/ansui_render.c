#define _POSIX_C_SOURCE 200809L

#include "ansui_render.h"
#include "int/_internals.h"

#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#if defined(__x86_64__)
#include "ansuix86.h"
#define ANSUI_HAVE_X86_ASM 1
#endif

/* ------------------------------------------------------------------ */
/* Pixel helpers: Assembly hot loops on x86-64, portable C elsewhere.  */
/* ------------------------------------------------------------------ */

static uint32_t _ipixelWord(ANSUI_PIXEL px) {
  uint32_t w;
  memcpy(&w, &px, sizeof(w));
  return w;
}

static int _ipixelsEqual(ANSUI_PIXEL a, ANSUI_PIXEL b) {
#ifdef ANSUI_HAVE_X86_ASM
  return _icmpPixels(a, b);
#else
  return (_ipixelWord(a) & 0x00ffffffu) == (_ipixelWord(b) & 0x00ffffffu);
#endif
}

static void _ifill(ANSUI_PIXEL *dst, ANSUI_PIXEL px, size_t count) {
#ifdef ANSUI_HAVE_X86_ASM
  _ifillPixels(dst, _ipixelWord(px), count);
#else
  for (size_t i = 0; i < count; i++)
    dst[i] = px;
#endif
}

static void _icopy(ANSUI_PIXEL *dst, const ANSUI_PIXEL *src, size_t count) {
#ifdef ANSUI_HAVE_X86_ASM
  _icopyPixels(dst, src, count);
#else
  memcpy(dst, src, count * sizeof(ANSUI_PIXEL));
#endif
}

static ANSUI_PIXEL _imakePixel(uint8_t c, ANSUI_PIXEL_CH_COLOR fg,
                               ANSUI_PIXEL_BG_COLOR bg) {
  ANSUI_PIXEL px;
  px.c = c;
  px.char_color = fg;
  px.bg_color = bg;
  px.redraw = 1;
  return px;
}

/* Sentinel that never equals a real pixel, forcing a full first frame. */
static ANSUI_PIXEL _iinvalidPixel(void) {
  ANSUI_PIXEL px;
  px.c = 0;
  px.char_color = 0;
  px.bg_color = 0;
  px.redraw = 0xff;
  return px;
}

static int _ivalidConfig(const ANSUI_CONFIG *cfg) {
  return cfg != NULL && cfg->w > 0 && cfg->h > 0;
}

static size_t _icfgArea(const ANSUI_CONFIG *cfg) {
  return (size_t)cfg->w * (size_t)cfg->h;
}

/* ------------------------------------------------------------------ */
/* Default configs                                                     */
/* ------------------------------------------------------------------ */

static ANSUI_CONFIG *_iloadWinDefaultConfig(void) {
  ANSUI_CONFIG *cfg = malloc(sizeof(*cfg));
  if (!cfg)
    return NULL;
  cfg->w = 25;
  cfg->h = 10;
  cfg->c = ' ';
  cfg->char_color = CH_BLACK;
  cfg->bg_color = BG_RED;
  return cfg;
}

static ANSUI_CONFIG *_iloadObjDefaultConfig(void) {
  ANSUI_CONFIG *cfg = malloc(sizeof(*cfg));
  if (!cfg)
    return NULL;
  cfg->w = 5;
  cfg->h = 5;
  cfg->c = 'o';
  cfg->char_color = CH_BLACK;
  cfg->bg_color = BG_GREEN;
  return cfg;
}

static ANSUI_CONFIG_GLOBAL *_iloadGlobConfigDefaultConfig(void) {
  ANSUI_CONFIG_GLOBAL *cfg = malloc(sizeof(*cfg));
  if (!cfg)
    return NULL;
  cfg->clear_color = COLOR_RESET;
  cfg->fps_max = 60;
  cfg->vsync = ANSUI_FALSE;
  return cfg;
}

void *ansuiLoadDefaultConfig(ANSUI_LOAD_ATTR attr) {
  switch (attr) {
  case ANSUI_LOAD_GLOBAL_ATTR:
    return _iloadGlobConfigDefaultConfig();
  case ANSUI_LOAD_WINDOW_ATTR:
    return _iloadWinDefaultConfig();
  case ANSUI_LOAD_OBJECT_ATTR:
    return _iloadObjDefaultConfig();
  default:
    return NULL;
  }
}

void ansuiSetFPS(ANSUI_CONFIG_GLOBAL *cfg, uint32_t fps) {
  if (cfg)
    cfg->fps_max = fps;
}

void ansuiSetVSYNC(ANSUI_CONFIG_GLOBAL *cfg, int toggle) {
  if (cfg)
    cfg->vsync = toggle ? ANSUI_TRUE : ANSUI_FALSE;
}

/* ------------------------------------------------------------------ */
/* Canvas / window / object lifecycle                                  */
/* ------------------------------------------------------------------ */

static int _inextId = 1;

ANSUI_CANVAS *ansuiCreateCanvas(void) {
  ANSUI_CANVAS *canvas = calloc(1, sizeof(*canvas));
  if (!canvas)
    return NULL;

  canvas->backend = _ibackend_type;
  canvas->win_cap = 4;
  canvas->obj_cap = 8;
  canvas->win_arr = malloc(sizeof(*canvas->win_arr) * (size_t)canvas->win_cap);
  canvas->obj_arr = malloc(sizeof(*canvas->obj_arr) * (size_t)canvas->obj_cap);
  canvas->global_cfg = _iloadGlobConfigDefaultConfig();
  if (!canvas->win_arr || !canvas->obj_arr || !canvas->global_cfg) {
    ansuiDestroyCanvas(canvas);
    return NULL;
  }
  return canvas;
}

ANSUI_OBJECT *ansuiCreateObject(ANSUI_CONFIG *cfg) {
  if (!_ivalidConfig(cfg))
    return NULL;

  ANSUI_OBJECT *obj = calloc(1, sizeof(*obj));
  if (!obj)
    return NULL;

  size_t area = _icfgArea(cfg);
  obj->pxa = malloc(area * sizeof(ANSUI_PIXEL));
  obj->prev_pxa = malloc(area * sizeof(ANSUI_PIXEL));
  if (!obj->pxa || !obj->prev_pxa) {
    free(obj->pxa);
    free(obj->prev_pxa);
    free(obj);
    return NULL;
  }

  obj->cfg = cfg; /* ownership transferred */
  obj->x = obj->y = 0;
  obj->prev_x = obj->prev_y = 0;
  obj->id = _inextId++;
  _ifill(obj->pxa, _imakePixel(cfg->c, cfg->char_color, cfg->bg_color), area);
  _ifill(obj->prev_pxa, _iinvalidPixel(), area);
  return obj;
}

ANSUI_WINDOW *ansuiCreateWindow(ANSUI_CONFIG *cfg, ANSUI_WINDOW_FLAG flag) {
  if (!_ivalidConfig(cfg))
    return NULL;

  _irefreshTermSize();
  if ((flag & ANSUI_WINDOW_FLAG_AUTO_RESIZE) && _iws.ws_col > 0 &&
      _iws.ws_row > 0) {
    if (cfg->w > _iws.ws_col)
      cfg->w = (int16_t)_iws.ws_col;
    if (cfg->h > _iws.ws_row)
      cfg->h = (int16_t)_iws.ws_row;
  }

  ANSUI_WINDOW *win = calloc(1, sizeof(*win));
  if (!win)
    return NULL;

  size_t area = _icfgArea(cfg);
  win->pxa = malloc(area * sizeof(ANSUI_PIXEL));
  win->prev_pxa = malloc(area * sizeof(ANSUI_PIXEL));
  if (!win->pxa || !win->prev_pxa) {
    free(win->pxa);
    free(win->prev_pxa);
    free(win);
    return NULL;
  }

  win->cfg = cfg; /* ownership transferred */
  win->flags = flag;
  win->id = _inextId++;
  if ((flag & ANSUI_WINDOW_FLAG_POS_CENTERED) && _iws.ws_col > 0 &&
      _iws.ws_row > 0) {
    win->x = (_iws.ws_col - cfg->w) / 2;
    win->y = (_iws.ws_row - cfg->h) / 2;
    if (win->x < 0)
      win->x = 0;
    if (win->y < 0)
      win->y = 0;
  }
  win->prev_x = win->x;
  win->prev_y = win->y;
  _ifill(win->pxa, _imakePixel(cfg->c, cfg->char_color, cfg->bg_color), area);
  _ifill(win->prev_pxa, _iinvalidPixel(), area);
  return win;
}

ANSUI_STATUS ansuiDestroyObject(ANSUI_OBJECT *obj) {
  if (!obj)
    return ANSUI_STATUS_SUCCESS;
  free(obj->pxa);
  free(obj->prev_pxa);
  free(obj->cfg);
  free(obj->buffer);
  free(obj);
  return ANSUI_STATUS_SUCCESS;
}

ANSUI_STATUS ansuiDestroyWindow(ANSUI_WINDOW *win) {
  if (!win)
    return ANSUI_STATUS_SUCCESS;
  free(win->pxa);
  free(win->prev_pxa);
  free(win->cfg);
  free(win);
  return ANSUI_STATUS_SUCCESS;
}

ANSUI_STATUS ansuiDestroyCanvas(ANSUI_CANVAS *canvas) {
  if (!canvas)
    return ANSUI_STATUS_SUCCESS;
  /* Windows/objects are owned by the caller and destroyed separately. */
  free(canvas->win_arr);
  free(canvas->obj_arr);
  free(canvas->global_cfg);
  free(canvas->out_buf);
  free(canvas);
  return ANSUI_STATUS_SUCCESS;
}

/* ------------------------------------------------------------------ */
/* Registration and stamping                                           */
/* ------------------------------------------------------------------ */

static ANSUI_STATUS _iregisterWindow(ANSUI_CANVAS *canvas, ANSUI_WINDOW *win) {
  for (int i = 0; i < canvas->win_amnt; i++)
    if (canvas->win_arr[i] == win)
      return ANSUI_STATUS_SUCCESS;

  if (canvas->win_amnt == canvas->win_cap) {
    int cap = canvas->win_cap ? canvas->win_cap * 2 : 4;
    ANSUI_WINDOW **arr = realloc(canvas->win_arr, sizeof(*arr) * (size_t)cap);
    if (!arr)
      return ANSUI_STATUS_ERROR_OUT_OF_MEMORY;
    canvas->win_arr = arr;
    canvas->win_cap = cap;
  }
  canvas->win_arr[canvas->win_amnt++] = win;
  win->curnt_canvas = canvas;
  return ANSUI_STATUS_SUCCESS;
}

static ANSUI_STATUS _iregisterObject(ANSUI_CANVAS *canvas, ANSUI_OBJECT *obj) {
  for (int i = 0; i < canvas->obj_amnt; i++)
    if (canvas->obj_arr[i] == obj)
      return ANSUI_STATUS_SUCCESS;

  if (canvas->obj_amnt == canvas->obj_cap) {
    int cap = canvas->obj_cap ? canvas->obj_cap * 2 : 8;
    ANSUI_OBJECT **arr = realloc(canvas->obj_arr, sizeof(*arr) * (size_t)cap);
    if (!arr)
      return ANSUI_STATUS_ERROR_OUT_OF_MEMORY;
    canvas->obj_arr = arr;
    canvas->obj_cap = cap;
  }
  canvas->obj_arr[canvas->obj_amnt++] = obj;
  return ANSUI_STATUS_SUCCESS;
}

/* Stamp an object into a window, clipped to the window bounds.
 * Fully-opaque rows go through the Assembly copy; rows containing
 * transparent pixels (c == '\0') take the C path. */
static void _istampObject(ANSUI_WINDOW *win, const ANSUI_OBJECT *obj) {
  int ww = win->cfg->w, wh = win->cfg->h;
  int ow = obj->cfg->w, oh = obj->cfg->h;

  for (int oy = 0; oy < oh; oy++) {
    int wy = obj->y + oy;
    if (wy < 0 || wy >= wh)
      continue;

    int ox0 = 0, wx0 = obj->x;
    if (wx0 < 0) {
      ox0 = -wx0;
      wx0 = 0;
    }
    int count = ow - ox0;
    if (wx0 + count > ww)
      count = ww - wx0;
    if (count <= 0)
      continue;

    const ANSUI_PIXEL *src = &obj->pxa[(size_t)oy * (size_t)ow + (size_t)ox0];
    ANSUI_PIXEL *dst = &win->pxa[(size_t)wy * (size_t)ww + (size_t)wx0];

    int opaque = 1;
    for (int i = 0; i < count; i++) {
      if (src[i].c == '\0') {
        opaque = 0;
        break;
      }
    }
    if (opaque) {
      _icopy(dst, src, (size_t)count);
    } else {
      for (int i = 0; i < count; i++)
        if (src[i].c != '\0')
          dst[i] = src[i];
    }
  }
}

ANSUI_STATUS ansuiDrawObject(ANSUI_CANVAS *canvas, ANSUI_OBJECT *obj) {
  if (!canvas)
    return ANSUI_STATUS_ERROR_NULL_CANVAS;
  if (!obj)
    return ANSUI_STATUS_ERROR_NULL_OBJECT;

  ANSUI_STATUS st = _iregisterObject(canvas, obj);
  if (st != ANSUI_STATUS_SUCCESS)
    return st;

  for (int i = 0; i < canvas->win_amnt; i++)
    _istampObject(canvas->win_arr[i], obj);
  obj->prev_x = obj->x;
  obj->prev_y = obj->y;
  return ANSUI_STATUS_SUCCESS;
}

ANSUI_STATUS ansuiDrawWindow(ANSUI_CANVAS *canvas, ANSUI_WINDOW *win) {
  if (!canvas)
    return ANSUI_STATUS_ERROR_NULL_CANVAS;
  if (!win)
    return ANSUI_STATUS_ERROR_MISSING_WINDOW;

  ANSUI_STATUS st = _iregisterWindow(canvas, win);
  if (st != ANSUI_STATUS_SUCCESS)
    return st;

  for (int i = 0; i < canvas->obj_amnt; i++)
    _istampObject(win, canvas->obj_arr[i]);
  return ANSUI_STATUS_SUCCESS;
}

ANSUI_STATUS ansuiBeginFrame(ANSUI_WINDOW *win) {
  if (!win)
    return ANSUI_STATUS_ERROR_MISSING_WINDOW;
  _ifill(win->pxa,
         _imakePixel(win->cfg->c, win->cfg->char_color, win->cfg->bg_color),
         _icfgArea(win->cfg));
  return ANSUI_STATUS_SUCCESS;
}

void ansuiClear(ANSUI_PIXEL_BG_COLOR c) {
  char seq[32];
  int n = snprintf(seq, sizeof(seq), "\033[%dm\033[2J\033[1H", (int)c);
  if (n > 0)
    _iwriteAll(seq, (size_t)n);
}

/* ------------------------------------------------------------------ */
/* Rendering                                                           */
/* ------------------------------------------------------------------ */

static int _ioutReserve(ANSUI_CANVAS *canvas, size_t extra) {
  if (canvas->out_len + extra <= canvas->out_cap)
    return 0;
  size_t cap = canvas->out_cap ? canvas->out_cap : 8192;
  while (cap < canvas->out_len + extra)
    cap *= 2;
  char *buf = realloc(canvas->out_buf, cap);
  if (!buf)
    return -1;
  canvas->out_buf = buf;
  canvas->out_cap = cap;
  return 0;
}

static int _ioutAppend(ANSUI_CANVAS *canvas, const char *s, size_t len) {
  if (_ioutReserve(canvas, len) != 0)
    return -1;
  memcpy(canvas->out_buf + canvas->out_len, s, len);
  canvas->out_len += len;
  return 0;
}

static int _ioutAppendStr(ANSUI_CANVAS *canvas, const char *s) {
  return _ioutAppend(canvas, s, strlen(s));
}

/* Append a small non-negative integer without printf overhead. */
static int _ioutAppendUint(ANSUI_CANVAS *canvas, unsigned value) {
  char tmp[16];
  int i = (int)sizeof(tmp);
  if (value == 0)
    tmp[--i] = '0';
  while (value > 0) {
    tmp[--i] = (char)('0' + value % 10u);
    value /= 10u;
  }
  return _ioutAppend(canvas, tmp + i, sizeof(tmp) - (size_t)i);
}

static int _ioutCursorTo(ANSUI_CANVAS *canvas, int row, int col) {
  /* ESC [ row ; col H  (1-based) */
  if (_ioutAppendStr(canvas, "\033[") != 0)
    return -1;
  if (_ioutAppendUint(canvas, (unsigned)(row + 1)) != 0)
    return -1;
  if (_ioutAppendStr(canvas, ";") != 0)
    return -1;
  if (_ioutAppendUint(canvas, (unsigned)(col + 1)) != 0)
    return -1;
  return _ioutAppendStr(canvas, "H");
}

static int _ioutSgr(ANSUI_CANVAS *canvas, ANSUI_PIXEL_CH_COLOR fg,
                    ANSUI_PIXEL_BG_COLOR bg) {
  if (_ioutAppendStr(canvas, "\033[") != 0)
    return -1;
  if (_ioutAppendUint(canvas, fg) != 0)
    return -1;
  if (_ioutAppendStr(canvas, ";") != 0)
    return -1;
  if (_ioutAppendUint(canvas, bg) != 0)
    return -1;
  return _ioutAppendStr(canvas, "m");
}

static double _ielapsedSeconds(struct timespec from, struct timespec to) {
  return (double)(to.tv_sec - from.tv_sec) +
         (double)(to.tv_nsec - from.tv_nsec) / 1e9;
}

static void _ipaceFrame(ANSUI_CANVAS *canvas) {
  uint32_t fps = canvas->global_cfg ? canvas->global_cfg->fps_max : 0;
  if (fps == 0) {
    clock_gettime(CLOCK_MONOTONIC, &_ilastTick);
    return;
  }

  double target = 1.0 / (double)fps;
  struct timespec now;
  clock_gettime(CLOCK_MONOTONIC, &now);
  double elapsed = _ielapsedSeconds(_ilastTick, now);
  if (elapsed < target) {
    double remain = target - elapsed;
    struct timespec ts;
    ts.tv_sec = (time_t)remain;
    ts.tv_nsec = (long)((remain - (double)ts.tv_sec) * 1e9);
    nanosleep(&ts, NULL);
  }
  clock_gettime(CLOCK_MONOTONIC, &_ilastTick);
}

ANSUI_STATUS ansuiRender(ANSUI_CANVAS *canvas) {
  if (!canvas)
    return ANSUI_STATUS_ERROR_NULL_CANVAS;
  if (canvas->win_amnt == 0)
    return ANSUI_STATUS_ERROR_MISSING_WINDOW;

  _irefreshTermSize();
  int termW = _iws.ws_col > 0 ? _iws.ws_col : INT_MAX;
  int termH = _iws.ws_row > 0 ? _iws.ws_row : INT_MAX;

  canvas->out_len = 0;

  if (_iinitialized && !_ialtScreen) {
    /* Alternate screen + hidden cursor, restored by ansuiQuit(). */
    if (_ioutAppendStr(canvas, "\033[?1049h\033[?25l\033[2J") != 0)
      return ANSUI_STATUS_ERROR_OUT_OF_MEMORY;
    _ialtScreen = 1;
  }

  size_t changedTotal = 0;
  int curFg = -1, curBg = -1;

  for (int w = 0; w < canvas->win_amnt; w++) {
    ANSUI_WINDOW *win = canvas->win_arr[w];
    int ww = win->cfg->w, wh = win->cfg->h;
    int moved = (win->x != win->prev_x || win->y != win->prev_y);

    for (int y = 0; y < wh; y++) {
      int ty = win->y + y;
      if (ty < 0 || ty >= termH)
        continue;

      int x = 0;
      while (x < ww) {
        int tx = win->x + x;
        size_t i = (size_t)y * (size_t)ww + (size_t)x;
        ANSUI_PIXEL px = win->pxa[i];

        if (tx < 0 || tx >= termW ||
            (!moved && _ipixelsEqual(px, win->prev_pxa[i]))) {
          x++;
          continue;
        }

        /* Start of a changed run. */
        if (_ioutCursorTo(canvas, ty, tx) != 0)
          return ANSUI_STATUS_ERROR_OUT_OF_MEMORY;

        while (x < ww) {
          tx = win->x + x;
          i = (size_t)y * (size_t)ww + (size_t)x;
          px = win->pxa[i];
          if (tx < 0 || tx >= termW ||
              (!moved && _ipixelsEqual(px, win->prev_pxa[i])))
            break;

          if ((int)px.char_color != curFg || (int)px.bg_color != curBg) {
            if (_ioutSgr(canvas, px.char_color, px.bg_color) != 0)
              return ANSUI_STATUS_ERROR_OUT_OF_MEMORY;
            curFg = px.char_color;
            curBg = px.bg_color;
          }
          char ch = px.c ? (char)px.c : ' ';
          if (_ioutAppend(canvas, &ch, 1) != 0)
            return ANSUI_STATUS_ERROR_OUT_OF_MEMORY;
          changedTotal++;
          x++;
        }
      }
    }

    _icopy(win->prev_pxa, win->pxa, _icfgArea(win->cfg));
    win->prev_x = win->x;
    win->prev_y = win->y;
  }

  struct timespec now;
  clock_gettime(CLOCK_MONOTONIC, &now);
  double dt = _ielapsedSeconds(_ilastTick, now);

  if (_idebugMode && _iws.ws_row > 0) {
    char overlay[96];
    double fps = dt > 0.0 ? 1.0 / dt : 0.0;
    int n = snprintf(overlay, sizeof(overlay),
                     "\033[%d;1H\033[0m\033[2Kfps %.1f  changed %zu",
                     (int)_iws.ws_row, fps, changedTotal);
    if (n > 0 && _ioutAppend(canvas, overlay, (size_t)n) != 0)
      return ANSUI_STATUS_ERROR_OUT_OF_MEMORY;
  }

  if (_ioutAppendStr(canvas, "\033[0m") != 0)
    return ANSUI_STATUS_ERROR_OUT_OF_MEMORY;

  if (canvas->out_len > 0 && _iwriteAll(canvas->out_buf, canvas->out_len) != 0)
    return ANSUI_STATUS_ERROR_IO;

  _ipaceFrame(canvas);
  return ANSUI_STATUS_SUCCESS;
}
