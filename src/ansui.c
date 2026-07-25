#include <bits/time.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>

#include "../include/ansui.h"

/*
        AS A MONO-HEADER LIBRARY,
        == ALL INTERNAL FUNCTIONS STARTS WITH _i
        == ALL FOR PUBLIC USE IS NORMAL, SELF-INDUCING
        == all functions start with ansui#();
*/

// glob_cfg is not being used: no needed for that
// could use it in the future
static struct ANSUI_CONFIG_GLOBAL glob_cfg;
static int8_t _idebugMode = 0; // Could be changed

#include <err.h>
#include <fcntl.h>
#include <unistd.h>

/*
TODO: this => WARNING AND ERROR OUTPUT CHECK

char *_iformatColor(uint8_t where, uint8_t color) {
  "%c%dm", where ? "\e[38;5;" : "\e[48;5;", color;
  return string;
}

char *_iansuiWarn(ANSUI_STATUS status) {
  char *warn_msg = NULL;
  int fb = 0, bufsz = 200;
  char *buffer;
  fb += snprintf(buffer + fb, bufsz - fb, "\e[38;5;%cmWARNING:\e[0m", CH_MAGENTA);
  switch (status) {
  case ANSUI_STATUS_ERROR_TERMINAL_WINDOW_AMOUNT:
    fb += snprintf(warn_msg + fb, bufsz - fb, "");
    break;
  case ANSUI_STATUS_ERROR_MISSING_WINDOW:
    break;
  case ANSUI_STATUS_ERROR_MISSING_CANVAS:
    break;
  }
}
*/
// === INITIALIZATION
struct winsize ws;

static int fd;
static struct winsize _iansuiGetTermSize() {
  struct winsize ws;
  fd = open("/dev/tty", O_RDWR);

  if (fd < 0 || ioctl(fd, TIOCGWINSZ, &ws))
    err(8, "/dev/tty");
  return ws;
}

#include <termios.h>

static struct termios _ioldt;
static int _ioldf;

inline static void _igetTerminalConfig() {
  // Retrieve default flags and terminal config
  tcgetattr(fd, &_ioldt);
  _ioldf = fcntl(fd, F_GETFL, 0);
}

// Only call this if ANSUI_FLAG_INPUT is set
static void _isetTerminalConfigInputMode() {
  // Save default terminal configs
  struct termios _inewt = _ioldt;

  // Sets off ICANON and ECHO
  _inewt.c_lflag &= ~(ICANON | ECHO);

  // Sets them attributes as the same as _inewt
  tcsetattr(fd, 0, &_inewt);
  // And flags with no block, change it at current time
  fcntl(fd, F_SETFL, _ioldf | O_NONBLOCK);
}

char *_igetWarningString(ANSUI_WARNING warn) {
  switch (warn) {
  case ANSUI_WARNING_WRONG_BACKEND:
    return "You are calling something not compatible with the backend you chose beforehand.";
    break;
  }

  return "__internal error__";
}

// The idea is to have only one, but could initialize both one SDL window and
// render some stuff on terminal

/// If backend == ANSUI_TERMINAL_BACKEND, then returning is possible
/// Else, will return nothing.]
static ANSUI_BACKEND_TYPE _ibackend_type;
struct winsize *ansuiInit(ANSUI_BACKEND_TYPE backend) {
  _ibackend_type = backend;
  // Will treat the terminal itself as the window ( one only ) => original TUI
  // idea
  if (_ibackend_type & ANSUI_TERMINAL_BACKEND) {
    // NOTE: Initialization consists on retrieving terminal info, like
    // TIOCGWINSZ
    //	 Getting to know $HOME, current $PATH, probably some user info and other
    // variables

    // DONE: Enforcing ansuiInit() is called => later use on get key and quit
    //  Save old settings -> we'll be changing terminal's modes
    ws = _iansuiGetTermSize(); // This way we get info about ROWS, COLS
    _igetTerminalConfig();
  }

