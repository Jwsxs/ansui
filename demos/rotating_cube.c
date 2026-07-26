#include "ansui.h"
#include <math.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <unistd.h>

typedef struct {
  float x, y, z;
} Vec3;

static Vec3 rotateX(Vec3 p, float a) {
  float s = sinf(a), c = cosf(a);
  return (Vec3){p.x, p.y * c - p.z * s, p.y * s + p.z * c};
}
static Vec3 rotateY(Vec3 p, float a) {
  float s = sinf(a), c = cosf(a);
  return (Vec3){p.x * c + p.z * s, p.y, -p.x * s + p.z * c};
}

static Vec3 cube[8] = {
    {-1, -1, -1},
    {1, -1, -1},
    {1, 1, -1},
    {-1, 1, -1},
    {-1, -1, 1},
    {1, -1, 1},
    {1, 1, 1},
    {-1, 1, 1},
};
static int edges[12][2] = {
    {0, 1},
    {1, 2},
    {2, 3},
    {3, 0},
    {4, 5},
    {5, 6},
    {6, 7},
    {7, 4},
    {0, 4},
    {1, 5},
    {2, 6},
    {3, 7},
};

static void draw_line(ANSUI_WINDOW *win, int x0, int y0, int x1, int y1, char c) {
  int w = win->cfg->w, h = win->cfg->h;
  int dx = abs(x1 - x0), dy = -abs(y1 - y0);
  int sx = x0 < x1 ? 1 : -1;
  int sy = y0 < y1 ? 1 : -1;
  int err = dx + dy;
  while (1) {
    if (x0 >= 0 && x0 < w && y0 >= 0 && y0 < h) {
      win->pxa[y0 * w + x0].c = c;
      win->pxa[y0 * w + x0].char_color = CH_BRIGHTWHITE;
      win->pxa[y0 * w + x0].bg_color = BG_BLACK;
    }
    if (x0 == x1 && y0 == y1)
      break;
    int e2 = 2 * err;
    if (e2 >= dy) {
      err += dy;
      x0 += sx;
    }
    if (e2 <= dx) {
      err += dx;
      y0 += sy;
    }
  }
}

static void clear_pxa(ANSUI_WINDOW *win) {
  int size = win->cfg->w * win->cfg->h;
  for (int i = 0; i < size; i++) {
    win->pxa[i].c = ' ';
    win->pxa[i].char_color = CH_BRIGHTWHITE;
    win->pxa[i].bg_color = BG_BLACK;
  }
}

int main() {
  struct winsize *ws = ansuiInit(ANSUI_TERMINAL_BACKEND);
  ansuiInitFlag(ANSUI_FLAG_TERMINAL_INPUT | ANSUI_FLAG_TERMINAL_DEBUG);

  ANSUI_CANVAS *canvas = ansuiCreateCanvas();

  ANSUI_CONFIG *cfg = ansuiLoadDefaultConfig(ANSUI_LOAD_WINDOW_ATTR);
  cfg->w = ws->ws_col - 1;
  cfg->h = ws->ws_row - 1;
  cfg->c = ' ';

  ANSUI_WINDOW *win = ansuiCreateWindow(cfg, ANSUI_WINDOW_FLAG_NONE);
  win->x = 0;
  win->y = 0;

  float angle_x = 0, angle_y = 0;
  int cx = cfg->w / 2, cy = cfg->h / 2;
  float scale = (cfg->h < cfg->w ? cfg->h : cfg->w) * 0.35f;

  ansuiClear(COLOR_RESET);
  int running = 1;
  while (running) {
    ansuiClear(COLOR_RESET);

    int ch = ansuiGetKey();

    if (ch == ANSUI_KEY_Q) {
      break;
      running = 0;
    }

    clear_pxa(win);

    Vec3 proj[8];
    for (int i = 0; i < 8; i++) {
      Vec3 p = rotateX(cube[i], angle_x);
      p = rotateY(p, angle_y);
      float z = p.z + 4.0f;
      float px = p.x / z, py = p.y / z;
      proj[i].x = cx + px * scale * 2.0f;
      proj[i].y = cy + py * scale;
    }

    for (int e = 0; e < 12; e++) {
      Vec3 a = proj[edges[e][0]], b = proj[edges[e][1]];
      draw_line(win, (int)a.x, (int)a.y, (int)b.x, (int)b.y, '#');
    }

    ansuiDrawWindow(canvas, win);
    ansuiRender(canvas);

    angle_x += 0.04f;
    angle_y += 0.07f;
    usleep(16666);
  }

  ansuiDestroyWindow(win);
  ansuiDestroyCanvas(canvas);
  ansuiQuit();
  return ANSUI_STATUS_SUCCESS;
}
