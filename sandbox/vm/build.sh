#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p .build
clang++ -std=c++17 -O2 -Wall -Wextra vm.cpp -o .build/vm.wasm
if [ "$#" -eq 0 ]; then
    set -- examples/0x0001_PRINT.BAS
fi
wasm .build/vm.wasm "$@"
