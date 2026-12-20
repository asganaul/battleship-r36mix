#!/usr/bin/env bash
# Run with bash tests/ps5/test_zlib_stage.sh after preparing the PS5 toolchain.
set -euo pipefail

ROOT="$(builtin cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
source "$ROOT/.toolchain/ps5/env.sh"
SPIKE="$ROOT/scripts/ps5/spike"
WORK="$(mktemp -d "$ROOT/.toolchain/ps5/test-zlib.XXXXXXXX")"
trap 'rm -rf -- "$WORK"' EXIT

# Given a warm toolchain and a fresh title directory
mkdir "$WORK/bin"
printf '%s\n' '#!/bin/sh' 'echo "Unexpected download: $1 $2" >&2' 'exit 1' > "$WORK/bin/wget"
chmod +x "$WORK/bin/wget"
cmake -S "$SPIKE" -B "$WORK/build" -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_TOOLCHAIN_FILE="$ROOT/cmake/toolchains/PS5.cmake"
cmake --build "$WORK/build" -j 2

# When packaging without access to the zlib server
PATH="$WORK/bin:$PATH" BUILD_JOBS=2 PS5_EXTRA_SDK_LIBS="libScePad.so libSceUserService.so libSceAudioOut.so" \
    bash "$ROOT/scripts/ps5/native-app-stage.sh" "$WORK/app" PPSA99264 "$WORK/build/spike.o" "$SPIKE/param.json"

# Then the pinned runtime is present in the staged title
builtin cd "$WORK/app/dist/PPSA99264/sce_module"
sha256sum --check --strict "$PS5_NATIVE_APP_TEMPLATE/runtime/libc.prx.sha256"
