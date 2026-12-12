#include "ansui.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>

typedef struct {
  float x, y, z;
} Vec3;

typedef struct {
  float x, y, z; // z kept (view-space depth) for the solid mode's painter's-algorithm test
} Proj;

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

// wireframe mode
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

// solid mode: 6 faces, wound CCW when viewed from outside, split into 2 triangles each
static int faces[6][4] = {
    {0, 1, 2, 3}, // back
    {5, 4, 7, 6}, // front
    {4, 0, 3, 7}, // left
    {1, 5, 6, 2}, // right
    {4, 5, 1, 0}, // bottom
    {3, 2, 6, 7}, // top
};

// one shade per face so rotation makes the lighting obviously change
static ANSUI_PIXEL_BG_COLOR face_shade[6] = {
    BG_BLUE,
    BG_BRIGHTBLUE,
    BG_CYAN,
    BG_BRIGHTCYAN,
    BG_BLACK,
    BG_BRIGHTBLACK,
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

// Fills a triangle in screen space using a half-space test.
// depth[] tracks the closest z already painted per pixel (higher = closer).
static void fill_triangle(ANSUI_WINDOW *win, float *depth, Proj a, Proj b, Proj c,
                          ANSUI_PIXEL_BG_COLOR shade) {
  int w = win->cfg->w, h = win->cfg->h;

  int minx = (int)fminf(a.x, fminf(b.x, c.x));
  int maxx = (int)ceilf(fmaxf(a.x, fmaxf(b.x, c.x)));
  int miny = (int)fminf(a.y, fminf(b.y, c.y));
  int maxy = (int)ceilf(fmaxf(a.y, fmaxf(b.y, c.y)));

  if (minx < 0)
    minx = 0;
  if (miny < 0)
    miny = 0;
  if (maxx >= w)
    maxx = w - 1;
  if (maxy >= h)
    maxy = h - 1;

  float area = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
  if (fabsf(area) < 1e-6f)
    return;

  for (int y = miny; y <= maxy; y++) {
    for (int x = minx; x <= maxx; x++) {
      float px = x + 0.5f, py = y + 0.5f;

      float w0 = (b.x - a.x) * (py - a.y) - (b.y - a.y) * (px - a.x);
      float w1 = (c.x - b.x) * (py - b.y) - (c.y - b.y) * (px - b.x);
      float w2 = (a.x - c.x) * (py - c.y) - (a.y - c.y) * (px - c.x);

      int inside = (w0 >= 0 && w1 >= 0 && w2 >= 0) || (w0 <= 0 && w1 <= 0 && w2 <= 0);
      if (!inside)
        continue;

      float l0 = w1 / area, l1 = w2 / area, l2 = w0 / area;
      float z = l0 * a.z + l1 * b.z + l2 * c.z;

      int i = y * w + x;
      if (z > depth[i]) { // closer to camera wins
        depth[i] = z;
        win->pxa[i].c = ' ';
        win->pxa[i].bg_color = shade;
        win->pxa[i].char_color = CH_BLACK;
      }
    }
  }
}

static void clear_pxa(ANSUI_WINDOW *win, ANSUI_PIXEL_BG_COLOR bg) {
  int size = win->cfg->w * win->cfg->h;
  for (int i = 0; i < size; i++) {
    win->pxa[i].c = ' ';
    win->pxa[i].char_color = CH_BRIGHTWHITE;
    win->pxa[i].bg_color = bg;
  }
}

int main(int argc, char **argv) {
  int solid = 0;
  for (int i = 1; i < argc; i++) {
    if (strcmp(argv[i], "--solid") == 0)
      solid = 1;
  }

  struct winsize *ws = ansuiInit(ANSUI_INIT_TERMINAL_BACKEND);
  if (!ws || ws->ws_col < 8 || ws->ws_row < 4)
    return 1;
  ansuiInitFlag(ANSUI_INIT_FLAG_TERMINAL_INPUT | ANSUI_INIT_FLAG_TERMINAL_DEBUG);

  ANSUI_CANVAS *canvas = ansuiCreateCanvas();

  ANSUI_CONFIG *cfg = ansuiLoadDefaultConfig(ANSUI_LOAD_WINDOW_ATTR);
  cfg->w = ws->ws_col - 1;
  cfg->h = ws->ws_row - 1;
  cfg->c = ' ';

  ANSUI_WINDOW *win = ansuiCreateWindow(cfg, ANSUI_WINDOW_FLAG_NONE);
  win->x = 0;
  win->y = 0;

  // Only the solid mode needs a depth buffer, so only allocate it when asked for.
  float *depth =
      solid ? malloc(sizeof(float) * (size_t)cfg->w * (size_t)cfg->h) : NULL;
  if (solid && !depth)
    return 1;

  float angle_x = 0, angle_y = 0;
  int cx = cfg->w / 2, cy = cfg->h / 2;
  float scale = (cfg->h < cfg->w ? cfg->h : cfg->w) * 0.35f;

  // Cleared once up front, not every frame — the diff-based renderer already
  // handles the frame-to-frame repaint, and calling ansuiClear() inside the
  // loop (as the original wireframe demo did) forces a full-terminal escape
  // sequence every single frame regardless of what the diff engine decides,
  // fighting the very optimization ansuiDrawWindow is built around.
  ansuiClear(COLOR_RESET);

  int running = 1;
  while (running) {
    ANSUI_KEY k = ansuiGetKey();
    if (k == ANSUI_KEY_Q || k == ANSUI_KEY_ESCAPE)
      break;

    clear_pxa(win, solid ? COLOR_RESET : BG_BLACK);
    if (solid)
      for (int i = 0; i < cfg->w * cfg->h; i++)
        depth[i] = -1e9f; // furthest possible

    Proj proj[8];
    for (int i = 0; i < 8; i++) {
      Vec3 p = rotateX(cube[i], angle_x);
      p = rotateY(p, angle_y);
      float z = p.z + 4.0f;
      float px = p.x / z, py = p.y / z;
      proj[i].x = cx + px * scale * 2.0f;
      proj[i].y = cy + py * scale;
      proj[i].z = -z; // negate so "closer" == "larger" for the depth test above
    }

    if (solid) {
      for (int f = 0; f < 6; f++) {
        int *q = faces[f];
        fill_triangle(win, depth, proj[q[0]], proj[q[1]], proj[q[2]], face_shade[f]);
        fill_triangle(win, depth, proj[q[0]], proj[q[2]], proj[q[3]], face_shade[f]);
      }
    } else {
      for (int e = 0; e < 12; e++) {
        Vec3 a = {proj[edges[e][0]].x, proj[edges[e][0]].y, 0};
        Vec3 b = {proj[edges[e][1]].x, proj[edges[e][1]].y, 0};
        draw_line(win, (int)a.x, (int)a.y, (int)b.x, (int)b.y, '#');
      }
    }

    ansuiDrawWindow(canvas, win);
    ansuiRender(canvas);

    angle_x += 0.04f;
    angle_y += 0.07f;
    /* frame pacing is handled by ansuiRender() */
  }

  if (depth)
    free(depth);
  ansuiDestroyWindow(win);
  ansuiDestroyCanvas(canvas);
  ansuiQuit();
  return ANSUI_STATUS_SUCCESS;
}
