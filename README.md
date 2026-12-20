# M8CZ

M8CZ means **M8C for CardputerZero**.

M8CZ is an independent CardputerZero client for the Dirtywave M8 Headless protocol.
It mirrors the tracker on an external 320x240 ILI9341 display while using the
built-in 320x170 screen for status, controls, audio state, and settings.

This project is based on protocol and resource work from
[laamaa/m8c](https://github.com/laamaa/m8c). It is **not** an official
Dirtywave application and is not affiliated with or endorsed by Dirtywave.

## Features

- Direct M8 serial stream parsing over USB CDC
- Waits for a missing Teensy and reconnects automatically after USB disconnects
- Restores the previous external-display owner after M8CZ exits
- External 320x240 ILI9341 output over SPI and GPIO
- Built-in status HUD and five-page settings interface
- CardputerZero keyboard control with persistent key mapping
- M8 USB Audio routing to the ES8389 speaker path
- APPLaunch-compatible AArch64 Debian package
- Host-side and AArch64 verification tooling

The native backend does not run or link the upstream SDL3 m8c application.

## Upstream

- Reference project: `laamaa/m8c`
- Reference version: `2.2.4`
- Reference commit: `2f47f10fde57f01b85fee160faf7f82bdf4bf6ee`

See [UPSTREAM.md](UPSTREAM.md) for synchronization policy and
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) for attribution.

## Build And Test

Host build:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
```

CardputerZero build and verification:

```sh
./scripts/verify-cardputerzero-prep.sh
```

The AArch64 executable is produced at:

```text
build/cardputerzero-aarch64/m8c_cp0_live_probe
```

The installed APPLaunch package uses the customer-facing name `M8CZ`. APPLaunch
starts the wrapper at `/usr/share/APPLaunch/bin/run-m8c`, which launches the
native executable at `/usr/share/APPLaunch/bin/m8c`.

## Run On CardputerZero

Install the Debian package, then open `M8CZ` from APPLaunch. The app shows the
M8 screen on the external ILI9341 display and uses the built-in display for
connection state, controls, audio state, and settings.

- `Shift+Esc` opens the settings pages.
- Hold `Esc` for about 0.8 seconds to exit to APPLaunch.
- M8CZ stops another `/dev/spidev0.1` owner before drawing and restores it on a
  clean exit.
- M8CZ switches `HAT_P0/HAT_P1` to USB4 for a pin-connected Teensy and restores
  the previous mode on exit.
- If the Teensy is not present yet, M8CZ stays open and waits for it.

## Hardware

- CardputerZero
- TermZero base display module with the 2.8-inch ILI9341 display
- Teensy Expansion module with Teensy 4.1 running M8 Headless firmware

Mechanical integration, PCB design, power, and module assembly are maintained
by the [TermZero project](https://github.com/Prokuon/termzero). M8CZ consumes
the display and Teensy interfaces supplied by those modules.

Software interface contracts, protocol constraints, validation steps, and
architecture notes are under [docs/cardputerzero](docs/cardputerzero).

## License

The retained MIT license and third-party font licensing terms are in
[LICENSE](LICENSE).
