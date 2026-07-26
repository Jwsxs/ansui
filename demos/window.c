#include "ansui.h"

int main() {
  ansuiInit(ANSUI_INIT_TERMINAL_BACKEND);
  ansuiInitFlag(ANSUI_INIT_FLAG_TERMINAL_INPUT | ANSUI_INIT_FLAG_TERMINAL_DEBUG);

  ANSUI_CANVAS *canvas = ansuiCreateCanvas();

  ANSUI_CONFIG *win_cfg = ansuiLoadDefaultConfig(ANSUI_LOAD_WINDOW_ATTR);
  win_cfg->w = 128;
  win_cfg->h = 72;
  ANSUI_WINDOW *win = ansuiCreateWindow(win_cfg, ANSUI_WINDOW_FLAG_AUTO_RESIZE);

  ANSUI_CONFIG *obj_cfg = ansuiLoadDefaultConfig(ANSUI_LOAD_OBJECT_ATTR);
  ANSUI_OBJECT *obj = ansuiCreateObject(obj_cfg);

  int running = 1;
  while (running) {
    ANSUI_KEY k = ansuiGetKey();
    if (k == ANSUI_KEY_Q)
      running = 0;
    if (k == ANSUI_KEY_A && obj->x > 0)
      obj->x--;
    if (k == ANSUI_KEY_D)
      obj->x++;
    if (k == ANSUI_KEY_W && obj->y > 0)
      obj->y--;
    if (k == ANSUI_KEY_S)
      obj->y++;

    ansuiBeginFrame(win);
    ansuiDrawObject(canvas, obj);
    ansuiDrawWindow(canvas, win);
    ansuiRender(canvas);
  }

  ansuiDestroyObject(obj);
  ansuiDestroyWindow(win);
  ansuiDestroyCanvas(canvas);
  ansuiQuit();
}