  // Each window have it's own canvas ( multiple possible )
  if (_ibackend_type & ANSUI_SDL_BACKEND) {
    printf("\e[38;1;%dmWARNING:\n%s\n== Running anyway\n\n", CH_MAGENTA, _igetWarningString(ANSUI_WARNING_WRONG_BACKEND));
    usleep(500000);
  }

  return &ws;
}

#include <time.h>

static struct timespec _ilastTick, _icurntTick;

// NOTE: We will have struct winsize at a global scope, outside this local
// function
//	 Therefore, we'd be returning a pointer to this struct
void *ansuiInitFlag(ANSUI_FLAG flag) {
  // for terminal input
  if (_ibackend_type & ANSUI_TERMINAL_BACKEND) {
    if (flag & ANSUI_FLAG_TERMINAL_INPUT) {
      // For availability
      _isetTerminalConfigInputMode();
    }

    if (flag & ANSUI_FLAG_TERMINAL_DEBUG) {
      _idebugMode = 1;
    }

    clock_gettime(CLOCK_MONOTONIC, &_ilastTick);
  }

  // Returning only &ws since that's all it's needed to return => input
  // keyboard should be fine everywhere

  return &ws;
}

ANSUI_STATUS ansuiQuit() {
  printf("\e[%dm", COLOR_RESET);

  tcsetattr(fd, 0, &_ioldt);
  fcntl(fd, F_SETFL, _ioldf);

  // Free memory got from ansuiInit();
  close(fd); // file descriptor

  return ANSUI_STATUS_SUCCESS;
}

// === KEYBOARD

ANSUI_KEY ansuiGetKey() {
  unsigned char ch;
  ssize_t n = read(fd, &ch, 1);

  if (n <= 0) {
    return ANSUI_KEY_NONE;
  }

  return (ch >= 97) ? (ANSUI_KEY)ch - 32 : (ANSUI_KEY)ch;
}

// === ATTRIBUTES
// Could first load Win as bordered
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

// === UTIL

// HACK: BOTH OF THESE
static void _iansuiFillPixelArray(ANSUI_CONFIG *cfg, ANSUI_PIXEL *pxa) {
  int16_t size = cfg->w * cfg->h;

  for (int i = 0; i < size; i++) {
    pxa[i].c = cfg->c;
    pxa[i].char_color = cfg->char_color;
    pxa[i].bg_color = cfg->bg_color;
    pxa[i].redraw = 0;
  }
}

// static int8_t ansuiChangePixelArray(ANSUI_PIXEL *pxa, ANSUI_PIXEL *new_pxa)
// {}

// === CONFIG

#define VSYNC_BIT 0x80000000
#define FPS_MASK 0x7FFFFFFF

void ansuiSetFPS(ANSUI_CONFIG_GLOBAL *cfg, uint32_t fps) {
  cfg->fps_max = (cfg->fps_max & FPS_MASK) | (fps & FPS_MASK); // max fps of 2147483648
}

void ansuiSetVSYNC(ANSUI_CONFIG_GLOBAL *cfg, int toggle) {
  cfg->vsync = toggle ? (cfg->vsync | VSYNC_BIT) : (cfg->vsync & ~VSYNC_BIT);
}

// === OBJECT

// What is something that could differentiate OBJS from WINDOWS ?
ANSUI_OBJECT *ansuiCreateObject(ANSUI_CONFIG *cfg) {
  ANSUI_OBJECT *obj = malloc(sizeof(ANSUI_OBJECT));
  obj->cfg = cfg;

  obj->pxa = malloc(sizeof(ANSUI_PIXEL) * obj->cfg->w * obj->cfg->h);
  obj->prev_pxa = malloc(sizeof(ANSUI_PIXEL) * obj->cfg->w * obj->cfg->h);

  // QT: Should object have any flags?
  //     If so, which flags should be?
  _iansuiFillPixelArray(obj->cfg, obj->pxa);

  obj->buffer = NULL;
  obj->fb = 0;

  obj->curnt_canvas = NULL;
  obj->index = -1; // Have been not registered yet

  obj->x = 0;
  obj->y = 0;

  return obj;
}

// === WINDOW

