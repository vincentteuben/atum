#!/bin/sh
set -eu
if [ ! -f src/vm.cpp ]; then cd ..; fi
mkdir -p .build
if [ "${VM_NATIVE:-0}" = 1 ]; then binary=.build/native_test; else binary=.build/native_test.wasm; fi
clang -std=c++17 -O2 -Wall -Wextra -fno-exceptions -fno-rtti -nostdlib++ -I src test/native_test.cpp src/vm.cpp src/native_interface.cpp -lc -o "$binary"
if [ "${VM_NATIVE:-0}" = 1 ]; then "$binary"; else wasm "$binary"; fi
printf 'Native interface and VM lifecycle: PASS\n'
