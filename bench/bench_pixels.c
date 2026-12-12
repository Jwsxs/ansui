#define _POSIX_C_SOURCE 200809L

#include "ansui.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#if defined(__x86_64__)
#include "ansuix86.h"
#endif

static double now_seconds(void) {
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

enum { W = 240, H = 80, N = W * H, ITERS = 20000 };

int main(void) {
  ANSUI_PIXEL *a = malloc(sizeof(ANSUI_PIXEL) * N);
  ANSUI_PIXEL *b = malloc(sizeof(ANSUI_PIXEL) * N);
  if (!a || !b)
    return 1;

  ANSUI_PIXEL px = {'#', CH_WHITE, BG_BLUE, 1};
  uint32_t word;
  memcpy(&word, &px, sizeof(word));

  double t0 = now_seconds();
  for (int it = 0; it < ITERS; it++)
    for (int i = 0; i < N; i++)
      a[i] = px;
  double t_c_fill = now_seconds() - t0;

  t0 = now_seconds();
  for (int it = 0; it < ITERS; it++)
    memcpy(b, a, sizeof(ANSUI_PIXEL) * N);
  double t_c_copy = now_seconds() - t0;

  size_t changed = 0;
  t0 = now_seconds();
  for (int it = 0; it < ITERS; it++) {
    changed = 0;
    for (int i = 0; i < N; i++) {
      uint32_t wa, wb;
      memcpy(&wa, &a[i], sizeof(wa));
      memcpy(&wb, &b[i], sizeof(wb));
      changed += ((wa & 0x00ffffffu) != (wb & 0x00ffffffu));
    }
  }
  double t_c_count = now_seconds() - t0;

  printf("frame %dx%d (%d pixels), %d iterations\n", W, H, N, ITERS);
  printf("C    fill  %8.2f us/frame\n", t_c_fill / ITERS * 1e6);
  printf("C    copy  %8.2f us/frame\n", t_c_copy / ITERS * 1e6);
  printf("C    count %8.2f us/frame (changed=%zu)\n", t_c_count / ITERS * 1e6,
         changed);

#if defined(__x86_64__)
  t0 = now_seconds();
  for (int it = 0; it < ITERS; it++)
    _ifillPixels(a, word, N);
  double t_asm_fill = now_seconds() - t0;

  t0 = now_seconds();
  for (int it = 0; it < ITERS; it++)
    _icopyPixels(b, a, N);
  double t_asm_copy = now_seconds() - t0;

  t0 = now_seconds();
  for (int it = 0; it < ITERS; it++)
    changed = _icountChangedPixels(a, b, N);
  double t_asm_count = now_seconds() - t0;

  printf("ASM  fill  %8.2f us/frame\n", t_asm_fill / ITERS * 1e6);
  printf("ASM  copy  %8.2f us/frame\n", t_asm_copy / ITERS * 1e6);
  printf("ASM  count %8.2f us/frame (changed=%zu)\n",
         t_asm_count / ITERS * 1e6, changed);
#endif

  free(a);
  free(b);
  return 0;
}
