// while on initialization
// there must be something to check onto which OS' the user's running

// i believe it should be checkedd in ansuiInit itself,

// to check which macros is defined on,
// gcc -dM -E - </dev/null

// in any way:

#include <stdint.h>

#if defined(__linux__)
	#define __USER_OS "linux"
#elif defined(_WIN64) // 64bit window
	#define __USER_OS "windows"
#elif defined (__CYGWIN__) && !defined(_WIN32)
	#define __USER_OS "windows"
#endif

#ifndef ANSUI_INIT_H
#define ANSUI_INIT_H

#define ANSUI_TRUE 1
#define ANSUI_FALSE 0

typedef enum {
	ANSUI_STATUS_SUCCESS,
	ANSUI_STATUS_ERROR_TERMINAL_WINDOW_AMOUNT,

	ANSUI_STATUS_ERROR_MISSING_CANVAS,
	ANSUI_STATUS_ERROR_NULL_CANVAS,

	ANSUI_STATUS_ERROR_MISSING_WINDOW,
	ANSUI_STATUS_ERROR_NULL_WINARR,
} ANSUI_STATUS;

typedef enum : uint8_t {
	ANSUI_INIT_FLAG_NONE = 0x0000u, // no flag, will run normally
	ANSUI_INIT_FLAG_DEBUG = 0x0001u, // this'll mainly show fps count for now
} ANSUI_FLAG;

ANSUI_STATUS ansuiInit(ANSUI_FLAG flag);
ANSUI_STATUS ansuiQuit();

#endif // ANSUI_INIT_H
