# CardputerZero Device Baseline

Observed during release validation on 2026-12-20.

## System

- Hostname: `CardputerZero`
- Debian GNU/Linux 13.7 trixie
- Kernel: `6.18.39+rpt-rpi-v8`
- Architecture: AArch64
- `/proc/cardputerzero_hw_id`: `0x06`
- APPLaunch runs as a systemd user service under `prokyon`
- Installed package: `m8c-cardputerzero` `0.3.28`

## Built-In Display

- Framebuffer: `/dev/fb0`
- `/dev/fb_lcd` points to `/dev/fb0`
- Resolution: `320x170`
- Framebuffer format: 16-bit, 640-byte stride
- `/proc/fb` name: `panel-mipi-dbid`
- DRM card: `/dev/dri/card1`

M8CZ owns this framebuffer while active for the status HUD. APPLaunch resumes
the launcher after the app exits.

## External ILI9341 Display

- SPI device: `/dev/spidev0.1`
- SPI clock: 20 MHz
- MADCTL: `0xA8`
- GPIO chip: `/dev/gpiochip0`
- DC: G22
- RST: G14
- Backlight: G15
- Chip select: G7 / SPI0 CS1

The external 320x240 image, orientation, color, partial updates, and repeated
startup behavior were validated on the physical device.

`cardputer-display-mirror.service` is the normal idle owner of
`/dev/spidev0.1`. M8CZ records and stops that owner before drawing, then
restores it after exit.

## Pin-Connected Teensy

- USB `D+`: HAT_P0 / G26 through EXT USB4 mode
- USB `D-`: HAT_P1 / G23 through EXT USB4 mode
- USB device: Dirtywave M8, `16c0:048a`
- Serial port: `/dev/ttyACM0`
- Interfaces: USB CDC serial and USB Audio

M8CZ switches the HAT pins to USB4 when a pin-connected Teensy is not yet
detected, then restores the previous USB4 setting on exit. Use the
pin-connected path without a second Teensy micro USB connection.

## Keyboard And Audio

- Keyboard: `/dev/input/by-path/platform-3f804000.i2c-event`
- M8 capture device: PipeWire or ALSA M8 USB Audio
- Playback device: ES8389 / CardputerZero speaker path
- Route: `pw-record` or `parecord` piped to `pw-play` or `paplay`, with ALSA
  fallback

Repeated launch, external display, keyboard control, reconnect behavior, and
audible M8 output were accepted on the physical device.

## Power And Expansion

- Top-connector power: `/sys/class/leds/ext_5v_out/brightness`
- HAT USB mode: `/sys/class/leds/ext_usb_gpio_fun/brightness`
- M8CZ attempts to enable switched EXT 5V when available.
- I2C remains on G2/G3 and is independent of the display and USB4 pins.

See [DISPLAY_AND_GPIO.md](DISPLAY_AND_GPIO.md) for the runtime interface
contract.
