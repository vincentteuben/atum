#!/bin/sh
set -eu

cd "$(dirname "$0")"
case "${1:-$(uname -s)}" in
    Linux|ubuntu) target=ubuntu ;;
    MINGW*|MSYS*|CYGWIN*|windows) target=windows ;;
    null|ipad|llm) target=$1 ;;
    *) echo "Unknown host. Use: sh build.sh [null|ubuntu|windows|ipad|llm]" >&2; exit 1 ;;
esac

exec pio run -e "$target"
