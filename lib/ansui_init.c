#include "ansui_init.h"
#include "ansui_render.h"
#include <err.h>
#include <fcntl.h>
#include <stdio.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

extern struct winsize ws;
extern int fd;
extern int8_t _idebugMode;
extern struct timespec _ilastTick, _icurntTick;
extern ANSUI_BACKEND_TYPE _ibackend_type;

static struct termios _ioldt;
static int _ioldf;

static struct winsize _iansuiGetTermSize() {
  struct winsize ws;
  fd = open("/dev/tty", O_RDWR);

  if (fd < 0 || ioctl(fd, TIOCGWINSZ, &ws))
    err(8, "/dev/tty");
  return ws;
}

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

// The idea is to have only one, but could initialize both one SDL window and
// render some stuff on terminal

/// If backend == ANSUI_TERMINAL_BACKEND, then returning is possible
/// Else, will return nothing.]
struct winsize *ansuiInit(ANSUI_BACKEND_TYPE backend) {
  _idebugMode = 0;
  _ibackend_type = backend;
  // Will treat the terminal itself as the window ( one only ) => original TUI
  // idea
  if (_ibackend_type & ANSUI_INIT_TERMINAL_BACKEND) {
    // NOTE: Initialization consists on retrieving terminal info, like
    // TIOCGWINSZ
    //   Getting to know $HOME, current $PATH, probably some user info and other
    // variables

    // DONE: Enforcing ansuiInit() is called => later use on get key and quit
    //  Save old settings -> we'll be changing terminal's modes
    ws = _iansuiGetTermSize(); // This way we get info about ROWS, COLS
    _igetTerminalConfig();
  }

  // Each window have it's own canvas ( multiple possible )
  if (_ibackend_type & ANSUI_INIT_SDL_BACKEND) {
  }

  clock_gettime(CLOCK_MONOTONIC, &_ilastTick);

  return &ws;
}

ANSUI_STATUS ansuiInitFlag(ANSUI_FLAG flag) {
  // for terminal input
  if (_ibackend_type & ANSUI_INIT_TERMINAL_BACKEND) {
    if (flag & ANSUI_INIT_FLAG_TERMINAL_INPUT) {
      // For availability
      _isetTerminalConfigInputMode();
    }

    if (flag & ANSUI_INIT_FLAG_TERMINAL_DEBUG) {
      _idebugMode = 1;
    }
  }

  return ANSUI_STATUS_SUCCESS;
}

ANSUI_STATUS ansuiQuit() {
  printf("\e[%dm", COLOR_RESET);

  tcsetattr(fd, 0, &_ioldt);
  fcntl(fd, F_SETFL, _ioldf);

  // Free memory got from ansuiInit();
  close(fd); // file descriptor

  return ANSUI_STATUS_SUCCESS;
}
