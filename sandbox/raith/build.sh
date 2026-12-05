#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p .build
if [ "${VM_NATIVE:-0}" = 1 ]; then binary=.build/raith; else binary=.build/raith.wasm; fi
printf 'Building RAITH...\n'
clang -std=c++17 -O2 -Wall -Wextra -fno-exceptions -fno-rtti -nostdlib++ src/main.cpp src/vm.cpp src/basic_compiler.cpp src/native_interface.cpp -lc -o "$binary"
if [ "${1:-}" = --build-only ]; then exit 0; fi
sh test/test.sh --no-build
