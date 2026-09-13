// int/_internals.c
#include "../ansui_init.h"
#include <stdint.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <time.h>

struct winsize ws;
int fd;
int8_t _idebugMode;
struct timespec _ilastTick, _icurntTick;
// ANSUI_BACKEND_TYPE _ibackend_type; // QT: this really needed?


