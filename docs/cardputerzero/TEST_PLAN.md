# M8CZ Test Plan

This document separates completed release checks from useful longer-running
hardware acceptance work.

## Automated Host Tests

`./scripts/verify-cardputerzero-prep.sh` verifies:

- Dirty rectangle addition, merging, clipping, and overflow fallback
- RGB565 conversion and framebuffer presentation
- ILI9341 reset, initialization, address windows, and pixel byte order
- Mock display accounting
- CardputerZero key mapping and modifier combinations
- Serial configuration, write, drain, reconnect state, and retry backoff
- SLIP decoding and M8 command-stream accounting
- System information, character, rectangle, and waveform rendering
- Built-in HUD rendering at 320x170
- External-display owner release and restore behavior
- APPLaunch package inputs and icon dimensions
- AArch64 compilation and cross-link checks

Current result: 17 of 17 CTest cases pass, the external-display handoff test
passes, and the AArch64 verification build passes.

## CardputerZero Release Checks

Completed for version `0.3.28`:

- External 320x240 display initialization, orientation, color, and partial
  updates
- Built-in 320x170 HUD output
- F/X/Z/C movement keys and modifier combinations
- `Shift+Esc` settings access and long-`Esc` exit
- Pin-connected Teensy discovery through EXT USB4 mode
- M8 serial stream and keyboard controller output
- Five consecutive cold starts with valid drawing packets
- Clean restoration of the previous external-display owner
- Automatic waiting and reconnect when the Teensy is absent
- Manual APPLaunch launch, exit, and immediate relaunch
- Manual confirmation of external display and audible M8 audio

## Longer-Running Acceptance

The following checks remain useful before or after a wider hardware release:

- Twelve consecutive physical Teensy disconnect and reconnect cycles
- A multi-hour continuous session without display, serial, or memory regressions
- APPLaunch launch and return after a full CardputerZero reboot
- SPI stability sweep at 30, 40, and 60 MHz for the M8CZ sink
- Long-term operation with the I2C and USB4 paths configured together

M8CZ currently defaults to 20 MHz for the ILI9341. The 40 MHz setting used by
the separate display mirror service is not used by this application.

## Performance Expectations

These are acceptance targets rather than guarantees:

- External updates remain visually stable at the default 20 MHz SPI clock.
- Input-to-serial latency remains below 50 ms.
- Audio routing does not block serial input or display updates.
- Optional telemetry must not prevent the app from running when a sensor or
  audio device is unavailable.