// HACK: Will be letting this one until some more advanced/complex stuff (for
// me) comes upon my mind and I have to remake it by a whole
ANSUI_WINDOW *ansuiCreateWindow(ANSUI_CONFIG *cfg, ANSUI_WINDOW_FLAG flag) {
  // TODO: flag implementation
  (void)flag;

  ANSUI_WINDOW *win = malloc(sizeof(ANSUI_WINDOW));
  win->cfg = cfg;

  win->pxa = malloc(sizeof(ANSUI_PIXEL) * win->cfg->w * win->cfg->h);
  win->prev_pxa = malloc(sizeof(ANSUI_PIXEL) * win->cfg->w * win->cfg->h);

  _iansuiFillPixelArray(win->cfg, win->pxa);
  // free(cfg);

  win->buffer = NULL;
  win->fb = 0;

  win->curnt_canvas = NULL;

  return win;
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

ANSUI_STATUS ansuiCanvasDestroy(ANSUI_CANVAS *canvas) {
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

ANSUI_STATUS ansuiWinDestroy(ANSUI_WINDOW *win) {
  // Every malloc on *win is:
  free(win->pxa);
  free(win->prev_pxa);
  free(win->cfg);
  free(win->buffer);

  // And free the window itself;
  free(win);
  return ANSUI_STATUS_SUCCESS;
}

ANSUI_STATUS ansuiObjDestroy(ANSUI_OBJECT *obj) {
  free(obj->pxa);
  free(obj->prev_pxa);
  free(obj->cfg);
  free(obj->buffer);

  free(obj);
  return ANSUI_STATUS_SUCCESS;
}

// === DRAW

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
        if (px1.c != px2.c) return 0;
        if (px1.bg_color != px2.bg_color) return 0;
        if (px1.char_color != px1.char_color) return 0;
        return 1;
}
*/

// Comparing these is be dramatically improved on x86-side
// These are comparing:
//    on C: 8 bits + the size decided to go on with them, one at a time
//    on ASM: 32 bits in a single instruction, being ~88% faster
extern uint8_t _icmpPixels(ANSUI_PIXEL px1, ANSUI_PIXEL px2);

static char *win_buffer = NULL;
static int last_win_bufsz = 0;
ANSUI_STATUS ansuiDrawWindow(ANSUI_CANVAS *canvas, ANSUI_WINDOW *win, int x, int y) {
  if (canvas == NULL) {
    return ANSUI_STATUS_ERROR_MISSING_CANVAS;
  }

  // NOTE: Basically all we need is a formated buffer and therefore a pointer to it
  int char_bufsz = win->cfg->w * win->cfg->h; // NOTE: Must be +1 when sent to snprintf();
  int ansi_bufsz = char_bufsz * 27;           // 9 => NOTE: Max ANSII String Size =>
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
        fb += snprintf(win_buffer + fb, bufsz - fb, "\e[%d;%dH\033[%dm\033[%dm%c", y + h, x + w, win->pxa[i].bg_color, win->pxa[i].char_color, win->pxa[i].c);
        px_amnt++;
      }
      i++;
    }
  }
  if (_idebugMode)
    fb += snprintf(win_buffer + fb, bufsz - fb, "\e[0m\e[%d;1HPrinted %d pixels | FPS: %f", ws.ws_row, px_amnt, _icalcGetFPS());

  if (canvas->win_amnt < 1) {
    canvas->win_arr = realloc(canvas->win_arr, sizeof(ANSUI_WINDOW *) * (canvas->win_amnt + 1));
    canvas->win_arr[canvas->win_amnt] = win;
    canvas->win_arr[canvas->win_amnt]->buffer = malloc(bufsz);
    canvas->win_amnt++;

    win->curnt_canvas = canvas;
  }
  memcpy(canvas->win_arr[canvas->win_amnt - 1]->buffer, win_buffer, bufsz);
  canvas->win_arr[canvas->win_amnt - 1]->fb = fb;

  // Free buffer for use of it again on a next render calls.
  // Although shadowing is quite reinforced there
  // Save memory space

  memcpy(win->prev_pxa, win->pxa, sizeof(ANSUI_PIXEL) * win->cfg->w * win->cfg->h);
  return ANSUI_STATUS_SUCCESS;
}

