#include "ansui.h"
#include <math.h>
#include <stdlib.h>
#include <time.h>
#include <sys/ioctl.h>

#define MAP_WIDTH 50
#define MAP_HEIGHT 50

static int map[MAP_HEIGHT][MAP_WIDTH];

static void buildMap(int (*map)[MAP_WIDTH]) {
	for (int h = 0; h < MAP_HEIGHT; h++) {
		for (int w = 0; w < MAP_WIDTH; w++) {
			if (h == 0 || h == MAP_HEIGHT - 1 || w == 0 || w == MAP_WIDTH - 1) {
				map[h][w] = 1;
			} else {
				map[h][w] = (rand() % 6 == 0) ? 1 + rand() % 4 : 0;
			}
		}
	}
	map[1][1] = 0;
}

// far/near shade for each wall type (1..4), indexed [type][0]=far [1]=near
static ANSUI_PIXEL_BG_COLOR wall_shade[5][2] = {
    {COLOR_RESET, COLOR_RESET}, // unused (0 = empty space)
    {BG_BLACK, BG_BRIGHTBLACK},
    {BG_BLUE, BG_BRIGHTBLUE},
    {BG_RED, BG_BRIGHTRED},
    {BG_MAGENTA, BG_BRIGHTMAGENTA},
};

int main(void) {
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

  float px = 1.5f, py = 1.5f;    // player position, in map cells — map[1][1] is a verified-open (0) cell
  float dir = 0.0f;              // facing angle, radians
  const float FOV = 3.14159265358979323846f / 3.0f; // 60 degrees
  const float MOVE_SPEED = 0.12f;
  const float TURN_SPEED = 0.08f;
  const float MAX_DEPTH = 16.0f;

  srand((unsigned)time(NULL)); // reseta seed pra rand()
  buildMap(map);

  int running = 1;
  while (running) {
    ANSUI_KEY k = ansuiGetKey();
    if (k == ANSUI_KEY_Q)
      running = 0;

    float nx = px, ny = py;
    if (k == ANSUI_KEY_W || k == ANSUI_KEY_UP) {
      nx += cosf(dir) * MOVE_SPEED;
      ny += sinf(dir) * MOVE_SPEED;
    }
    if (k == ANSUI_KEY_S || k == ANSUI_KEY_DOWN) {
      nx -= cosf(dir) * MOVE_SPEED;
      ny -= sinf(dir) * MOVE_SPEED;
    }
    if (k == ANSUI_KEY_A || k == ANSUI_KEY_LEFT)
      dir -= TURN_SPEED;
    if (k == ANSUI_KEY_D || k == ANSUI_KEY_RIGHT)
      dir += TURN_SPEED;

    int inx = (int)nx, iny = (int)ny;
    if (inx >= 0 && inx < MAP_WIDTH && iny >= 0 && iny < MAP_HEIGHT && map[iny][inx] == 0) {
      // simple AABB-free collision: only walk into empty, in-bounds cells
      px = nx;
      py = ny;
    }

    ansuiBeginFrame(win);

    for (int col = 0; col < cfg->w; col++) {
      float ray_angle = (dir - FOV / 2.0f) + ((float)col / (float)cfg->w) * FOV;
      float rdx = cosf(ray_angle), rdy = sinf(ray_angle);

      float dist = 0.0f;
      int hit = 0, wall_type = 0;
      while (!hit && dist < MAX_DEPTH) {
        dist += 0.02f;
        int tx = (int)(px + rdx * dist);
        int ty = (int)(py + rdy * dist);
	int out = tx < 0 || tx >= MAP_WIDTH || ty < 0 || ty >= MAP_HEIGHT;

        if ( out || map[ty][tx] != 0) {
          hit = 1;
          wall_type = out ? 1 : map[ty][tx];
        }
      }

      // correct fisheye distortion
      dist *= cosf(ray_angle - dir);

      int wall_h = (int)(cfg->h / (dist + 0.0001f));
      if (wall_h > cfg->h)
        wall_h = cfg->h;
      int wall_top = (cfg->h - wall_h) / 2;
      int wall_bottom = wall_top + wall_h;

      ANSUI_PIXEL_BG_COLOR near_far = dist < 4.0f ? wall_shade[wall_type][1] : wall_shade[wall_type][0];

      for (int row = 0; row < cfg->h; row++) {
        int i = row * cfg->w + col;
        if (row < wall_top) {
          win->pxa[i].c = ' ';
          win->pxa[i].bg_color = BG_BRIGHTBLACK; // sky
        } else if (row >= wall_bottom) {
          win->pxa[i].c = ' ';
          win->pxa[i].bg_color = row - wall_bottom < (cfg->h - wall_bottom) / 2 ? BG_BLACK : COLOR_RESET; // two-tone floor
        } else {
          win->pxa[i].c = ' ';
          win->pxa[i].bg_color = near_far;
        }
      }
    }

    ansuiDrawWindow(canvas, win);
    ansuiRender(canvas); /* frame pacing is handled by the library */
  }

  ansuiDestroyWindow(win);
  ansuiDestroyCanvas(canvas);
  ansuiQuit();
  return ANSUI_STATUS_SUCCESS;
}
