#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
out="$1"
mkdir -p "$out"
"${CLANGXX:-clang++}" --target=wasm32 -std=c++11 -O2 -ffreestanding -fno-exceptions -fno-rtti -nostdlib -Iinclude \
    tools/wasm_burner.cpp -Wl,--no-entry -Wl,--export-memory -Wl,--strip-all \
    -Wl,--export=burner_tx -Wl,--export=burner_rx -Wl,--export=burner_capacity \
    -Wl,--export=burner_write -Wl,--export=burner_read -Wl,--export=burner_boot \
    -Wl,--export=burner_result -o "$out/burner.wasm"
"${CLANG:-clang}" --target=wasm32 -std=c11 -O2 -ffreestanding -nostdlib kernel/hello.c \
    -Wl,--no-entry -Wl,--export=kernel -Wl,--strip-all -o "$out/kernel.wasm"
python3 tools/pack_image.py 4 "$out/kernel.wasm" "$out/kernel.img"
python3 tools/render_burner.py "$out"
