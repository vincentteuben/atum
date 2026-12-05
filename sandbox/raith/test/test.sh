#!/bin/sh
set -eu
if [ ! -f src/vm.cpp ]; then cd ..; fi
mkdir -p .build
if [ "${1:-}" != --no-build ]; then sh build.sh --build-only; fi

# Redirect the executable directly, not a shell function (a-Shell).
for example in test/0x*.BAS; do
    stem=${example%.BAS}
    printf 'TEST: %s\n' "$example"
    if [ "${VM_NATIVE:-0}" = 1 ]; then
        .build/raith --hex "$example" > .build/actual.hex
        .build/raith --compile "$example" .build/program.bin
        case "$stem" in
            *GFX_*) .build/raith --fixture --hash "$example" > .build/actual.out; .build/raith --fixture --hash --bytecode .build/program.bin > .build/binary.out ;;
            *) .build/raith --fixture "$example" > .build/actual.out; .build/raith --fixture --bytecode .build/program.bin > .build/binary.out ;;
        esac
    else
        wasm .build/raith.wasm --hex "$example" > .build/actual.hex
        wasm .build/raith.wasm --compile "$example" .build/program.bin
        case "$stem" in
            *GFX_*) wasm .build/raith.wasm --fixture --hash "$example" > .build/actual.out; wasm .build/raith.wasm --fixture --hash --bytecode .build/program.bin > .build/binary.out ;;
            *) wasm .build/raith.wasm --fixture "$example" > .build/actual.out; wasm .build/raith.wasm --fixture --bytecode .build/program.bin > .build/binary.out ;;
        esac
    fi
    diff "$stem.hex" .build/actual.hex
    diff "$stem.out" .build/actual.out
    diff "$stem.out" .build/binary.out
    printf 'PASS: %s\n' "$example"
done
printf 'All 15 opcode tests passed.\n'
