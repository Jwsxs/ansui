#include "ansui_render.h"

#include <err.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

extern struct winsize ws;
extern int fd;
extern int8_t _idebugMode;
extern struct timespec _ilastTick, _icurntTick;
extern ANSUI_BACKEND_TYPE _ibackend_type;

static void _iansuiFillPixelArray(ANSUI_CONFIG *cfg, ANSUI_PIXEL *pxa) {
  int16_t size = cfg->w * cfg->h;

  for (int i = 0; i < size; i++) {
    pxa[i].c = cfg->c;
    pxa[i].char_color = cfg->char_color;
    pxa[i].bg_color = cfg->bg_color;
    pxa[i].redraw = 0;
  }
}

static float _icalcGetFPS() {
  clock_gettime(1, &_icurntTick);
  // HACK: Get each second and nanosecond. Divide by milisseconds
  double _id = (_icurntTick.tv_sec - _ilastTick.tv_sec) +
               (_icurntTick.tv_nsec - _ilastTick.tv_nsec) / 1e9;
  _ilastTick = _icurntTick;

  // NOTE: Should wait for finishing of while loop on dev's code
  // TODO: Two threads -> one for renderization, the other for input (?)
  return (1.0 / _id);
}

// I'll be saving this for later cases of comparison => if somehow manage to
// optimize even more
/*
[[gnu::noinline]] uint8_t _cmpPixels(ANSUI_PIXEL px1, ANSUI_PIXEL px2) {
  if (px1.c != px2.c)
    return 0;
  if (px1.bg_color != px2.bg_color)
    return 0;
  if (px1.char_color != px2.char_color)
    return 0;
  return 1;
}
*/

// Comparing these is be dramatically improved on x86-side
// These are comparing:
//    on C: 8 bits + the size decided to go on with them, one at a time
//    on ASM: 32 bits in a single instruction, being ~88% faster
extern uint8_t _icmpPixels(ANSUI_PIXEL px1, ANSUI_PIXEL px2);

static ANSUI_CONFIG *_iloadWinDefaultConfig() {
  ANSUI_CONFIG *cfg = malloc(sizeof(ANSUI_CONFIG));
  cfg->w = 25;
  cfg->h = 10;
  cfg->c = ' ';
  cfg->char_color = CH_BLACK;
  cfg->bg_color = BG_RED;
  return cfg;
}

// Could first load Obj full opaque
static ANSUI_CONFIG *_iloadObjDefaultConfig() {
  ANSUI_CONFIG *cfg = malloc(sizeof(ANSUI_CONFIG));
  cfg->w = 5;
  cfg->h = 5;
  cfg->c = 'o';
  cfg->char_color = CH_BLACK;
  cfg->bg_color = BG_GREEN;
  return cfg;
}

static ANSUI_CONFIG_GLOBAL *_iloadGlobConfigDefaultConfig() {
  ANSUI_CONFIG_GLOBAL *cfg = malloc(sizeof(ANSUI_CONFIG_GLOBAL));
  cfg->clear_color = COLOR_RESET;
  cfg->fps_max = 60;
  cfg->vsync = ANSUI_FALSE;
  return cfg;
}

ANSUI_STATUS _iansuiStampObject(ANSUI_WINDOW *win, ANSUI_OBJECT *obj) {
  if (win == NULL || obj == NULL) {
    return ANSUI_STATUS_ERROR_MISSING_WINDOW;
  }

  // object's x and y have to be according to the window's position
  int rel_x = obj->x - win->x;
  int rel_y = obj->y - win->y;

  for (int h = 0; h < obj->cfg->h; h++) {
    int py = rel_y + h;
    if (py < 0 || py >= win->cfg->h)
      continue; // out of window's bound

    for (int w = 0; w < obj->cfg->w; w++) {
      int px = rel_x + w;
      if (px < 0 || px >= win->cfg->w)
        continue;

      // the
      int obj_i = h * obj->cfg->w + w;
      int win_i = py * win->cfg->w + px;

      win->pxa[win_i] = obj->pxa[obj_i];
    }
  }

  return ANSUI_STATUS_SUCCESS;
}

char *_igetWarningString(ANSUI_WARNING warn) {
  switch (warn) {
  case ANSUI_WARNING_WRONG_BACKEND:
    return "You are calling something not compatible with the backend you chose beforehand.";
    break;
  }

  return "__internal error__";
}

void *ansuiLoadDefaultConfig(ANSUI_LOAD_ATTR attr) {
  void *cfg; // void* will be pointing to anything

  switch (attr) {
  case ANSUI_LOAD_GLOBAL_ATTR:
    cfg = _iloadGlobConfigDefaultConfig();
    break;
  case ANSUI_LOAD_WINDOW_ATTR:
    cfg = _iloadWinDefaultConfig();
    break; // QT: Is this needed?
  case ANSUI_LOAD_OBJECT_ATTR:
    cfg = _iloadObjDefaultConfig();
    break;
  default:
    // better to return NULL than garbage stuff...
    cfg = NULL;
    break;
  }
  return cfg;
}

