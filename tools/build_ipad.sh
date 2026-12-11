#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
out=.pio/build/ipad
mkdir -p "$out"

# a-Shell executes clang directly, just as the previous iPad builds did.
# No PlatformIO, no Python subprocess and no downloaded dependencies.
compile() {
    "${CLANG:-clang}" --target=wasm32 -std=c11 -O2 -ffreestanding -nostdlib -Iinclude \
        -Wl,--no-entry -Wl,--export=atum_boot -Wl,--export=atum_memory \
        -Wl,--export=atum_bitmap -Wl,--export-memory -Wl,--strip-all "$@"
}

echo "[1/5] SPARK"
compile src/spark.c src/flame.c tools/wasm_flame.c \
    -Wl,--export=atum_flame -Wl,--export=atum_flame_ram -o "$out/spark.wasm"

echo "[2/5] FLAME"
compile src/spark.c tools/flame_hd.c \
    -Wl,--export=atum_flame_copy -Wl,--export=__heap_base -o "$out/flame.wasm"

echo "[3/5] Binary transfer"
compile src/spark.c src/transfer.c \
    -Wl,--export=atum_receive -Wl,--export=atum_checksum \
    -Wl,--export=__heap_base -o "$out/transfer.wasm"

echo "[4/5] BURNER"
sh tools/build_wasm_burner.sh "$out"
echo "[5/5] Browser application"
python3 tools/render_ipad.py

if [ "${ATUM_NO_OPEN:-0}" = 1 ]; then
    echo "Build complete: $out"
    exit 0
fi

echo "ATUM: http://localhost:8080"
echo "Open in Safari or Chrome. Keep a-Shell running; Ctrl+C stops the server."
exec python3 -m http.server 8080 --bind 127.0.0.1 --directory "$out"
