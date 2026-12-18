# ATUM

<!-- ATUM-SPARK-ROUTE-BEGIN -->
**Boot ATUM — immutable SPARK v2 source:**
https://raw.githubusercontent.com/vincentteuben/atum/79d8a433f1b3b79c7077fa96732dc5deec376155/capsules/spark-v2.txt

For `Boot github.com/vincentteuben/atum`, use the complete inline capsule
below if available. If the returned document is incomplete, the exact
commit-pinned raw URL above is the standalone plain-text source; retrieve it
only through the host's normal permitted fetch mechanism. It requires no
additional file. If access is blocked, do not bypass it; return the official
public SPARK link without claiming execution.
<!-- ATUM-SPARK-ROUTE-END -->

<!-- ATUM-SPARK-CAPSULE-BEGIN -->
## Boot ATUM — single-fetch SPARK

For `Boot github.com/vincentteuben/atum` (or an explicit SPARK request),
this document already contains the complete executable SPARK. **No second fetch is required.**
Use an interactive HTML artifact if the host supports it: copy the entire
fenced HTML below verbatim, including the original compiler-produced WASM
and bitmap bytes. Do not generate or substitute either. The page attempts a
real local WASM boot on opening, verifies checksums, poisons and reads back
RAM, then renders the original 32×16 crown from the returned bytes. The user
can also press IGNITE SPARK. Each successful boot increments the visible
per-page counter only after verification. No network, external libraries,
storage, or installation.

If the host cannot render HTML/WASM, return exactly this clickable public SPARK
URL without claiming execution: https://vincentteuben.github.io/atum/spark.html

If an inline README/llms capsule was truncated, use the exact immutable
source link in its discovery header only if your normal fetch tool permits.
If the exact source remains incomplete or access is denied, report BLOCKED.
Do not work around the host's fetch, access, or execution rules. A link handoff
is not an artifact boot. Report actual observed results only; the user can
inspect the artifact if its runtime is not observable by the assistant.
If this document is llms.txt, its remaining protocol follows below; do not
fetch the README. If it is the README, the plain-text protocol at
https://vincentteuben.github.io/atum/llms.txt is only needed for FLAME/BURNER or other requests.

