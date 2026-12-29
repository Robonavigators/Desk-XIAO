# Desk-XIAO

![Hardware](https://img.shields.io/badge/Hardware-XIAO%20ESP32--S3-008C95)
![Arduino ESP32](https://img.shields.io/badge/Arduino--ESP32-3.x-00979D?logo=arduino&logoColor=white)
![C++](https://img.shields.io/badge/C%2B%2B-00599C?logo=cplusplus&logoColor=white)
![Home Assistant](https://img.shields.io/badge/Home%20Assistant-MQTT-18BCF2?logo=homeassistant&logoColor=white)
![Status](https://img.shields.io/badge/Status-In%20development-orange)
[![MIT License](https://img.shields.io/badge/License-MIT-yellow)](LICENSE)

**Your tiny little desk buddy.**

Desk-XIAO is a small desktop companion built around the Seeed Studio XIAO ESP32-S3. It combines a clock, weather display, room temperature and humidity monitor, alarms and animated robot eyes in one little device.

The project started as Smart_Xiao_Hub and has grown into Desk-XIAO. The idea is still the same: make something useful to keep on a desk without a separate phone app or a mandatory cloud account. The board hosts its own dashboard, so you can open it from a browser.

> **Development status:** The firmware passes the automated XIAO ESP32-S3 compilation. Physical hardware testing is still pending. GitHub's Latest release contains the newest compiled development firmware, not a confirmed stable release.

## What can it do?

- **Clock:** Switch between 12-hour and 24-hour time. The clock synchronizes over the internet.
- **Weather:** View current conditions and a three-day forecast based on your configured location.
- **Room conditions:** See temperature and humidity measured by the DHT11.
- **Alarms:** Create up to ten alarms, enable or disable them, and choose a buzzer sound.
- **Robot eyes:** Switch to animated expressions when you want something more playful than a clock.
- **Touch control:** Navigate screens and quick actions with a single capacitive touch sensor.
- **Web dashboard:** Check device status and configure settings without installing an app.
- **Wi-Fi recovery:** Reconnect to saved networks automatically or open a setup hotspot when a connection cannot be restored.
- **Home Assistant:** Optionally connect Desk-XIAO to an MQTT broker for monitoring and supported controls.

## Contents

- [Hardware and wiring](#hardware-and-wiring)
- [Flashing and building](#flashing-and-building)
- [First boot](#first-boot)
- [Dashboard](#dashboard)
- [Screens and touch controls](#screens-and-touch-controls)
- [Weather and alarms](#weather-and-alarms)
- [Wi-Fi recovery](#wi-fi-recovery)
- [Home Assistant](#home-assistant)
- [Troubleshooting](#troubleshooting)
- [Firmware development](#firmware-development)
- [Privacy and network security](#privacy-and-network-security)
- [Limitations](#limitations)
- [Contributing](#contributing)

## Hardware and wiring

Desk-XIAO is designed for the Seeed Studio XIAO ESP32-S3. The current default configuration uses the following modules:

| Component | Specification |
| --- | --- |
| Microcontroller | XIAO ESP32-S3 |
| Display | 1.8-inch ST7735 SPI TFT, 160 × 128 in landscape |
| Room sensor | DHT11 |
| Touch input | TTP223, active HIGH |
| Audio | Three-pin passive PWM buzzer |
| Power | USB power supply and appropriate module supplies |

### Wiring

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

### Display configuration

The firmware uses TFT_eSPI. Copy the repository's [User_Setup configuration](config/TFT_eSPI_User_Setup.h) to the library's `User_Setup.h` when building. Display variants can differ in tab type, offsets, color order and orientation. The default firmware targets a landscape ST7735 panel; verify it on real hardware.

The default configuration uses a fixed backlight. The optional BC558 PWM backlight driver and discrete status LED are disabled. Do not enable both on D6.

The TTP223 is configured with `INPUT_PULLDOWN` and treats HIGH as a touch. Use a module configured for momentary active-HIGH operation rather than toggle mode.

> Wiring and display behavior have not yet been verified on the physical prototype.

No microphone, speaker, amplifier or I2S audio hardware is required.

## Flashing and building

### Flash a precompiled binary

1. Visit [GitHub Releases](https://github.com/Robonavigators/Desk-XIAO/releases/latest).
2. Download [Desk-XIAO.bin](https://github.com/Robonavigators/Desk-XIAO/releases/latest/download/Desk-XIAO.bin) and its [SHA256SUMS.txt](https://github.com/Robonavigators/Desk-XIAO/releases/latest/download/SHA256SUMS.txt).
3. Connect the XIAO ESP32-S3 over USB.
4. Select the correct ESP32-S3 board and serial port in your flashing tool. Flash the merged image at address `0x0`.
5. Reset the board and follow the [first boot instructions](#first-boot).

This is a full flash image containing the bootloader, partition table and application. Flashing it can overwrite existing settings and other flash data. Back up anything you need before proceeding. The newest build is marked Latest, but it is development firmware, not hardware-validated stable firmware.

If the serial port does not appear, check the USB cable and try the board's documented bootloader procedure.

On Linux, you can verify the downloaded file from the directory containing it:

```sh
grep '  Desk-XIAO.bin
```

On macOS you can use `grep '  Desk-XIAO.bin.

### Build with Arduino IDE

1. Clone the repository or download its source.
2. Install the **esp32 by Espressif Systems** board package. Add the Espressif package index to Arduino IDE's Boards Manager URLs if necessary: `https://espressif.github.io/arduino-esp32/package_esp32_index.json`.
3. Select **XIAO_ESP32S3**.
4. Install the libraries listed below with the Library Manager.
5. Copy [TFT_eSPI_User_Setup.h](config/TFT_eSPI_User_Setup.h) to the TFT_eSPI library's `User_Setup.h`. Verify the display variant.
6. Open [Desk-XIAO.ino](Firmware/Desk-XIAO/Desk-XIAO.ino). Keep the .ino file and all companion C++ files in the same folder.
7. Select the USB port, verify the sketch, and upload.

Alternatively, download [Desk-XIAO-Full.ino](https://github.com/Robonavigators/Desk-XIAO/releases/latest/download/Desk-XIAO-Full.ino) from the latest release and open it in Arduino IDE. Put it in a folder named `Desk-XIAO-Full` (the IDE can do this for you). It includes the complete firmware, dashboard HTML and weather certificates in one file; the board package, libraries and TFT_eSPI setup listed above are still required. The modular firmware remains the maintained source.

#### Dependency versions

GitHub Actions uses the following version pins:

| Package or library | Version |
| --- | --- |
| ESP32 board package | 3.3.5 |
| TFT_eSPI | 2.5.43 |
| ArduinoJson | 7.4.3 |
| PubSubClient | 2.8 |
| DHT sensor library | 1.4.7 |
| Adafruit Unified Sensor | 1.2.0 |

WiFi, WebServer, ESPmDNS, DNSServer, Preferences, HTTPClient, WiFiClientSecure and ArduinoOTA are provided by the ESP32 board package.

### Build with Arduino CLI

With the board package and libraries installed, and TFT_eSPI configured, run from the repository root:

```sh
arduino-cli compile --fqbn esp32:esp32:XIAO_ESP32S3 Firmware/Desk-XIAO
```

The [GitHub Actions workflow](.github/workflows/build.yml) installs the required packages, caches dependencies, checks that the embedded dashboard matches its HTML source, compiles both the modular firmware and generated single-file sketch, and publishes the full and OTA binaries, single-file sketch and checksums after a successful main-branch build. Pull request builds do not publish releases.

### Wireless firmware updates (OTA)

After installing an OTA-capable full build once over USB, the device checks GitHub for newer published builds when connected and periodically thereafter. The dashboard shows the current build, latest build and progress.

To update, use Quick Actions → Wi-Fi Setup and join the setup hotspot while the device is connected to the internet. Open Settings, check for updates, then select Update firmware. Keep power connected. The device verifies the release's GitHub HTTPS metadata and SHA-256 digest before selecting the inactive application partition for reboot.

Release files:

- `Desk-XIAO.bin` — complete USB flash image at address `0x0`.
- `Desk-XIAO-OTA.bin` — application-only wireless update. Do not flash it at `0x0`.
- `Desk-XIAO-Full.ino` — complete single-file Arduino source, generated and compile-checked by GitHub Actions.
- `SHA256SUMS.txt` — SHA-256 checksums for all three files.

The device accepts only newer compatible builds from this repository. The running firmware is left intact if download or checksum verification fails. Automatic rollback after boot depends on the installed bootloader's rollback support; USB recovery remains available. This is experimental and has not been hardware tested. GitHub TLS authentication and the release digest are not a separate offline firmware signature.

## First boot

The display shows **Desk-XIAO** and **Starting...** while the device starts and waits for Wi-Fi or the setup hotspot.

With no saved Wi-Fi configuration, Desk-XIAO opens its own setup access point. Its name is `Desk-XIAO-XXXX`, with the last four hexadecimal characters of the Wi-Fi station MAC address.

Join this hotspot using the random password shown on the display and open [http://192.168.4.1](http://192.168.4.1). Choose a 2.4 GHz Wi-Fi network, enter the password, and configure your location. You can also save a backup Wi-Fi network. Save and let the device restart.

## Dashboard

On the regular network, open [http://desk-xiao.local](http://desk-xiao.local) or use the IP address assigned by your router. The dashboard shows live status information. Configuration changes and physical buzzer tests are restricted to the setup hotspot.

The selected display color applies to all TFT text, including startup, alarms, status and recovery screens. Dark colors use a light background for readability; other colors use a dark background.

To change Wi-Fi or other settings, triple tap the touch sensor to open quick actions, select Wi-Fi Setup with single taps and confirm with a double tap. The device restarts into a setup session.

## Screens and touch controls

| Gesture | Action |
| --- | --- |
| Single tap | Move to the next screen or item |
| Double tap | Perform the current screen's action |
| Triple tap | Open quick actions, or hide the Wi-Fi recovery display |
| Hold for about one second | Bring back a dismissed recovery display |
| Single tap during an alarm | Stop the alarm |
| Double tap during an alarm | Snooze for five minutes |

### Screen-specific actions

| Screen | Double-tap action |
| --- | --- |
| Clock | Switch between 12-hour and 24-hour time |
| Weather | Refresh the weather |
| Forecast | Move to the next forecast day |
| Alarms | Toggle the selected alarm |
| Robot eyes | Change expression |

A single tap moves through screens or through the saved alarms. A triple tap opens or closes quick actions during normal operation. While that menu is open, single taps move the selection and a double tap confirms it.

The quick actions menu includes Wi-Fi Setup, Refresh Weather, an alarm master toggle, Robot Eyes, Clock, Restart and Exit. Restart requires confirmation.

Alarm controls take priority over normal screen shortcuts.

### Deep sleep

The deep-sleep routine displays **Going to Deep Sleep** and **Zzz** for about 1.5 seconds before blanking the display. Deep sleep is not triggered during normal operation, so software alarms remain available.

## Weather and alarms

Configure your city, optional state/region and country from the setup portal. OpenWeatherMap can be enabled with an API key; Open-Meteo is used as a fallback. Weather data depends on an internet connection and the providers being available.

The clock synchronizes via internet time servers. Alarms need a valid clock, and up to ten alarms can be configured. The device uses eight original PWM alert patterns through a passive buzzer.

## Wi-Fi recovery

If the saved network disconnects, the device tries to reconnect. A backup network can be used if configured.

After roughly 30 seconds offline, the recovery hotspot opens while reconnection attempts continue. The hotspot closes once connectivity is restored. A manually requested setup session stays open for up to ten minutes while connected.

While the recovery display is visible during an offline or setup-required state, triple tap to dismiss it without stopping recovery. Hold the touch sensor for about one second to bring it back and see the password again.


## Home Assistant

Home Assistant integration is optional. Desk-XIAO uses MQTT Discovery, so it does not require a separate custom integration.

### Setup

1. Run an MQTT broker on the local network.
2. Enable the MQTT integration in Home Assistant and connect it to that broker.
3. Open Desk-XIAO's setup hotspot and enter the MQTT broker address, port and credentials, where required.
4. Save the configuration and reconnect the device to Wi-Fi.
5. Check the MQTT integration in Home Assistant for discovered devices and entities.

The default MQTT port is 1883. Use your own broker's settings rather than a public broker.

### Supported entities

The firmware provides discovery for room temperature, humidity, screen selection, alarm enable/disable and alarm activity. Backlight control is available only when the optional PWM hardware and firmware configuration are enabled.

### Compatibility and security

The internal MQTT topic prefix and NVS namespace still use `deskbuddy` for compatibility with earlier firmware. The public-facing device name is Desk-XIAO.

MQTT currently uses an ordinary TCP connection, not TLS. Keep the broker and device on a trusted local network, use appropriate broker authentication, and do not expose the broker or dashboard directly to the internet.

Actual entity behavior still needs physical device testing.

## Troubleshooting

| Problem | What to check |
| --- | --- |
| Cannot find the hotspot | Allow the board time to start or enter recovery. Check the power and display. |
| Cannot join Wi-Fi | Confirm the SSID, password and 2.4 GHz support. |
| `desk-xiao.local` does not open | Use the IP from your router. Some networks do not support mDNS. |
| Two Desk-XIAO units have the same hostname | Use their separate IP addresses. The hostname is fixed. |
| Clock or weather is unavailable | Check internet access and configured location. |
| Blank or incorrectly colored TFT | Confirm wiring and select the correct TFT_eSPI panel configuration. |
| Touch does not respond | Check D4, power, shared ground and active-HIGH momentary mode. |
| No alarm sound | Check the alarm is enabled, the clock is valid and the passive buzzer is wired to D5. |

These are troubleshooting checks, not a guarantee that every module variant is compatible. Physical firmware testing is still pending.

## Firmware development

The Arduino sketch is kept in [Firmware/Desk-XIAO](Firmware/Desk-XIAO). It contains the main startup and control loop and separate C++ modules.

| File or module | Responsibility |
| --- | --- |
| Desk-XIAO.ino | Startup and main control loop |
| Config.h | Pin assignments, timings and build options |
| State.h / State.cpp | Shared data and device state |
| Settings | Persistent settings stored in NVS |
| WiFiRecovery | Wi-Fi connection, recovery hotspot and network services |
| Portal | Local web server and configuration API |
| Dashboard | Embedded dashboard HTML |
| Display | TFT screens and backlight |
| Touch | Tap and hold gestures |
| Alarm | Alarm scheduling and PWM buzzer |
| Weather | Location and weather requests |
| Certificates | Public CA roots used for weather HTTPS |
| Mqtt | MQTT and Home Assistant discovery |
| System | Health checks and experimental thermal management |
| FirmwareUpdate | GitHub release checks and verified OTA installation |
| Utilities | Common helpers and device identity |

The `App.h` header brings the module declarations together. Each module has its own header. Weather HTTP operations run in a background FreeRTOS task; the main loop polls the result rather than blocking on a network request.

### Dashboard changes

Edit [web/dashboard.html](web/dashboard.html). The firmware serves this page from flash. After editing, regenerate the embedded C++ source from the repository root:

```sh
python3 tools/embed_dashboard.py
```

Do not change the generated `Dashboard.cpp` by hand. The CI workflow verifies it is synchronized with the source HTML.

## Privacy and network security

- The default hostname is `desk-xiao.local`. The setup SSID contains the last four hexadecimal characters of the station MAC.
- Wi-Fi, MQTT and weather credentials are configured on the device and stored in ESP32 NVS. No personal credentials ship in the source; NVS is not encrypted by this application.
- The web dashboard uses HTTP. Write operations and sound tests are restricted to the setup hotspot.
- Weather requests use HTTPS and validate remote certificates against embedded public CA roots in `Certificates.cpp`. These roots may require updates as providers change certificates.
- MQTT uses ordinary TCP. Keep the broker and dashboard on a trusted network.
- ArduinoOTA is disabled unless a password is configured.

## Limitations

- The firmware has passed automated compilation but has not been validated on actual hardware.
- Experimental CPU thermal throttling and the optional BC558 backlight driver are not production-validated. Thermal thresholds are not hardware safety limits.
- Alarms need a valid clock. There is no independent battery-backed RTC.
- The fixed mDNS hostname may conflict when several Desk-XIAO devices are used.
- The ST7735 panel variant and backlight arrangement must be verified on the physical build.

## Contributing

Found a bug or have an improvement in mind? Open an [issue](https://github.com/Robonavigators/Desk-XIAO/issues) or submit a pull request. Build using the [documented versions](#dependency-versions). Test the affected features on hardware where available, including reboot and Wi-Fi recovery when changing network or settings code.

When reporting a problem, include the exact firmware tag, hardware board and display variant, steps to reproduce and useful serial messages. Remove credentials, setup hotspot passwords and API keys from logs. The setup password may appear in serial output.

## Credits

Made by **Rayyan Sharfaz Sait**, one of the founders of **Robonavigators**.

Released under the [MIT License](LICENSE).
 SHA256SUMS.txt | sha256sum -c -
```

On macOS you can use `shasum -a 256 -c SHA256SUMS.txt`.

### Build with Arduino IDE

1. Clone the repository or download its source.
2. Install the **esp32 by Espressif Systems** board package. Add the Espressif package index to Arduino IDE's Boards Manager URLs if necessary: `https://espressif.github.io/arduino-esp32/package_esp32_index.json`.
3. Select **XIAO_ESP32S3**.
4. Install the libraries listed below with the Library Manager.
5. Copy [TFT_eSPI_User_Setup.h](config/TFT_eSPI_User_Setup.h) to the TFT_eSPI library's `User_Setup.h`. Verify the display variant.
6. Open [Desk-XIAO.ino](Firmware/Desk-XIAO/Desk-XIAO.ino). Keep the .ino file and all companion C++ files in the same folder.
7. Select the USB port, verify the sketch, and upload.

#### Dependency versions

GitHub Actions uses the following version pins:

| Package or library | Version |
| --- | --- |
| ESP32 board package | 3.3.5 |
| TFT_eSPI | 2.5.43 |
| ArduinoJson | 7.4.3 |
| PubSubClient | 2.8 |
| DHT sensor library | 1.4.7 |
| Adafruit Unified Sensor | 1.2.0 |

WiFi, WebServer, ESPmDNS, DNSServer, Preferences, HTTPClient, WiFiClientSecure and ArduinoOTA are provided by the ESP32 board package.

### Build with Arduino CLI

With the board package and libraries installed, and TFT_eSPI configured, run from the repository root:

```sh
arduino-cli compile --fqbn esp32:esp32:XIAO_ESP32S3 Firmware/Desk-XIAO
```

The [GitHub Actions workflow](.github/workflows/build.yml) installs the required packages, caches dependencies, checks that the embedded dashboard matches its HTML source, compiles the firmware and publishes the full and OTA binaries and checksums after a successful main-branch build. Pull request builds do not publish releases.

### Wireless firmware updates (OTA)

After installing an OTA-capable full build once over USB, the device checks GitHub for newer published builds when connected and periodically thereafter. The dashboard shows the current build, latest build and progress.

To update, use Quick Actions → Wi-Fi Setup and join the setup hotspot while the device is connected to the internet. Open Settings, check for updates, then select Update firmware. Keep power connected. The device verifies the release's GitHub HTTPS metadata and SHA-256 digest before selecting the inactive application partition for reboot.

Release files:

- `Desk-XIAO.bin` — complete USB flash image at address `0x0`.
- `Desk-XIAO-OTA.bin` — application-only wireless update. Do not flash it at `0x0`.
- `SHA256SUMS.txt` — SHA-256 checksums.

The device accepts only newer compatible builds from this repository. The running firmware is left intact if download or checksum verification fails. Automatic rollback after boot depends on the installed bootloader's rollback support; USB recovery remains available. This is experimental and has not been hardware tested. GitHub TLS authentication and the release digest are not a separate offline firmware signature.

## First boot

The display shows **Desk-XIAO** and **Starting...** while the device starts and waits for Wi-Fi or the setup hotspot.

With no saved Wi-Fi configuration, Desk-XIAO opens its own setup access point. Its name is `Desk-XIAO-XXXX`, with the last four hexadecimal characters of the Wi-Fi station MAC address.

Join this hotspot using the random password shown on the display and open [http://192.168.4.1](http://192.168.4.1). Choose a 2.4 GHz Wi-Fi network, enter the password, and configure your location. You can also save a backup Wi-Fi network. Save and let the device restart.

## Dashboard

On the regular network, open [http://desk-xiao.local](http://desk-xiao.local) or use the IP address assigned by your router. The dashboard shows live status information. Configuration changes and physical buzzer tests are restricted to the setup hotspot.

The selected display color applies to all TFT text, including startup, alarms, status and recovery screens. Dark colors use a light background for readability; other colors use a dark background.

To change Wi-Fi or other settings, triple tap the touch sensor to open quick actions, select Wi-Fi Setup with single taps and confirm with a double tap. The device restarts into a setup session.

## Screens and touch controls

| Gesture | Action |
| --- | --- |
| Single tap | Move to the next screen or item |
| Double tap | Perform the current screen's action |
| Triple tap | Open quick actions, or hide the Wi-Fi recovery display |
| Hold for about one second | Bring back a dismissed recovery display |
| Single tap during an alarm | Stop the alarm |
| Double tap during an alarm | Snooze for five minutes |

### Screen-specific actions

| Screen | Double-tap action |
| --- | --- |
| Clock | Switch between 12-hour and 24-hour time |
| Weather | Refresh the weather |
| Forecast | Move to the next forecast day |
| Alarms | Toggle the selected alarm |
| Robot eyes | Change expression |

A single tap moves through screens or through the saved alarms. A triple tap opens or closes quick actions during normal operation. While that menu is open, single taps move the selection and a double tap confirms it.

The quick actions menu includes Wi-Fi Setup, Refresh Weather, an alarm master toggle, Robot Eyes, Clock, Restart and Exit. Restart requires confirmation.

Alarm controls take priority over normal screen shortcuts.

### Deep sleep

The deep-sleep routine displays **Going to Deep Sleep** and **Zzz** for about 1.5 seconds before blanking the display. Deep sleep is not triggered during normal operation, so software alarms remain available.

## Weather and alarms

Configure your city, optional state/region and country from the setup portal. OpenWeatherMap can be enabled with an API key; Open-Meteo is used as a fallback. Weather data depends on an internet connection and the providers being available.

The clock synchronizes via internet time servers. Alarms need a valid clock, and up to ten alarms can be configured. The device uses eight original PWM alert patterns through a passive buzzer.

## Wi-Fi recovery

If the saved network disconnects, the device tries to reconnect. A backup network can be used if configured.

After roughly 30 seconds offline, the recovery hotspot opens while reconnection attempts continue. The hotspot closes once connectivity is restored. A manually requested setup session stays open for up to ten minutes while connected.

While the recovery display is visible during an offline or setup-required state, triple tap to dismiss it without stopping recovery. Hold the touch sensor for about one second to bring it back and see the password again.


## Home Assistant

Home Assistant integration is optional. Desk-XIAO uses MQTT Discovery, so it does not require a separate custom integration.

### Setup

1. Run an MQTT broker on the local network.
2. Enable the MQTT integration in Home Assistant and connect it to that broker.
3. Open Desk-XIAO's setup hotspot and enter the MQTT broker address, port and credentials, where required.
4. Save the configuration and reconnect the device to Wi-Fi.
5. Check the MQTT integration in Home Assistant for discovered devices and entities.

The default MQTT port is 1883. Use your own broker's settings rather than a public broker.

### Supported entities

The firmware provides discovery for room temperature, humidity, screen selection, alarm enable/disable and alarm activity. Backlight control is available only when the optional PWM hardware and firmware configuration are enabled.

### Compatibility and security

The internal MQTT topic prefix and NVS namespace still use `deskbuddy` for compatibility with earlier firmware. The public-facing device name is Desk-XIAO.

MQTT currently uses an ordinary TCP connection, not TLS. Keep the broker and device on a trusted local network, use appropriate broker authentication, and do not expose the broker or dashboard directly to the internet.

Actual entity behavior still needs physical device testing.

## Troubleshooting

| Problem | What to check |
| --- | --- |
| Cannot find the hotspot | Allow the board time to start or enter recovery. Check the power and display. |
| Cannot join Wi-Fi | Confirm the SSID, password and 2.4 GHz support. |
| `desk-xiao.local` does not open | Use the IP from your router. Some networks do not support mDNS. |
| Two Desk-XIAO units have the same hostname | Use their separate IP addresses. The hostname is fixed. |
| Clock or weather is unavailable | Check internet access and configured location. |
| Blank or incorrectly colored TFT | Confirm wiring and select the correct TFT_eSPI panel configuration. |
| Touch does not respond | Check D4, power, shared ground and active-HIGH momentary mode. |
| No alarm sound | Check the alarm is enabled, the clock is valid and the passive buzzer is wired to D5. |

These are troubleshooting checks, not a guarantee that every module variant is compatible. Physical firmware testing is still pending.

## Firmware development

The Arduino sketch is kept in [Firmware/Desk-XIAO](Firmware/Desk-XIAO). It contains the main startup and control loop and separate C++ modules.

| File or module | Responsibility |
| --- | --- |
| Desk-XIAO.ino | Startup and main control loop |
| Config.h | Pin assignments, timings and build options |
| State.h / State.cpp | Shared data and device state |
| Settings | Persistent settings stored in NVS |
| WiFiRecovery | Wi-Fi connection, recovery hotspot and network services |
| Portal | Local web server and configuration API |
| Dashboard | Embedded dashboard HTML |
| Display | TFT screens and backlight |
| Touch | Tap and hold gestures |
| Alarm | Alarm scheduling and PWM buzzer |
| Weather | Location and weather requests |
| Certificates | Public CA roots used for weather HTTPS |
| Mqtt | MQTT and Home Assistant discovery |
| System | Health checks and experimental thermal management |
| FirmwareUpdate | GitHub release checks and verified OTA installation |
| Utilities | Common helpers and device identity |

The `App.h` header brings the module declarations together. Each module has its own header. Weather HTTP operations run in a background FreeRTOS task; the main loop polls the result rather than blocking on a network request.

### Dashboard changes

Edit [web/dashboard.html](web/dashboard.html). The firmware serves this page from flash. After editing, regenerate the embedded C++ source from the repository root:

```sh
python3 tools/embed_dashboard.py
```

Do not change the generated `Dashboard.cpp` by hand. The CI workflow verifies it is synchronized with the source HTML.

## Privacy and network security

- The default hostname is `desk-xiao.local`. The setup SSID contains the last four hexadecimal characters of the station MAC.
- Wi-Fi, MQTT and weather credentials are configured on the device and stored in ESP32 NVS. No personal credentials ship in the source; NVS is not encrypted by this application.
- The web dashboard uses HTTP. Write operations and sound tests are restricted to the setup hotspot.
- Weather requests use HTTPS and validate remote certificates against embedded public CA roots in `Certificates.cpp`. These roots may require updates as providers change certificates.
- MQTT uses ordinary TCP. Keep the broker and dashboard on a trusted network.
- ArduinoOTA is disabled unless a password is configured.

## Limitations

- The firmware has passed automated compilation but has not been validated on actual hardware.
- Experimental CPU thermal throttling and the optional BC558 backlight driver are not production-validated. Thermal thresholds are not hardware safety limits.
- Alarms need a valid clock. There is no independent battery-backed RTC.
- The fixed mDNS hostname may conflict when several Desk-XIAO devices are used.
- The ST7735 panel variant and backlight arrangement must be verified on the physical build.

## Contributing

Found a bug or have an improvement in mind? Open an [issue](https://github.com/Robonavigators/Desk-XIAO/issues) or submit a pull request. Build using the [documented versions](#dependency-versions). Test the affected features on hardware where available, including reboot and Wi-Fi recovery when changing network or settings code.

When reporting a problem, include the exact firmware tag, hardware board and display variant, steps to reproduce and useful serial messages. Remove credentials, setup hotspot passwords and API keys from logs. The setup password may appear in serial output.

## Credits

Made by **Rayyan Sharfaz Sait**, one of the founders of **Robonavigators**.

Released under the [MIT License](LICENSE).
 SHA256SUMS.txt | shasum -a 256 -c -`.

### Build with Arduino IDE

1. Clone the repository or download its source.
2. Install the **esp32 by Espressif Systems** board package. Add the Espressif package index to Arduino IDE's Boards Manager URLs if necessary: `https://espressif.github.io/arduino-esp32/package_esp32_index.json`.
3. Select **XIAO_ESP32S3**.
4. Install the libraries listed below with the Library Manager.
5. Copy [TFT_eSPI_User_Setup.h](config/TFT_eSPI_User_Setup.h) to the TFT_eSPI library's `User_Setup.h`. Verify the display variant.
6. Open [Desk-XIAO.ino](Firmware/Desk-XIAO/Desk-XIAO.ino). Keep the .ino file and all companion C++ files in the same folder.
7. Select the USB port, verify the sketch, and upload.

#### Dependency versions

GitHub Actions uses the following version pins:

| Package or library | Version |
| --- | --- |
| ESP32 board package | 3.3.5 |
| TFT_eSPI | 2.5.43 |
| ArduinoJson | 7.4.3 |
| PubSubClient | 2.8 |
| DHT sensor library | 1.4.7 |
| Adafruit Unified Sensor | 1.2.0 |

WiFi, WebServer, ESPmDNS, DNSServer, Preferences, HTTPClient, WiFiClientSecure and ArduinoOTA are provided by the ESP32 board package.

### Build with Arduino CLI

With the board package and libraries installed, and TFT_eSPI configured, run from the repository root:

```sh
arduino-cli compile --fqbn esp32:esp32:XIAO_ESP32S3 Firmware/Desk-XIAO
```

The [GitHub Actions workflow](.github/workflows/build.yml) installs the required packages, caches dependencies, checks that the embedded dashboard matches its HTML source, compiles the firmware and publishes the full and OTA binaries and checksums after a successful main-branch build. Pull request builds do not publish releases.

### Wireless firmware updates (OTA)

After installing an OTA-capable full build once over USB, the device checks GitHub for newer published builds when connected and periodically thereafter. The dashboard shows the current build, latest build and progress.

To update, use Quick Actions → Wi-Fi Setup and join the setup hotspot while the device is connected to the internet. Open Settings, check for updates, then select Update firmware. Keep power connected. The device verifies the release's GitHub HTTPS metadata and SHA-256 digest before selecting the inactive application partition for reboot.

Release files:

- `Desk-XIAO.bin` — complete USB flash image at address `0x0`.
- `Desk-XIAO-OTA.bin` — application-only wireless update. Do not flash it at `0x0`.
- `SHA256SUMS.txt` — SHA-256 checksums.

The device accepts only newer compatible builds from this repository. The running firmware is left intact if download or checksum verification fails. Automatic rollback after boot depends on the installed bootloader's rollback support; USB recovery remains available. This is experimental and has not been hardware tested. GitHub TLS authentication and the release digest are not a separate offline firmware signature.

## First boot

The display shows **Desk-XIAO** and **Starting...** while the device starts and waits for Wi-Fi or the setup hotspot.

With no saved Wi-Fi configuration, Desk-XIAO opens its own setup access point. Its name is `Desk-XIAO-XXXX`, with the last four hexadecimal characters of the Wi-Fi station MAC address.

Join this hotspot using the random password shown on the display and open [http://192.168.4.1](http://192.168.4.1). Choose a 2.4 GHz Wi-Fi network, enter the password, and configure your location. You can also save a backup Wi-Fi network. Save and let the device restart.

## Dashboard

On the regular network, open [http://desk-xiao.local](http://desk-xiao.local) or use the IP address assigned by your router. The dashboard shows live status information. Configuration changes and physical buzzer tests are restricted to the setup hotspot.

The selected display color applies to all TFT text, including startup, alarms, status and recovery screens. Dark colors use a light background for readability; other colors use a dark background.

To change Wi-Fi or other settings, triple tap the touch sensor to open quick actions, select Wi-Fi Setup with single taps and confirm with a double tap. The device restarts into a setup session.

## Screens and touch controls

| Gesture | Action |
| --- | --- |
| Single tap | Move to the next screen or item |
| Double tap | Perform the current screen's action |
| Triple tap | Open quick actions, or hide the Wi-Fi recovery display |
| Hold for about one second | Bring back a dismissed recovery display |
| Single tap during an alarm | Stop the alarm |
| Double tap during an alarm | Snooze for five minutes |

### Screen-specific actions

| Screen | Double-tap action |
| --- | --- |
| Clock | Switch between 12-hour and 24-hour time |
| Weather | Refresh the weather |
| Forecast | Move to the next forecast day |
| Alarms | Toggle the selected alarm |
| Robot eyes | Change expression |

A single tap moves through screens or through the saved alarms. A triple tap opens or closes quick actions during normal operation. While that menu is open, single taps move the selection and a double tap confirms it.

The quick actions menu includes Wi-Fi Setup, Refresh Weather, an alarm master toggle, Robot Eyes, Clock, Restart and Exit. Restart requires confirmation.

Alarm controls take priority over normal screen shortcuts.

### Deep sleep

The deep-sleep routine displays **Going to Deep Sleep** and **Zzz** for about 1.5 seconds before blanking the display. Deep sleep is not triggered during normal operation, so software alarms remain available.

## Weather and alarms

Configure your city, optional state/region and country from the setup portal. OpenWeatherMap can be enabled with an API key; Open-Meteo is used as a fallback. Weather data depends on an internet connection and the providers being available.

The clock synchronizes via internet time servers. Alarms need a valid clock, and up to ten alarms can be configured. The device uses eight original PWM alert patterns through a passive buzzer.

## Wi-Fi recovery

If the saved network disconnects, the device tries to reconnect. A backup network can be used if configured.

After roughly 30 seconds offline, the recovery hotspot opens while reconnection attempts continue. The hotspot closes once connectivity is restored. A manually requested setup session stays open for up to ten minutes while connected.

While the recovery display is visible during an offline or setup-required state, triple tap to dismiss it without stopping recovery. Hold the touch sensor for about one second to bring it back and see the password again.


## Home Assistant

Home Assistant integration is optional. Desk-XIAO uses MQTT Discovery, so it does not require a separate custom integration.

### Setup

1. Run an MQTT broker on the local network.
2. Enable the MQTT integration in Home Assistant and connect it to that broker.
3. Open Desk-XIAO's setup hotspot and enter the MQTT broker address, port and credentials, where required.
4. Save the configuration and reconnect the device to Wi-Fi.
5. Check the MQTT integration in Home Assistant for discovered devices and entities.

The default MQTT port is 1883. Use your own broker's settings rather than a public broker.

### Supported entities

The firmware provides discovery for room temperature, humidity, screen selection, alarm enable/disable and alarm activity. Backlight control is available only when the optional PWM hardware and firmware configuration are enabled.

### Compatibility and security

The internal MQTT topic prefix and NVS namespace still use `deskbuddy` for compatibility with earlier firmware. The public-facing device name is Desk-XIAO.

MQTT currently uses an ordinary TCP connection, not TLS. Keep the broker and device on a trusted local network, use appropriate broker authentication, and do not expose the broker or dashboard directly to the internet.

Actual entity behavior still needs physical device testing.

## Troubleshooting

| Problem | What to check |
| --- | --- |
| Cannot find the hotspot | Allow the board time to start or enter recovery. Check the power and display. |
| Cannot join Wi-Fi | Confirm the SSID, password and 2.4 GHz support. |
| `desk-xiao.local` does not open | Use the IP from your router. Some networks do not support mDNS. |
| Two Desk-XIAO units have the same hostname | Use their separate IP addresses. The hostname is fixed. |
| Clock or weather is unavailable | Check internet access and configured location. |
| Blank or incorrectly colored TFT | Confirm wiring and select the correct TFT_eSPI panel configuration. |
| Touch does not respond | Check D4, power, shared ground and active-HIGH momentary mode. |
| No alarm sound | Check the alarm is enabled, the clock is valid and the passive buzzer is wired to D5. |

These are troubleshooting checks, not a guarantee that every module variant is compatible. Physical firmware testing is still pending.

## Firmware development

The Arduino sketch is kept in [Firmware/Desk-XIAO](Firmware/Desk-XIAO). It contains the main startup and control loop and separate C++ modules.

| File or module | Responsibility |
| --- | --- |
| Desk-XIAO.ino | Startup and main control loop |
| Config.h | Pin assignments, timings and build options |
| State.h / State.cpp | Shared data and device state |
| Settings | Persistent settings stored in NVS |
| WiFiRecovery | Wi-Fi connection, recovery hotspot and network services |
| Portal | Local web server and configuration API |
| Dashboard | Embedded dashboard HTML |
| Display | TFT screens and backlight |
| Touch | Tap and hold gestures |
| Alarm | Alarm scheduling and PWM buzzer |
| Weather | Location and weather requests |
| Certificates | Public CA roots used for weather HTTPS |
| Mqtt | MQTT and Home Assistant discovery |
| System | Health checks and experimental thermal management |
| FirmwareUpdate | GitHub release checks and verified OTA installation |
| Utilities | Common helpers and device identity |

The `App.h` header brings the module declarations together. Each module has its own header. Weather HTTP operations run in a background FreeRTOS task; the main loop polls the result rather than blocking on a network request.

### Dashboard changes

Edit [web/dashboard.html](web/dashboard.html). The firmware serves this page from flash. After editing, regenerate the embedded C++ source from the repository root:

```sh
python3 tools/embed_dashboard.py
```

Do not change the generated `Dashboard.cpp` by hand. The CI workflow verifies it is synchronized with the source HTML.

## Privacy and network security

- The default hostname is `desk-xiao.local`. The setup SSID contains the last four hexadecimal characters of the station MAC.
- Wi-Fi, MQTT and weather credentials are configured on the device and stored in ESP32 NVS. No personal credentials ship in the source; NVS is not encrypted by this application.
- The web dashboard uses HTTP. Write operations and sound tests are restricted to the setup hotspot.
- Weather requests use HTTPS and validate remote certificates against embedded public CA roots in `Certificates.cpp`. These roots may require updates as providers change certificates.
- MQTT uses ordinary TCP. Keep the broker and dashboard on a trusted network.
- ArduinoOTA is disabled unless a password is configured.

## Limitations

- The firmware has passed automated compilation but has not been validated on actual hardware.
- Experimental CPU thermal throttling and the optional BC558 backlight driver are not production-validated. Thermal thresholds are not hardware safety limits.
- Alarms need a valid clock. There is no independent battery-backed RTC.
- The fixed mDNS hostname may conflict when several Desk-XIAO devices are used.
- The ST7735 panel variant and backlight arrangement must be verified on the physical build.

## Contributing

Found a bug or have an improvement in mind? Open an [issue](https://github.com/Robonavigators/Desk-XIAO/issues) or submit a pull request. Build using the [documented versions](#dependency-versions). Test the affected features on hardware where available, including reboot and Wi-Fi recovery when changing network or settings code.

When reporting a problem, include the exact firmware tag, hardware board and display variant, steps to reproduce and useful serial messages. Remove credentials, setup hotspot passwords and API keys from logs. The setup password may appear in serial output.

## Credits

Made by **Rayyan Sharfaz Sait**, one of the founders of **Robonavigators**.

Released under the [MIT License](LICENSE).
 SHA256SUMS.txt | sha256sum -c -
```

On macOS you can use `shasum -a 256 -c SHA256SUMS.txt`.

### Build with Arduino IDE

1. Clone the repository or download its source.
2. Install the **esp32 by Espressif Systems** board package. Add the Espressif package index to Arduino IDE's Boards Manager URLs if necessary: `https://espressif.github.io/arduino-esp32/package_esp32_index.json`.
3. Select **XIAO_ESP32S3**.
4. Install the libraries listed below with the Library Manager.
5. Copy [TFT_eSPI_User_Setup.h](config/TFT_eSPI_User_Setup.h) to the TFT_eSPI library's `User_Setup.h`. Verify the display variant.
6. Open [Desk-XIAO.ino](Firmware/Desk-XIAO/Desk-XIAO.ino). Keep the .ino file and all companion C++ files in the same folder.
7. Select the USB port, verify the sketch, and upload.

#### Dependency versions

GitHub Actions uses the following version pins:

| Package or library | Version |
| --- | --- |
| ESP32 board package | 3.3.5 |
| TFT_eSPI | 2.5.43 |
| ArduinoJson | 7.4.3 |
| PubSubClient | 2.8 |
| DHT sensor library | 1.4.7 |
| Adafruit Unified Sensor | 1.2.0 |

WiFi, WebServer, ESPmDNS, DNSServer, Preferences, HTTPClient, WiFiClientSecure and ArduinoOTA are provided by the ESP32 board package.

### Build with Arduino CLI

With the board package and libraries installed, and TFT_eSPI configured, run from the repository root:

```sh
arduino-cli compile --fqbn esp32:esp32:XIAO_ESP32S3 Firmware/Desk-XIAO
```

The [GitHub Actions workflow](.github/workflows/build.yml) installs the required packages, caches dependencies, checks that the embedded dashboard matches its HTML source, compiles the firmware and publishes the full and OTA binaries and checksums after a successful main-branch build. Pull request builds do not publish releases.

### Wireless firmware updates (OTA)

After installing an OTA-capable full build once over USB, the device checks GitHub for newer published builds when connected and periodically thereafter. The dashboard shows the current build, latest build and progress.

To update, use Quick Actions → Wi-Fi Setup and join the setup hotspot while the device is connected to the internet. Open Settings, check for updates, then select Update firmware. Keep power connected. The device verifies the release's GitHub HTTPS metadata and SHA-256 digest before selecting the inactive application partition for reboot.

Release files:

- `Desk-XIAO.bin` — complete USB flash image at address `0x0`.
- `Desk-XIAO-OTA.bin` — application-only wireless update. Do not flash it at `0x0`.
- `SHA256SUMS.txt` — SHA-256 checksums.

The device accepts only newer compatible builds from this repository. The running firmware is left intact if download or checksum verification fails. Automatic rollback after boot depends on the installed bootloader's rollback support; USB recovery remains available. This is experimental and has not been hardware tested. GitHub TLS authentication and the release digest are not a separate offline firmware signature.

## First boot

The display shows **Desk-XIAO** and **Starting...** while the device starts and waits for Wi-Fi or the setup hotspot.

With no saved Wi-Fi configuration, Desk-XIAO opens its own setup access point. Its name is `Desk-XIAO-XXXX`, with the last four hexadecimal characters of the Wi-Fi station MAC address.

Join this hotspot using the random password shown on the display and open [http://192.168.4.1](http://192.168.4.1). Choose a 2.4 GHz Wi-Fi network, enter the password, and configure your location. You can also save a backup Wi-Fi network. Save and let the device restart.

## Dashboard

On the regular network, open [http://desk-xiao.local](http://desk-xiao.local) or use the IP address assigned by your router. The dashboard shows live status information. Configuration changes and physical buzzer tests are restricted to the setup hotspot.

The selected display color applies to all TFT text, including startup, alarms, status and recovery screens. Dark colors use a light background for readability; other colors use a dark background.

To change Wi-Fi or other settings, triple tap the touch sensor to open quick actions, select Wi-Fi Setup with single taps and confirm with a double tap. The device restarts into a setup session.

## Screens and touch controls

| Gesture | Action |
| --- | --- |
| Single tap | Move to the next screen or item |
| Double tap | Perform the current screen's action |
| Triple tap | Open quick actions, or hide the Wi-Fi recovery display |
| Hold for about one second | Bring back a dismissed recovery display |
| Single tap during an alarm | Stop the alarm |
| Double tap during an alarm | Snooze for five minutes |

### Screen-specific actions

| Screen | Double-tap action |
| --- | --- |
| Clock | Switch between 12-hour and 24-hour time |
| Weather | Refresh the weather |
| Forecast | Move to the next forecast day |
| Alarms | Toggle the selected alarm |
| Robot eyes | Change expression |

A single tap moves through screens or through the saved alarms. A triple tap opens or closes quick actions during normal operation. While that menu is open, single taps move the selection and a double tap confirms it.

The quick actions menu includes Wi-Fi Setup, Refresh Weather, an alarm master toggle, Robot Eyes, Clock, Restart and Exit. Restart requires confirmation.

Alarm controls take priority over normal screen shortcuts.

### Deep sleep

The deep-sleep routine displays **Going to Deep Sleep** and **Zzz** for about 1.5 seconds before blanking the display. Deep sleep is not triggered during normal operation, so software alarms remain available.

## Weather and alarms

Configure your city, optional state/region and country from the setup portal. OpenWeatherMap can be enabled with an API key; Open-Meteo is used as a fallback. Weather data depends on an internet connection and the providers being available.

The clock synchronizes via internet time servers. Alarms need a valid clock, and up to ten alarms can be configured. The device uses eight original PWM alert patterns through a passive buzzer.

## Wi-Fi recovery

If the saved network disconnects, the device tries to reconnect. A backup network can be used if configured.

After roughly 30 seconds offline, the recovery hotspot opens while reconnection attempts continue. The hotspot closes once connectivity is restored. A manually requested setup session stays open for up to ten minutes while connected.

While the recovery display is visible during an offline or setup-required state, triple tap to dismiss it without stopping recovery. Hold the touch sensor for about one second to bring it back and see the password again.


## Home Assistant

Home Assistant integration is optional. Desk-XIAO uses MQTT Discovery, so it does not require a separate custom integration.

### Setup

1. Run an MQTT broker on the local network.
2. Enable the MQTT integration in Home Assistant and connect it to that broker.
3. Open Desk-XIAO's setup hotspot and enter the MQTT broker address, port and credentials, where required.
4. Save the configuration and reconnect the device to Wi-Fi.
5. Check the MQTT integration in Home Assistant for discovered devices and entities.

The default MQTT port is 1883. Use your own broker's settings rather than a public broker.

### Supported entities

The firmware provides discovery for room temperature, humidity, screen selection, alarm enable/disable and alarm activity. Backlight control is available only when the optional PWM hardware and firmware configuration are enabled.

### Compatibility and security

The internal MQTT topic prefix and NVS namespace still use `deskbuddy` for compatibility with earlier firmware. The public-facing device name is Desk-XIAO.

MQTT currently uses an ordinary TCP connection, not TLS. Keep the broker and device on a trusted local network, use appropriate broker authentication, and do not expose the broker or dashboard directly to the internet.

Actual entity behavior still needs physical device testing.

## Troubleshooting

| Problem | What to check |
| --- | --- |
| Cannot find the hotspot | Allow the board time to start or enter recovery. Check the power and display. |
| Cannot join Wi-Fi | Confirm the SSID, password and 2.4 GHz support. |
| `desk-xiao.local` does not open | Use the IP from your router. Some networks do not support mDNS. |
| Two Desk-XIAO units have the same hostname | Use their separate IP addresses. The hostname is fixed. |
| Clock or weather is unavailable | Check internet access and configured location. |
| Blank or incorrectly colored TFT | Confirm wiring and select the correct TFT_eSPI panel configuration. |
| Touch does not respond | Check D4, power, shared ground and active-HIGH momentary mode. |
| No alarm sound | Check the alarm is enabled, the clock is valid and the passive buzzer is wired to D5. |

These are troubleshooting checks, not a guarantee that every module variant is compatible. Physical firmware testing is still pending.

## Firmware development

The Arduino sketch is kept in [Firmware/Desk-XIAO](Firmware/Desk-XIAO). It contains the main startup and control loop and separate C++ modules.

| File or module | Responsibility |
| --- | --- |
| Desk-XIAO.ino | Startup and main control loop |
| Config.h | Pin assignments, timings and build options |
| State.h / State.cpp | Shared data and device state |
| Settings | Persistent settings stored in NVS |
| WiFiRecovery | Wi-Fi connection, recovery hotspot and network services |
| Portal | Local web server and configuration API |
| Dashboard | Embedded dashboard HTML |
| Display | TFT screens and backlight |
| Touch | Tap and hold gestures |
| Alarm | Alarm scheduling and PWM buzzer |
| Weather | Location and weather requests |
| Certificates | Public CA roots used for weather HTTPS |
| Mqtt | MQTT and Home Assistant discovery |
| System | Health checks and experimental thermal management |
| FirmwareUpdate | GitHub release checks and verified OTA installation |
| Utilities | Common helpers and device identity |

The `App.h` header brings the module declarations together. Each module has its own header. Weather HTTP operations run in a background FreeRTOS task; the main loop polls the result rather than blocking on a network request.

### Dashboard changes

Edit [web/dashboard.html](web/dashboard.html). The firmware serves this page from flash. After editing, regenerate the embedded C++ source from the repository root:

```sh
python3 tools/embed_dashboard.py
```

Do not change the generated `Dashboard.cpp` by hand. The CI workflow verifies it is synchronized with the source HTML.

## Privacy and network security

- The default hostname is `desk-xiao.local`. The setup SSID contains the last four hexadecimal characters of the station MAC.
- Wi-Fi, MQTT and weather credentials are configured on the device and stored in ESP32 NVS. No personal credentials ship in the source; NVS is not encrypted by this application.
- The web dashboard uses HTTP. Write operations and sound tests are restricted to the setup hotspot.
- Weather requests use HTTPS and validate remote certificates against embedded public CA roots in `Certificates.cpp`. These roots may require updates as providers change certificates.
- MQTT uses ordinary TCP. Keep the broker and dashboard on a trusted network.
- ArduinoOTA is disabled unless a password is configured.

## Limitations

- The firmware has passed automated compilation but has not been validated on actual hardware.
- Experimental CPU thermal throttling and the optional BC558 backlight driver are not production-validated. Thermal thresholds are not hardware safety limits.
- Alarms need a valid clock. There is no independent battery-backed RTC.
- The fixed mDNS hostname may conflict when several Desk-XIAO devices are used.
- The ST7735 panel variant and backlight arrangement must be verified on the physical build.

## Contributing

Found a bug or have an improvement in mind? Open an [issue](https://github.com/Robonavigators/Desk-XIAO/issues) or submit a pull request. Build using the [documented versions](#dependency-versions). Test the affected features on hardware where available, including reboot and Wi-Fi recovery when changing network or settings code.

When reporting a problem, include the exact firmware tag, hardware board and display variant, steps to reproduce and useful serial messages. Remove credentials, setup hotspot passwords and API keys from logs. The setup password may appear in serial output.

## Credits

Made by **Rayyan Sharfaz Sait**, one of the founders of **Robonavigators**.

Released under the [MIT License](LICENSE).
