#!/bin/sh
set -eu
if [ ! -f src/vm.cpp ]; then cd ..; fi
mkdir -p .build
if [ "${1:-}" != --no-build ]; then sh build.sh --build-only; fi
vm() {
    if [ "${VM_NATIVE:-0}" = 1 ]; then .build/raith "$@"; else wasm .build/raith.wasm "$@"; fi
}
for example in test/0x*.BAS; do
    stem=${example%.BAS}
    printf 'TEST: %s\n' "$example"
    vm --hex "$example" > .build/actual.hex
    diff "$stem.hex" .build/actual.hex
    vm --compile "$example" .build/program.bin
    case "$stem" in
        *GFX_*) vm --fixture --hash "$example" > .build/actual.out; vm --fixture --hash --bytecode .build/program.bin > .build/binary.out ;;
        *) vm --fixture "$example" > .build/actual.out; vm --fixture --bytecode .build/program.bin > .build/binary.out ;;
    esac
    diff "$stem.out" .build/actual.out
    diff "$stem.out" .build/binary.out
    printf 'PASS: %s\n' "$example"
done
printf 'All 15 opcode tests passed.\n'
