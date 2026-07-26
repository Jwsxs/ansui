#include "ansui_input.h"
#include "ansui_init.h"
#include <stdint.h>
#include <stdio.h>
#include <unistd.h>

extern struct winsize ws;
extern int fd;
extern int8_t _idebugMode;
extern struct timespec _ilastTick, _icurntTick;
extern ANSUI_BACKEND_TYPE _ibackend_type;

ANSUI_KEY ansuiGetKey() {
  unsigned char ch;
  ssize_t n = read(fd, &ch, 1);

  if (n <= 0) {
    return ANSUI_KEY_NONE;
  }

  return (ch >= 97) ? (ANSUI_KEY)ch - 32 : (ANSUI_KEY)ch;
}
