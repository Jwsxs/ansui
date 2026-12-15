// Demo of retrieving info from terminal for use with our user
#include "ansui.h"

#include <stdio.h>

int main(void) {
  struct winsize *ws = ansuiInit(ANSUI_INIT_TERMINAL_BACKEND);
  if (!ws)
    return 1;

  // ws_col => total columns, ws_row => total rows (updated on resize)
  printf("cols: %zu\nrows: %zu\n\nxpixel: %zu\nypixel: %zu\n",
         (size_t)ws->ws_col, (size_t)ws->ws_row, (size_t)ws->ws_xpixel,
         (size_t)ws->ws_ypixel);

  ansuiQuit();
  return 0;
}
