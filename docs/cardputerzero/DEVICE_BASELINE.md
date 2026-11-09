# CardputerZero Device Baseline

Observed through ADB on 2026-11-08.

## System

- ADB serial: `CardputerZero-314ccdb6`
- Hostname: `CardputerZero`
- Debian GNU/Linux 13.7 trixie
- Kernel: `6.18.39+rpt-rpi-v8`
- Architecture: AArch64
- `/proc/cardputerzero_hw_id`: `0x06`
- ADB shell user: `root`
- APPLaunch process PID 1425, running as `prokyon`
- No `APPLaunch.service` unit; APPLaunch is started directly

## Built-In Display

- `/dev/fb0`
- `/dev/fb_lcd -> fb0`
- Resolution: `320x170`
- Bits per pixel: 16
- Framebuffer stride: 640 bytes
- `/proc/fb` name: `panel-mipi-dbid`
- DRM card: `/dev/dri/card1`
- DRM path: `/dev/dri/by-path/platform-3f204000.spi-cs-0-card`
- DRM mode: `320x170`, connected

The built-in HUD was written successfully and captured from `/dev/fb0`.
The hardware probe reads live M8 serial presence, battery capacity, and CPU
temperature. Because Teensy is not connected, the verified frame shows
`M8 LINK: WAITING`.
APPLaunch must be paused or owned by the same process or its status bar can
draw over the HUD.

![Built-in HUD captured from the connected device](device-hud.png)

## External SPI Display

- `/dev/spidev0.1` exists
- Group: `spi`
- SPI0 CS1 is owned by the kernel on GPIO7
- EXT 5V is currently off
- No `/dev/fb1` exists
- External display hardware has not yet been powered or initialized

## GPIO Availability

The BCM GPIO chip is `/dev/gpiochip0`.

- GPIO7: SPI0 CS1, owned by spidev
- GPIO9: SPI0 MISO
- GPIO10: SPI0 MOSI
- GPIO11: SPI0 SCLK
- GPIO22: input, available
- GPIO23: input, available
- GPIO26: input, available

M5IOE1 is `/dev/gpiochip2`. `ext_5v_out` is line 12 and currently low.

## Keyboard and Audio

- Keyboard: `/dev/input/by-path/platform-3f804000.i2c-event`
- ES8389 capture and playback device present as ALSA card 1
- HDMI playback device present as ALSA card 0
- Battery gauge present: capacity 85%, voltage 4.019 V
- CPU temperature observed at 52 C

## Not Yet Connected

- Teensy M8 Headless is not present on USB
- `/dev/m8headless` does not exist
- No M8 USB Audio interface is enumerated
