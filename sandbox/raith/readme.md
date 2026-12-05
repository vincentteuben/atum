# RAITH — Virtual Gaming Computer

RAITH is a virtual machine for a gaming computer. It defines a small, portable game computer with **15 system instructions**. The aim is to give everyone a simple, documented platform for making games, independent of the physical computer on which they run. Native C/C++ and BASIC access the same system functions.

This first milestone implements, specifies and tests all fifteen system instructions. The BASIC frontend currently supports calls, query-result assignments and printing, not yet general-purpose arithmetic, loops or branches. Native game code can use the interface today; fully interactive games written entirely in BASIC are the next milestone, not a feature already delivered. The command-line host uses deterministic input fixtures; a live display/input host can drive the same native interface later.

## Architecture

```text
BASIC source -> BasicCompiler -> portable bytecode -> VM::step()
                                                       |
Native C/C++ ------------------------------------------+
                                                       v
                                              native_interface.h
                                            15 system operations
                                                       |
                                      framebuffer / input / ticks / RNG
                                                       ^
                                               host_interface.h
```

The VM class is the minimal processor contract: construct, load, reset, start, stop, step and isRunning. It borrows the bytecode buffer, owns no source text or files, and executes exactly one instruction per successful step. A successful final instruction returns true and stops execution; malformed bytecode stops and returns false. Reset rewinds, clears the shared BASIC registers and stops. Start resumes at the existing PC. Load attaches a new program and resets. The current implementation represents one virtual computer: native devices and the 26 BASIC registers are shared across VM instances; concurrent execution is not supported. The host owns the program buffer and must keep it alive.

## The fifteen instructions

| Opcode | Native function | BASIC |
|---|---|---|
| 0x0001 | msg | PRINT "Hello World!" |
| 0x0002 | ticks | T = TICKS() |
| 0x0003 | key_is_down | K = KEY DOWN(A) |
| 0x0004 | key_is_up | K = KEY UP(B) |
| 0x0005 | mouse_is_down | M = MOUSE DOWN() |
| 0x0006 | mouse_get_x | X = MOUSE X() |
| 0x0007 | mouse_get_y | Y = MOUSE Y() |
| 0x0008 | video_res_width | W = VIDEO WIDTH() |
| 0x0009 | video_res_height | H = VIDEO HEIGHT() |
| 0x000A | video_fb_size | S = VIDEO SIZE() |
| 0x000B | video_fb_ptr | P = VIDEO BUFFER() |
| 0x000C | gfx_clear | GFX CLEAR WHITE |
| 0x000D | gfx_draw_square | GFX RECT 1,2,4,3,GREEN |
| 0x000E | fast_rand16 | R = RANDOM() |
| 0x000F | fast_srand | RANDOM SEED 12345 |

See `doc/` for the individual contracts, exact bytecode and expected results. Opcode zero is reserved. The 16-bit space allows future system and processor instructions; no extra opcodes are implemented in this milestone.

## Native and host contracts

The native interface retains the original fifteen function signatures, key masks, color constants, 800x480 display and LCG random generator. The framebuffer is RGBA8888 (1,536,000 bytes), initially zero. Both drawing routines use 0xRRGGBBAA consistently and clip rectangles without 16-bit coordinate wrap. `mouse_is_down()` preserves the original 0x80/0 behavior. The native pointer is usable from C/C++; portable bytecode receives logical framebuffer handle 1 instead, without a dereference facility. The timer advances only when the host calls `c_incr_timer()`. Keyboard and mouse are driven by `c_set_keymap()` and `c_set_mouseclick()`. CLI `msg()` writes a line to stdout. No platform calls are encoded as extra opcodes.

## Bytecode contract (v1)

All instructions start with an unsigned 16-bit little-endian opcode. Numeric values are unsigned 32-bit. No header or END instruction: the supplied program length defines EOF. Encoding is independent of native endianness and pointer size.

