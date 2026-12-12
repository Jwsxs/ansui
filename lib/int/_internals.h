#ifndef ANSUI_INTERNALS_H
#define ANSUI_INTERNALS_H

#include "../ansui_init.h"

#include <stdint.h>
#include <time.h>

/* Library-wide terminal state. Internal only: applications must not rely on
 * these symbols. (A future refactor can fold this into a context struct to
 * support multiple independent terminals/backends.) */
extern struct winsize _iws;
extern int _ifd;
extern int8_t _idebugMode;
extern int8_t _iinitialized;
extern int8_t _iinputMode;
extern int8_t _ialtScreen;
extern struct timespec _ilastTick;
extern ANSUI_BACKEND_TYPE _ibackend_type;

/* Write all bytes to the terminal (or stdout before init). Returns 0 on
 * success, -1 on failure. */
int _iwriteAll(const void *buf, size_t len);

/* Refresh _iws from the terminal, if initialised. */
void _irefreshTermSize(void);

#endif /* ANSUI_INTERNALS_H */
