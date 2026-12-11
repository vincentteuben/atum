#!/bin/sh
set -eu

cd "$(dirname "$0")"
case "${1:-$(uname -s)}" in
    Linux|ubuntu) target=ubuntu ;;
    MINGW*|MSYS*|CYGWIN*|windows) target=windows ;;
    null|ipad|llm) target=$1 ;;
    *) echo "Unknown host. Use: sh build.sh [null|ubuntu|windows|ipad|llm]" >&2; exit 1 ;;
esac

pio run -e "$target"

case "$target" in
    ubuntu)
        image="$PWD/.pio/build/ubuntu/flame.ppm"
        rm -f "$image"
        .pio/build/ubuntu/program design/flame_logo_512x512_RGB565.bin "$image"
        if [ "${ATUM_NO_OPEN:-0}" != 1 ] && [ -n "${DISPLAY:-}${WAYLAND_DISPLAY:-}" ]; then
            xdg-open "$image"
        else
            echo "FLAME: $image"
        fi
        ;;
    null) exec ".pio/build/null/program" ;;
    windows) exec ".pio/build/$target/program.exe" ;;
    ipad|llm) echo "Open .pio/build/$target/spark.html or transfer.html in the target host." ;;
esac
