#define _POSIX_C_SOURCE 200809L

#include "ansui_init.h"
#include "ansui_render.h"
#include "int/_internals.h"

#include <fcntl.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

static struct termios _ioldt;
static int _ioldf = 0;
static int _ihaveOldConfig = 0;

/* Restore the terminal from a signal handler: only async-signal-safe calls
 * (write/tcsetattr/fcntl/close/_exit). */
static void _irestoreTerminal(void) {
  if (_ifd >= 0) {
    if (_ialtScreen) {
      static const char leave[] = "\033[?25h\033[?1049l\033[0m";
      ssize_t unused = write(_ifd, leave, sizeof(leave) - 1);
      (void)unused;
      _ialtScreen = 0;
    }
    if (_ihaveOldConfig) {
      tcsetattr(_ifd, TCSANOW, &_ioldt);
      fcntl(_ifd, F_SETFL, _ioldf);
    }
  }
}

static void _isignalHandler(int sig) {
  _irestoreTerminal();
  _exit(128 + sig);
}

static void _iwinchHandler(int sig) {
  (void)sig;
  _irefreshTermSize();
}

static int _igetTerminalConfig(void) {
  if (tcgetattr(_ifd, &_ioldt) != 0)
    return -1;
  _ioldf = fcntl(_ifd, F_GETFL, 0);
  if (_ioldf < 0)
    return -1;
  _ihaveOldConfig = 1;
  return 0;
}

/* Raw-ish input mode: no line buffering, no echo, non-blocking reads. */
static int _isetTerminalConfigInputMode(void) {
  struct termios newt = _ioldt;

  newt.c_lflag &= (tcflag_t)~(ICANON | ECHO);
  newt.c_cc[VMIN] = 0;
  newt.c_cc[VTIME] = 0;

  if (tcsetattr(_ifd, TCSANOW, &newt) != 0)
    return -1;
  if (fcntl(_ifd, F_SETFL, _ioldf | O_NONBLOCK) != 0)
    return -1;
  _iinputMode = 1;
  return 0;
}

struct winsize *ansuiInit(ANSUI_BACKEND_TYPE backend) {
  _idebugMode = 0;
  _ibackend_type = backend;
  clock_gettime(CLOCK_MONOTONIC, &_ilastTick);

  if (backend & ANSUI_INIT_SDL_BACKEND) {
    /* Not implemented yet: fail loudly instead of pretending. */
    if (!(backend & ANSUI_INIT_TERMINAL_BACKEND))
      return NULL;
  }
  if (!(backend & ANSUI_INIT_TERMINAL_BACKEND))
    return NULL;

  if (_iinitialized)
    return &_iws;

  _ifd = open("/dev/tty", O_RDWR);
  if (_ifd < 0)
    return NULL;

  if (ioctl(_ifd, TIOCGWINSZ, &_iws) != 0 || _igetTerminalConfig() != 0) {
    close(_ifd);
    _ifd = -1;
    return NULL;
  }

  /* Never leave the user's terminal raw/hidden if we die. */
  struct sigaction sa;
  memset(&sa, 0, sizeof(sa));
  sa.sa_handler = _isignalHandler;
  sigemptyset(&sa.sa_mask);
  sigaction(SIGINT, &sa, NULL);
  sigaction(SIGTERM, &sa, NULL);

  memset(&sa, 0, sizeof(sa));
  sa.sa_handler = _iwinchHandler;
  sigemptyset(&sa.sa_mask);
  sigaction(SIGWINCH, &sa, NULL);

  _iinitialized = 1;
  return &_iws;
}

ANSUI_STATUS ansuiInitFlag(ANSUI_FLAG flag) {
  if (!_iinitialized)
    return ANSUI_STATUS_ERROR_NOT_INITIALIZED;

  if (_ibackend_type & ANSUI_INIT_TERMINAL_BACKEND) {
    if (flag & ANSUI_INIT_FLAG_TERMINAL_INPUT) {
      if (_isetTerminalConfigInputMode() != 0)
        return ANSUI_STATUS_ERROR_IO;
    }
    if (flag & ANSUI_INIT_FLAG_TERMINAL_DEBUG)
      _idebugMode = 1;
    return ANSUI_STATUS_SUCCESS;
  }

  return ANSUI_STATUS_ERROR_WRONG_BACKEND;
}

ANSUI_STATUS ansuiInitFlags(ANSUI_FLAG flag) { return ansuiInitFlag(flag); }

ANSUI_STATUS ansuiQuit(void) {
  if (!_iinitialized && _ifd < 0)
    return ANSUI_STATUS_SUCCESS;

  _irestoreTerminal();

  if (_ifd >= 0)
    close(_ifd);
  _ifd = -1;
  _iinitialized = 0;
  _iinputMode = 0;
  _ihaveOldConfig = 0;
  return ANSUI_STATUS_SUCCESS;
}
