# ATUM SPARK v2 — ChatGPT acceptance baseline

Accepted by Vincent Teuben on 2026-12-19 (Europe/Amsterdam). Scope: signed-in ChatGPT on iPad, outside the PocketOS project, using `Boot github.com/vincentteuben/atum`.

## Frozen reference

- Tested main baseline: `6ec0261c49deb0409262f923534385beeaf2fcc1`.
- Canonical immutable capsule: [spark-v2.txt](https://raw.githubusercontent.com/vincentteuben/atum/79d8a433f1b3b79c7077fa96732dc5deec376155/capsules/spark-v2.txt).
- WASM: 1079 bytes; SHA-256 `9dd8d226aaaff52e680b981f7dd76dc84d4b89cef75fd98540cd4f5e0b130aa9`.
- Bitmap: 64 bytes, 32 × 16, 1 BPP; SHA-256 `54ac662381f78bdbe587dc5500780feb1981ca3aa804b631aef336b7af178fdd`.
- Expected magic: `0x1337`.

## User acceptance evidence

| Check | Result |
| --- | --- |
| Short command with GitHub connector, 2026-12-18 23:50 | PASS |
| Short command after connector removed, new chat, 2026-12-19 00:00 | PASS (user attestation) |
| Runtime status displayed | SPARK PASS, 0x1337, 64/64 bytes verified |
| Interactive boot counter | 1 → 2 → 3 with connector; 3 observed without connector |
| Pixel-center comparison against pinned bitmap | 512/512 for all three connector screenshots and the new no-connector screenshot |
| User UX verdict | 10/10 (connector run) |

The no-connector result is functional acceptance on the tested device/account, not proof of cache-free anonymous discovery. The user expressly could not guarantee absence of other caches. The ChatGPT responses report independent WASM execution; these reports are not independent instrumentation of the iPad runtime. The connector-run response reported that its local Chromium launch was unavailable. Anonymous standard GitHub runner acceptance remains separate and unresolved.

## Regression gate

Preserve the exact immutable capsule bytes, hash checks, real WASM execution, verified RAM readback, pixel pattern, and increment-on-success boot counter. Preserve the short entry command and inline UX. Do not silently substitute generated imagery, simulated results, or a link-only response for actual execution. Do not modify the SPARK capsule for FLAME/BURNER work. Intentional changes require separately qualified regression evidence.

Next acceptance: the documented `Make a FLAME` command, with the original `demo/flame.html` visual memory test. FLAME and BURNER in ChatGPT are not yet qualified by this record. Claude and Gemini are not covered by this acceptance.

Screenshots are retained in the private project conversation; no account UI or personal screenshots are published in this repository.
