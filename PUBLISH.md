# Application Store Publish Record

Keep this file in the application project root. Update it when package
metadata, listing copy, assets, privacy choices, or submission status changes.

Portal: <https://dev.cardputer.cc/#/upload>

## Package

- Debian package path: `build/applauncher-package/m8c-cardputerzero_0.3.28-m5stack1_arm64.deb`
- Package: `m8c-cardputerzero`
- Version: `0.3.28`
- Architecture: `arm64`
- Maintainer: Prokuon <52870372+Prokuon@users.noreply.github.com>
- APPLaunch desktop path: `applications/m8c-cardputerzero.desktop`
- APPLaunch wrapper: `bin/run-m8c`
- Native executable: `bin/m8c`

## Source and Ownership

- Public source repository: <https://github.com/Prokuon/m8c-cardputerzero>
- Expected GitHub uploader/owner: `Prokuon`
- Hide uploader email: `true`

## Listing

- Application name: M8CZ
- One-line summary: M8C for CardputerZero - M8 Headless tracker display and controller
- Description: Runs the Dirtywave M8 Headless client on CardputerZero with TermZero. Requires a Teensy 4.1 running M8 Headless firmware, the TermZero base display, and Teensy Expansion. Mirrors the tracker on the external ILI9341 display and uses the built-in display for HUD, key mapping, display, audio, link, and system settings.
- Categories: Media, Hardware & IoT
- Author: Prokuon
- Share code: M8CZ
- Localizations: English (default), Simplified Chinese

## Assets

- 256 x 256 source icon: `packaging/share/images/m8cz.png`
- Icon packaged in `.deb`: `usr/share/APPLaunch/share/images/m8cz.png`
- Screenshot 1 (320 x 170): `store/screenshots/01-main-hud.png`
- Screenshot 2 (320 x 170): `store/screenshots/02-keymap-settings.png`
- Screenshot 3 (320 x 170): `store/screenshots/03-display-settings.png`
- Screenshot 4 (320 x 170): `store/screenshots/04-audio-settings.png`
- Optional screenshot 5 (portal supports up to 6): TODO
- Optional screenshot 6 (portal supports up to 6): TODO

## Preflight

- [x] `.deb` exists and can be parsed.
- [x] Control fields contain Package, Version, Architecture, and Maintainer.
- [x] Architecture is appropriate for the package (`arm64` for native binaries).
- [x] APPLaunch `.desktop`, executable, and PNG icon exist inside the package.
- [x] Package name ownership and update version are valid.
- [x] Listing copy and categories have been reviewed.
- [x] Four clean 320 x 170 baseline screenshots exist.
- [x] No credentials, tokens, or private server details are embedded.
- [x] The user explicitly approved external submission.

## Submission Result

- Status: `submitted for review`
- Submitted at: `2026-12-20T18:41:33+08:00`
- Portal message: CI passed; maintainer review pending for the first release.
- Actions URL: N/A
- Tracking or pull-request URL: <https://github.com/CardputerZero/packages/pull/1824>
- Review video: <https://github.com/Prokuon/m8c-cardputerzero/releases/download/v0.3.28/M8CZ-0.3.28-on-device-demo.mp4>
