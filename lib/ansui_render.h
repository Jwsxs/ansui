#include "ansui_init.h"
#include <stdint.h>

#ifndef ANSUI_RENDER_H
#define ANSUI_RENDER_H

// NOTE: FORGOT TO ADD HERE, BUT IT'S ON DESCRIPTION OF COMMIT d8f7c73
// 	 EVERY AND ANYTHING here THAT'S MARKED AS EXTERN IS TO BE WORKED ON x86
// 	 check `ansui_render.s`

typedef enum : uint8_t {
	CH_BLACK = 30,
	CH_RED = 31,
	CH_GREEN = 32,
	CH_YELLOW = 33,
	CH_BLUE = 34,
	CH_MAGENTA = 35,
	CH_CYAN = 36,
	CH_WHITE = 37,

	CH_BRIGHTBLACK = 90,
	CH_BRIGHTRED = 91,
	CH_BRIGHTGREEN = 92,
	CH_BRIGHTYELLOW = 93,
	CH_BRIGHTBLUE = 94,
	CH_BRIGHTMAGENTA = 95,
	CH_BRIGHTCYAN = 96,
	CH_BRIGHTWHITE = 97,
} ANSUI_PIXEL_CH_COLOR;

typedef enum : uint8_t {
	BG_BLACK = 40,
	BG_RED = 41,
	BG_GREEN = 42,
	BG_YELLOW = 43,
	BG_BLUE = 44,
	BG_MAGENTA = 45,
	BG_CYAN = 46,
	BG_WHITE = 47,

	BG_BRIGHTBLACK = 100,
	BG_BRIGHTRED = 101,
	BG_BRIGHTGREEN = 102,
	BG_BRIGHTYELLOW = 103,
	BG_BRIGHTBLUE = 104,
	BG_BRIGHTMAGENTA = 105,
	BG_BRIGHTCYAN = 106,
	BG_BRIGHTWHITE = 107,

	COLOR_RESET = 0,
} ANSUI_PIXEL_BG_COLOR;

typedef enum {
	ANSUI_LOAD_GLOBAL_ATTR = 0x0001u,
	ANSUI_LOAD_WINDOW_ATTR = 0x0002u,
	ANSUI_LOAD_OBJECT_ATTR = 0x0004u,
} ANSUI_LOAD_ATTR; // god bless this font keeping them text all on the same size

void *ansuiLoadDefaultConfig(ANSUI_LOAD_ATTR attr);

typedef struct __attribute__((packed)) {
	uint8_t c;
	ANSUI_PIXEL_CH_COLOR char_color;
	ANSUI_PIXEL_BG_COLOR bg_color;
	uint8_t redraw;
} ANSUI_PIXEL;

typedef struct ANSUI_CONFIG {
	int16_t w, h;
	int8_t c;
	ANSUI_PIXEL_CH_COLOR char_color; // = ANSUI_PIXEL_RESET_COLOR;
	ANSUI_PIXEL_BG_COLOR bg_color;	 // = ANSUI_PIXEL_COLOR_BG_BRED;
} ANSUI_CONFIG;

typedef struct ANSUI_CONFIG_GLOBAL {
	struct {
		uint32_t fps_max : 31;
		uint32_t vsync : 1;
	};
	ANSUI_PIXEL_BG_COLOR clear_color;
} ANSUI_CONFIG_GLOBAL;

void ansuiSetFPS(ANSUI_CONFIG_GLOBAL *cfg, uint32_t fps);
void ansuiSetVSYNC(ANSUI_CONFIG_GLOBAL *cfg, int toggle);

typedef struct ANSUI_WINDOW ANSUI_WINDOW;
typedef struct ANSUI_OBJECT ANSUI_OBJECT;

// canvas == framebuffer
typedef struct __attribute__((packed)) ANSUI_CANVAS {
	// ANSUI_BACKEND_TYPE backend; // no need to dev specify the backend
				       // the handling should be done by ansui itself
	ANSUI_WINDOW **win_arr;
	int win_amnt;
	ANSUI_OBJECT **obj_arr;
	int obj_amnt;
} ANSUI_CANVAS;

extern ANSUI_CANVAS *ansuiCreateCanvas();
ANSUI_STATUS ansuiDestroyCanvas(ANSUI_CANVAS *canvas);

// objects are placed stored anywhere, but drawn on canvas
typedef struct __attribute__((packed)) ANSUI_OBJECT {
	int x, y;
	int prev_x, prev_y;
	ANSUI_PIXEL *pxa, *prev_pxa;
	ANSUI_CONFIG *cfg;
	char *buffer;
	int fb;
	int id;
} ANSUI_OBJECT;

extern ANSUI_OBJECT *ansuiCreateObject(ANSUI_CONFIG *cfg);
extern ANSUI_STATUS ansuiDrawObject(ANSUI_CANVAS *canvas, ANSUI_OBJECT *obj);
ANSUI_STATUS ansuiDestroyObject(ANSUI_OBJECT *obj);

// windows are drawn exclusively
// this way you can have one canvas drawn on different windows
// aka. one SDL and one terminal, showing the same thing

typedef enum : uint8_t {
	ANSUI_WINDOW_TERMINAL_BACKEND = 0x01u, // 0b0001
	ANSUI_WINDOW_SDL_BACKEND = 0x02u, // 0b0010
} ANSUI_WINDOW_BACKEND; //

typedef struct __attribute__((packed)) ANSUI_WINDOW {
	ANSUI_WINDOW_BACKEND backend; // i really believe backend should be handled by the window
				      // might be wrong? yeah, for sure. but i'll let it be.
	ANSUI_PIXEL *pxa, *prev_pxa;
	ANSUI_CONFIG *cfg;
} ANSUI_WINDOW;

typedef enum : uint8_t {
	ANSUI_WINDOW_FLAG_NONE = 0b0000u,

	ANSUI_WINDOW_FLAG_AUTO_RESIZE = 0b0001u, // 
	ANSUI_WINDOW_FLAG_POS_CENTERED = 0b0010u,
} ANSUI_WINDOW_FLAG;

extern ANSUI_WINDOW *ansuiCreateWindow(ANSUI_CONFIG *cfg, ANSUI_WINDOW_FLAG flag);
extern ANSUI_STATUS ansuiDrawWindow(ANSUI_CANVAS *canvas, ANSUI_WINDOW *win);
ANSUI_STATUS ansuiDestroyWindow(ANSUI_WINDOW *win);

// this can be opt out => I don't plan on having to use it
// ANSUI_STATUS ansuiBeginFrame(ANSUI_WINDOW *win); // QT: win or framebuffer?
// but the main idea for using it is to prepare the frame beforehand, somehow haha

extern ANSUI_STATUS ansuiRender(ANSUI_CANVAS *canvas);
void ansuiClear(ANSUI_PIXEL_BG_COLOR c);

#endif /* ANSUI_RENDER_H */
