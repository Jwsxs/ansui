#include "ansui_init.h"
#include "ansui_render.h"
#include <err.h>
#include <fcntl.h>
#include <stdio.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

extern struct winsize ws; //
extern int fd; // global file descriptor used for stuff later on
extern int8_t _idebugMode;
extern struct timespec _ilastTick, _icurntTick;
// extern ANSUI_BACKEND_TYPE _ibackend_type;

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
	// retrieve default flags and terminal config
	tcgetattr(fd, &_ioldt);
	_ioldf = fcntl(fd, F_GETFL, 0);
}

// only call this if ANSUI_FLAG_INPUT is set
static void _isetTerminalConfigInputMode() {
	// save default terminal configs
	struct termios _inewt = _ioldt;

	// sets off ICANON and ECHO
	_inewt.c_lflag &= ~(ICANON | ECHO);

	// sets them attributes as the same as _inewt
	tcsetattr(fd, 0, &_inewt);
	// and flags with no block, change it at current time
	fcntl(fd, F_SETFL, _ioldf | O_NONBLOCK);
}

// The idea is to have only one, but could initialize both one SDL window and
// render some stuff on terminal

/// If backend == ANSUI_TERMINAL_BACKEND, then returning is possible
/// Else, will return nothing.]
struct winsize *ansuiInit(ANSUI_FLAG flag) {
	// _idebugMode = 0;
	// _ibackend_type = backend; // was storing this to be used later
				     // might prob just pull from window' itself => QT: why didn't i do it before?
	
	// get current time to be later on passed to fps
	// last tikc here is extern and can be acessed,
	// can prob be manipulated to fps_max or some related stuff i believe
	clock_gettime(CLOCK_MONOTONIC, &_ilastTick);

	return &ws;
}

/*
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
*/

ANSUI_STATUS ansuiQuit() {
	printf("\e[%dm", COLOR_RESET);

	tcsetattr(fd, 0, &_ioldt);
	fcntl(fd, F_SETFL, _ioldf);

	// Free memory got from ansuiInit();
	close(fd); // file descriptor

	return ANSUI_STATUS_SUCCESS;
}
