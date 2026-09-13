#include "ansui_render.h"
#include "ansui_init.h"

#include <err.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
// #include <string.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

// TODO: ALL DRAW (POSSIBLY CREATION) FUNCTIONS WILL BE REFACTORED TO ASM
//			BECAUSE OF BETTER MEMORY MANAGEMENT THAT' ANSUI CAN GET WITH IT
//			THIS'LL TAKE LONG, PROBABLY, BUT I HOPE NOT SO MUCH THAT I KILL THIS PROJECT
//			I Jwsxs WROTE THIS AT DATE 26.07

extern struct winsize ws;
extern int fd;
extern int8_t _idebugMode;
extern struct timespec _ilastTick, _icurntTick;
// extern ANSUI_WINDOW_BACKEND _ibackend_type;

// NOTE: this is only for debugging purposes,
static float _icalcGetFPS() {
	clock_gettime(1, &_icurntTick);
	// HACK: Get each second and nanosecond. Divide by milisseconds
	double _id = (_icurntTick.tv_sec - _ilastTick.tv_sec) + (_icurntTick.tv_nsec - _ilastTick.tv_nsec) / 1e9;
	_ilastTick = _icurntTick;

	// NOTE: Should wait for finishing of while loop on dev's code
	// TODO: Two threads -> one for renderization, the other for input (?)
	return (1.0 / _id);
}

static ANSUI_CONFIG *_iloadWinDefaultConfig() {
	ANSUI_CONFIG *cfg = malloc(sizeof(ANSUI_CONFIG));
	cfg->w = 25;
	cfg->h = 10;
	cfg->c = ' ';
	cfg->char_color = CH_BLACK;
	cfg->bg_color = BG_RED;
	return cfg;
}

// Could first load Obj full opaque
static ANSUI_CONFIG *_iloadObjDefaultConfig() {
	ANSUI_CONFIG *cfg = malloc(sizeof(ANSUI_CONFIG));
	cfg->w = 5;
	cfg->h = 5;
	cfg->c = 'o';
	cfg->char_color = CH_BLACK;
	cfg->bg_color = BG_GREEN;
	return cfg;
}

static ANSUI_CONFIG_GLOBAL *_iloadGlobConfigDefaultConfig() {
	ANSUI_CONFIG_GLOBAL *cfg = malloc(sizeof(ANSUI_CONFIG_GLOBAL));
	cfg->clear_color = COLOR_RESET;
	cfg->fps_max = 60;
	cfg->vsync = ANSUI_FALSE;
	return cfg;
}

void *ansuiLoadDefaultConfig(ANSUI_LOAD_ATTR attr) {
	void *cfg; // void* will be pointing to anything

	switch (attr) {
	case ANSUI_LOAD_GLOBAL_ATTR:
		cfg = _iloadGlobConfigDefaultConfig();
		break;
	case ANSUI_LOAD_WINDOW_ATTR:
		cfg = _iloadWinDefaultConfig();
		break; // QT: Is this needed?
	case ANSUI_LOAD_OBJECT_ATTR:
		cfg = _iloadObjDefaultConfig();
		break;
	default:
		// better to return NULL than garbage stuff...
		cfg = NULL;
		break;
	}
	return cfg;
}

#define VSYNC_BIT 0x80000000
#define FPS_MASK 0x7FFFFFFF

void ansuiSetFPS(ANSUI_CONFIG_GLOBAL *cfg, uint32_t fps) {
	cfg->fps_max = (cfg->fps_max & FPS_MASK) | (fps & FPS_MASK); // max fps of 2147483648
}

void ansuiSetVSYNC(ANSUI_CONFIG_GLOBAL *cfg, int toggle) {
	cfg->vsync = toggle ? (cfg->vsync | VSYNC_BIT) : (cfg->vsync & ~VSYNC_BIT);
}

// ==== DESTROY

ANSUI_STATUS ansuiDestroyObject(ANSUI_OBJECT *obj) {
	free(obj->pxa);
	free(obj->prev_pxa);
	free(obj->cfg);

	free(obj);
	return ANSUI_STATUS_SUCCESS;
}

ANSUI_STATUS ansuiDestroyWindow(ANSUI_WINDOW *win) {
	// Every malloc on *win is:
	free(win->pxa);
	free(win->prev_pxa);
	free(win->cfg);

	// And free the window itself;
	free(win);
	return ANSUI_STATUS_SUCCESS;
}

/* NOTE: ON WINDOWS DRAWN THIS SOHULD BE CHECKED:
 *	 BEFORE IT WAS PUT ON INIT and was  wrong


	// Will treat the terminal itself as the window ( one only ) => original TUI idea
	if (backend & ANSUI_WINDOW_TERMINAL_BACKEND) {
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
	if (backend & ANSUI_WINDOW_SDL_BACKEND) {
		// TODO: to be done
	}

 *
*/
ANSUI_STATUS ansuiDestroyCanvas(ANSUI_CANVAS *canvas) {
	for (int w = 0; w < canvas->win_amnt; w++) {
		canvas->win_arr[w] = NULL;
	}

	for (int o = 0; o < canvas->obj_amnt; o++) {
		canvas->obj_arr[o] = NULL;
	}

	free(canvas->win_arr);
	free(canvas->obj_arr);
	free(canvas);

	return ANSUI_STATUS_SUCCESS;
}

inline void ansuiClear(ANSUI_PIXEL_BG_COLOR c) {
	printf("\033[%dm\033[2J\033[1H", c);
}
