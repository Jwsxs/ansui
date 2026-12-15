// Example of receiving inputs from terminal
#include "ansui.h"

#include <stdio.h>

int main(void) {
  if (!ansuiInit(ANSUI_INIT_TERMINAL_BACKEND))
    return 1;
  ansuiInitFlag(ANSUI_INIT_FLAG_TERMINAL_INPUT);

  int running = 1;
  while (running) {
    ANSUI_KEY ch = ansuiGetKey();

    if (ch == ANSUI_KEY_Q || ch == ANSUI_KEY_ESCAPE)
      running = 0;

    if (ch != ANSUI_KEY_NONE) {
      if (ch >= 32 && ch < 127)
        printf("%d\t%c\r\n", (int)ch, (char)ch);
      else
        printf("%d\t<special>\r\n", (int)ch);
      fflush(stdout);
    }
  }

  ansuiQuit();
  return 0;
}
