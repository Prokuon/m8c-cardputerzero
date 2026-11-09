# Display and GPIO Plan

## Official CardputerZero Pin Map

Source: <https://docs.m5stack.com/en/CardputerZero#pinmap>

The official `EXT 2.54-14P` expansion connector is the intended external
display interface:

| Pin | Left signal | CM0 GPIO | Pin | Right signal | Notes |
|---:|---|---|---:|---|---|
| 1 | HAT_P0 / GPIO26 | G26 | 2 | 5VIN | HAT_P0 is GPIO when HAT switch is low |
| 3 | HAT_P1 / GPIO23 | G23 | 4 | GND | HAT_P1 is GPIO when HAT switch is low |
| 5 | GPIO22 | G22 | 6 | 5VOUT | HAT output is off by default |
| 7 | SPI0_CLK | G11 | 8 | I2C1_SDA | G2 |
| 9 | SPI0_MOSI | G10 | 10 | I2C1_SCL | G3 |
| 11 | SPI0_MISO | G9 | 12 | UART_RXD | G15 |
| 13 | SPI0_CS1 | G7 | 14 | UART_TXD | G14 |

The top connector has no 3.3V power output. It exposes `5VIN` and switched
`5VOUT`. An ILI9341 module used with this connector must either accept 5V power
through its own regulator or receive 3.3V through a suitable external power
adapter. CM0 signal levels remain 3.3V.

`HAT_P0` and `HAT_P1` are GPIO by default and can be switched to USB4 through
`PYG1_HAT_SW` on the M5IOE1 I/O expander. The display design requires them to
remain in GPIO mode.

`PYG13_HAT_EN` controls top-connector power. The official guide states that the
5V output is off by default and is enabled from `Settings > ExtPort`.

CardputerZero does not support Cap hot-plugging. Power off the device before
connecting or removing the external display adapter.

## Candidate Display Mapping

This is the implementation target until continuity testing confirms the
TERM512 display adapter:

| ILI9341 signal | EXT pin | CM0 signal | Plan |
|---|---:|---|---|
| SCLK | 7 | G11 / SPI0_CLK | Required |
| MOSI | 9 | G10 / SPI0_MOSI | Required |
| MISO | 11 | G9 / SPI0_MISO | Optional; not used by m8c |
| CS | 13 | G7 / SPI0_CS1 | Required |
| DC | 5 | G22 | Required |
| RST | 1 | HAT_P0 / G26 | Required while HAT switch is low |
| BL | 3 | HAT_P1 / G23 | Optional; otherwise tie to module power |
| GND | 4 | GND | Required |
| VCC | 6 | 5VOUT | Only for a module with a 5V regulator |

This uses every available general-purpose pin on the 14-pin connector except
I2C and UART. A custom Cap adapter must not also require those pins.

## Official Internal Display

Source: same official PinMap.

The built-in ST7789v3 display uses:

| Signal | CM0 GPIO |
|---|---|
| MOSI | G10 |
| SCLK | G11 |
| DC | G25 |
| CS | G8 |
| TE | G5 |
| Reset | M5IOE1 PYG12_LCD_RST |
| Backlight | M5IOE1 PYG10_BL_PWM |

The internal display shares G10/G11 with the external SPI0 bus. This does not
prevent independent kernel devices, but the display command and reset paths
are separate. Do not assume the external display can be driven by reusing the
internal display CS, DC, or M5IOE1 reset.

## Area512 Reference Implementation

Area512 v2.8 implements an external 320x240 display with an ESP32-S3. Its
`captft/gfx/area512_display.cpp` and `Panel_ILI9341.hpp` are useful references
for:

- ILI9341 initialization commands
- 240x320 physical geometry and landscape rotation
- RGB565 color order
- Region rendering and SPI transfer structure

Area512's GPIO numbers belong to the ESP32 Cardputer hardware and must not be
copied to CardputerZero.

## TERM512 Adapter Reuse

Source: <https://github.com/Prokuon/term512>

TERM512 is a passive CapTFT adapter made from:

- A 2.8-inch 240x320 ILI9341 module
- An AMS1117-3.3V regulator module
- A 2x7 2.54 mm pin header
- Hand-wired connections

The LCD itself is reusable on CardputerZero. The existing 2x7 header harness
is not directly reusable because its pin functions are assigned for
CardputerADV. CardputerZero also uses a 2x7 header, but the pins have different
definitions. Do not insert the TERM512 header into CardputerZero without
rewiring or replacing it.

