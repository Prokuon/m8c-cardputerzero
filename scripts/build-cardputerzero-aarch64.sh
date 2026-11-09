#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
APP_DIR=$(CDPATH= cd -- "$SCRIPT_DIR/.." && pwd)
ROOT_DIR=$(CDPATH= cd -- "$APP_DIR/../.." && pwd)
BUILD_DIR=${M8C_CP0_AARCH64_BUILD_DIR:-"$APP_DIR/build/cardputerzero-aarch64"}
SPECS_FILE="$BUILD_DIR/aarch64-linux-gnu.specs"

if [[ -x "$ROOT_DIR/scripts/cz-env" ]]; then
    run_env=("$ROOT_DIR/scripts/cz-env")
else
    run_env=()
fi

mkdir -p "$BUILD_DIR"
"${run_env[@]}" aarch64-linux-gnu-gcc -dumpspecs > "$SPECS_FILE"

"${run_env[@]}" cmake \
    -S "$APP_DIR/platform/cardputerzero" \
    -B "$BUILD_DIR" \
    -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_TOOLCHAIN_FILE="$APP_DIR/cmake/toolchains/aarch64-linux-gnu.cmake" \
    -DCMAKE_SKIP_RPATH=TRUE \
    -DCMAKE_C_FLAGS="-specs=$SPECS_FILE" \
    -DCMAKE_EXE_LINKER_FLAGS="-specs=$SPECS_FILE" \
    -DM8C_CP0_BUILD_SDL_PROBE=OFF

"${run_env[@]}" cmake --build "$BUILD_DIR"

file \
    "$BUILD_DIR/m8c_cp0_ili9341_probe" \
    "$BUILD_DIR/m8c_cp0_live_probe" \
    "$BUILD_DIR/m8c_cp0_internal_hud_probe" \
    "$BUILD_DIR/m8c_cp0_doctor" \
    "$BUILD_DIR/m8c_cp0_hud_probe" \
    "$BUILD_DIR/m8c_cp0_stream_replay"

if "${run_env[@]}" aarch64-linux-gnu-readelf -d \
        "$BUILD_DIR/m8c_cp0_doctor" | grep -Eq 'RPATH|RUNPATH'; then
    printf 'AArch64 executable contains a development host runtime path.\n' >&2
    exit 1
fi
