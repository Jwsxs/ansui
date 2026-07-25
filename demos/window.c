// Example of basic window creation

#include "../include/ansui.h"

int main() {
  ansuiInit(ANSUI_TERMINAL_BACKEND);
  ansuiInitFlag(ANSUI_FLAG_TERMINAL_INPUT | ANSUI_FLAG_TERMINAL_DEBUG);

  ANSUI_CANVAS *canvas = ansuiCreateCanvas();

  ANSUI_CONFIG *win_cfg = ansuiLoadDefaultConfig(ANSUI_LOAD_WINDOW_ATTR);
  win_cfg->bg_color = BG_RED;
  ANSUI_WINDOW *win = ansuiCreateWindow(win_cfg, ANSUI_WINDOW_FLAG_AUTO_RESIZE);

  ANSUI_CONFIG *obj_cfg = ansuiLoadDefaultConfig(ANSUI_LOAD_OBJECT_ATTR);
  obj_cfg->bg_color = BG_BLUE;
  ANSUI_OBJECT *obj = ansuiCreateObject(obj_cfg);

  int running = 1;
  while (running) {
    char ch = ansuiGetKey();
    if (ch == ANSUI_KEY_Q)
      running = 0;

    ansuiDrawWindow(canvas, win, 0, 0);

    if (ch == ANSUI_KEY_A)
      obj->x--;
    if (ch == ANSUI_KEY_D)
      obj->x++;

    ansuiDrawObject(canvas, obj);

    ansuiRender(canvas);
  }

  ansuiWinDestroy(win);
  ansuiObjDestroy(obj);

  ansuiCanvasDestroy(canvas);

  ansuiQuit();
}
