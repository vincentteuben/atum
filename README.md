# ATUM

**One Computer. Any Hardware.**

ATUM is a portable virtual computer platform for developing games, graphical applications and system tools in C++. It defines a small, consistent computer architecture independent of the underlying processor, operating system or physical device.

ATUM brings together the technology and experience of five earlier projects: PocketOS (kernel, GUI, animation and runtime), KEHMRA (2D vector graphics and fonts), FENIX (software 3D rendering), RAITH (WebAssembly and games), and PTAH (GUI architecture).

> **Status:** ATUM v0.0.5: Snake is the default registered application. KEHMRA is vendored; the freestanding WASM integration includes a bounded scratch allocator. The previous clock and touch demos remain available. Native targets and simulator configuration GUI remain planned.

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

### Command (formerly service port)

The current kernel exposes a synchronous, transport-independent command.exec(line) API. The browser bridge exposes window.atum.exec(line). Press ESC on a hardware keyboard to open a native command prompt. The planned RX/TX console, USB and authenticated/encrypted remote transports will use the same API. BASIC is planned, not implemented.

```text
> PING
PONG
> VERSION
ATUM 0.0.5
```

The service port is independent of the foreground application and is used for diagnostics, automated black-box testing and remote control. Recovery from a hung application requires additional scheduling or watchdog support.

## Hello World (application SDK)

Applications include only `app.h`, derive from `Application` and register themselves using `APP_REGISTER`. The OS owns the update cycle. Optional lifecycle callbacks are `setup()`, `loop()`, `cleanup()`, `pause()`, `resume()` and `event(const Event&)`.

### Console application (planned)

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

### Graphical application (planned)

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

### Touch application (implemented)

```cpp
#include "app.h"

class HelloTouch : public Application
{
    unsigned revision = 0;

    void draw(int x, int y)
    {
        gfx.clear(WHITE);
        gfx.fill_rect(x - 32, y - 32, 64, 64, BLACK);
    }

public:
    void setup() override
    {
        revision = touch.revision();
        draw(display.width() / 2, display.height() / 2);
    }

    void loop() override
    {
        if (revision == touch.revision()) return;
        revision = touch.revision();
        draw(touch.x(), touch.y());
    }
};

APP_REGISTER("hello_touch", HelloTouch);
```

The square is a registered C++ application. It redraws only when the touch position changes, including a complete press/release between two OS ticks. The current touch HAL tracks one contact; the future multitouch API will extend this contract.

## Current demo: Snake

`src/apps/snake.cpp` is the default app. Tap to start; swipe in a direction or tap relative to the head to steer. Wall or self collision stops the snake; tap again to reset, then tap or swipe to start. No score, labels or menus. Eating red fruit grows the snake and plays a short 196 Hz PCM tone. The clock continues ticking silently when Snake is active.

All game geometry is authored as KEHMRA v1.0 bytecode through `vector_gfx` (`src/gfx/kehmra_canvas.*`); the upstream engine snapshot, including the built-in font, is in `src/gfx/kehmra/` (commit 29903e60362e67287ca9d763c09ee948f3a80a41). The adapter composites ARGB8888 into the existing RGB565 framebuffer. No changes to the JavaScript display/touch/audio bridge. The WASM-only compatibility layer in `tools/wasm-libc/` and `kehmra_runtime.cpp` supplies the renderer's required memory, sorting and geometry math functions. Its 512 KiB frame scratch arena is reset before each synchronous VM execution; it is not a general OS heap or full libc. The math implementation is scoped to the renderer's finite geometry use. The standalone build is still bare Clang, no WASI/Emscripten.

The game uses `timer.now()` for monotonic timing, independent of CLOCK SET, and `speaker.tone(hz)` for PCM. Use ESC / `APP START clock_demo` or `APP START hello_touch` to switch demos; `APP START snake` restarts Snake.

## Clock demo

Select `clock_demo` using `APP START clock_demo`. It fills the 1280 x 720 RGB565 display with a large black seven-segment HH:MM:SS clock on white. Tap or drag to leave a red dot at the last contact position. The clock initializes from the host's local calendar time, then advances from elapsed monotonic host milliseconds; manual clock settings remain independent of host time. It does not yet implement time zones, DST or persistent RTC storage.

Each elapsed second triggers a short G4 (~392 Hz) tone. C++ generates signed PCM16 mono samples at 44.1 kHz; JavaScript only presents the buffer via WebAudio. Tap the canvas once to enable audio (browser autoplay policy). Missed tones while suspended are not replayed as a burst.

