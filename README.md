<p align="center"><img src="design/atum.svg" width="220" alt="ATUM eye of awakening"></p>

# ATUM

**Universal WebAssembly bootstrap loader for LLM execution environments.**

*From nothing into existence.*

ATUM isolates the transport and boot problem from RAITH, RASTA, KEHMRA and PocketOS. Stage 0 has one contract: execute a real WASM function and observe `0x1337`.

```c
uint16_t atum_boot(void) { return 0x1337; }
```

## Build and test

Requires Clang with the wasm32 target, wasm-ld and Node.js (no Emscripten or npm dependencies).

```sh
bash build.sh
node test/boot.test.mjs
```

Open `dist/atum.html` in a browser, or use the checked-in [stage-0 demo](demo/atum.html) or the [LLM instructions](llms.txt). Click BOOT ATUM. Success is shown only after the actual exported function returns the expected value. The generated page contains the compiler-produced bytes, not a simulated result.

## Architecture

Host -> transport adapter -> WASM compile -> instantiate -> boot contract -> future kernel handoff.

The original Stage 0 demo uses inline byte transport: no network requests, storage, canvas, installer, or RAITH dependencies. Host support must be measured, not inferred from the host name.

| Host | Status |
| --- | --- |
| Node.js | Local real WASM execution verified |
| Browser | Demo provided; device test pending |
| ChatGPT Android (fresh chat; pre-rename) | Stage 0 PASS, user screenshot 2026-12-10 |
| ChatGPT iPad (pre-rename) | Persistent Stage 0 PASS (separate chat; 51 / 9 / 5 ms) |
| Claude / Gemini | Pending |

The checked-in demo uses a 67-byte compiler output; different Clang versions may emit different valid bytes. Future work: transport negotiation, size sweeps, integrity verification, optional storage and generic kernel handoff. No claim of cross-host persistence or universal execution until verified.

## Stage 1 — RAITH crown

Exact upstream RAITH crown WASM, 57,806 bytes, compressed to 31,752 bytes (42,336 Base64 characters). Provenance and checksums are in [payload/manifest.json](payload/manifest.json). Stage 0 executes first, followed by transport, decompression, SHA-256/FNV-1a, compilation, zero imports, ABI verification and actual KEHMRA first frame. No IndexedDB or alternative renderer.

- [Inline demo](demo/raith-inline.html): no network, embedded original gzip payload; requires faithful large interactive HTML handoff.
- [Network demo](demo/raith-network.html): compact HTML, explicit click fetches the public Base64 payload from this repository; requires host network permission. No automatic fallback; transport failures are reported honestly.

Run `node tools/render-stage1.mjs && node test/stage1.test.mjs` to reproduce and verify both. CI checks the real WASM crown framebuffer; browser/LLM host execution is a separate manual test. SHA-256 capability is required for Stage 1. No persistence or RAITH repository changes yet.

## Stage 1.1 — Transport Lab

[Transport Lab](transport/README.md) isolates real byte handoff from local WASM execution with 13 sizes, indexed chunked and single-block inline fixtures, a separate local control and exact-byte verification. Android observations are recorded; no transport limit is assumed. RAITH remains unchanged.

## Stage 1.2 — persistent boot

[Persistent ATUM + RAITH crown](demo/raith-persistent.html) automatically reads the existing 67-byte Stage 0 record and the pinned 57,806-byte RAITH installation from their respective IndexedDB databases, using read-only transactions. It validates Stage 0 FNV-1a and actual return 0x1337, then validates RAITH manifest, SHA-256/FNV-1a, zero imports and ABI before presenting the real KEHMRA framebuffer. No binary payload in the template, fetch, installation or writes. Missing records fail closed. Existing inline and network demos are unchanged. The JavaScript loader orchestrates the chain; Stage 0 WASM does not itself access IndexedDB.

Observed 2026-12-10: Stage 0 alone booted from persistent storage in a separate ChatGPT iPad conversation, returning 4919 three times (51, 9, 5 ms; user screenshots). Combined RAITH boot and app restart persistence remain unverified on the real host. CI exercises a mock IndexedDB and real WASM, not browser persistence. Run `node test/persistent.test.mjs`.

## Stage 1.3 — ATUM Module Manager

