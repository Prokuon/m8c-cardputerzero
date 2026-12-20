#!/bin/sh
set -eu

APP_DIR=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
tmp_dir=$(mktemp -d /tmp/m8c-display-handoff.XXXXXX)
trap 'rm -rf "$tmp_dir"' EXIT

mkdir -p "$tmp_dir/bin" "$tmp_dir/app" "$tmp_dir/runtime"
device="$tmp_dir/spidev-test"
: > "$device"

printf '%s\n' '#!/bin/sh' 'exit 1' > "$tmp_dir/bin/fuser"
printf '%s\n' \
    '#!/bin/sh' \
    'printf "%s\n" "$*" >> "$SYSTEMCTL_LOG"' \
    'exit 0' > "$tmp_dir/bin/systemctl"
chmod 0755 "$tmp_dir/bin/fuser" "$tmp_dir/bin/systemctl"

printf 'service\tcardputer-display-mirror.service\n' > "$tmp_dir/state"
SYSTEMCTL_LOG="$tmp_dir/systemctl.log" \
PATH="$tmp_dir/bin:$PATH" \
    "$APP_DIR/packaging/bin/restore-external-display" \
    "$tmp_dir/state" "$device"
grep -Fqx -- '--user start cardputer-display-mirror.service' \
    "$tmp_dir/systemctl.log"

PATH="$tmp_dir/bin:$PATH" \
    "$APP_DIR/packaging/bin/release-external-display" \
    "$device" "$tmp_dir/empty-state"
test -f "$tmp_dir/empty-state"
test ! -s "$tmp_dir/empty-state"

install -m 0755 "$APP_DIR/packaging/bin/run-m8c" "$tmp_dir/app/run-m8c"
install -m 0755 \
    "$APP_DIR/packaging/bin/release-external-display" \
    "$tmp_dir/app/release-external-display"
install -m 0755 \
    "$APP_DIR/packaging/bin/restore-external-display" \
    "$tmp_dir/app/restore-external-display"
printf '%s\n' \
    '#!/bin/sh' \
    'printf "%s\n" "$*" > "$M8C_ARGS_LOG"' \
    'exit 7' > "$tmp_dir/app/m8c"
chmod 0755 "$tmp_dir/app/m8c"

set +e
XDG_RUNTIME_DIR="$tmp_dir/runtime" \
M8C_ARGS_LOG="$tmp_dir/m8c.args" \
PATH="$tmp_dir/bin:$PATH" \
    "$tmp_dir/app/run-m8c" --test-argument
status=$?
set -e

test "$status" -eq 7
grep -Fqx -- '--test-argument' "$tmp_dir/m8c.args"
printf 'external display handoff tests passed\n'
