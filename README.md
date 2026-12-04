# ATUM

**One Computer. Any Hardware.**

ATUM is a portable virtual computer platform for developing games, graphical applications and system tools in C++. It defines a small, consistent computer architecture independent of the underlying processor, operating system or physical device.

ATUM brings together the technology and experience of five earlier projects: PocketOS (kernel, GUI, animation and runtime), KEHMRA (2D vector graphics and fonts), FENIX (software 3D rendering), RAITH (WebAssembly and games), and PTAH (GUI architecture).

> **Status:** Initial architecture and SDK specification. The examples and build commands below describe the intended developer experience; the first bare-WASM proof of concept is available; the OS and SDK implementation is still planned.

## Architecture

```text
Applications / Games
        |
Application SDK (app.h)
        |
ATUM OS / Application Manager / Service Port
        |
KEHMRA / FENIX / GUI / Animation / Audio
        |
Virtual Computer HAL
        |
BIOS / Hardware Configuration
        |
SDL3 / Bare WASM / ESP32
```

| Layer | Responsibility |
| --- | --- |
| Applications | Portable C++ applications, without a platform-specific `main()` |
| SDK | A single `app.h` entry point, application lifecycle and high-level APIs |
| OS | Application registration, scheduling, events, system services and diagnostics |
| Engines | Independent 2D and 3D rendering, GUI, animation and audio mixing |
| HAL | Small, hardware-independent interfaces with explicit data formats and ownership |
| BIOS | Boot configuration, available memory, display resolution, capabilities and platform drivers |
| Backend | Physical hardware or a configurable virtual computer |

The core is designed for freestanding C++17. Platform-specific dependencies remain in the backends. Long-running operations must not block the OS update cycle.

### Minimal Gaming Computer

| Interface | Data / functionality |
| --- | --- |
| `display.h` | Configurable widescreen RGB565 framebuffer |
| `touch.h` | Multitouch contact IDs, coordinates and states |
| `mouse.h` | Pointer coordinates, buttons and scroll |
| `keyboard.h` | Key events, modifiers and text input |
| `speaker.h` | 44.1 kHz signed 16-bit stereo PCM stream |
| `timer.h` | Monotonic time |
| `clock.h` | Calendar date and time, second resolution |
| `filesystem.h` | CRUD storage using paths and byte buffers |
| `random.h` | Random numbers |
| `system.h` | System lifecycle and hardware capabilities |

Subsystems are configurable and may be absent. A display-only or display-and-touch computer is a valid configuration. HTTP, sensors, camera and microphone can be added later without changing the core application model.

### Targets

| Target | Backend |
| --- | --- |
| Windows / Linux | SDL3 |
| macOS | SDL3 (planned additional desktop target) |
| iPad / browser | Bare Clang WebAssembly, with a minimal JavaScript hardware bridge; no Emscripten |
| M5Stack Tab5 | ESP32-P4, 1280 × 720 RGB565, multitouch (reference hardware) |
| M5Stack Cardputer | ESP32-S3, 240 × 135, keyboard (minimum hardware profile) |

The same C++ application source is compiled for each target. A future version may add a portable application bytecode format and OS VM, allowing applications to be loaded and executed without recompilation.

### Simulator and BIOS

The desktop and browser simulators provide a configurable virtual motherboard. They start the selected application and expose a full-screen configuration screen through ESC (or an alternative browser control). Configure RAM, resolution, input devices, clock, audio and storage; select an application; press **RUN**.

The simulator supplies the same BIOS configuration contract as physical hardware. Desktop file selection uses SDL3's native file dialogs; the browser uses a file picker and drag and drop. Initially, applications are statically registered; loading portable application binaries is a later VM milestone.

### Service port

Every ATUM instance exposes a transport-independent RX/TX command stream at the OS level, separate from application output. The same protocol can be used through a local console, USB serial or a remote connection (including browser WebSockets). Remote access must be authenticated and encrypted.

```text
> PING
PONG
> VERSION
OK 0.1.0
```

The service port is independent of the foreground application and is used for diagnostics, automated black-box testing and remote control. Recovery from a hung application requires additional scheduling or watchdog support.

## Hello World

Applications include only `app.h`, derive from `Application` and register themselves using `APP_REGISTER`. The OS owns the update cycle. Optional lifecycle callbacks are `setup()`, `loop()`, `cleanup()`, `pause()`, `resume()` and `event(const Event&)`.

### Console application

```cpp
#include "app.h"

class HelloWorld : public Application
{
public:
    void setup() override
    {
        console_print("Hello World!\n");
    }
};

APP_REGISTER("hello", HelloWorld);
```

### Graphical application

```cpp
#include "app.h"

class HelloGraphics : public Application
{
public:
    void setup() override
    {
        gfx.clear(WHITE);
        gfx.text("Hello World!", CENTER, CENTER);
    }
};

APP_REGISTER("hello_gfx", HelloGraphics);
```

The graphical example uses the default handwritten font at normal size and centers black text on a white display. Font metrics and framebuffer presentation are handled by the framework.

### Touch application

```cpp
#include "app.h"

class HelloTouch : public Application
{
public:
    void loop() override
    {
        gfx.clear(WHITE);

        for (auto point : touch.points())
            gfx.fill_rect(point.x - 10, point.y - 10,
                          20, 20, BLACK);
    }
};

APP_REGISTER("hello_touch", HelloTouch);
```

This is the first interactive acceptance test: draw a black square at each active touch point using only the display and touch subsystems.

## Build and run

### First working target: bare WebAssembly

Install PlatformIO Core and LLVM Clang with the WebAssembly linker (`wasm-ld`).
Ensure `clang++` is on PATH, or set `ATUM_CLANGXX` to the full path of a compatible Clang++ executable.
On macOS, use an LLVM build with the WebAssembly target and linker rather than assuming Apple Clang includes them.

```sh
git clone https://github.com/vincentteuben/atum.git
cd atum
pio run
pio run -t run
```

The default `wasm` environment uses the small in-repository PlatformIO platform under `tools/platform-wasm`.
It compiles `src/main.cpp` directly to `.pio/build/wasm/atum.wasm` with no Emscripten, WASI, or standard library.
The run target builds first, starts a loopback-only HTTP server on a free port, and opens the default browser.
The page displays Hello World from WASM memory and a button increments a counter in C++.
Press Ctrl+C in the terminal to stop the server. If automatic browser launch is unavailable, open the printed URL manually.

For development without PlatformIO (e.g. a-Shell, if its Clang and Python support the required features):

```sh
python3 tools/wasm.py build
python3 tools/wasm.py serve --port 8080 --no-browser
```

Open `http://127.0.0.1:8080/` in the browser. On iPadOS, the server may need to remain in the foreground or side-by-side with the browser.

### Planned native targets

```sh
pio run -e windows_x86    # or linux_x86
pio run -e tab5 -t upload # or cardputer
```

These environments and the SDK examples above are not yet implemented.
The first release is complete when the console, graphics and touch reference applications work on the applicable targets without changes to application source.