#define VSYNC_BIT 0x80000000
#define FPS_MASK 0x7FFFFFFF

void ansuiSetFPS(ANSUI_CONFIG_GLOBAL *cfg, uint32_t fps) {
  cfg->fps_max = (cfg->fps_max & FPS_MASK) | (fps & FPS_MASK); // max fps of 2147483648
}

void ansuiSetVSYNC(ANSUI_CONFIG_GLOBAL *cfg, int toggle) {
  cfg->vsync = toggle ? (cfg->vsync | VSYNC_BIT) : (cfg->vsync & ~VSYNC_BIT);
}

ANSUI_CANVAS *ansuiCreateCanvas() {
  ANSUI_CANVAS *canvas = malloc(sizeof(ANSUI_CANVAS));

  canvas->backend = _ibackend_type;
  canvas->win_arr = NULL;
  canvas->win_amnt = 0;
  canvas->obj_arr = NULL;
  canvas->obj_amnt = 0;

  return canvas;
}

ANSUI_STATUS ansuiDestroyCanvas(ANSUI_CANVAS *canvas) {
  for (int w = 0; w < canvas->win_amnt; w++) {
    canvas->win_arr[w] = NULL;
  }

  for (int o = 0; o < canvas->obj_amnt; o++) {
    canvas->obj_arr[o] = NULL;
  }

  free(canvas->win_arr);
  free(canvas->obj_arr);
  free(canvas);

  return ANSUI_STATUS_SUCCESS;
}

ANSUI_OBJECT *ansuiCreateObject(ANSUI_CONFIG *cfg) {
  ANSUI_OBJECT *obj = malloc(sizeof(ANSUI_OBJECT));
  obj->cfg = cfg;

  obj->pxa = calloc(sizeof(ANSUI_PIXEL) * obj->cfg->w * obj->cfg->h, sizeof(ANSUI_PIXEL));
  obj->prev_pxa = calloc(sizeof(ANSUI_PIXEL) * obj->cfg->w * obj->cfg->h, sizeof(ANSUI_PIXEL));

  // QT: Should object have any flags?
  //     If so, which flags should be?
  _iansuiFillPixelArray(obj->cfg, obj->pxa);

  obj->buffer = NULL;
  obj->fb = 0;

  obj->curnt_canvas = NULL;
  obj->index = -1; // Have been not registered yet

  obj->x = 0;
  obj->prev_x = 0;
  obj->y = 0;
  obj->prev_y = 0;

  return obj;
}

static char *obj_buffer = NULL;
static int last_obj_bufsz = 0;
ANSUI_STATUS ansuiDrawObject(ANSUI_CANVAS *canvas, ANSUI_OBJECT *obj) {
  if (canvas == NULL || canvas->win_amnt == 0) {
    return ANSUI_STATUS_ERROR_MISSING_CANVAS;
  }

  if (canvas != obj->curnt_canvas) {
    canvas->obj_arr = realloc(canvas->obj_arr, sizeof(ANSUI_OBJECT *) * (canvas->obj_amnt + 1));
    canvas->obj_arr[canvas->obj_amnt] = obj;
    obj->index = canvas->obj_amnt;
    obj->curnt_canvas = canvas;
    canvas->obj_amnt++;
  }

  _iansuiStampObject(canvas->win_arr[0], obj);

  memcpy(obj->prev_pxa, obj->pxa, sizeof(ANSUI_PIXEL) * obj->cfg->w * obj->cfg->h);
  obj->prev_x = obj->x;
  obj->prev_y = obj->y;
  return ANSUI_STATUS_SUCCESS;
}

ANSUI_STATUS ansuiDestroyObject(ANSUI_OBJECT *obj) {
  free(obj->pxa);
  free(obj->prev_pxa);
  free(obj->cfg);

  free(obj);
  return ANSUI_STATUS_SUCCESS;
}

ANSUI_WINDOW *ansuiCreateWindow(ANSUI_CONFIG *cfg, ANSUI_WINDOW_FLAG flag) {
  // TODO: flag implementation
  (void)flag;

  ANSUI_WINDOW *win = malloc(sizeof(ANSUI_WINDOW));

  win->cfg = cfg;

  win->pxa = calloc(sizeof(ANSUI_PIXEL) * win->cfg->w * win->cfg->h, sizeof(ANSUI_PIXEL));
  win->prev_pxa = calloc(sizeof(ANSUI_PIXEL) * win->cfg->w * win->cfg->h, sizeof(ANSUI_PIXEL));

  _iansuiFillPixelArray(win->cfg, win->pxa);
  // free(cfg);

  win->buffer = NULL;
  win->fb = 0;

  win->curnt_canvas = NULL;

  win->x = 0;
  win->y = 0;

  return win;
}

