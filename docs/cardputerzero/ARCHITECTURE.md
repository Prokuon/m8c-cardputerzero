# M8CZ Architecture

## Status

This document describes the native CardputerZero implementation shipped in
M8CZ 0.3.28. It is deliberately split from the upstream SDL3 m8c application
so the CardputerZero build stays small and the upstream desktop build remains
unchanged.

The external display, keyboard, pin-connected Teensy, serial stream, built-in
HUD, audio route, APPLaunch package, and repeated cold-start behavior have
been validated on a physical CardputerZero.

## Product Shape

The product is a dual-display M8 remote:

- The external 320x240 ILI9341 display is the primary M8 screen.
- The built-in 320x170 ST7789V display is an auxiliary status and performance
  console.
- The CardputerZero keyboard controls the M8 through M8CZ.
- APPLaunch starts the application as a non-terminal external app.

The built-in display does not show a second tracker screen. It shows only data
that is known to be available from m8c, the M8 protocol, or the host system.

Hardware assembly, PCB design, power, mechanical integration, and the external
connector layout belong to the
[TermZero project](https://github.com/Prokuon/termzero). M8CZ only depends on
the runtime interfaces supplied by the TermZero base display and Teensy
Expansion modules.

## Process Model

APPLaunch launches the package wrapper:

```text
/usr/share/APPLaunch/bin/run-m8c
```

Before starting the native executable, the wrapper records any process that
currently owns `/dev/spidev0.1`. Systemd user services are stopped through
systemd, and the Prokuon Screen daemon is stopped as a direct process. The
wrapper restores that owner after M8CZ exits.

The wrapper starts one long-running M8CZ process. That process owns:

- The USB serial connection to the Teensy M8 Headless
- The CardputerZero evdev keyboard
- The external ILI9341 display
- The optional built-in display HUD
- The optional M8 USB audio path

APPLaunch pauses its own LVGL timers and input group while the external app
runs. M8CZ therefore draws both displays itself when the built-in
display is enabled.

## Data Flow

```text
Teensy 4.1 / M8 Headless
        |
        | USB CDC
        v
SLIP decoder -> native command renderer
                     |
                     +--> system information and stream statistics
                     +--> rectangle / character / waveform commands
                     |
                     v
             320x240 RGB565 canvas
                     |
                     +--> dirty rectangles -> ILI9341 spidev
                     +--> status snapshot -> 320x170 fbdev HUD

CardputerZero keyboard
        |
        | evdev
        v
input state -> controller bitmask -> USB CDC writer

M8 USB Audio
        |
        | PipeWire or ALSA capture
        v
ES8389 playback path
```

## Rendering Strategy

M8CZ renders the M8 command stream directly in native C:

1. Decode SLIP packets and route system, rectangle, character, and waveform
   commands to the stream renderer.
2. Maintain a 320x240 RGB565 software canvas with foreground, background, and
   glyph state decoded from the protocol.
3. Merge dirty regions and present qualifying regions through the Linux
   spidev ILI9341 backend.
4. Render the built-in 320x170 status HUD into the Linux framebuffer in
   parallel.

The device build does not link SDL3, libserialport, X11, Wayland, or a desktop
compositor. The host build keeps a mock display backend for deterministic
tests and stream replay.

## Display Ownership

The runtime ownership is:

| Display | Owner | Purpose |
|---|---|---|
| External ILI9341 | M8CZ process | Full 320x240 M8 screen |
| Built-in ST7789V | M8CZ process while active | 320x170 status HUD |
| Built-in ST7789V | APPLaunch while idle | Launcher and applications |

The wrapper releases a previous `/dev/spidev0.1` owner before M8CZ starts and
restores that owner after a clean exit. The built-in HUD remains optional and
degrades safely when the expected framebuffer is unavailable.

## Dependency Strategy

The CardputerZero executable is a native AArch64 C program. It uses:

- Linux termios and USB CDC for M8 serial discovery and stream transport
- Linux spidev and gpio-cdev for the ILI9341 display
- Linux fbdev and evdev for the built-in HUD and keyboard
- PipeWire through `pactl`, `pw-record`, and `pw-play`, with PulseAudio and
  ALSA fallbacks for M8 audio
- Sysfs LED controls for EXT 5V and HAT USB4 mode switching

The software assumes the TermZero display module provides these signals. This
table is the application interface contract, not an assembly guide:

| Signal | CardputerZero signal |
|---|---|
| SCLK | G11 / SPI0_CLK |
| MOSI | G10 / SPI0_MOSI |
| CS | G7 / SPI0_CS1 |
| DC | G22 |
| RST | G14 |
| BL | G15 |

The pin-connected Teensy uses `HAT_P0/G26` as USB `D+` and `HAT_P1/G23` as
USB `D-`. M8CZ switches those pins to USB4 when a Teensy is required and
restores the previous mode on exit. This layout leaves I2C on G2/G3 independent.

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

## Serial Session Recovery

The native serial state machine keeps M8CZ running while no Teensy is present
and reopens the port after disconnects:

1. Send `D`, drain the CDC output, wait 100ms, and send `E` to establish a clean
   remote-display session.
2. Send display resets during the initial warm-up.
3. Retry `E` while fewer than 32 valid drawing packets have arrived.
4. On exit, send `C 0` and `D`, drain the output, and allow 100ms for delivery.

The wrapper restores the previous external-display owner after process exit.

## Release Verification

Release 0.3.28 is covered by:

- 17 host tests, including serial drain and external-display handoff
- AArch64 compilation and packaging verification
- Five consecutive real-device cold starts with more than 4,700 drawing packets
  per run and zero SLIP errors
- Manual CardputerZero verification of repeated launch, external display,
  keyboard control, and audible M8 audio