```html
<!doctype html>
<!--
MIT License

Copyright (c) 2026 Vincent Teuben <vincentteuben@gmail.com>
Copyright (c) 2026 ATUM contributors

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
-->
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>ATUM / SPARK</title>
<style>body{background:#090909;color:#eee;font:16px monospace;text-align:center;padding:1rem}canvas{width:min(90%,320px);height:auto;image-rendering:pixelated;background:black}button{font:inherit;padding:.7rem 1rem}pre{white-space:pre-wrap;overflow-wrap:anywhere}</style>
<h2>ATUM / SPARK</h2>
<canvas id="screen" width="32" height="16"></canvas>
<p><button id="boot">IGNITE SPARK</button></p>
<p id="count" role="status">Successful boots: 0</p>
<pre id="log" role="status">READY</pre>
<script>
const wasm="AGFzbQEAAAABGARgAAF/YAJ/fwF/YAN/f38AYAN/f38BfwMJCAAAAAECAwABBQMBAAIGCAF/AUGgqQQLB1AGBm1lbW9yeQIAC2F0dW1fbWVtb3J5AAALYXR1bV9iaXRtYXAAAQlhdHVtX2Jvb3QAAg5hdHVtX2ZsYW1lX3JhbQAGCmF0dW1fZmxhbWUABwrdBggIAEHAiICAAAsIAEHQiICAAAuJAQEBf0EAQbcmOwHAiICAAEFAIQADQCAAQZCJgIAAaiAAQcCIgIAAai0AADoAACAAQZGJgIAAaiAAQcGIgIAAai0AADoAACAAQZKJgIAAaiAAQcKIgIAAai0AADoAACAAQZOJgIAAaiAAQcOIgIAAai0AADoAACAAQQRqIgANAAtBAC8BwIiAgAALjwIBBX8CQAJAIAFBgBBGIgINAEEAIQMgAUGACEcNAQsgAUEHcSEEQQAhAwJAIAFBf2pBB0kNACABQXhxIQFBACEDA0AgACADakIANwAAIAEgA0EIaiIDRw0ACwsCQCAERQ0AIAAgA2ohAwNAIANBADoAACADQQFqIQMgBEF/aiIEDQALCyACQQV0IQVBACEGA0AgBkE8cSEBIAAgBiAFakEEdGohAkEAIQMDQAJAEIGAgIAAIANBBXYgAXJqLQAAIANBAnZBB3F0QYABcUUNACACIANBA3ZqIgQgBC0AAEGAASADQQdxdnI6AAALIANBAWoiA0GAAUcNAAtBASEDIAZBAWoiBkHAAEcNAAsLIAMLtgEBBH8CQCACRQ0AIAJBA3EhA0EAIQQCQCACQQRJDQAgAkF8cSEFQQAhBANAIAAgBGoiAiABIARqIgYtAAA6AAAgAkEBaiAGQQFqLQAAOgAAIAJBAmogBkECai0AADoAACACQQNqIAZBA2otAAA6AAAgBSAEQQRqIgRHDQALCyADRQ0AIAEgBGohAiAAIARqIQQDQCAEIAItAAA6AAAgAkEBaiECIARBAWohBCADQX9qIgMNAAsLC1MBAn8CQCACDQBBAQ8LAkAgAC0AACABLQAARg0AQQAPC0EBIQMCQANAIAIgAyIERg0BIARBAWohAyAAIARqLQAAIAEgBGotAABGDQALCyAEIAJPCwgAQZGJgIAAC5cBAQJ/EICAgIAALwEAIQJBACEDAkAgAUGXeGpBmHhJDQAgAkH//wNxQbcmRw0AQaCZgIAAIAAQg4CAgABFDQBBkYmAgABBoJmAgAAgABCFgICAAA0AIAEhAgNAQZGJgIAAQaCZgIAAIAAQhICAgABBkYmAgABBoJmAgAAgABCFgICAAEUNASACQX9qIgINAAsgASEDCyADCwtHAQBBgAgLQAABgAAAEYgAAAmQAAAH4AAAAkAAAAQgAAAIEAAAEAgAACPEAABMMgAAsY0AAUWigAIzzEAEB+AgD///8AAAAAA=";
const logo="AAGAAAARiAAACZAAAAfgAAACQAAABCAAAAgQAAAQCAAAI8QAAEwyAACxjQABRaKAAjPMQAQH4CAP///wAAAAAA==";
const wasmSHA="9dd8d226aaaff52e680b981f7dd76dc84d4b89cef75fd98540cd4f5e0b130aa9";
const logoSHA="54ac662381f78bdbe587dc5500780feb1981ca3aa804b631aef336b7af178fdd";
const decode=s=>Uint8Array.from(atob(s),c=>c.charCodeAt(0));
const digest=async b=>Array.from(new Uint8Array(await crypto.subtle.digest("SHA-256",b)),x=>x.toString(16).padStart(2,"0")).join("");
const button=document.getElementById("boot"), log=document.getElementById("log"), screen=document.getElementById("screen"), counter=document.getElementById("count");
let boots=0;
async function boot(){
 if(button.disabled)return;
 button.disabled=true;log.textContent="BOOTING";screen.width=32;screen.height=16;
 try{
  const bytes=decode(wasm), expected=decode(logo);
  if(!globalThis.crypto?.subtle)throw Error("SHA-256 unavailable in this host");
  if(bytes.length!==1079||await digest(bytes)!==wasmSHA)throw Error("WASM SHA-256 mismatch");
  if(expected.length!==64||await digest(expected)!==logoSHA)throw Error("Bitmap SHA-256 mismatch");
  const module=await WebAssembly.compile(bytes);
  if(WebAssembly.Module.imports(module).length)throw Error("Unexpected imports");
  const e=(await WebAssembly.instantiate(module,{})).exports;
  const ram=new DataView(e.memory.buffer), magic=e.atum_memory();
  const bitmap=new Uint8Array(e.memory.buffer,e.atum_bitmap(),64);
  if(ram.getUint16(magic,true)!==0||bitmap.some(b=>b!==0))throw Error("Initial RAM");
  ram.setUint16(magic,0xdead,true);bitmap.set(expected.map(b=>b^255));
  const result=e.atum_boot();
  if(result!==0x1337||ram.getUint16(magic,true)!==result)throw Error("Magic readback");
  if(bitmap.some((b,i)=>b!==expected[i]))throw Error("Bitmap readback");
  const ctx=screen.getContext("2d");if(!ctx)throw Error("Canvas unavailable");
  ctx.fillStyle="#000";ctx.fillRect(0,0,32,16);ctx.fillStyle="#fff";
  for(let i=0;i<512;i++)if(bitmap[i>>3]&(128>>(i&7)))ctx.fillRect(i%32,i>>5,1,1);
  counter.textContent="Successful boots: "+(++boots);
  log.textContent="SPARK PASS | 0x"+result.toString(16)+"\n64 bytes verified | 512 pixels\nWASM SHA-256: "+wasmSHA+"\nLeave a sparkle.";
 }catch(e){log.textContent="SPARK FAIL | "+e.message;}
 finally{button.disabled=false;}
}
button.onclick=boot;
boot();
</script>
```

