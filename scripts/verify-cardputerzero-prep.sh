#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
APP_DIR=$(CDPATH= cd -- "$SCRIPT_DIR/.." && pwd)
ROOT_DIR=$(CDPATH= cd -- "$APP_DIR/../.." && pwd)
BUILD_DIR=${M8C_CP0_BUILD_DIR:-"$APP_DIR/build/cardputerzero-prep"}

if [[ -x "$ROOT_DIR/scripts/cz-env" ]]; then
    run_env=("$ROOT_DIR/scripts/cz-env")
else
    run_env=()
fi

printf 'Building CardputerZero preparation code...\n'
"${run_env[@]}" cmake \
    -S "$APP_DIR/platform/cardputerzero" \
    -B "$BUILD_DIR" \
    -G Ninja \
    -DCMAKE_BUILD_TYPE=Debug
"${run_env[@]}" cmake --build "$BUILD_DIR"
"${run_env[@]}" ctest \
    --test-dir "$BUILD_DIR" \
    --output-on-failure

tmp_dir=$(mktemp -d /tmp/m8c-cp0-verify.XXXXXX)
trap 'rm -rf "$tmp_dir"' EXIT

"$BUILD_DIR/m8c_cp0_offscreen_probe" "$tmp_dir/frame.rgb565" >/dev/null
frame_size=$(stat -c '%s' "$tmp_dir/frame.rgb565")
if [[ "$frame_size" != "153600" ]]; then
    printf 'unexpected RGB565 frame size: %s\n' "$frame_size" >&2
    exit 1
fi

aarch64_dir="$tmp_dir/aarch64"
mkdir -p "$aarch64_dir"
for source in "$APP_DIR"/platform/cardputerzero/src/*.c \
              "$APP_DIR"/tools/m8c_cp0_ili9341_probe.c \
              "$APP_DIR"/tools/m8c_cp0_live_probe.c \
              "$APP_DIR"/tools/m8c_cp0_internal_hud_probe.c \
              "$APP_DIR"/tools/m8c_cp0_hud_probe.c \
              "$APP_DIR"/tools/m8c_cp0_stream_replay.c; do
    object="$aarch64_dir/$(basename "${source%.c}").o"
    "${run_env[@]}" aarch64-linux-gnu-gcc \
        -std=c11 \
        -D_DEFAULT_SOURCE \
        -Wall \
        -Wextra \
        -Wpedantic \
        -Werror \
        -I"$APP_DIR/platform/cardputerzero/include" \
        -c "$source" \
        -o "$object"
done

"$APP_DIR/scripts/build-cardputerzero-aarch64.sh"

sh -n "$APP_DIR/packaging/bin/run-m8c"
sh -n "$APP_DIR/packaging/bin/release-external-display"
sh -n "$APP_DIR/packaging/bin/restore-external-display"
"$APP_DIR/tests/cardputerzero/test_external_display_handoff.sh"
bash -n "$APP_DIR/scripts/collect-cardputerzero-info.sh"

APP_DIR="$APP_DIR" python3 - <<'PY'
import json
import os
import struct
from pathlib import Path

root = Path(os.environ["APP_DIR"])
manifest = json.loads((root / "app-builder.json").read_text(encoding="utf-8"))
assert manifest["package_name"] == "m8c-cardputerzero"
assert manifest["store"]["permissions"]["external_display"] is True

icon = root / manifest["store"]["icon"]
header = icon.read_bytes()[:24]
assert header[:8] == b"\x89PNG\r\n\x1a\n"
width, height = struct.unpack(">II", header[16:24])
assert width == 256 and height == 256, (width, height)

desktop = (
    root / "packaging/applications/m8c-cardputerzero.desktop"
).read_text(encoding="utf-8")
for expected in (
    "[Desktop Entry]",
    "Name=M8CZ",
    "Exec=bin/run-m8c",
    "Terminal=false",
    "Icon=share/images/m8cz.png",
):
    assert expected in desktop, expected

control = (root / "packaging/DEBIAN/control").read_text(encoding="utf-8")
for field in ("Package:", "Version:", "Architecture:", "Maintainer:"):
    assert field in control, field
PY

printf 'CardputerZero preparation and AArch64 source verification passed.\n'