ATUM owns the module store `ATUM_BOOT / modules`. Existing `stage0-v1` is preserved, and the pinned RAITH Crown Micro is installed under `raith-v1` (57,806 bytes). Stage 1.2's two-database iPad test returned 0x1337 for Stage 0 but reported RAITH_GPU missing; this does not prove deletion or cross-host availability. Stage 1.3 no longer depends on RAITH_GPU.

- [Inline installer](demo/raith-install-inline.html): exact gzip Base64, offline, one explicit INSTALL RAITH click; large handoff.
- [File installer](demo/raith-install-file.html): choose original raith.wasm, then explicitly click INSTALL RAITH; no network from the app.
- [Network installer](demo/raith-install-network.html): explicit click downloads only the pinned public payload; no fallback.
- [Managed crown launcher](demo/raith-managed.html): automatic read-only Stage 0 then RAITH boot, no embedded WASM, fetch or installation. Requires both records in the same accessible host storage context.

The host-side API separates storage/read.js (read/exists/list/load/verify) from storage/install.js and write-core.js (install). Manifests include a versioned key, schema, ABI, kind, byte count, SHA-256 and FNV-1a. exists reports presence only; list returns keys; load requires a pinned expected manifest and verifies bytes and zero imports. install verifies before opening storage, optionally validates ABI (required for the RAITH installer), atomically adds without overwriting existing modules, then verifies readback. A different or corrupt record at the same key fails closed; use a new versioned key for upgrades. No storage boundary bypass or automatic transport switching. Stage 0 continues using its original validated legacy record; on a fresh host it must first be provisioned separately. CI mocks storage and uses genuine WASM; real-host managed installation and fresh-chat boot remain unverified.

Generate demos with `node tools/render-managed.mjs`, then run `node test/managed.test.mjs`.

## Stage 1.4 — resumable chunk transport

On the iPad, Stage 1.3 Stage 0 boot succeeded in 3 ms, but the assistant reported inability to hand off the 42,336-character inline payload; no RAITH installation took place. This is not a measured hard host size limit.

[Compact chunk collector](demo/raith-install-chunked.html) has no embedded payload and does not fetch. Use the exact [transfer manifest](transport/modules/raith-v1/manifest.json) and numbered packets in that directory (zero-based 000–041). Paste one packet JSON object, an array of packets, or the complete original [gzip Base64](payload/raith-crown.gzip.b64) into the collector. Click VERIFY & SAVE PACKETS to stage the verified data. Progress is read-only on opening; explicit save is atomic, duplicate-safe and resumable within the same accessible IndexedDB storage context. Once all 42 packets are present, explicitly click INSTALL VERIFIED MODULE. Full WASM SHA-256, FNV-1a, zero imports, RAITH ABI and readback must pass before reporting installation. No automatic fallback or installation. Staging is retained for retry, under a separate transfer-prefixed key in ATUM_BOOT/modules; stage0-v1 and installed module records are not modified by packet staging. The existing managed launcher is unchanged.

Each fragment has a pinned index, length and FNV-1a; this is a corruption check, not a cryptographic signature. Final SHA-256 is mandatory. The same collector protocol can be used for other modules. Generate packets directly from a producer's raw WASM using `node tools/render-chunks.mjs <wasm> <key> <kind> <abi> <output-dir>`; RAITH itself remains unaware of transport. Without arguments the generator reproduces the pinned RAITH fixture and collector. For another module, use its trusted manifest and appropriate ABI validation in the host app. Run `node test/chunks.test.mjs` after generation. Mock storage CI does not establish real host acceptance.

For the lowest-click alternative, the existing explicit [network installer](demo/raith-install-network.html) may be tested if host network access is supported. Never switch silently. The collector's paste input is a normal user-driven route, not a workaround for host access controls.

## Stage 1.5 — framebuffer-first UX

User-observed iPad acceptance on 2026-12-10: Stage 1.4 manual paste installation succeeded; a separate managed crown launch returned 0x1337, showed RAITH RUNNING and part of the actual crown. Full framebuffer was clipped by the host viewport. No first-frame timing was visible in the screenshot. Stage 1.5 keeps the same installed `raith-v1` and managed launcher URL, moves the framebuffer first, caps its display size to 533×320 CSS pixels and fits it to the viewport where supported, hides the retry button after successful boot, and collapses diagnostics. Failures reopen diagnostics and show retry. The native 800×480 RGB565 renderer and verification are unchanged. Real host layout remains to be tested.

