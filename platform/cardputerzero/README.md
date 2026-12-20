# CardputerZero Native Backend

This directory contains the standalone CardputerZero M8 client backend. It
uses the M8 remote-display protocol directly and does not link the upstream
SDL3 m8c application.

## Build and Test

From the repository root:

```sh
cmake -S platform/cardputerzero \
  -B build/cardputerzero-prep \
  -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug

cmake --build build/cardputerzero-prep

ctest --test-dir build/cardputerzero-prep --output-on-failure
```

## Offscreen Probe

```sh
./build/cardputerzero-prep/m8c_cp0_offscreen_probe
./build/cardputerzero-prep/m8c_cp0_offscreen_probe frame.rgb565
```

The output frame is 320x240 RGB565 and is exactly 153,600 bytes.

## HUD Probe

```sh
./build/cardputerzero-prep/m8c_cp0_hud_probe hud.ppm
```

The output is a 320x170 PPM preview of the built-in M8CZ status screen.

## Hardware Bring-Up Probe

On CardputerZero with the TermZero display module installed:

```sh
./build/cardputerzero-prep/m8c_cp0_ili9341_probe \
  --spidev /dev/spidev0.1 \
  --speed 20000000 \
  --dc 22 \
  --rst 14 \
  --backlight 15
```

Add `--enable-hat-power` when the `ext_5v_out` brightness control is available.
The probe displays red, green, blue, white, black, and a checkerboard.

## Internal Display Probe

On CardputerZero:

```sh
./build/cardputerzero-prep/m8c_cp0_internal_hud_probe /dev/fb0
```

The probe requires a 320x170 16-bit or 32-bit framebuffer. It temporarily owns
the display, so run it directly rather than alongside a drawing APPLaunch page.

## Device Doctor

```sh
./build/cardputerzero-aarch64/m8c_cp0_doctor
```

The doctor checks the Teensy serial path, SPI device, GPIO device, keyboard,
HAT power state, framebuffer presence, thermal sensor, memory, and APPLaunch.

## Stream Replay

Without arguments, the replay tool processes a built-in M8 command sample:

```sh
./build/cardputerzero-prep/m8c_cp0_stream_replay
```

The file input format is a sequence of little-endian 16-bit packet lengths
followed by the packet bytes. It is a host-side test format, not the final SLIP
wire format.
