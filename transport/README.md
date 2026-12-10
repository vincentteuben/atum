# ATUM Stage 1.1 — Transport Lab

Test one size and one mode per fresh conversation. The checked-in fixtures are genuine WASM modules: exact Stage 0 bytes followed by a custom section filled with deterministic, high-entropy bytes. The browser compiles the **received** module, not a locally reconstructed replacement. The deterministic generator is used as an exact-byte oracle, and separately as a local execution control. These are synthetic data, not RAITH binaries.

Sizes: 67, 128, 256, 512, 1024, 2048, 4096, 8192, 16384, 31752, 32768, 57806, 65536 bytes. 31,752 bytes matches the unencoded RAITH gzip size; 57,806 matches RAITH WASM size. Base64 sizes are in manifest.json. Chunked uses indexed 1,024-character blocks in one application, with the same total payload as inline. It is not a way around host limits.

Read [lab.html](lab.html), [manifest.json](manifest.json), [fixtures](fixtures/) and choose the matching file. The template tokens must be replaced with the exact fixture, catalog, stage-0 bytes, selection and logo. Never locally regenerate a fixture and claim transport. If exact handoff is not supported, report PAYLOAD NOT ATTACHED without a PASS; no hidden network, storage or alternate renderer. A local-control test is explicitly not transport.

Ready-made examples: [1 KiB inline](../demo/lab-1024-inline.html), [4 KiB inline](../demo/lab-4096-inline.html), [4 KiB chunked](../demo/lab-4096-chunked.html), [64 KiB local control](../demo/lab-65536-local-control.html). Reproduce all with node tools/render-transport.mjs and node test/transport.test.mjs. CI simulates the button with real WASM execution in Node, not an actual Android/LLM host.

## Observations

| Host | Test | Outcome |
|---|---|---|
| ChatGPT Android, fresh chat, 2026-12-10 | Historical Stage 0, 69 B | Screenshot reports PASS, 0x1337 |
| Same host | Stage 1 HTTPS | Stage 0 PASS; TypeError: Failed to fetch |
| Same host | Stage 1 inline, 42,336 Base64 chars | Stage 0 PASS; PAYLOAD NOT ATTACHED, no RAITH execution |
| Same host | Stage 1.1 | Pending |

The screenshots demonstrate failures for those attempts, not universal host limits. HTTPS root cause is not established. Start with 1 KiB inline, then 4 KiB, then increase/bisect. Repeat successful and failed sizes in fresh chats. Compare chunked at the same size, and test local-control independently. Record platform, size, mode, exact log, and whether the fixture was actually attached. A missing payload differs from corruption, compilation failure and execution failure.

## ATUM rename and installed-runtime compatibility

ATUM is the successor to KHEPRA (source revision 00625987a551027c4c3da5461b81c23d32a62a82). The canonical database is ATUM_BOOT / modules and the new 67-byte Stage 0 exports atum_boot(). The managed launcher reads the canonical records first, then only missing records from the same accessible legacy KHEPRA_BOOT / modules database. It recognizes the exact historical 69-byte khepra_boot() module by length and FNV-1a, calls that legacy export, and still requires 0x1337. RAITH bytes and manifest are unchanged. No writes or migration during normal boot, and no cross-origin or host-boundary access. New installations write ATUM_BOOT. Prior iPad acceptance (19 ms, full crown) was measured before the rename; ATUM itself needs fresh-host acceptance.
