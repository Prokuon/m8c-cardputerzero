# M8C CardputerZero Architecture

## Status

This document describes the CardputerZero port of m8c. It is deliberately
split from the upstream m8c desktop implementation so the original SDL desktop
build remains usable.

The design is being prepared without a physical CardputerZero. Hardware
validation is a required later gate and must not be replaced by assumptions.

## Product Shape

The product is a dual-display M8 remote:

- The external 320x240 ILI9341 display is the primary M8 screen.
- The built-in 320x170 ST7789V display is an auxiliary status and performance
  console.
- The CardputerZero keyboard controls the M8 through m8c.
- APPLaunch starts the application as a non-terminal external app.

The built-in display does not show a second tracker screen. It shows only data
that is known to be available from m8c, the M8 protocol, or the host system.

The external display uses the official EXT 2.54-14P Cap connector.
CardputerZero does not support Cap hot-plugging, so the adapter must only be
connected or removed while the device is powered off. The top-connector 5V
output is disabled by default and must be enabled through `Settings > ExtPort`
when the selected display module requires it.

## Process Model

APPLaunch launches the package wrapper:

```text
/usr/share/APPLaunch/bin/run-m8c
```

The wrapper starts one long-running m8c process. That process owns:

- The USB serial connection to the Teensy M8 Headless
- The CardputerZero evdev keyboard
- The external ILI9341 display
- The optional built-in display HUD
- The optional M8 USB audio path

APPLaunch pauses its own LVGL timers and input group while the external app
runs. The m8c process therefore must draw both displays itself if the built-in
display is enabled.

## Data Flow

```text
Teensy 4.1 / M8 Headless
        |
        | USB CDC
        v
SLIP parser -> M8 command decoder
                     |
                     +--> system info / connection state
                     +--> rectangle / character / waveform commands
                     |
                     v
             320x240 RGB565 canvas
                     |
                     +--> dirty rectangles
                     +--> built-in 320x170 HUD state
                     |
                     v
              display sink selection
               /                    \
       fbdev backend          ILI9341 spidev backend

CardputerZero keyboard
        |
        | evdev
        v
input state -> M8 controller bitmask -> serial writer
```

## Rendering Strategy

The first implementation keeps m8c's SDL3 renderer in `offscreen` mode:

1. Create a fixed 320x240 software-rendered target.
2. Render the M8 texture and overlays.
3. Read only dirty rectangles as RGB565.
4. Pass those rectangles to the selected display sink.

This preserves m8c's settings and log overlays while avoiding a dependency on
X11, Wayland, or KMSDRM.

The display abstraction must support:

```c
display_init(config);
display_present_rect(rect, pixels, stride);
display_present_full(pixels, stride);
display_shutdown();
```

The first backend is a mock backend for host tests. The real spidev backend is
added only after the CardputerZero expansion connector is measured.

## Display Ownership

The intended runtime ownership is:

| Display | Owner | Purpose |
|---|---|---|
| External ILI9341 | m8c process | Full 320x240 M8 screen |
| Built-in ST7789V | m8c process while active | 320x170 status HUD |
| Built-in ST7789V | APPLaunch while idle | Launcher and applications |

The built-in HUD is optional in the first hardware MVP. If APPLaunch and m8c
are observed drawing the built-in framebuffer concurrently, the HUD must be
disabled until ownership is made explicit.

## Dependency Strategy

Desktop builds continue to use the normal SDL3 window backend.

CardputerZero builds use:

- SDL3 configured with `offscreen` video support
- Static or package-local SDL3
- libserialport for the first serial implementation
- Linux spidev and GPIO APIs for the direct ILI9341 backend
- ALSA or the existing sound stack only when audio is enabled

No target dependency on X11, Wayland, or a desktop compositor is allowed.

The official pin map identifies SPI0 CS1 on G7 as the external chip select.
The candidate adapter uses G7 for display CS and consumes G22, G26, and
optionally G23 for DC, reset, and backlight control. Final assignment remains
subject to a continuity test of the physical TERM512 adapter.

## M8 Protocol Boundary

m8c receives a remote display command stream, not a structured song or project
model. The following are not exposed by the current protocol and must not be
required for core operation:

- Song name
- Current pattern or phrase
- Current track or instrument
- Cursor row
- Tempo
- Playback position
- M8 filesystem contents
- M8 mixer or effect state

See `DATA_CONTRACT.md` for the exact data inventory.

## Initial Milestones

1. Host-side architecture, mock display, frame, input, and serial state tests.
2. CardputerZero dependency build and cross-link check.
3. External display bring-up with a standalone probe.
4. Real M8 screen and control MVP.
5. Built-in HUD.
6. Audio analysis and optional recording.
7. Performance tuning, APPLaunch packaging, and long-run acceptance.
