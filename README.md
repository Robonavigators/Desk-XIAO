# Desk-XIAO

![Hardware](https://img.shields.io/badge/Hardware-XIAO%20ESP32--S3-008C95)
![Arduino ESP32](https://img.shields.io/badge/Arduino--ESP32-3.x-00979D?logo=arduino&logoColor=white)
![C++](https://img.shields.io/badge/C%2B%2B-00599C?logo=cplusplus&logoColor=white)
![Home Assistant](https://img.shields.io/badge/Home%20Assistant-MQTT-18BCF2?logo=homeassistant&logoColor=white)
![Status](https://img.shields.io/badge/Status-In%20development-orange)
[![MIT License](https://img.shields.io/badge/License-MIT-yellow)](LICENSE)

**Your desk buddy.**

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

## Getting started

Choose how you want to install Desk-XIAO.

### 1. Download the firmware

If you only want to flash the device, download the compiled firmware rather than building the code yourself.

[Download the latest firmware (.bin)](https://github.com/Robonavigators/Desk-XIAO/releases/latest/download/desk-xiao-s3-full.bin)

The release also includes a SHA-256 checksum. Use the merged firmware image with a compatible ESP32 flashing tool, starting at flash address `0x0`. This is a full flash image, so back up any important existing board data first.

For a complete walkthrough, see [Flashing and building](Docs/Flashing-and-Building.md).

### 2. Get the hardware

| Component | What it does |
| --- | --- |
| Seeed Studio XIAO ESP32-S3 | Runs the firmware and connects to Wi-Fi |
| 1.8-inch ST7735 SPI TFT (160 × 128) | Displays the clock, weather and other screens |
| DHT11 | Measures room temperature and humidity |
| TTP223 (active HIGH) | Provides touch controls |
| Three-pin passive buzzer | Plays alarm sounds |
| USB power supply | Powers the board |

No speaker, amplifier, microphone or I2S audio hardware is required.

See the [hardware guide](Docs/Hardware.md) for the full pin mapping and wiring notes.

### 3. Set up Desk-XIAO

1. Power on the device.
2. Connect to its Wi-Fi hotspot named `Desk-XIAO-XXXX`. The last four characters come from the device's MAC address.
3. Enter the password shown on the display.
4. Open [http://192.168.4.1](http://192.168.4.1) in a browser.
5. Choose your Wi-Fi network and enter its password. Set your location for weather, then save the settings.

After the device reconnects to your network, open [http://desk-xiao.local](http://desk-xiao.local). If that address does not work, use the board's IP address instead.

The regular dashboard is read-only. To change settings, open Wi-Fi Setup from the touch sensor's quick actions menu and join the setup hotspot.

### 4. Use the touch sensor

| Gesture | Action |
| --- | --- |
| Single tap | Move to the next screen or item |
| Double tap | Perform the current screen's action |
| Triple tap | Open quick actions, or hide the Wi-Fi recovery display |
| Hold for about one second | Bring back a dismissed recovery display |
| Single tap during an alarm | Stop the alarm |
| Double tap during an alarm | Snooze for five minutes |

You can find all screen-specific controls in the [user guide](Docs/User-Guide.md).

## Home Assistant

Desk-XIAO can work with Home Assistant through MQTT. This is entirely optional. You can use it as a standalone clock and weather display without a Home Assistant server.

If you already run an MQTT broker, enter the broker's details in the setup portal. Home Assistant can then discover supported entities.

See [Home Assistant setup](Docs/Home-Assistant.md) for details.

## Documentation

| Guide | Contents |
| --- | --- |
| [Hardware](Docs/Hardware.md) | Components, wiring and display settings |
| [Flashing and building](Docs/Flashing-and-Building.md) | Install the binary or compile with Arduino IDE |
| [User guide](Docs/User-Guide.md) | First boot, dashboard, alarms, Wi-Fi recovery and troubleshooting |
| [Home Assistant](Docs/Home-Assistant.md) | MQTT configuration and supported entities |
| [Firmware development](Docs/Firmware-Development.md) | Source layout, architecture, privacy and limitations |

## Building from source

For developers who want to change the firmware, start with the [Arduino sketch](Firmware/Desk-XIAO/Desk-XIAO.ino). Keep the entire sketch folder together and follow the [build instructions](Docs/Flashing-and-Building.md).

## Contributing

Found a bug or have an improvement in mind? Open an [issue](https://github.com/Robonavigators/Desk-XIAO/issues) or submit a pull request. For hardware issues, include the board and display variant, steps to reproduce the problem and relevant serial output. Remove Wi-Fi passwords, API keys and other credentials before sharing logs.

Physical testing reports are especially useful while the firmware is in development.

## Credits

Made by **Rayyan Sharfaz Sait**, one of the founders of **Robonavigators**.

Released under the [MIT License](LICENSE).