static char *win_buffer = NULL;
static int last_win_bufsz = 0;
ANSUI_STATUS ansuiDrawWindow(ANSUI_CANVAS *canvas, ANSUI_WINDOW *win) {
  if (canvas == NULL) {
    return ANSUI_STATUS_ERROR_MISSING_CANVAS;
  }

  if (canvas->backend & ANSUI_TERMINAL_BACKEND) {
    // NOTE: Basically all we need is a formated buffer and therefore a pointer to it
    int char_bufsz = win->cfg->w * win->cfg->h; // NOTE: Must be +1 when sent to snprintf();
    int ansi_bufsz = char_bufsz * 26;           // 9 => NOTE: Max ANSII String Size =>
                                                // \e[0;107m for example, has 9 chars
    int bufsz = char_bufsz + ansi_bufsz + 1;    // NOTE: At the end, just append '\0', since buffer has to be detected
                                                // as a string NOTE :For later on fputs(buffer, stdout);

    // To drop malloc'ing every single frame
    // Compare last_bufsz against the current bufsz, and realloc if is smaller
    // Doing this, no need to malloc and free every single frame
    if (last_win_bufsz < bufsz) {
      win_buffer = realloc(win_buffer, bufsz);
      last_win_bufsz = bufsz;
    }

    int fb = 0;
    int i = 0;
    int px_amnt = 0;

    for (int h = 0; h < win->cfg->h; h++) {
      for (int w = 0; w < win->cfg->w; w++) {
        if (_icmpPixels(win->prev_pxa[i], win->pxa[i]) != 1 || win->pxa[i].redraw == 1) {
          // TODO: Instead of directly parse them as integers, could make something to convert everything into char before adding to the buffer
          fb += snprintf(win_buffer + fb, bufsz - fb, "\e[%d;%dH\e[%dm\e[%dm%c", win->y + h, win->x + w, win->pxa[i].bg_color, win->pxa[i].char_color, win->pxa[i].c);
          px_amnt++;
        }
        i++;
      }
    }
    if (_idebugMode)
      fb += snprintf(win_buffer + fb, bufsz - fb, "\e[0m\e[%d;1HPrinted %d pixels | FPS: %f", ws.ws_row, px_amnt, _icalcGetFPS());

    if (canvas->win_amnt < 1) {
      canvas->win_arr = realloc(canvas->win_arr, sizeof(ANSUI_WINDOW *));
      canvas->win_arr[canvas->win_amnt] = win;
      canvas->win_amnt++;
      win->curnt_canvas = canvas;
    }
    canvas->win_arr[canvas->win_amnt - 1]->buffer = malloc(bufsz);
    memcpy(canvas->win_arr[canvas->win_amnt - 1]->buffer, win_buffer, fb);
    canvas->win_arr[canvas->win_amnt - 1]->fb = fb;

    // Free buffer for use of it again on a next render calls.
    // Although shadowing is quite reinforced there
    // Save memory space

    memcpy(win->prev_pxa, win->pxa, sizeof(ANSUI_PIXEL) * win->cfg->w * win->cfg->h);
  }
  return ANSUI_STATUS_SUCCESS;
}

ANSUI_STATUS ansuiDestroyWindow(ANSUI_WINDOW *win) {
  // Every malloc on *win is:
  free(win->pxa);
  free(win->prev_pxa);
  free(win->cfg);
  free(win->buffer);

  // And free the window itself;
  free(win);
  return ANSUI_STATUS_SUCCESS;
}

ANSUI_STATUS ansuiBeginFrame(ANSUI_WINDOW *win) {
  _iansuiFillPixelArray(win->cfg, win->pxa);

  return ANSUI_STATUS_SUCCESS;
}

// TODO: take render loop to ASM
uint8_t ansuiRender(ANSUI_CANVAS *canvas) {
  if (canvas->backend & ANSUI_TERMINAL_BACKEND) {
    // NOTE: Only 1 allowed
    write(fd, canvas->win_arr[0]->buffer, canvas->win_arr[0]->fb);
  }

  if (canvas->backend & ANSUI_SDL_BACKEND) {
    // NOTE: Can be more than 1, in need of any not x11 running
  }

  return ANSUI_STATUS_SUCCESS;
}

inline void ansuiClear(ANSUI_PIXEL_BG_COLOR c) {
  printf("\033[%dm\033[2J\033[1H", c);
}
