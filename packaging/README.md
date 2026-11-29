# APPLaunch Packaging

This directory contains the APPLaunch metadata and assets for
`m8c-cardputerzero`. The Debian package is generated with the CardputerZero
packaging helper from an AArch64 build.

Build and verify the package inputs:

```sh
./scripts/verify-cardputerzero-prep.sh
```

The packaging helper copies the AArch64 `m8c_cp0_live_probe` binary into the
package as `/usr/share/APPLaunch/bin/m8c`.

`bin/run-m8c` stops the optional `cardputer-display-mirror.service` before M8C
takes ownership of the external ILI9341 and restarts it after M8C exits.

APPLaunch entry points:

```ini
Exec=bin/run-m8c
Icon=share/images/m8c-cardputerzero.png
Terminal=false
```
