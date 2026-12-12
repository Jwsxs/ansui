#define _POSIX_C_SOURCE 200809L

#include "_internals.h"

#include <errno.h>
#include <stddef.h>
#include <unistd.h>

struct winsize _iws;
int _ifd = -1;
int8_t _idebugMode = 0;
int8_t _iinitialized = 0;
int8_t _iinputMode = 0;
int8_t _ialtScreen = 0;
struct timespec _ilastTick;
ANSUI_BACKEND_TYPE _ibackend_type = 0;

int _iwriteAll(const void *buf, size_t len) {
  const char *p = (const char *)buf;
  int fd = _ifd >= 0 ? _ifd : STDOUT_FILENO;

  while (len > 0) {
    ssize_t n = write(fd, p, len);
    if (n < 0) {
      if (errno == EINTR)
        continue;
      return -1;
    }
    p += (size_t)n;
    len -= (size_t)n;
  }
  return 0;
}

void _irefreshTermSize(void) {
  if (_ifd >= 0) {
    struct winsize ws;
    if (ioctl(_ifd, TIOCGWINSZ, &ws) == 0 && ws.ws_col > 0 && ws.ws_row > 0)
      _iws = ws;
  }
}
