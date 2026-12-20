# Official References

Checked on 2026-11-07.

## CardputerZero Product and Pin Map

<https://docs.m5stack.com/en/CardputerZero>

Facts used by this project:

- Raspberry Pi CM0, RP3A0 quad-core Cortex-A53 at 1 GHz
- 512 MB RAM
- 320x170 ST7789v3 internal display
- 46-key matrix keyboard using TCA8418RTWR
- EXT 2.54-14P expansion bus with SPI0, UART, I2C, GPIO, and switchable USB
- SPI0 is on G11 clock, G10 MOSI, G9 MISO, and G7 CS1
- HAT_P0/G26 and HAT_P1/G23 are GPIO by default
- Top-connector 5V output is off by default
- Cap modules are not hot-swappable
- 1750 mAh battery and BQ27220 battery gauge
- ES8389 audio codec and AW8737A speaker amplifier

## CardputerZero Usage Guide

<https://docs.m5stack.com/en/compute/cardputerzero/usage>

Facts used by this project:

- Top-connector and Grove 5V output are enabled from `Settings > ExtPort`.
- Cap expansion modules must be connected while power is off.
- The built-in application convention uses a short ESC as back/cancel and a
  long ESC to leave an app.
- USB Host mode is required for devices connected through the USB-A and HAT
  USB paths.

## CardputerZero Image Guide

<https://docs.m5stack.com/en/compute/cardputerzero/image>

The device is provisioned from a microSD card through M5 Imager. The target
runtime is a Debian-based aarch64 Linux system.

## M8C

<https://github.com/laamaa/m8c>

The local fork is based on the upstream m8c command protocol, SLIP parser,
320x240 framebuffer layout, input map, and serial discovery behavior.

## TERM512

<https://github.com/Prokuon/term512>

TERM512 is the visual and mechanical predecessor of the 2.8-inch ILI9341
display module. The CardputerZero-specific PCB, Pogo Pin interface, power
design, and module integration are maintained separately by the
[TermZero project](https://github.com/Prokuon/termzero).
