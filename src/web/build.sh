#!/bin/sh
# Builds build/web/apollo2.wasm for the browser demo with clang's wasm32 target, no Emscripten: src/web/libc stands in
# for the C library, and the firmware's setjmp/longjmp uses wasm exception handling. Run from Git Bash.
set -e
cd "$(dirname "$0")/../.."
mkdir -p build/web
clang --target=wasm32 -std=c11 -O2 -ffreestanding -nostdlib -nostdlibinc -isystem src/web/libc -Isrc \
    -Wall -Wno-unused-variable -Wno-unused-but-set-variable \
    -mexception-handling -mllvm -wasm-enable-sjlj \
    -Wl,--no-entry -Wl,--strip-all -Wl,-z,stack-size=1048576 \
    -o build/web/apollo2.wasm \
    src/web/*.c src/web/libc/*.c src/board/*.c src/engine/*.c src/firmware/*.c src/firmware/data/*.c \
    src/synth/*.c src/orpheus/*.c src/render/*.c
ls -l build/web/apollo2.wasm