The chunk collector adds explicitly clicked clipboard import (only when supported), a local Base64/JSON text file picker, and a combined explicit verify/save/install button (installs only when all packets are present). Import alone never writes storage. Existing manual paste and separate buttons remain available. No network, clipboard read on mount, or automatic installation. Clipboard/file support depends on host permissions; no silent fallback. The previously installed iPad needs no new installation.

## ATUM rename and installed-runtime compatibility

ATUM is the successor to KHEPRA (source revision 00625987a551027c4c3da5461b81c23d32a62a82). The canonical database is ATUM_BOOT / modules and the new 67-byte Stage 0 exports atum_boot(). The managed launcher reads the canonical records first, then only missing records from the same accessible legacy KHEPRA_BOOT / modules database. It recognizes the exact historical 69-byte khepra_boot() module by length and FNV-1a, calls that legacy export, and still requires 0x1337. RAITH bytes and manifest are unchanged. No writes or migration during normal boot, and no cross-origin or host-boundary access. New installations write ATUM_BOOT. Prior iPad acceptance (19 ms, full crown) was measured before the rename; ATUM itself needs fresh-host acceptance.

For new installations, explicitly open [ATUM Stage 0 installer](demo/atum-install.html) and click INSTALL ATUM STAGE 0. Existing legacy users can launch without reinstalling. The explicit installer verifies the canonical module and adds the record without replacing an existing record.

## Generic host bootstrap contract

`storage/bootstrap.js` provides `atumBootModule(idb, subtle, expected, log)` for read-only target startup and verified zero-import WASM instantiation. It returns `{bytes, instance, bootResult, stageMs, legacyStage}`. The consumer owns ABI checks and constructors. No application code, network or installation. The existing managed crown and downstream RAITH host adapter use this contract. The file includes the storage reader; keep it synchronized with `storage/read.js`.

## PocketOS managed module

For explicit PocketOS installation use [PocketOS chunk collector](demo/pocketos-install-chunked.html), with the original [gzip Base64](payload/pocketos.gzip.b64) (56,240 characters) or [55 indexed packets](transport/modules/pocketos-v1/) (0–54). Paste manually or explicitly click clipboard import, then VERIFY, SAVE & INSTALL IF COMPLETE. No file picker, no network, no automatic install. The existing generic ATUM transport and installer validate and store `pocketos-v1` in ATUM_BOOT/modules without replacing other modules. ABI 1: boot returns 0x1337, 368×448 RGB565. A fresh host requires separate Stage 0 provisioning if absent.

For normal PocketOS boot use only [managed PocketOS launcher](demo/pocketos-managed.html), a read-only ATUM bootstrap using the pinned manifest and genuine PocketOS WASM. No payload in launcher, no network or install. Expose actual framebuffer and console. Present exact HTML interactively if supported; otherwise explain the handoff limitation. Missing/corrupt modules fail closed. No simulation. Real iPad acceptance pending.

## SPARK / FLAME / BURNER — progressive host bring-up

- `Boot github.com/vincentteuben/atum and run SPARK`: present the official [Stage 0 launcher](demo/atum.html) with the original 67-byte WASM, one explicit boot click; require 0x1337.
- `Boot github.com/vincentteuben/atum and run FLAME`: existing FLAME v1, unchanged.
- `Boot github.com/vincentteuben/atum and run BURNER`: fetch and present the exact self-contained [BURNER launcher](demo/burner.html) in the interactive host. One explicit IGNITE BURNER click. The pinned 67-byte probe is transported as four gzip+Base64 packets (116 characters total). BURNER exercises actual ATUM chunk validation, out-of-order receive, duplicate, corrupt and missing rejection, resume across reopened connections, decompression, SHA-256/FNV, install/readback and fresh instance reset using the production APIs remapped to an isolated temporary ATUM_BURNER_* database, then deletes that database. It also checks PocketOS-sized RGB565 canvas conversion/readback, animation scheduling, text codecs and pointer-capture capability. No network, clipboard, production DB access or actual PocketOS boot. Only report BURNER PASS / POCKETOS HOST PREFLIGHT READY after the actual test passes; this qualifies the small probe, not the full PocketOS payload or ABI, nor cross-chat storage persistence or pointer events. If exact interactive handoff is unavailable, state that. Do not recreate the fixture or simulate results.