extern uint8_t _icmpPositions(int x, int y);

static char *obj_buffer = NULL;
static int last_obj_bufsz = 0;
ANSUI_STATUS ansuiDrawObject(ANSUI_CANVAS *canvas, ANSUI_OBJECT *obj) {
  if (canvas == NULL || canvas->win_amnt == 0) {
    return ANSUI_STATUS_ERROR_MISSING_CANVAS;
  }

  // NOTE: Basically all we need is a formated buffer and therefore a pointer to it
  int char_bufsz = obj->cfg->w * obj->cfg->h; // NOTE: Must be +1 when sent to snprintf();
  int ansi_bufsz = char_bufsz * 27;           // 9 => NOTE: Max ANSII String Size =>
                                              // \e[0;107m for example, has 9 chars
  int bufsz = char_bufsz + ansi_bufsz + 1;    // NOTE: At the end, just append '\0', since buffer has to be detected
                                              // as a string NOTE :For later on fputs(buffer, stdout);

  // To drop malloc'ing every single frame
  // Compare last_bufsz against the current bufsz, and realloc if is smaller
  // Doing this, no need to malloc and free every single frame
  if (last_obj_bufsz < bufsz) {
    obj_buffer = realloc(obj_buffer, bufsz);
    last_obj_bufsz = bufsz;
  }

  int fb = 0;
  int i = 0;
  // int px_amnt = 0;

  for (int h = 0; h < obj->cfg->h; h++) {
    for (int w = 0; w < obj->cfg->w; w++) {
      if (_icmpPositions(obj->x, obj->prev_x) == 0 || _icmpPositions(obj->y, obj->prev_y) == 0) {
        obj->pxa[i].redraw = 1;
        fb += snprintf(obj_buffer + fb, bufsz - fb, "\e[%d;%dH\033[%dm\033[%dm%c", obj->y + h, obj->x + w, obj->pxa[i].bg_color, obj->pxa[i].char_color, obj->pxa[i].c);
        // px_amnt++;
      } else {
      }
      i++;
    }
  }

  if (canvas != obj->curnt_canvas) {
    canvas->obj_arr = realloc(canvas->obj_arr, sizeof(ANSUI_OBJECT *) * (canvas->obj_amnt + 1));
    canvas->obj_arr[canvas->obj_amnt] = obj;
    canvas->obj_arr[canvas->obj_amnt]->buffer = malloc(bufsz);

    obj->index = canvas->obj_amnt;
    obj->curnt_canvas = canvas;

    canvas->obj_amnt++;
  }

  memcpy(canvas->obj_arr[obj->index]->buffer, obj_buffer, bufsz);
  canvas->obj_arr[obj->index]->fb = fb;

  //	Free buffer for use of it again on a next render calls.
  //	Although shadowing is quite reinforced there
  //	Save memory space

  memcpy(obj->prev_pxa, obj->pxa, sizeof(ANSUI_PIXEL) * obj->cfg->w * obj->cfg->h);
  return ANSUI_STATUS_SUCCESS;
}

uint8_t ansuiRender(ANSUI_CANVAS *canvas) {
  if (canvas->backend & ANSUI_TERMINAL_BACKEND) {
    // NOTE: Only 1 allowed
    if (write(fd, canvas->win_arr[0]->buffer, canvas->win_arr[0]->fb) < 0)
      return ANSUI_STATUS_ERROR_MISSING_WINDOW;
    for (int o = 0; o < canvas->obj_amnt; o++) {
      if (write(fd, canvas->obj_arr[o]->buffer, canvas->obj_arr[o]->fb) < 0)
        return ANSUI_STATUS_ERROR_MISSING_WINDOW;
    }
  }

  if (canvas->backend & ANSUI_SDL_BACKEND) {
    // NOTE: Can be more than 1, in need of any not x11 running
  }

  return ANSUI_STATUS_SUCCESS;
}

// === RENDER

inline void ansuiClear(ANSUI_PIXEL_BG_COLOR c) {
  printf("\033[%dm\033[2J\033[1H", c);
}
