# M8CZ Development Status

Release: `0.3.28`

Branch: `main`

## Implemented

- Native C CardputerZero backend without SDL3 or libserialport
- Direct M8 SLIP decoding and software rendering at 320x240
- External ILI9341 output through `/dev/spidev0.1`
- Built-in 320x170 status HUD through Linux fbdev
- CardputerZero evdev keyboard mapping and persistent key configuration
- Automatic EXT USB4 switching for a pin-connected Teensy
- Waiting and automatic reconnection when the Teensy is absent
- Clean M8 display-session setup, retry, disconnect, and serial drain
- M8 USB Audio routing to the ES8389 speaker path
- External-display ownership handoff and restoration
- APPLaunch wrapper, AArch64 Debian package, icon, and store metadata
- Screenshot generation and deterministic host verification

## Verified On Host

The verification suite currently checks:

- Dirty rectangle merging and clipping
- RGB565 drawing and full/partial presentation
- ILI9341 reset, initialization, address windows, and pixel ordering
- F/X/Z/C and modifier key combinations
- Serial drain, reconnect, and retry behavior
- M8 command-stream accounting and system-info extraction
- Built-in HUD snapshots at 320x170
- External-display owner release and restore behavior
- APPLaunch `.desktop`, executable, icon, and package inputs
- AArch64 compilation and absence of host RPATH/RUNPATH entries

Run:

```sh
./scripts/verify-cardputerzero-prep.sh
```

The current suite passes 17 out of 17 CTest cases, the external-display
handoff test, and the AArch64 build check.

## Verified On CardputerZero

- Debian 13 AArch64 with APPLaunch running as `prokyon`
- Installed `m8c-cardputerzero` version `0.3.28`
- Built-in 320x170 framebuffer and M8CZ HUD
- External ILI9341 display at 20 MHz with the production pin mapping
- Pin-connected Teensy on G26/G23 through EXT USB4 mode
- M8 serial enumeration, control input, and repeated cold starts
- M8 USB Audio interface and ES8389 playback path
- Restoration of `cardputer-display-mirror.service` after M8CZ exits

Five consecutive 8-second cold starts completed with 5714, 5737, 5471, 5687,
and 4757 drawing packets. All runs finished with `slip_errors=0`.

Manual CardputerZero acceptance confirmed repeated APPLaunch launch and exit,
the external M8 screen, keyboard control, and audible M8 audio.

## Known Engineering Risks

- The display warm-up retry threshold of 32 drawing packets is heuristic.
  A permanently sparse or blank stream could cause repeated `E` commands.
- Audio health checks process liveness, not whether captured PCM is non-silent.
- Serial drain and child-process cleanup do not currently have hard timeouts.
- Good sessions still report one startup packet with an unsupported type or
  length (`invalid=1`), although `slip_errors=0` and rendering is unaffected.
- A multi-hour endurance run has not been recorded for the documentation.

## Remaining Release Work

1. Fill the public source repository and uploader fields in `PUBLISH.md`.
2. Complete the Application Store preflight checklist.
3. Confirm the final public documentation.
4. Push the release commit, create tag `v0.3.28`, and create a GitHub Release.
5. Submit the `.deb` only after explicit approval.
