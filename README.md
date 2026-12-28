# Desk-XIAO

![Hardware](https://img.shields.io/badge/Hardware-XIAO%20ESP32--S3-008C95)
![Arduino ESP32](https://img.shields.io/badge/Arduino--ESP32-3.x-00979D?logo=arduino&logoColor=white)
![C++](https://img.shields.io/badge/C%2B%2B-00599C?logo=cplusplus&logoColor=white)
![Home Assistant](https://img.shields.io/badge/Home%20Assistant-MQTT-18BCF2?logo=homeassistant&logoColor=white)
![Status](https://img.shields.io/badge/Status-In%20development-orange)
[![MIT License](https://img.shields.io/badge/License-MIT-yellow)](LICENSE)

A small desk companion built around the Seeed Studio XIAO ESP32-S3. It keeps the time, shows the weather and room conditions, runs alarms, and has a pair of animated robot eyes. Everything is configured from a web page served by the board itself.

Desk-XIAO started out as Smart_Xiao_Hub. The idea was to make something useful enough to leave on a desk every day, without needing a cloud account or a phone app.

**Status:** Development firmware. The firmware passes the automated XIAO ESP32-S3 build, but physical hardware testing is still pending. There is no stable release yet.

## Hardware

- Seeed Studio XIAO ESP32-S3
- 1.8-inch ST7735 SPI TFT (160 × 128, landscape)
- DHT11 temperature and humidity sensor
- TTP223 capacitive touch module (active HIGH)
- Three-pin passive buzzer module
- USB power supply

### Wiring

Use the D-pin labels printed on the XIAO board.

| Component | Signal | XIAO pin | GPIO |
| --- | --- | --- | --- |
| TFT | CS | D0 | 1 |
| TFT | DC / A0 | D1 | 2 |
| TFT | RST | D2 | 3 |
| DHT11 | DATA | D3 | 4 |
| TTP223 | OUT | D4 | 5 |
| Buzzer | SIG | D5 | 6 |
| TFT | SCLK | D8 | 7 |
| TFT | MOSI | D10 | 9 |

D6, D7 and D9 are unused in the default configuration. Connect all module grounds together. Check the module's power requirements before connecting it. Use 3.3 V-compatible signals on the XIAO GPIOs; the TFT backlight needs a suitable power source.

## Build and upload

1. Clone this repository.
2. Open `Firmware/Desk-XIAO/Desk-XIAO.ino` in Arduino IDE.
3. Install the **esp32 by Espressif Systems** board package (3.x) and select **XIAO_ESP32S3**.
4. Install these libraries through the Library Manager:
   - TFT_eSPI
   - ArduinoJson (7.x)
   - PubSubClient
   - DHT sensor library and Adafruit Unified Sensor
5. Configure TFT_eSPI for the display. Start with [TFT_eSPI_User_Setup.h](config/TFT_eSPI_User_Setup.h) and copy it to the library's `User_Setup.h`. Adjust the ST7735 tab type and orientation if your panel needs a different setup.
6. Select the board's USB port, verify the sketch, then upload.

The sketch and its companion C++ files must stay together in the `Desk-XIAO` folder. Do not copy just the `.ino` file.

### Precompiled firmware

Successful builds are available as GitHub Actions artifacts. Successful builds from the main branch also publish a [development release](https://github.com/Robonavigators/Desk-XIAO/releases), with these files:

- `desk-xiao-s3-full.bin` — merged image for a complete flash.
- `desk-xiao-s3-app.bin` — application only, for an existing compatible bootloader and partition layout.
- `SHA256SUMS.txt` — checksums for both binaries.

The newest successful main-branch build is marked Latest on GitHub. This does not mean the firmware is hardware-tested or stable.

## First boot

When the device has no saved Wi-Fi configuration:

1. Join `Desk-XIAO-XXXX`, where `XXXX` is the last four hexadecimal characters of its Wi-Fi station MAC address.
2. Enter the randomly generated password shown on the TFT.
3. Open [http://192.168.4.1](http://192.168.4.1).
4. Choose your Wi-Fi network, enter the password, and set your city and country. State/region and a backup network are optional.
5. Save and let the device restart.

Once connected, open [http://desk-xiao.local](http://desk-xiao.local) or use the device's IP address. Some routers and client devices do not support mDNS. If you have two Desk-XIAO units, their fixed hostname can conflict; use their IP addresses instead.

The dashboard is read-only on the regular network. To change settings, open Wi-Fi Setup from the quick actions menu and connect to the setup hotspot.

## Using Desk-XIAO

| Gesture | Action |
| --- | --- |
| Single tap | Next screen or item |
| Double tap | Screen-specific action; e.g. clock format, weather refresh, alarm toggle |
| Triple tap | Quick actions, or hide the Wi-Fi recovery screen |
| Hold for about one second | Redisplay a dismissed recovery screen and its password |
| Single tap during an alarm | Stop |
| Double tap during an alarm | Snooze for five minutes |

The clock needs internet time synchronization, and weather needs a configured location. OpenWeatherMap is optional; Open-Meteo is used as a fallback. Up to ten alarms can be configured from the setup portal, and the passive buzzer has eight original alert patterns.

Wi-Fi recovery keeps retrying saved networks. After roughly 30 seconds offline, it opens the setup hotspot while continuing to reconnect. The hotspot closes after connectivity is restored. A manually requested setup session stays open for up to ten minutes while connected.

## Home Assistant

MQTT support is optional. Run an MQTT broker on your local network, enter its address and credentials in the setup portal, and enable the MQTT integration in Home Assistant. Discovery provides room temperature, humidity, screen selection, alarm enable/disable and alarm activity. Backlight control is available only if the optional PWM hardware and firmware configuration are enabled.

The internal MQTT topic and NVS namespace still use `deskbuddy` for compatibility with earlier firmware. The public-facing name is Desk-XIAO.

## Privacy and limitations

- Wi-Fi, MQTT and weather credentials are entered on the device and saved in ESP32 NVS. No personal credentials ship in the source. NVS is not encrypted by this application.
- The local dashboard uses HTTP. Weather requests use HTTPS and verify the remote certificate against embedded public root CAs. The CA list may need maintenance as providers change certificates.
- MQTT uses an ordinary TCP connection; keep it on a trusted local network. Do not expose the dashboard or broker directly to the internet.
- ArduinoOTA is disabled unless you set a password.
- Thermal throttling and the optional BC558 backlight driver are experimental. The temperature thresholds are not hardware safety limits.
- Alarms require a valid clock. The device does not have an independent battery-backed RTC.
- The firmware is not yet hardware-tested. Please report the board, display variant and serial logs when opening a reproducible issue, but remove passwords and API keys from logs first.

## Source layout

The firmware is split into small C++ modules under [Firmware/Desk-XIAO](Firmware/Desk-XIAO). The main sketch handles startup and the control loop. Settings, network recovery, display, touch, weather, alarms, MQTT and the web server live in their own files.

To change the dashboard, edit [web/dashboard.html](web/dashboard.html) and regenerate the embedded C++ file:

```sh
python3 tools/embed_dashboard.py
```

The public weather CA certificates are in `Certificates.cpp`; their declaration is in `Certificates.h`. Weather HTTP requests run in a background FreeRTOS task, with results passed back to the main loop.

## Credits

Made by **Rayyan Sharfaz Sait**, one of the founders of **Robonavigators**.

Released under the [MIT License](LICENSE).
