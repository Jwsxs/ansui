#ifndef ANSUI_INIT_H
#define ANSUI_INIT_H

#include <stdint.h>
#include <sys/ioctl.h>

#define ANSUI_TRUE 1
#define ANSUI_FALSE 0

typedef enum {
  ANSUI_STATUS_SUCCESS = 0,
  ANSUI_STATUS_ERROR_TERMINAL_WINDOW_AMOUNT,
  ANSUI_STATUS_ERROR_MISSING_CANVAS,
  ANSUI_STATUS_ERROR_NULL_CANVAS,
  ANSUI_STATUS_ERROR_MISSING_WINDOW,
  ANSUI_STATUS_ERROR_NULL_WINARR,
  ANSUI_STATUS_ERROR_NULL_OBJECT,
  ANSUI_STATUS_ERROR_INVALID_ARGUMENT,
  ANSUI_STATUS_ERROR_OUT_OF_MEMORY,
  ANSUI_STATUS_ERROR_WRONG_BACKEND,
  ANSUI_STATUS_ERROR_NOT_INITIALIZED,
  ANSUI_STATUS_ERROR_IO,
} ANSUI_STATUS;

typedef enum {
  ANSUI_WARNING_WRONG_BACKEND,
  ANSUI_WARNING_NULL_OBJARR,
} ANSUI_WARNING;

/* Bit flags. Kept as plain integer typedefs (instead of C23 fixed-underlying
 * enums) so the library builds as C11. */
typedef uint8_t ANSUI_BACKEND_TYPE;
enum {
  ANSUI_INIT_TERMINAL_BACKEND = 0x01u,
  ANSUI_INIT_SDL_BACKEND = 0x02u,
};

typedef uint16_t ANSUI_FLAG;
enum {
  ANSUI_INIT_FLAG_TERMINAL_NONE = 0x0000u,
  ANSUI_INIT_FLAG_TERMINAL_DEBUG = 0x0001u,
  ANSUI_INIT_FLAG_TERMINAL_INPUT = 0x0002u,
  ANSUI_INIT_FLAG_TERMINAL_VIDEO = 0x0004u, /* TODO: texture mapping support */

  ANSUI_INIT_FLAG_SDL_NONE = 0x0000u,
  ANSUI_INIT_FLAG_SDL_DEBUG = 0x0100u,
  ANSUI_INIT_FLAG_SDL_INPUT = 0x0200u,
  ANSUI_INIT_FLAG_SDL_VIDEO = 0x0400u, /* TODO: texture mapping support */
};

/* Initialise a backend. For the terminal backend this opens /dev/tty and
 * returns a pointer to the current terminal size (owned by the library,
 * updated on resize), or NULL on failure. The SDL backend is not
 * implemented yet and also returns NULL. */
struct winsize *ansuiInit(ANSUI_BACKEND_TYPE backend);
ANSUI_STATUS ansuiInitFlag(ANSUI_FLAG flag);
/* Alias matching the spelling used in older documentation. */
ANSUI_STATUS ansuiInitFlags(ANSUI_FLAG flag);

/* Restore the terminal. Safe to call more than once, and safe to call
 * without a successful ansuiInit(). */
ANSUI_STATUS ansuiQuit(void);

#endif /* ANSUI_INIT_H */