The display is the only HTML element. Press ESC with a keyboard for a native command prompt, or use `window.atum.exec("CLOCK GET")` from JavaScript. No simulator configuration screen yet.

```text
PING
VERSION
HELP
CLOCK GET
CLOCK SET 2027-01-02 01:02:03
DATE GET
DATE SET 2027-01-02
TIME GET
TIME SET 23:59:59
APP START hello_touch
APP START clock_demo
```

Dates use YYYY-MM-DD and time HH:MM:SS. Invalid calendar dates and out-of-range times return errors rather than silently clamping. The temporary clock, speaker and command modules live in `src/hal/clock.*`, `src/hal/speaker.*` and `src/services/command.*`. BIOS enables display, touch, clock and audio. The speaker mailbox is intentionally not a general PCM streaming driver yet.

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

### Previous POC: display + touch

Select the original demo with `APP START hello_touch`. The screen contains only a canvas, backed by a 1280 × 720 RGB565 framebuffer (1,843,200 bytes) in WASM memory. A black 64 × 64 square starts in the center of the white display. Touch or click anywhere on the canvas to move it, drag to move it continuously, and release to leave it at its last position. The first active contact owns the drag; additional contacts are ignored for now. Rectangles are clipped at display edges.

```text
Browser pointer events
        |
touch_set(id, x, y, state)
        |
Touch HAL -> OS event / loop
        |
HelloTouch -> gfx.clear() / gfx.fill_rect()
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
| `__wasm_call_ctors()`, `os_boot()` | Initialize static app registration, then boot BIOS and start the registered app |
| `display_width()`, `display_height()` | Display dimensions |
| `display_framebuffer()` | Address of the RGB565 pixel buffer in WASM linear memory |
| `touch_set(id, x, y, state)` | Input event: UP=0, DOWN=1, MOVE=2, CANCEL=3 |
| `os_update()` | Update the demo; returns 1 when a new frame is ready |

The original touch and clock demos use the minimal graphics routines. Snake uses the vendored KEHMRA graphics VM. PocketOS is not integrated yet. The OS owns one foreground application and invokes its six optional lifecycle callbacks. The current event type carries touch events only; event dispatch is synchronous on the host thread. Application instances have static lifetime and use no dynamic allocation. The browser explicitly calls the WASM constructors exactly once before boot.

### Source layout

```text
src/
├── main.cpp              # WASM entry point, BIOS configuration
├── bios/
│   └── bios.h            # Hardware configuration and boot binding
├── hal/
│   ├── display.h/.cpp    # RGB565 framebuffer and dirty tracking
│   └── touch.h/.cpp      # Single-contact input state
├── os/
│   ├── app.h            # Application, Event, APP_REGISTER
│   └── os.h/.cpp        # Registry, lifecycle and update
├── gfx/
│   └── gfx.h/.cpp       # Minimal clipped rectangle rendering
└── apps/
    └── hello_touch.cpp  # First registered application
targets/wasm/index.html
tools/wasm.py
tools/platform-wasm/
test/wasm_touch.mjs
platformio.ini
build.sh
```

Build output: `.pio/build/wasm/atum.wasm` and `index.html`. The build script discovers all C++ sources under `src/`.

### Regression test

With Node.js installed on a development machine:

```sh
python3 tools/wasm.py build
node test/wasm_touch.mjs
node test/wasm_clock.mjs
node test/wasm_snake.mjs
```

The test checks zero imports, boot and static registration, exact RGB565 pixel counts, drag, release, contact ownership, cancellation, edge clipping, fast taps and dirty-frame behavior. The refactored binary was tested with Clang and Node.js; the new browser startup path still needs an iPad acceptance test.

### Next milestones

1. Extend Command with a transport-independent RX/TX stream, remote authentication and BASIC.
2. Expand BIOS configuration and move platform-specific entry points into their target directories.
3. Implement the configurable simulator screen (ESC, settings, application selection, RUN) and actual multitouch.
4. Add SDL3 desktop and ESP32 backends; validate the same reference applications across targets.
5. Extend KEHMRA integration, then integrate the PocketOS GUI and animation engine, FENIX and PCM audio incrementally. Add storage, clock and other services as needed.
6. Implement the console and graphical Hello World SDK examples and design the versioned portable application format and OS VM once the native SDK contract is proven.

The native PlatformIO environments, full BIOS driver ABI and remaining SDK interfaces are not yet implemented. The immediate goal is a small, tested vertical slice, not a full OS.
