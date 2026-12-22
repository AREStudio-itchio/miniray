# miniray

A minimalist, single-header, public-domain 2D game library for Windows inspired by the raylib API — built for zero-dependency setups and instant compilation with TCC.

## Features

* **Zero external dependencies:** Built directly on Win32 and OpenGL 1.1 (`user32`, `gdi32`, `opengl32`).
* **Tiny footprint:** Compiles to **~18 KB** natively with TCC (**~7.5 KB** packed with UPX).
* **Drop-in API compatibility:** Uses raylib-compatible types (`Color`, `Vector2`, `Rectangle`, `Camera2D`) and function signatures so prototypes can scale to full raylib without rewriting game code.
* **Automatic letterboxing:** Maintains virtual resolution and aspect ratio across window resizing and borderless fullscreen (`ToggleFullscreen()`).
* **2D Camera & Math:** World/screen coordinate transforms, delta-time loop, random values, and AABB/circle collision checks.
* **Optional single-header modules:** Enable sprites, bitmap text, streaming audio, or gamepad input only when needed.

## Requirements
If you use miniray with TCC, install the full version of WinAPI for TCC, copy the "include" folder, and paste it into your TCC installation (without deleting any existing files); replace any duplicate files, and you're all set.
[Click](https://download.savannah.gnu.org/releases/tinycc/) to go to the downloads.

## Quick Start

Define `MINIRAY_IMPLEMENTATION` in **one** `.c` file before including `miniray.h`:

```c
#define MINIRAY_IMPLEMENTATION
#include "miniray.h"

int main(void) {
    InitWindow(800, 600, "MiniRay");
    SetTargetFPS(60);

    while (!WindowShouldClose()) {
        BeginDrawing();
            ClearBackground(DARKGRAY);
            DrawCircle(400, 300, 40.0f, ORANGE);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
```

## Building

### TCC (Tiny C Compiler)
```bash
tcc main.c -o game.exe -lopengl32 -lgdi32 -luser32
```

### MinGW / GCC
```bash
gcc main.c -o game.exe -Os -s -lopengl32 -lgdi32 -luser32 -mwindows
```

### MSVC (`cl.exe`)
```bash
cl main.c opengl32.lib gdi32.lib user32.lib
```

## Optional Modules

Define any of these macros before `#include "miniray.h"` and place the corresponding header in your include path:

| Macro | Required Header | Description |
| :--- | :--- | :--- |
| `RAY_USE_IMAGE` | `stb_image.h` | Load and draw textures (`LoadTexture`, `DrawTexture`, `DrawTexturePro`). |
| `RAY_USE_TEXT` | `stb_easy_font.h` | Built-in bitmap text rendering (`DrawText`). |
| `RAY_USE_AUDIO` | `miniaudio.h` | Sound effects and streaming music (`LoadSound`, `LoadMusicStream`). |
| `RAY_USE_GAMEPAD` | `minigamepad.h` | Controller buttons and analog axes (`IsGamepadAvailable`, etc.). |

## License

MiniRay is released into the public domain under the **Unlicense**. Optional third-party headers (`stb_*`, `miniaudio`, `minigamepad`) are public domain / permissive and require no binary attribution.
