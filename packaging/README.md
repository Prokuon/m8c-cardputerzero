# APPLaunch Packaging

This directory contains the APPLaunch metadata and assets for
`m8c-cardputerzero`, displayed in APPLaunch as `M8CZ`. The Debian package is
generated with the CardputerZero packaging helper from an AArch64 build.

Build and verify the package inputs:

```sh
./scripts/verify-cardputerzero-prep.sh
```

The packaging helper copies the AArch64 `m8c_cp0_live_probe` binary into the
package as `/usr/share/APPLaunch/bin/m8c`.

`bin/run-m8c` records and releases the current owner of `/dev/spidev0.1` before
M8CZ starts. Owners that belong to a systemd user service are stopped through
systemd; the Prokuon Screen daemon is stopped as a direct process. When M8CZ
exits, the recorded service or daemon is started again. Systemd service owners
are captured by unit, while Prokuon Screen is recognized by its `daemon.py`
command path.

APPLaunch entry points:

```ini
Exec=bin/run-m8c
Icon=share/images/m8cz.png
Terminal=false
```
