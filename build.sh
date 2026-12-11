#!/bin/sh
set -eu

cd "$(dirname "$0")"
case "${1:-$(uname -s)}" in
    Linux|ubuntu) target=ubuntu ;;
    MINGW*|MSYS*|CYGWIN*|windows) target=windows ;;
    Darwin|iOS|iPadOS|ipad) target=ipad ;;
    null|llm) target=$1 ;;
    *) echo "Unknown host. Use: sh build.sh [null|ubuntu|windows|ipad|llm]" >&2; exit 1 ;;
esac

if [ "$target" = ipad ]; then
    exec sh tools/build_ipad.sh
fi

pio run -e "$target"

case "$target" in
    ubuntu)
        image="$PWD/.pio/build/ubuntu/flame.ppm"
        rm -f "$image"
        .pio/build/ubuntu/program design/flame_logo_512x512_RGB565.bin "$image" --burner
        if [ "${ATUM_NO_OPEN:-0}" != 1 ] && [ -n "${DISPLAY:-}${WAYLAND_DISPLAY:-}" ]; then
            xdg-open "$image"
        else
            echo "FLAME: $image"
        fi
        ;;
    null) exec ".pio/build/null/program" ;;
    windows)
        image="$PWD/.pio/build/windows/flame.bmp"
        rm -f "$image"
        .pio/build/windows/program.exe design/flame_logo_512x512_RGB565.bin "$image" --burner .pio/build/windows/bootloader.nv .pio/build/windows/kernel.img
        if [ "${ATUM_NO_OPEN:-0}" != 1 ]; then
            cmd.exe //c start "" "$(cygpath -w "$image")"
        else
            echo "FLAME: $image"
        fi
        ;;
    llm) echo "Open .pio/build/$target/spark.html or transfer.html in the target host." ;;
esac
