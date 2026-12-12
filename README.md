# ansui

Terminal GUI library for better handling of interfaces on terminals.

Stands for ANSI TUI.

## ABOUT IT

Are you sick of having to handle your terminal all the time?
Have you thought about using any sample media library but you are stuck on TTYs?
Are you done handling yourself all the graphical user interfaces that has none to do with the agility of your terminal?

Then **ANSUI** is the best library available for you!

## TECHNICAL README

Zero-dependency terminal user interface library for applications mainly
focused on windows. Huge inspiration on SDL's media workaround, planning
to add more support for CLI applications, like ratatui or ncurses, but
keeping it not heavy.

Each terminal cell is a 4-byte `ANSUI_PIXEL` (char, char colour, background
colour, redraw flag), so a whole frame diffs/copies as 32-bit words. On
x86-64 the hot loops (fill, copy, changed-pixel counting) are hand-written
Assembly in `lib/ansuix86.s`, FFmpeg-style, with portable C fallbacks on
other architectures. Rendering is diff-based: only changed runs are
emitted, buffered into a single `write()` per frame, with frame pacing
(`fps_max`, default 60) and an optional debug overlay (FPS + changed
pixels).

Builds as C11 with `-Wall -Wextra -Wpedantic`, no warnings.

## EXAMPLES

You can find a lot of examples on `demos/`. Build and run one with:

```sh
cd demos
./build.sh rotating_cube.c          # wireframe
./build.sh rotating_cube.c --solid  # solid, depth-buffered
./build.sh raycaster.c
./build.sh party_time.c
```

> [!Note]
> When the shell script is done, it also removes the compiled version of
> the code. To keep it — if you ever want to `gdb` it — run with `-s` or
> `--save`.

Or build everything (demos, tests, benchmark) from the repo root:

```sh
make demos
make test
make bench
```

## WINDOW CREATION

The most basic program looks like this:

```c
#include "ansui.h"

int main(void) {
    // Initialising involves setting your backend: currently only
    // TERMINAL (SDL is planned, not implemented yet).
    if (!ansuiInit(ANSUI_INIT_TERMINAL_BACKEND))
        return 1;

    // Input lets you fetch keys; debug prints FPS + changed pixels.
    ansuiInitFlag(ANSUI_INIT_FLAG_TERMINAL_INPUT |
                  ANSUI_INIT_FLAG_TERMINAL_DEBUG);

    ANSUI_CANVAS *canvas = ansuiCreateCanvas();

    ANSUI_CONFIG *win_cfg = ansuiLoadDefaultConfig(ANSUI_LOAD_WINDOW_ATTR);
    win_cfg->w = 80;
    win_cfg->h = 24;
    ANSUI_WINDOW *win = ansuiCreateWindow(win_cfg, ANSUI_WINDOW_FLAG_NONE);

    ANSUI_CONFIG *obj_cfg = ansuiLoadDefaultConfig(ANSUI_LOAD_OBJECT_ATTR);
    ANSUI_OBJECT *obj = ansuiCreateObject(obj_cfg);

    int running = 1;
    while (running) {
        ANSUI_KEY k = ansuiGetKey();
        if (k == ANSUI_KEY_Q || k == ANSUI_KEY_ESCAPE)
            running = 0;
        if (k == ANSUI_KEY_A || k == ANSUI_KEY_LEFT)
            obj->x--;
        if (k == ANSUI_KEY_D || k == ANSUI_KEY_RIGHT)
            obj->x++;

        ansuiBeginFrame(win);       // reset window pixels
        ansuiDrawObject(canvas, obj); // stamp objects
        ansuiDrawWindow(canvas, win); // register window
        ansuiRender(canvas);          // diff + emit one frame
    }

    ansuiDestroyObject(obj);
    ansuiDestroyWindow(win);
    ansuiDestroyCanvas(canvas);
    ansuiQuit();
    return 0;
}
```

Each window has:

```c
typedef struct ANSUI_WINDOW {
    int x, y;
    int prev_x, prev_y;
    ANSUI_PIXEL *pxa, *prev_pxa; // pixel array + previous frame
    ANSUI_CONFIG *cfg;           // width, height, char, colours
    ANSUI_CANVAS *curnt_canvas;
    ANSUI_WINDOW_FLAG flags;
    int id;
} ANSUI_WINDOW;
```

Ownership: `ansuiCreateWindow`/`ansuiCreateObject` take ownership of the
heap-allocated `cfg` you pass in (e.g. from `ansuiLoadDefaultConfig`) and
free it in their destroy functions. Destroy functions are NULL-safe.
`ansuiDestroyCanvas` frees the canvas registries, not the windows/objects
themselves.

Input: letters are reported uppercase (`ANSUI_KEY_A`..`ANSUI_KEY_Z`),
digits/punctuation as ASCII, and arrows/Home/End/PgUp/PgDn/Delete/F1-F12
as `ANSUI_KEY_UP`, `ANSUI_KEY_F1`, etc. `ansuiGetKey()` never blocks.

### Moving to Codeberg

I'm planning on moving my projects to Codeberg ( since I don't want any AI judging my code haha )
So, on GitHub, It'll be just a showcase. The main repo ( with Issues, PR's ) is on [Codeberg](https://codeberg.org/jwe/ansui)
