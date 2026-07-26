#include "ansui.h"
#include <stdlib.h>
#include <sys/ioctl.h>
#include <unistd.h>

#define N_OBJECTS 24

typedef struct {
  ANSUI_OBJECT *obj;
  float x, y;   // sub-pixel position (obj->x/y are ints)
  float vx, vy; // velocity in cells/frame
} Bouncer;

static ANSUI_PIXEL_BG_COLOR palette[] = {
    BG_RED,
    BG_GREEN,
    BG_YELLOW,
    BG_BLUE,
    BG_MAGENTA,
    BG_CYAN,
    BG_BRIGHTRED,
    BG_BRIGHTGREEN,
    BG_BRIGHTYELLOW,
    BG_BRIGHTBLUE,
    BG_BRIGHTMAGENTA,
    BG_BRIGHTCYAN,
};

static float frand(float lo, float hi) {
  return lo + (hi - lo) * ((float)rand() / (float)RAND_MAX);
}

int main() {
  struct winsize *ws = ansuiInit(ANSUI_INIT_TERMINAL_BACKEND);
  ansuiInitFlag(ANSUI_INIT_FLAG_TERMINAL_INPUT | ANSUI_INIT_FLAG_TERMINAL_DEBUG);

  ANSUI_CANVAS *canvas = ansuiCreateCanvas();

  ANSUI_CONFIG *win_cfg = ansuiLoadDefaultConfig(ANSUI_LOAD_WINDOW_ATTR);
  win_cfg->w = ws->ws_col - 1;
  win_cfg->h = ws->ws_row - 1;
  win_cfg->c = ' ';
  win_cfg->bg_color = COLOR_RESET;
  ANSUI_WINDOW *win = ansuiCreateWindow(win_cfg, ANSUI_WINDOW_FLAG_NONE);
  win->x = 0;
  win->y = 0;

  // Registering the window with the canvas up front (rather than relying on
  // the first ansuiDrawWindow call to do it) guarantees canvas->win_amnt >= 1
  // before the first ansuiDrawObject call, since ansuiDrawObject refuses to
  // stamp when no window is registered yet.
  canvas->win_arr = malloc(sizeof(ANSUI_WINDOW *));
  canvas->win_arr[0] = win;
  canvas->win_amnt = 1;
  win->curnt_canvas = canvas;

  Bouncer swarm[N_OBJECTS];
  for (int i = 0; i < N_OBJECTS; i++) {
    ANSUI_CONFIG *obj_cfg = ansuiLoadDefaultConfig(ANSUI_LOAD_OBJECT_ATTR);
    obj_cfg->w = 3 + rand() % 4; // 3..6 wide
    obj_cfg->h = 1 + rand() % 2; // 1..2 tall
    obj_cfg->c = ' ';
    obj_cfg->bg_color = palette[i % (sizeof(palette) / sizeof(palette[0]))];

    ANSUI_OBJECT *obj = ansuiCreateObject(obj_cfg);
    for (int p = 0; p < obj_cfg->w * obj_cfg->h; p++) {
      obj->pxa[p].c = ' ';
      obj->pxa[p].bg_color = obj_cfg->bg_color;
    }

    swarm[i].obj = obj;
    swarm[i].x = frand(0, win_cfg->w - obj_cfg->w);
    swarm[i].y = frand(0, win_cfg->h - obj_cfg->h);
    swarm[i].vx = frand(-1.5f, 1.5f);
    swarm[i].vy = frand(-0.8f, 0.8f);
    if (swarm[i].vx == 0)
      swarm[i].vx = 0.5f;
    if (swarm[i].vy == 0)
      swarm[i].vy = 0.5f;
  }

  int running = 1;
  while (running) {
    if (ansuiGetKey() == ANSUI_KEY_Q)
      running = 0;

    ansuiBeginFrame(win);

    for (int i = 0; i < N_OBJECTS; i++) {
      Bouncer *b = &swarm[i];
      int ow = b->obj->cfg->w, oh = b->obj->cfg->h;

      b->x += b->vx;
      b->y += b->vy;

      if (b->x <= 0 || b->x + ow >= win_cfg->w) {
        b->vx = -b->vx;
        b->x = b->x <= 0 ? 0 : win_cfg->w - ow;
      }
      if (b->y <= 0 || b->y + oh >= win_cfg->h) {
        b->vy = -b->vy;
        b->y = b->y <= 0 ? 0 : win_cfg->h - oh;
      }

      b->obj->x = (int)b->x;
      b->obj->y = (int)b->y;

      ansuiDrawObject(canvas, b->obj);
    }

    ansuiDrawWindow(canvas, win);
    ansuiRender(canvas);

    usleep(16666);
  }

  for (int i = 0; i < N_OBJECTS; i++)
    ansuiDestroyObject(swarm[i].obj);
  ansuiDestroyWindow(win);
  ansuiDestroyCanvas(canvas);
  ansuiQuit();
  return ANSUI_STATUS_SUCCESS;
}
