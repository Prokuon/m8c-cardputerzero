#!/usr/bin/env bash
set -u

section() {
    printf '\n[%s]\n' "$1"
}

run() {
    local command_name=$1
    shift
    if command -v "$command_name" >/dev/null 2>&1; then
        printf '$ %s %s\n' "$command_name" "$*"
        "$command_name" "$@" 2>&1 || printf '(exit %s)\n' "$?"
    else
        printf '$ %s %s\n(command not found)\n' "$command_name" "$*"
    fi
}

section "host"
run uname -a
run cat /etc/os-release
run id

section "cardputerzero identity"
if [[ -r /proc/cardputerzero_hw_id ]]; then
    cat /proc/cardputerzero_hw_id
else
    printf '/proc/cardputerzero_hw_id not available\n'
fi

section "framebuffers"
run cat /proc/fb
run ls -l /dev/fb0 /dev/fb1

section "DRM"
run ls -l /dev/dri

section "SPI"
run ls -l /dev/spidev0.0 /dev/spidev0.1 /dev/spidev1.0 /dev/spidev1.1

section "GPIO"
run gpioinfo
run ls -l /dev/gpiochip0 /dev/gpiochip1 /dev/gpiochip2
run cat /sys/kernel/debug/gpio
for pin in 5 7 9 10 11 22 23 26; do
    run pinctrl get "$pin"
done

section "HAT power"
run ls -l /sys/class/leds
for led in /sys/class/leds/ext_5v_out/brightness \
           /sys/class/leds/grove_5v_out/brightness; do
    if [[ -r "$led" ]]; then
        printf '%s: %s\n' "$led" "$(cat "$led")"
    else
        printf '%s not available\n' "$led"
    fi
done

section "input"
run ls -l /dev/input/by-path

section "USB"
run lsusb
if command -v lsusb >/dev/null 2>&1; then
    lsusb -t 2>&1 || true
fi

section "audio"
run arecord -l
run aplay -l

section "thermal"
run cat /sys/class/thermal/thermal_zone0/type
run cat /sys/class/thermal/thermal_zone0/temp

section "power"
if [[ -d /sys/class/power_supply ]]; then
    for supply in /sys/class/power_supply/*; do
        [[ -e "$supply" ]] || continue
        printf '%s\n' "$supply"
        for field in type online status capacity voltage_now current_now; do
            if [[ -r "$supply/$field" ]]; then
                printf '  %s: %s\n' "$field" "$(cat "$supply/$field")"
            fi
        done
    done
else
    printf '/sys/class/power_supply not available\n'
fi

section "APPLaunch"
run ls -ld /usr/share/APPLaunch
run ls -l /usr/share/APPLaunch/applications
run systemctl status APPLaunch.service --no-pager

section "groups and permissions"
run groups
run getfacl /dev/spidev0.0 /dev/spidev0.1 /dev/gpiochip0 /dev/fb0
