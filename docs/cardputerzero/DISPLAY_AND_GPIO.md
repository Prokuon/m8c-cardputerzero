# Display and GPIO Interface Contract

## Hardware Ownership

PCB design, component selection, Pogo Pin wiring, display assembly, power
regulation, and mechanical integration belong to the
[TermZero project](https://github.com/Prokuon/termzero).

This document only records the runtime interfaces that M8CZ expects from the
TermZero base display module, Teensy Expansion module, and CardputerZero
system. It is not an assembly or manual wiring guide.

## External ILI9341 Display

M8CZ opens `/dev/spidev0.1` and uses these defaults:

| Function | Runtime interface |
|---|---|
| SPI controller | `/dev/spidev0.1` |
| Clock | G11 / SPI0_CLK |
| MOSI | G10 / SPI0_MOSI |
| Chip select | G7 / SPI0_CS1 |
| Data/command | G22 |
| Reset | G14 |
| Backlight | G15 |
| SPI clock | 20 MHz |
| MADCTL | `0xA8` |

The MISO signal is not required by M8CZ. The display is rendered at 320x240
with big-endian RGB565 pixels and dirty-rectangle updates.

M8CZ attempts to enable switched display power through:

```text
/sys/class/leds/ext_5v_out/brightness
```

If the platform does not expose that control, the TermZero hardware is
responsible for powering the display.

## Teensy Expansion

The Teensy Expansion supplies the M8 Headless USB connection through:

| Signal | Runtime interface |
|---|---|
| USB D+ | HAT_P0 / G26 in USB4 mode |
| USB D- | HAT_P1 / G23 in USB4 mode |
| Mode control | `/sys/class/leds/ext_usb_gpio_fun/brightness` |
| Serial transport | USB CDC, normally `/dev/ttyACM0` |
| USB identity | Dirtywave M8, `16c0:048a` |

M8CZ switches HAT_P0 and HAT_P1 to USB4 when a pin-connected Teensy is not yet
detected. It waits for USB enumeration, handles disconnect and reconnect
without exiting, and restores the previous USB4 mode during cleanup.

I2C remains on G2/G3. The TermZero I2C Hub can use those pins independently of
the display and Teensy USB interfaces.

## Built-In Display

M8CZ uses the CardputerZero built-in 320x170 framebuffer for the status HUD:

```text
/dev/fb0
```

The framebuffer is 16-bit with a 640-byte stride. M8CZ pauses its own drawing
before returning to APPLaunch.

## External Display Ownership

`/dev/spidev0.1` is shared by display applications. Before M8CZ draws:

1. `run-m8c` records the current owner.
2. Systemd user services are stopped through systemd.
3. A directly launched Prokuon Screen daemon is terminated.
4. M8CZ takes ownership of the display.

After a clean exit, the wrapper restores the recorded owner.

## Hardware Documentation

For the bill of materials, PCB, assembly sequence, wiring images, cable-length
requirements, and module installation, use the
[TermZero repository](https://github.com/Prokuon/termzero).
