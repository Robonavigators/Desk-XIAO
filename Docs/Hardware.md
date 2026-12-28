# Hardware

[Back to Desk-XIAO](../README.md)

Desk-XIAO is designed for the Seeed Studio XIAO ESP32-S3. The current default configuration uses the following modules:

| Component | Specification |
| --- | --- |
| Microcontroller | XIAO ESP32-S3 |
| Display | 1.8-inch ST7735 SPI TFT, 160 × 128 in landscape |
| Room sensor | DHT11 |
| Touch input | TTP223, active HIGH |
| Audio | Three-pin passive PWM buzzer |
| Power | USB power supply and appropriate module supplies |

## Wiring

Use the D-pin labels printed on the XIAO board. These are not the same as the ESP32-S3's raw GPIO numbers.

| Component | Signal | XIAO pin | GPIO |
| --- | --- | --- | --- |
| TFT | CS | D0 | 1 |
| TFT | DC / A0 | D1 | 2 |
| TFT | RST / RES | D2 | 3 |
| DHT11 | DATA | D3 | 4 |
| TTP223 | OUT | D4 | 5 |
| Passive buzzer | SIG | D5 | 6 |
| TFT | SCLK | D8 | 7 |
| TFT | MOSI / DIN | D10 | 9 |

D6, D7 and D9 are unused in the default build. The TFT does not require a MISO connection in this setup.

Connect all module grounds to a shared ground. Confirm each module's supply voltage before wiring and use 3.3 V-compatible signals at the XIAO GPIOs. The TFT backlight needs an appropriate supply and current handling for the specific display module. A bare DHT11 may need a suitable data pull-up resistor; check the module's documentation. Disconnect power before making wiring changes.

## Display configuration

The firmware uses TFT_eSPI. Copy the repository's [User_Setup configuration](../config/TFT_eSPI_User_Setup.h) to the library's `User_Setup.h` when building. Display variants can differ in tab type, offsets, color order and orientation. The default firmware targets a landscape ST7735 panel; verify it on real hardware.

The default configuration uses a fixed backlight. The optional BC558 PWM backlight driver and discrete status LED are disabled. Do not enable both on D6.

The TTP223 is configured with `INPUT_PULLDOWN` and treats HIGH as a touch. Use a module configured for momentary active-HIGH operation rather than toggle mode.

> Wiring and display behavior have not yet been verified on the physical prototype.
