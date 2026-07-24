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

static struct ANSUI_CONFIG_GLOBAL glob_cfg;
static int8_t _idebugMode = 0; // Could be changed

#include <err.h>
#include <fcntl.h>
#include <unistd.h>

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

static void _igetTerminalConfig() {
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

// === KEYBOARD

ANSUI_KEY ansuiGetKey() {
  int ch = getc(stdin);
  if (ch == EOF) {
    return ANSUI_KEY_NONE;
  }

  return (ch >= 97) ? (ANSUI_KEY)ch - 32 : (ANSUI_KEY)ch;
}

// === ATTRIBUTES
// Could first load Win as bordered
static ANSUI_CONFIG *_iloadWinDefaultConfig() {
  ANSUI_CONFIG *cfg = malloc(sizeof(ANSUI_CONFIG));
  cfg->x = 0;
  cfg->y = 0;
  cfg->w = 25;
  cfg->h = 10;
  cfg->c = ' ';
  cfg->char_color = CH_BBLACK;
  cfg->bg_color = BG_BRED;
  return cfg;
}

// Could first load Obj full opaque
static ANSUI_CONFIG *_iloadObjDefaultConfig() {
  ANSUI_CONFIG *cfg = malloc(sizeof(ANSUI_CONFIG));
  cfg->x = 5;
  cfg->y = 5;
  cfg->w = 5;
  cfg->h = 5;
  cfg->c = 'o';
  cfg->char_color = CH_BBLACK;
  cfg->bg_color = BG_BGREEN;
  return cfg;
}

static ANSUI_CONFIG_GLOBAL *_iloadGlobConfigDefaultConfig() {
  ANSUI_CONFIG_GLOBAL *cfg = malloc(sizeof(ANSUI_CONFIG_GLOBAL));
  cfg->clear_color = BG_RESET;
  return cfg;
}

void *ansuiLoadDefaultConfig(ANSUI_LOAD_ATTR attr) {
  void *cfg; // void* will be pointing to anything

  // HACK: MAYBE USE THOSE BITS CHECKER TO GET THEM VALUES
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
  }
  return cfg;
}

// === UTIL

static void _iansuiResizeWinOutOfBorder(ANSUI_WIN *win) {
  if (win->cfg->w <= ws.ws_col && win->cfg->x + win->cfg->w > ws.ws_col) {
    win->cfg->x -= (win->cfg->x + win->cfg->w - ws.ws_col);
  }
  if (win->cfg->h <= ws.ws_row && win->cfg->y + win->cfg->h > ws.ws_row) {
    win->cfg->y -= (win->cfg->y + win->cfg->h - ws.ws_row);
  }
  if (win->cfg->w > ws.ws_col) {
    win->cfg->w = ws.ws_col;
    win->cfg->x = 0;
  }
  if (win->cfg->h > ws.ws_row) {
    win->cfg->h = ws.ws_row;
    win->cfg->y = 0;
  }
}

// HACK: BOTH OF THESE
static void _iansuiFillPixelArray(ANSUI_CONFIG *cfg, ANSUI_PIXEL *pxa) {
  int16_t size = cfg->w * cfg->h;

  for (int i = 0; i < size; i++) {
    pxa[i].c = cfg->c;
    pxa[i].char_color = cfg->char_color;
    pxa[i].bg_color = cfg->bg_color;
  }
}

static int8_t ansuiChangePixelArray(ANSUI_PIXEL *pxa, ANSUI_PIXEL *new_pxa) {}

// === CONFIG

#define VSYNC_BIT 0x80000000
#define FPS_MASK  0x7FFFFFFF

inline void ansuiSetFPS(ANSUI_CONFIG_GLOBAL* cfg, uint32_t fps) {
  *cfg = (*cfg & VSYNC_BIT) | (fps & FPS_MASK); // max fps of 2147483648
}

inline void ansuiSetVSYNC(ANSUI_CONFIG_GLOBAL* cfg, int toggle) {
  *cfg = toggle ? (*cfg | VSYNC_BIT) : (*cfg & ~ VSYNC_BIT);
}

// === OBJECT

// What is something that could differentiate OBJS from WINDOWS ?
ANSUI_OBJECT *ansuiCreateObject(ANSUI_CONFIG *cfg) {
  ANSUI_OBJECT *obj = malloc(sizeof(ANSUI_OBJECT));
  obj->cfg = cfg;

  obj->pxa = malloc(sizeof(ANSUI_PIXEL) * obj->cfg->w * obj->cfg->h);

  // QT: Should object have any flags?
  //     If so, which flags should be?
  _iansuiFillPixelArray(obj->cfg, obj->pxa);
  return obj;
}

// === WINDOW

// HACK: Will be letting this one until some more advanced/complex stuff (for
// me) comes upon my mind and I have to remake it by a whole
ANSUI_WIN *ansuiCreateWindow(ANSUI_CONFIG *cfg, ANSUI_WIN_FLAG flag) {
  // NOTE: When applying win = cfg, segfault occurs, even tho ANSUI_WIN is
  // ANSUI_CONFIG_WINDOW; no idea
  ANSUI_WIN *win = malloc(sizeof(ANSUI_WIN));
  win->cfg = cfg;

  win->pxa = malloc(sizeof(ANSUI_PIXEL) * win->cfg->w * win->cfg->h);
  win->prev_pxa = malloc(sizeof(ANSUI_PIXEL) * win->cfg->w * win->cfg->h);

  if (flag & ANSUI_WIN_FLAG_AUTO_RESIZE) {
    _iansuiResizeWinOutOfBorder(win);
  }

  if (flag & ANSUI_WIN_FLAG_POS_CENTERED) {
    win->cfg->x = (int16_t)((double)ws.ws_col / 2 - (double)win->cfg->w / 2);
    win->cfg->y = (int16_t)((double)ws.ws_row / 2 - (double)win->cfg->h / 2);
  }

  _iansuiFillPixelArray(win->cfg, win->pxa);
  // free(cfg);
  return win;
}

