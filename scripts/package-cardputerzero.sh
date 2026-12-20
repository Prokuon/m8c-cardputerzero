#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
APP_DIR=$(CDPATH= cd -- "$SCRIPT_DIR/.." && pwd)
SKILL_DIR=${CARDPUTER_ZERO_SKILL_DIR:-"$HOME/.codex/skills/cardputer-zero-application"}
HELPER="$SKILL_DIR/scripts/make_applauncher_package.py"
VERSION=$("${SCRIPT_DIR}/manifest-version.py" "$APP_DIR/app-builder.json")
OUT_DIR="$APP_DIR/build/applauncher-package"
STAGE_DIR="$OUT_DIR/debian-m8c-cardputerzero"
DEB_PATH="$OUT_DIR/m8c-cardputerzero_${VERSION}-m5stack1_arm64.deb"

if [[ ! -f "$HELPER" ]]; then
    printf 'packaging helper not found: %s\n' "$HELPER" >&2
    exit 1
fi

python3 "$HELPER" \
    --app-name M8CZ \
    --package m8c-cardputerzero \
    --version "$VERSION" \
    --binary "$APP_DIR/build/cardputerzero-aarch64/m8c_cp0_live_probe" \
    --wrapper-name m8c \
    --icon "$APP_DIR/packaging/share/images/m8cz.png" \
    --maintainer 'Prokuon <52870372+Prokuon@users.noreply.github.com>' \
    --description 'M8CZ (M8C for CardputerZero): Dirtywave M8 Headless client with external display, HUD, audio, and automatic recovery.' \
    --out "$OUT_DIR"

install -m 0755 \
    "$APP_DIR/packaging/bin/run-m8c" \
    "$STAGE_DIR/usr/share/APPLaunch/bin/run-m8c"
install -m 0755 \
    "$APP_DIR/packaging/bin/release-external-display" \
    "$STAGE_DIR/usr/share/APPLaunch/bin/release-external-display"
install -m 0755 \
    "$APP_DIR/packaging/bin/restore-external-display" \
    "$STAGE_DIR/usr/share/APPLaunch/bin/restore-external-display"

desktop="$STAGE_DIR/usr/share/APPLaunch/applications/m8c-cardputerzero.desktop"
sed -i \
    's#^Exec=/usr/share/APPLaunch/bin/m8c$#Exec=/usr/share/APPLaunch/bin/run-m8c#' \
    "$desktop"

dpkg-deb --root-owner-group -b "$STAGE_DIR" "$DEB_PATH"
printf 'deb: %s\n' "$DEB_PATH"
