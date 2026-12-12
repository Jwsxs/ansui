#define _POSIX_C_SOURCE 200809L

#include "ansui.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(__x86_64__)
#include "ansuix86.h"
#endif

static void test_pixel_layout(void) {
  /* The Assembly loops rely on a pixel being one 32-bit word. */
  assert(sizeof(ANSUI_PIXEL) == 4);
}

static void test_config_setters(void) {
  ANSUI_CONFIG_GLOBAL *cfg = ansuiLoadDefaultConfig(ANSUI_LOAD_GLOBAL_ATTR);
  assert(cfg != NULL);
  ansuiSetFPS(cfg, 144);
  assert(cfg->fps_max == 144);
  ansuiSetVSYNC(cfg, 1);
  assert(cfg->vsync == ANSUI_TRUE);
  ansuiSetVSYNC(cfg, 0);
  assert(cfg->vsync == ANSUI_FALSE);
  ansuiSetFPS(NULL, 60);   /* must not crash */
  ansuiSetVSYNC(NULL, 1);  /* must not crash */
  free(cfg);
  assert(ansuiLoadDefaultConfig((ANSUI_LOAD_ATTR)0x8000u) == NULL);
}

static void test_create_draw_destroy(void) {
  ANSUI_CANVAS *canvas = ansuiCreateCanvas();
  assert(canvas != NULL);

  ANSUI_CONFIG *win_cfg = ansuiLoadDefaultConfig(ANSUI_LOAD_WINDOW_ATTR);
  win_cfg->w = 10;
  win_cfg->h = 4;
  ANSUI_WINDOW *win = ansuiCreateWindow(win_cfg, ANSUI_WINDOW_FLAG_NONE);
  assert(win != NULL);

  ANSUI_CONFIG *obj_cfg = ansuiLoadDefaultConfig(ANSUI_LOAD_OBJECT_ATTR);
  obj_cfg->w = 3;
  obj_cfg->h = 2;
  ANSUI_OBJECT *obj = ansuiCreateObject(obj_cfg);
  assert(obj != NULL);
  obj->x = 8; /* partially off the right edge: must clip, not overflow */
  obj->y = 3; /* partially off the bottom edge */

  assert(ansuiBeginFrame(win) == ANSUI_STATUS_SUCCESS);
  assert(ansuiDrawObject(canvas, obj) == ANSUI_STATUS_SUCCESS);
  assert(ansuiDrawWindow(canvas, win) == ANSUI_STATUS_SUCCESS);

  /* The visible corner of the object was stamped. */
  ANSUI_PIXEL stamped = win->pxa[3 * 10 + 8];
  assert(stamped.c == 'o');
  assert(stamped.bg_color == BG_GREEN);

  /* Invalid arguments are rejected, destroys are NULL-safe. */
  assert(ansuiDrawObject(NULL, obj) == ANSUI_STATUS_ERROR_NULL_CANVAS);
  assert(ansuiDrawObject(canvas, NULL) == ANSUI_STATUS_ERROR_NULL_OBJECT);
  assert(ansuiDrawWindow(canvas, NULL) == ANSUI_STATUS_ERROR_MISSING_WINDOW);
  assert(ansuiBeginFrame(NULL) == ANSUI_STATUS_ERROR_MISSING_WINDOW);
  assert(ansuiDestroyObject(NULL) == ANSUI_STATUS_SUCCESS);
  assert(ansuiDestroyWindow(NULL) == ANSUI_STATUS_SUCCESS);
  assert(ansuiDestroyCanvas(NULL) == ANSUI_STATUS_SUCCESS);

  /* A bad config is rejected and ownership stays with the caller. */
  ANSUI_CONFIG *bad = ansuiLoadDefaultConfig(ANSUI_LOAD_OBJECT_ATTR);
  bad->w = 0;
  assert(ansuiCreateObject(bad) == NULL);
  free(bad);

  ansuiDestroyObject(obj);
  ansuiDestroyWindow(win);
  ansuiDestroyCanvas(canvas);
}

#if defined(__x86_64__)
static void test_asm_loops(void) {
  enum { N = 257 }; /* not a multiple of 4: exercises the scalar tail */
  ANSUI_PIXEL *a = malloc(sizeof(ANSUI_PIXEL) * N);
  ANSUI_PIXEL *b = malloc(sizeof(ANSUI_PIXEL) * N);
  assert(a != NULL && b != NULL);

  ANSUI_PIXEL red = {'#', CH_WHITE, BG_RED, 1};
  ANSUI_PIXEL red_dirty = {'#', CH_WHITE, BG_RED, 0}; /* redraw differs only */
  ANSUI_PIXEL blue = {'#', CH_WHITE, BG_BLUE, 1};

  assert(_icmpPixels(red, red_dirty) == 1);
  assert(_icmpPixels(red, blue) == 0);

  uint32_t word;
  memcpy(&word, &red, sizeof(word));
  _ifillPixels(a, word, N);
  for (int i = 0; i < N; i++)
    assert(_icmpPixels(a[i], red) == 1);

  _icopyPixels(b, a, N);
  assert(_icountChangedPixels(a, b, N) == 0);

  b[0] = blue;
  b[128] = blue;
  b[N - 1] = blue;
  b[64] = red_dirty; /* bookkeeping-only change: not a visible change */
  assert(_icountChangedPixels(a, b, N) == 3);

  free(a);
  free(b);
}
#endif

int main(void) {
  test_pixel_layout();
  test_config_setters();
  test_create_draw_destroy();
#if defined(__x86_64__)
  test_asm_loops();
#endif
  puts("all ansui tests passed");
  return 0;
}