int ansuiWinDestroy(ANSUI_WIN *win) {
  // Every malloc on *win is:
  free(win->pxa);
  free(win->cfg);

  // And free the window itself;
  free(win);
  return ANSUI_SUCCESS;
}

#include <time.h>

static struct timespec _ilastTick, _icurntTick;

// NOTE: We will have struct winsize at a global scope, outside this local
// function
//	 Therefore, we'd be returning a pointer to this struct
struct winsize *ansuiInit(ANSUI_FLAG flag) {
  _igetTerminalConfig();
  // NOTE: Initialization consists on retrieving terminal info, like TIOCGWINSZ
  //	 Getting to know $HOME, current $PATH, probably some user info and other
  // variables

  if (flag & ANSUI_FLAG_DEBUG) {
    _idebugMode = 1;
  }

  if (flag & ANSUI_FLAG_INPUT) {
    _isetTerminalConfigInputMode();
  }

  clock_gettime(CLOCK_MONOTONIC, &_ilastTick);

  // DONE: Enforcing ansuiInit() is called => later use on ansuiGetInput() and
  // ansuiQuit()
  //	Save old settings -> we'll be changing terminal's modes
  ws = _iansuiGetTermSize(); // This way we get info about ROWS, COLS

  // Returning only &ws since that's all it's needed to return => input keyboard
  // should be fine everywhere
  return &ws;
}

int ansuiQuit() {
  // QT: Should QUIT also clear the screen? I'm saying it should not
  // printf("\e[%dm\e[0;0H", BG_RESET);

  tcsetattr(fd, 0, &_ioldt);
  fcntl(fd, F_SETFL, _ioldf);

  // Free memory got from ansuiInit();
  close(fd); // file descriptor

  return ANSUI_SUCCESS;
}

// === RENDER

static float _icalcGetFPS() {
  clock_gettime(1, &_icurntTick);
  // HACK: Get each second and nanosecond. Divide by milisseconds
  double _id = (_icurntTick.tv_sec - _ilastTick.tv_sec) +
               (_icurntTick.tv_nsec - _ilastTick.tv_nsec) / 1e9;
  _ilastTick = _icurntTick;

  // NOTE: Should wait for finishing of while loop on dev's code
  // TODO: 1.0 can be set as FPS_MAX
  return (1.0 / _id);
}

// I'll be saving this for later cases of comparison => if somehow manage to optimize even more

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
//    on ASM: 32 bits in a single instruction, being ~19.76% faster
extern uint8_t _icmpPixels(ANSUI_PIXEL px1, ANSUI_PIXEL px2);

static char *buffer = NULL;
static int last_bufsz = 0;
// TODO: renderization will be set as internal, for FPS_MAX setting on global config
int8_t _iansuiRender(ANSUI_WIN *win) {
  // NOTE: Basically all we need is a formated buffer and therefore a pointer to
  // it
  int char_bufsz =
      win->cfg->w * win->cfg->h;    // NOTE: Must be +1 when sent to snprintf();
  int ansi_bufsz = char_bufsz * 27; // 9 => NOTE: Max ANSII String Size =>
                                    // \e[0;107m for example, has 9 chars
  int bufsz =
      char_bufsz + ansi_bufsz +
      1; // NOTE: At the end, just append '\0', since buffer has to be detected
         // as a string NOTE :For later on fputs(buffer, stdout);

  // To drop malloc'ing every single frame
  // Compare last_bufsz against the current bufsz, and realloc if is smaller
  // Doing this, no need to malloc and free every single frame
  if (last_bufsz < bufsz) {
    buffer = realloc(buffer, bufsz);
    last_bufsz = bufsz;
  }

  int fb = 0;
  int i = 0;
  int px_amnt = 0;

  for (int h = 0; h < win->cfg->h; h++) {
    for (int w = 0; w < win->cfg->w; w++) {
      if (_icmpPixels(win->prev_pxa[i], win->pxa[i]) != 1) {
        // TODO: Instead of directly parse them as integers, could get a
        fb += snprintf(buffer + fb, bufsz - fb, "\e[%d;%dH\033[%dm\033[%dm%c",
                       win->cfg->y + h, win->cfg->x + w, win->pxa[i].bg_color,
                       win->pxa[i].char_color, win->pxa[i].c);
        px_amnt++;
      }
      i++;
    }
  }
  if (_idebugMode)
    fb += snprintf(buffer + fb, bufsz - fb,
                   "\e[0m\e[%d;1HPrinted %d pixels | FPS: %f", ws.ws_row,
                   px_amnt, _icalcGetFPS());

  fb += snprintf(buffer + fb, bufsz - fb, "%s", "\n");

  write(fd, buffer, fb);

  //	Free buffer for use of it again on a next render calls.
  //	Although shadowing is quite reinforced there
  //	Save memory space

  memcpy(win->prev_pxa, win->pxa,
         sizeof(ANSUI_PIXEL) * win->cfg->w * win->cfg->h);
  return ANSUI_SUCCESS;
}

// NOTE: Send all windows to a possible array (?) and then draw everything
int8_t ansuiDraw();

void ansuiClear(ANSUI_PIXEL_BG_COLOR c) { printf("\033[%dm\033[2J\033[1H", c); }
