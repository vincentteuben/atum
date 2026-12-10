#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p dist
"${CC:-clang}" --target=wasm32 -Oz -nostdlib -Wl,--no-entry -Wl,--export=atum_boot -Wl,--strip-all -o dist/atum.wasm src/kernel.c
node tools/render.mjs dist/atum.wasm dist/atum.html
