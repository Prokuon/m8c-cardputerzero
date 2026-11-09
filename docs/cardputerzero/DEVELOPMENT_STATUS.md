# CardputerZero Development Status

## Completed Without Hardware

- Isolated m8c branch: `feature/cardputerzero`
- Architecture and process model
- Exact M8 data availability contract
- Area512-based display and GPIO reference notes
- Host test and hardware acceptance plan
- Dirty rectangle manager
- RGB565 frame and mock display sink
- ILI9341 command and RGB565 byte model
- Mock SPI transport and command recorder
- CardputerZero key mapping state
- Serial reconnect and retry state
- M8 command-stream shadow parser
- SDL3 offscreen 320x240 probe
- APPLaunch wrapper and `.desktop` skeleton
- APPLaunch Debian control skeleton
- udev rule skeleton
- Application Store publishing record
- 256x256 M8C icon
- CardputerZero information collection script
- One-command preparation verification script
- Official CardputerZero pin map and usage notes
- Candidate EXT 14P ILI9341 mapping
- TERM512 display and regulator reuse assessment
- Configurable Linux spidev/ILI9341 display sink
- Sysfs GPIO backend and HAT power helper
- Linux evdev keyboard reader
- Linux PTY-capable serial backend
- M8 USB VID/PID discovery through sysfs
- Linux fbdev backend for the built-in 320x170 display
- External ILI9341 hardware bring-up probe
- Internal HUD hardware bring-up probe
- 320x170 built-in status HUD
- Thermal and memory telemetry parsers

## Verified on Host

The preparation suite currently verifies:

- Dirty rectangle merging and clipping
- RGB565 drawing and full/partial presentation
- ILI9341 reset, init, address-window, and big-endian RGB565 output
- F/X/Z/C and modifier key combinations
- Serial backoff and reconnect transitions
- M8 command-stream accounting and system-info extraction
- SDL3 offscreen rendering at exactly 320x240
- RGB565 frame size of 153,600 bytes
- APPLaunch skeleton structure and icon dimensions
- 14 automated host tests
- Warning-clean AArch64 object compilation for all preparation sources
- AArch64 probes and test executables cross-link successfully
- AArch64 executables contain no host RPATH/RUNPATH

Run:

```sh
./scripts/verify-cardputerzero-prep.sh
```

## Blocked on CardputerZero Hardware

- Physical TERM512 adapter continuity test
- ILI9341 power and signal integrity
- Stable SPI frequency
- Real spidev and GPIO access
- APPLaunch user permissions
- Physical key codes and multi-key rollover
- Teensy serial enumeration
- M8 USB audio enumeration
- Built-in and external display concurrency
- Real display performance

## Connected Device Baseline

The device is now connected through ADB and has been inspected. See
`DEVICE_BASELINE.md`.

Confirmed working:

- Debian 13 AArch64
- Built-in 320x170 16-bit framebuffer
- Built-in HUD write and framebuffer capture
- `/dev/spidev0.1`
- Built-in keyboard path
- ES8389 audio devices
- Battery and thermal telemetry

Still pending:

- Teensy M8 Headless USB connection
- EXT 5V enablement
- External ILI9341 bring-up

## Next Work After Hardware Arrives

1. Run `scripts/collect-cardputerzero-info.sh`.
2. Measure the display connector and fill `DISPLAY_AND_GPIO.md`.
3. Run the ILI9341 bring-up test at 20 MHz.
4. Validate `/dev/spidev0.1` exposure and GPIO ownership.
5. Connect the real fbdev HUD sink.
6. Validate the physical keyboard and multi-key combinations.
7. Validate Teensy VID/PID and M8 USB Audio.