TERM512's display connector is:

| TERM512 screen pin | Function |
|---:|---|
| 1 | GND |
| 2 | 3.3V VCC |
| 3 | SCL |
| 4 | SDA / MOSI |
| 5 | RESET |
| 6 | DC |
| 7 | CS |
| 8 | Backlight, blue PCB only |

TERM512 powers the display through an AMS1117-3.3V module. Its 3.3V output
feeds screen pins 2 and 8, so the backlight is normally always on and there is
no software brightness signal to preserve.

### Safe CardputerZero Rewire

| TERM512 endpoint | CardputerZero endpoint |
|---|---|
| Screen 1 / regulator GND | EXT pin 4, GND |
| AMS1117 VIN | EXT pin 6, switched 5VOUT |
| AMS1117 VOUT | Screen 2, VCC |
| AMS1117 VOUT | Screen 8, BLK, when present |
| Screen 3, SCL | EXT pin 7, G11 / SPI0_CLK |
| Screen 4, SDA | EXT pin 9, G10 / SPI0_MOSI |
| Screen 5, RESET | EXT pin 1, HAT_P0 / G26 |
| Screen 6, DC | EXT pin 5, G22 |
| Screen 7, CS | EXT pin 13, G7 / SPI0_CS1 |
| Screen MISO | Not connected |

This mapping uses HAT_P0 in its default GPIO mode. Keep `PYG1_HAT_SW` low so
that G26 does not switch to USB4. G23/HAT_P1 remains available for a future
backlight-control modification.

Before use:

1. Power off CardputerZero.
2. Verify the TERM512 AMS1117 board is the 3.3V version.
3. Verify its input accepts the CardputerZero 5VOUT rail.
4. Check continuity for every rewired signal.
5. Enable EXT 5V in `Settings > ExtPort`.

The top-connector current limit is not stated in the official product page.
Measure the display, regulator, and backlight current before relying on a
battery-powered setup.

## Electrical Checks

1. Confirm the ILI9341 module is safe for 3.3V logic.
2. Confirm whether VCC feeds a regulator or goes directly to the panel.
3. Confirm backlight current and expansion-port power budget.
4. Confirm the module uses SPI, not an 8/16-bit parallel interface.
5. Check continuity of every wire before applying power.
6. Keep initial wiring short and verify signal integrity on SCLK.
7. Enable top-connector 5V in `Settings > ExtPort` only after checking the
   module power requirement.
8. Never connect or remove the Cap adapter while CardputerZero is powered.

## Linux Interface Checks

Run on CardputerZero after it arrives:

```sh
cat /proc/fb
ls -l /dev/fb* /dev/dri /dev/spidev* /dev/gpiochip*
gpioinfo
pinctrl get 7
pinctrl get 9
pinctrl get 10
pinctrl get 11
```

The expected external SPI device is `/dev/spidev0.1`, corresponding to SPI0
CS1 on G7. The device probe still reads `/proc` and `/dev` instead of blindly
hard-coding the node.

On the connected CardputerZero:

- `/dev/spidev0.1` is present and owned by the `spi` group.
- GPIO7 is already owned by the `spi0 CS1` kernel device.
- GPIO22, GPIO23, and GPIO26 are currently free inputs.
- The built-in framebuffer is `/dev/fb0`, named `panel-mipi-dbid`.
- The built-in DRM device is `/dev/dri/card1`.
- `EXT 5V` is currently off.

The primary implementation uses:

- `/dev/spidevX.Y`
- SPI mode 0
- 8 bits per word
- big-endian RGB565 pixel data

The initial display clock is 20 MHz. Higher clocks are tested only after the
20 MHz image is stable.

## Driver Initialization

The host-side test driver mirrors Area512's ILI9341 command table and supports:

- Reset pulse
- Sleep out and display on
- 16-bit color mode
- Configurable MADCTL rotation byte
- Column and row address windows
- RGB565 pixel writes

The exact MADCTL value remains a hardware-bring-up parameter.

## Backend Selection

Preferred:

```text
ILI9341 spidev backend
```

Compatibility and bring-up fallback:

```text
/dev/fb1 kernel framebuffer
```

Do not open the same ILI9341 device through both spidev and fbdev at the same
time.