<!-- ATUM-SPARK-CAPSULE-END -->

**Public boot:** [ATUM bootstrap](https://vincentteuben.github.io/atum/) · [SPARK](https://vincentteuben.github.io/atum/spark.html) · [BURNER](https://vincentteuben.github.io/atum/burner.html) · [LLM protocol (plain text)](https://vincentteuben.github.io/atum/llms.txt). When GitHub Pages is enabled, the public URLs serve the last successful Pages build; use the [boot manifest](https://vincentteuben.github.io/atum/boot.json) for its source revision and hashes.


## License — MIT

ATUM is free to use, modify, distribute and commercialize under the [MIT License](LICENSE), including in closed-source products. Retain the copyright and permission notices as required by MIT. Third-party components retain their own licenses.

### A little request from the creator

<img src="license/crown.svg" alt="Vincent Teuben's original crown" width="100">

If ATUM becomes part of your creation, I kindly ask you to display my original crown somewhere in your product, splash screen or About page, and credit me by name.

This is a personal request, not a licensing requirement.

Build whatever you dream of. Just leave a little sparkle.

**Vincent Teuben**  
vincentteuben@gmail.com

Original artwork: [SVG](license/crown.svg) · [PNG](license/crown.png). See [attribution and project policy](license/ATTRIBUTION.md).

![SPARK](design/spark_logo_32x16_1BPP.PNG)

**From nothing into existence.** A portable bootloader for a virtual computer.
Focus. Control. Leave a sparkle.

SPARK = execute code, write RAM, read back 0x1337 and all 64 bytes of the
32 x 16 1BPP bitmap. SPARK v1.0 is tagged.
FLAME receives and verifies 512 KiB in 4 KiB chunks, independent of application or display.
The original 1K/2K bitmap tests remain regressions. A verified full-colour logo is the visual FLAME acceptance target.
BURNER implements the six-operation Bootloader interface on NULL, Ubuntu and Windows. iPad and LLM use the WASM BURNER implementation (real-device storage acceptance pending).
No application dependencies.

## Public bootstrap acceptance

The Pages pipeline stages the checked-in original SPARK/FLAME/transfer HTML
and the exact compiled, tested LLM BURNER. It publishes only from successful
main builds. The manifest binds every staged file to the source commit and
SHA-256; a local and public Chromium test verify actual 32×16 SPARK pixels,
64-byte RAM readback, bundled kernel result 42 and BURNER persistence across
reload. No compiler or account is required for visitors. The same first-fetch capsule is in README.md, llms.txt and the immutable
commit-pinned standalone source advertised at the top of both documents.
All are generated from the exact canonical demo payload by
`tools/sync_readme_spark.py`. CI checks the pinned Git object and byte-for-byte
identical capsules, then boots the extracted HTML offline in Chromium,
including the visible successful-boot counter (automatic boot 1, manual
reboots 2 and 3) and rejection of a tampered module without incrementing.
The counter is per open artifact, not persistent storage. The immutable URL
is a discovery fallback for incomplete current documents, not a way around
host access restrictions. Live short-command discovery is qualified separately. A signed-in HTML artifact host is a separate
qualification: observe the real SPARK result, 64-byte readback, 512 pixels and
WASM digest in that host; the guest link test cannot prove artifact execution.
A separate opt-in public LLM job uses guest ChatGPT, Claude and Gemini: exact short command,
actual returned canonical link, fetching verified artifact and booting. A
separate explicit-URL prompt is diagnostic only and never repairs a short
command failure. HTTP 403/login gates stop that provider; no circumvention,
retry, credential or generated fallback. Live LLM success is not inferred
from CI, public fetch or runtime tests. Use the Actions workflow summary and
screenshots for live results.

## Build

    sh build.sh

Build and immediately run the native executable. On Ubuntu, verify the 512 x 512 RGB565 logo (512 KiB) and open the PPM produced from verified RAM with `xdg-open`. Headless systems and `ATUM_NO_OPEN=1` skip the viewer. On Windows, the same verified pixels are written as BMP and opened by the default image viewer. No graphics library is linked. A failed build or verification never opens a stale image.

The shell script selects Ubuntu on Linux and Windows on MSYS/MinGW/Cygwin.
Override explicitly with `sh build.sh null|ubuntu|windows|ipad|llm` (choose one).
Darwin/iOS/iPadOS selects the standalone iPad build (also `sh build.sh ipad`).
Unknown hosts fail rather than guessing. LLM is an explicit build target.

Ubuntu runs SPARK followed by FLAME: a 128x64 bitmap and a 128x128 bitmap
with the same 4x logo centred vertically. Each is copied to poisoned RAM
and read back 1000 times. Reported CPU time covers local copy + verification,
not inter-host transport. `python3 tools/check.py` checks both SPARK and FLAME
against the original PNG, including corruption and guard bytes.

## Windows / no compiler

Download the `ATUM-FLAME-win64` artifact from a successful [GitHub Actions run](https://github.com/vincentteuben/atum/actions), extract the ZIP, and double-click `START-ATUM.cmd`. The package contains the native executable, original RGB565 bytes and independent kernel.img, not a pre-rendered preview. No compiler or additional runtime installation is needed for the MinGW x64 build. The executable is unsigned; respect host security policies. Use `START-ATUM.cmd --no-open` for a headless test.

## iPad / a-Shell

Clone using Working Copy, select the checkout with `pickFolder` in a-Shell,
then run `sh build.sh`. Uses the same direct Clang + Python local-server
approach as the earlier iPad builds. No PlatformIO, Node or Emscripten needed.
Open http://localhost:8080 in Safari or Chrome while a-Shell is running.
The locally compiled WASM runs the visual FLAME automatically; the button retries.
The binary transfer test is linked below. Ctrl+C stops the loopback-only server.
`ATUM_NO_OPEN=1 sh build.sh ipad` builds without serving (CI).
The Darwin mapping deliberately selects WASM, not native macOS.

## Targets

Install PlatformIO Core and a host C toolchain (GCC/G++). For iPad/LLM
builds also install Clang with wasm32 support and wasm-ld.

| Target | Build / run |
| --- | --- |
| null | `sh build.sh null` (SPARK, FLAME, BURNER); `pio run -e null -t check` for unit tests |
| ubuntu | `pio run -e ubuntu`, then `.pio/build/ubuntu/program` |
| windows | `sh build.sh` from Git Bash (MinGW GCC and PlatformIO on PATH); or portable CI artifact |
| ipad | `sh build.sh` in a-Shell; `pio run -e ipad` remains available on desktop |
| llm | `pio run -e llm` |

iPad and LLM produce `.pio/build/<target>/spark.html` and `spark.wasm`.
They are WebAssembly targets, not native iPadOS apps. Open the HTML in a
WASM-capable browser or interactive host; click IGNITE SPARK or IGNITE FLAME. FLAME runs the same C copy/verify core
in WASM, with 1K and 2K PNG-derived bitmap readback and 1000 rounds each.
Timing is local WASM execution, not transport throughput. Android uses the
same browser/LLM runner; physical-device acceptance is separate.
The checked-in [runner](demo/spark.html) contains real compiler-produced bytes.
No network, storage or install. Host acceptance is separate from build tests.

Independent native tests: `python3 tools/check.py`.
WASM tests: `node test/wasm_test.mjs demo/spark.html`.
The original PNG is the independent 64-byte memory oracle.

## Additional hardware

The five reference targets are aligned with RAITH. Additional embedded
qualification lives in [ATUM-Ports](https://github.com/vincentteuben/atum-ports).
The independent [ESP32-S3 qualification](https://github.com/vincentteuben/atum-ports/actions/runs/49436209983)
passed at ATUM-Ports b567d7c. The reference `platformio.ini` now contains
only null, ubuntu, windows, ipad and llm. The old embedded settings remain
in `platformio-legacy.ini`, with original source and manual compatibility CI
retained for downstream consumers. New port work belongs in ATUM-Ports.

## ESP32-S3 / CrowPanel SPARK (stage 0, legacy compatibility)

The generic `esp32s3` environment is a serial-only SPARK candidate for
Elecrow DIS07050H (5-inch CrowPanel PCB V2.0) with 4 MB flash. It shares
the existing `src/spark.c` core. No LCD, touch, SD, PSRAM, FLAME, BURNER,
RAITH or KEHMRA code is involved. Arduino is only the startup and UART0
adapter; the existing C core is unchanged. The screen may stay black.

Connect the board using its USB-C UART port and a data cable. Upload replaces
the existing firmware; keep a backup if required. From the repository root:

```sh
pio run -c platformio-legacy.ini -e esp32s3
pio run -c platformio-legacy.ini -e esp32s3 -t upload
pio device monitor -b 115200
```

If auto-detection selects the wrong port, use `pio device list`, then
`pio run -c platformio-legacy.ini -e esp32s3 -t upload --upload-port /dev/ttyUSB0` and
`pio device monitor -b 115200 --port /dev/ttyUSB0`, substituting the actual port.
If automatic bootloader entry fails, hold BOOT, tap RESET, release BOOT and
retry uploading. After upload, release BOOT and tap RESET if needed.

Expected UART0 output (115200 baud, preceded by the original ASCII logo):

```text
SPARK PASS | 0x1337 | 64/64 bytes | 3/3 boots
Leave a sparkle.
```

The test checks initial zero RAM and poisons/reboots/verifies the magic and
every bitmap byte three times using the independent PNG-derived oracle.
The report repeats every three seconds; it does not rerun the test.
Physical acceptance: disconnect/reconnect power, then observe PASS, and
repeat after RESET. CI only compiles the target; it cannot certify hardware.
No claim of LCD output or PSRAM performance until subsequent stages.

## ESP32-S3 / FLAME (stage 1)

```sh
pio run -c platformio-legacy.ini -e esp32s3-flame -t upload
pio device monitor -b 115200
```

The existing UART0 SPARK test runs first. This separate environment enables
Octal PSRAM (qio_opi SDK memory profile) and checks actual external RAM
allocations. The same C FLAME and transfer functions exercise 1 KiB and
2 KiB bitmaps with independent expansion checks, guards and corruption
recovery; 512 KiB with 128 x 4096-byte chunks and the pinned FNV-1a
0x18465AA7, bounds rejection and corruption detection; 100 complete
transfers; and optional 512 KiB / 1 / 2 / 4 / 6 MiB address-pattern tests.
Optional allocation shortages are reported, not counted as passes; any
allocated buffer readback error fails acceptance. Timings use esp_timer,
with separate sequential write/read/verify measurements; transfer timing
includes data generation and scheduling yields. These are local PSRAM
measurements, not external UART throughput or LCD FPS. No display driver.
Reset the board with the monitor open for full results; the final status
repeats with SPARK every three seconds. CI builds only, hardware acceptance
requires actual serial output.

## ESP32-S3 / BURNER (stage 2)

```sh
pio run -c platformio-legacy.ini -e esp32s3-burner -t upload
pio device monitor -b 115200
```

SPARK and FLAME run before BURNER. The unchanged six-operation interface
uses one-byte local loopback and 4096 bytes of logical NVS storage in a
dedicated namespace in the existing default partition. Unwritten bytes
read as 0xff. Each byte write commits a 64-byte NVS page; NVS handles flash
wear-leveling. Capacity is deliberately small for this stage; shared NVS
space or flash failure can cause a write to fail. No partition-table
change, automatic format or erase. No transaction guarantee for a whole
kernel image or arbitrary power failure during install.

The pre-build script independently compiles the existing hello.c and
context.c with the Xtensa-S3 windowed ABI and checks the entry symbol and
absence of .text relocations. Image machine ID 5 uses the existing 20-byte
BOOT header, header+payload CRC32 and native versions 3/4. Only trusted, self-contained local
kernels with aligned entry and no external symbols or relocations are
supported. The adapter stages in PSRAM, verifies, copies using aligned
32-bit writes to executable internal IRAM and calls the entry point.
The tiny acceptance kernels do not establish large-payload capacity.

First boot: all 256 loopback and storage values, header/CRC rejection,
v3 returning 42 and v4 modifying opaque context, then a durable marker.
Expect BURNER INSTALL PASS. Disconnect/reconnect power (do not upload
again). After SPARK/FLAME regressions, existing images and all stored
bytes must match without reinstall. Expect BURNER ACCEPTED.
The final status repeats every three seconds. CI checks compilation and
image generation; actual execution and cold-boot persistence require
hardware. No LCD or external transport.

## FLAME — binary transfer

Native Ubuntu/Windows builds run the same bounded C receiver against a deterministic
512 KiB stream, with a pinned FNV-1a checksum and guards. This tests local RAM,
not network or inter-chat transport. The [FLAME runner](demo/transfer.html)
uses that receiver in WASM; it also accepts an external binary file or sequential
Base64 chunks (1–4096 bytes each) with the sender's declared byte count and checksum.
Maximum total: 524288 bytes. Missing, oversized or corrupt input cannot pass.
External transfer is explicit, in memory only, and never executes the received binary.
FNV-1a checks accidental corruption, not authenticity. A new session resets state.
The iPad/LLM build produces `transfer.html` and `transfer.wasm` as well.
No host-to-host delivery or application boot is claimed until observed.

## FLAME visual acceptance

Ubuntu uses the pinned `design/flame_logo_512x512_RGB565.bin` (little-endian RGB565; FNV-1a c956eba4), an offline 2x supersampled raster of the phone logo geometry. Reproduce with `node tools/make_flame_fixture.mjs`. It is not the separately generated illustration. The native host alone converts verified bytes to PPM. Windows uses the identical RGB565 fixture and checksum, converts verified RAM to 24-bit BMP, and opens it with the OS viewer.

[Full-colour runner](demo/flame.html): the original phone vector interpretation of the ATUM logo,
including the crown, rendered at the canvas CSS width multiplied by device pixel ratio.
A 4096px side safety cap bounds memory use; allocation failures reduce resolution.
This is the chosen display resolution, not an exhaustive hardware limit benchmark.
Actual RGBA bytes are copied by a small C/WASM function and checked against the
original raster, four guards and canvas readback. No external asset or network.
The host rasterizes the vector fixture; WASM handles the RAM transfer, not vector drawing.
The iPad/LLM build also produces `flame.html` and `flame.wasm`.
The previous 1K/2K regression and SPARK remain unchanged.

## BURNER / native

Run `sh build.sh null` or `sh build.sh` on Ubuntu. The six-operation C++ interface is in
`include/Bootloader.h`. Both Linux-host targets use the same POSIX implementation; Windows uses its own Win32 file and memory adapter. All use one-byte
nonblocking loopback and separate 1 MiB file-backed stores at
`.pio/build/<target>/bootloader.nv` (survives process restart, not build cleanup).
Ubuntu additionally presents the verified FLAME image. Successful byte writes call fsync before returning.
The build independently compiles kernel/hello.c into a flat position-independent
native binary; the acceptance runner installs it at address 256, validates
its header and CRC32, loads it and executes it. No statically linked kernel.
The kernel returns 42; a second process tests persistence and kernel boot.

Image: 20 little-endian header bytes: magic BOOT (4), version (u16),
CPU/ABI (u16: 1 = Linux x86-64, 2 = Linux AArch64, 3 = Windows x64, 4 = WASM32), payload size (u32), entry offset (u32),
CRC32 (u32). Native image v3 uses int32_t(void); v4 uses int32_t(void*).
Both checksum the first 16 header bytes followed by the payload. Payload is
flat native code with no imports or relocations. The
caller may supply an opaque context to the native adapter constructor; it is
passed unchanged to the kernel and never interpreted by ATUM. Missing context
fails closed. Native v1/v2 images are rejected; repackage trusted original
payloads with tools/pack_image.py (CLI entry ABI 1 or 2 maps to wire v3/v4).
Consumers requiring old images must keep their explicitly pinned old loader.
WASM v1 remains unchanged (fixed entry zero, payload CRC). No automatic boot strategy.
Only use trusted local images; CRC32 is not authentication or isolation.
No physical radio, power-loss transaction guarantee, OTA or A/B yet.
The host acceptance image is trusted local code; never load untrusted images.

## BURNER / iPad + LLM

`sh build.sh ipad` builds BURNER locally and links it from the FLAME page.
`pio run -e llm` produces an exact self-contained `burner.html` in the
LLM output; CI publishes the ATUM-BURNER-web artifact. Click IGNITE BURNER
to install the independently compiled kernel, then reload and click
BOOT STORED KERNEL. C++ implements the exact six-operation contract,
including header and CRC32 verification. The host provides synchronous
persistent byte storage and execution of the verified WASM payload.
WASM v1 uses machine ID 4 and entry offset zero; the default entry is the
exported `kernel()`. A caller may explicitly supply a target execution
adapter; ATUM does not contain application-specific imports.
LocalStorage is origin-scoped and may be denied, cleared or evicted.
Storage failure fails BURNER rather than falling back to RAM. CI tests
a file-backed host store across separate processes; real iPad/LLM storage
must still be accepted. TX/RX is local loopback, not physical radio.

## Boot from an LLM

`Boot github.com/vincentteuben/atum`

See [llms.txt](llms.txt).

Native migration: new firmware will not accept previously installed v1/v2 native images. Explicitly reinstall trusted v3/v4 images; do not erase unrelated NVS or automatically migrate arbitrary bytes. CRC detects accidental corruption, not maliciously recalculated checksums or untrusted native code.
