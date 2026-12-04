# ATUM

**One Computer. Any Hardware.**

ATUM is a portable virtual computer platform for developing games, graphical applications and system tools in C++. It defines a small, consistent computer architecture independent of the underlying processor, operating system or physical device.

ATUM brings together the technology and experience of five earlier projects: PocketOS (kernel, GUI, animation and runtime), KEHMRA (2D vector graphics and fonts), FENIX (software 3D rendering), RAITH (WebAssembly and games), and PTAH (GUI architecture).

> **Status:** Minimal bare-WASM display and touch POC implemented. The OS, SDK, service port and native backends below remain planned.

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

## Hello World (planned SDK)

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

This is the intended SDK-level multitouch test. The current POC implements a single persistent draggable square directly in `src/main.cpp`, before introducing the SDK.

## Build and run

### iPad / a-Shell

Pull the latest changes in Working Copy, open the repository in a-Shell and run from the project root:

```sh
sh build.sh
```

Open [http://127.0.0.1:8080/](http://127.0.0.1:8080/) in the browser. The script compiles the C++ source, copies the HTML hardware bridge and starts the local HTTP server. Press Ctrl+C to stop it. Keep a-Shell active or side-by-side if iPadOS suspends the server.

The script requires Python 3 and Clang++ with a WebAssembly linker, already available in the tested a-Shell workflow. No PlatformIO, Emscripten or WASI is required. If port 8080 is occupied, stop the old server or run `sh build.sh --port 8081`.

### Desktop / PlatformIO

Install PlatformIO Core and LLVM Clang with `wasm-ld`. Ensure `clang++` is on PATH, or set `ATUM_CLANGXX` to its full path. On macOS, use an LLVM build that supports the WebAssembly target and linker.

```sh
git clone https://github.com/vincentteuben/atum.git
cd atum
pio run
pio run -t run
```

The default `wasm` environment builds the same artifacts and the run target serves them on a free loopback port and opens the default browser. Alternatively, use `sh build.sh` and open the URL manually. The PlatformIO integration is not yet end-to-end verified.

### Current POC: display + touch

The screen contains only a canvas, backed by a 1280 × 720 RGB565 framebuffer (1,843,200 bytes) in WASM memory. A black 64 × 64 square starts in the center of the white display. Touch or click anywhere on the canvas to move it, drag to move it continuously, and release to leave it at its last position. The first active contact owns the drag; additional contacts are ignored for now. Rectangles are clipped at display edges.

```text
Browser pointer events
        |
touch_set(id, x, y, state)
        |
C++ touch state + square position
        |
os_update() -> gfx_clear() / gfx_fill_rect()
        |
RGB565 framebuffer in WASM memory
        |
JavaScript RGB565 -> RGBA conversion
        |
HTML canvas
```

JavaScript handles pointer events, coordinate scaling, the browser frame loop and pixel presentation only. All drawing and application state live in C++. The canvas preserves the 16:9 aspect ratio. A new framebuffer is presented only when the C++ update reports a change.

The temporary browser-facing ABI is:

| Export | Purpose |
| --- | --- |
| `display_width()`, `display_height()` | Display dimensions |
| `display_framebuffer()` | Address of the RGB565 pixel buffer in WASM linear memory |
| `touch_set(id, x, y, state)` | Input event: UP=0, DOWN=1, MOVE=2, CANCEL=3 |
| `os_update()` | Update the demo; returns 1 when a new frame is ready |

The prototype intentionally uses its own minimal graphics and touch routines, without importing PocketOS or KEHMRA yet.

### Source layout

```text
platformio.ini
build.sh
src/main.cpp
targets/wasm/index.html
tools/wasm.py
tools/platform-wasm/
```

Build output: `.pio/build/wasm/atum.wasm` and `index.html`.

### Next milestones

1. Extract the display and touch interfaces into independent HAL headers and introduce the BIOS configuration contract.
2. Add the application lifecycle and registry (`app.h`, `APP_REGISTER`), then move the square demo out of the platform entry point.
3. Add the always-available RX/TX service port with PING/PONG and VERSION, followed by automated black-box tests.
4. Implement the configurable simulator screen (ESC, settings, application selection, RUN) and actual multitouch.
5. Add SDL3 desktop and ESP32 backends; validate the same reference applications across targets.
6. Integrate KEHMRA, the PocketOS GUI and animation engine, FENIX and PCM audio incrementally. Add storage, clock and other services as needed.
7. Design the versioned portable application format and OS VM once the native SDK contract is proven.

The native PlatformIO environments and SDK examples are not yet implemented. The immediate goal is a small, tested vertical slice, not a full OS.