* **Operand:** tag `00` + UINT32 LE literal; or tag `01` + UINT8 register index (0..25 for A..Z).
* **Destination:** UINT8 register index 0..25, or `FF` to print the unsigned decimal result followed by LF.
* **Query** (0002..000B, 000E): opcode, destination, then operands if required (KEY DOWN/UP take one mask).
* **PRINT:** opcode, tag `00` + UINT16 LE UTF-8 byte length + exact non-NUL UTF-8 bytes; or tag `01` + numeric operand. No terminating NUL on wire.
* **GFX CLEAR / RANDOM SEED:** opcode followed by one operand.
* **GFX RECT:** opcode followed by five operands (x,y,w,h,color).

Example `PRINT "Hello World!"`:

```text
01 00 00 0C 00 48 65 6C 6C 6F 20 57 6F 72 6C 64 21
```

Example `T = TICKS()` then `PRINT T`:

```text
02 00 13
01 00 01 01 13
```

The compiler accepts optional numeric line labels, blank lines, case-insensitive keywords, CRLF, UTF-8 BOM, doubled quotes, decimal and 0x-prefixed literals, named colors and keys. Labels are ignored; execution is in file order. Query expressions can be assigned to single-letter registers or printed directly (with optional PRINT keyword). Numeric PRINT and drawing/seed arguments accept a literal, constant or register. In key arguments only, A/B are button aliases, and LEFT/RIGHT/UP/DOWN/SELECT/START are aliases; use explicit KEY_* names elsewhere. No general assignment, arithmetic, loops or IF/GOTO yet.

## Source tree

```text
src/
    native_interface.h / native_interface.cpp
    host_interface.h
    vm.h / vm.cpp
    basic_compiler.h / basic_compiler.cpp
    bytecode.h
    main.cpp
doc/                 One specification per opcode
test/                One .BAS, .out, .hex per opcode
    test.sh
    native_test.cpp / native_test.sh
examples/HELLO_GRAPHICS.BAS
build.sh
```

## Build and test

In a-Shell on iPad (Clang / WASM runner):

```sh
sh build.sh
wasm .build/raith.wasm --fixture test/0x0003_KEY_DOWN.BAS
```

On Linux:

```sh
VM_NATIVE=1 sh build.sh
.build/raith --fixture test/0x0003_KEY_DOWN.BAS
```

The C++17 implementation uses libc only, no STL/exceptions/RTTI. `sh build.sh --build-only` skips testing; `sh test/test.sh` runs the suite independently. For native Linux prefix commands with `VM_NATIVE=1`.

For the additional native API and processor lifecycle checks, run `VM_NATIVE=1 sh test/native_test.sh` on Linux (or `sh test/native_test.sh` in a-Shell). The example `examples/HELLO_GRAPHICS.BAS` draws a blue square at the host-supplied pointer position on a white framebuffer.

The CLI supports `--compile file.BAS file.bin`, `--bytecode file.bin`, `--hex file.BAS` and direct execution of BASIC. `--fixture` sets timer=1234, KEY_A pressed, mouse down at (123,234). `--hash` prints the 32-bit FNV-1a hash of the complete framebuffer as eight uppercase hex digits after execution. Each test starts a new process. The regression script compares independently specified bytecode, direct BASIC results and binary execution results. Graphics tests compare framebuffer hashes; native tests also check every pixel and clipping. File comparison avoids capturing WASM output through pipelines or subshells.

The CLI accepts at most 1 MiB source and bytecode. Invalid syntax, operand tags, register indices, opcode identifiers, truncated operands and out-of-range key/rectangle arguments fail rather than wrapping. The 15 checked-in examples are the acceptance tests for the first system-instruction milestone, not proof of a complete BASIC game language.

## Development rule

Specify an instruction, declare its native API and 16-bit opcode, implement it, compile an example, verify expected bytecode and observable behavior, run all regression tests, then freeze the contract. The next steps are a portable processor instruction set for arithmetic/control flow and a real interactive host, so games can be implemented entirely in BASIC without changing the existing system operations.
