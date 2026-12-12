#define _POSIX_C_SOURCE 200809L

#include "ansui_input.h"
#include "int/_internals.h"

#include <stddef.h>
#include <unistd.h>

/* Small read-ahead buffer so an escape sequence that arrives in one read()
 * is parsed across successive ansuiGetKey() calls. */
static unsigned char _ibuf[64];
static size_t _ibufLen = 0;
static size_t _ibufPos = 0;

static int _inextByte(void) {
  if (_ibufPos >= _ibufLen) {
    if (_ifd < 0)
      return -1;
    ssize_t n = read(_ifd, _ibuf, sizeof(_ibuf));
    if (n <= 0)
      return -1;
    _ibufLen = (size_t)n;
    _ibufPos = 0;
  }
  return _ibuf[_ibufPos++];
}

static int _ipeekByte(void) {
  int b = _inextByte();
  if (b >= 0)
    _ibufPos--;
  return b;
}

/* Parse the rest of a CSI sequence: ESC [ ... final-byte(0x40-0x7e). */
static ANSUI_KEY _iparseCsi(void) {
  int params[4] = {0, 0, 0, 0};
  int nparams = 0;
  int b;

  while ((b = _inextByte()) >= 0) {
    if (b >= '0' && b <= '9') {
      if (nparams == 0)
        nparams = 1;
      params[nparams - 1] = params[nparams - 1] * 10 + (b - '0');
    } else if (b == ';') {
      if (nparams < 4)
        nparams++;
    } else {
      break; /* final byte */
    }
  }
  if (b < 0)
    return ANSUI_KEY_ESCAPE;

  switch (b) {
  case 'A': return ANSUI_KEY_UP;
  case 'B': return ANSUI_KEY_DOWN;
  case 'C': return ANSUI_KEY_RIGHT;
  case 'D': return ANSUI_KEY_LEFT;
  case 'H': return ANSUI_KEY_HOME;
  case 'F': return ANSUI_KEY_END;
  case 'P': return ANSUI_KEY_F1;
  case 'Q': return ANSUI_KEY_F2;
  case 'R': return ANSUI_KEY_F3;
  case 'S': return ANSUI_KEY_F4;
  case '~':
    switch (params[0]) {
    case 1: case 7: return ANSUI_KEY_HOME;
    case 2: return ANSUI_KEY_INSERT;
    case 3: return ANSUI_KEY_DELETE;
    case 4: case 8: return ANSUI_KEY_END;
    case 5: return ANSUI_KEY_PAGE_UP;
    case 6: return ANSUI_KEY_PAGE_DOWN;
    case 11: return ANSUI_KEY_F1;
    case 12: return ANSUI_KEY_F2;
    case 13: return ANSUI_KEY_F3;
    case 14: return ANSUI_KEY_F4;
    case 15: return ANSUI_KEY_F5;
    case 17: return ANSUI_KEY_F6;
    case 18: return ANSUI_KEY_F7;
    case 19: return ANSUI_KEY_F8;
    case 20: return ANSUI_KEY_F9;
    case 21: return ANSUI_KEY_F10;
    case 23: return ANSUI_KEY_F11;
    case 24: return ANSUI_KEY_F12;
    default: return ANSUI_KEY_NONE;
    }
  default:
    return ANSUI_KEY_NONE;
  }
}

/* Parse an SS3 sequence: ESC O final-byte (arrows / F1-F4 on some terms). */
static ANSUI_KEY _iparseSs3(void) {
  switch (_inextByte()) {
  case 'A': return ANSUI_KEY_UP;
  case 'B': return ANSUI_KEY_DOWN;
  case 'C': return ANSUI_KEY_RIGHT;
  case 'D': return ANSUI_KEY_LEFT;
  case 'H': return ANSUI_KEY_HOME;
  case 'F': return ANSUI_KEY_END;
  case 'P': return ANSUI_KEY_F1;
  case 'Q': return ANSUI_KEY_F2;
  case 'R': return ANSUI_KEY_F3;
  case 'S': return ANSUI_KEY_F4;
  default: return ANSUI_KEY_NONE;
  }
}

ANSUI_KEY ansuiGetKey(void) {
  int ch = _inextByte();
  if (ch < 0)
    return ANSUI_KEY_NONE;

  if (ch == 27) { /* ESC: maybe a sequence, maybe the Escape key itself */
    int next = _ipeekByte();
    if (next == '[') {
      _inextByte();
      return _iparseCsi();
    }
    if (next == 'O') {
      _inextByte();
      return _iparseSs3();
    }
    return ANSUI_KEY_ESCAPE;
  }

  if (ch == '\r')
    return ANSUI_KEY_ENTER;
  if (ch >= 'a' && ch <= 'z')
    return (ANSUI_KEY)(ch - ('a' - 'A'));
  return (ANSUI_KEY)ch;
}
