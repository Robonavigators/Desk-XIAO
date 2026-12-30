# Desk-XIAO

[![Latest release](https://img.shields.io/github/v/release/Robonavigators/Desk-XIAO?label=Release)](https://github.com/Robonavigators/Desk-XIAO/releases/latest)
[![Firmware build](https://github.com/Robonavigators/Desk-XIAO/actions/workflows/build.yml/badge.svg)](https://github.com/Robonavigators/Desk-XIAO/actions/workflows/build.yml)
![XIAO ESP32-S3](https://img.shields.io/badge/Board-XIAO%20ESP32--S3-008C95)
![Arduino](https://img.shields.io/badge/Arduino-00979D?logo=arduino&logoColor=white)
[![MIT License](https://img.shields.io/badge/License-MIT-yellow)](LICENSE)

**Your tiny little desk buddy.**

Desk-XIAO is a small desk companion built with the Seeed Studio XIAO ESP32-S3. It started as Smart_Xiao_Hub and now brings a clock, weather, alarms and animated robot eyes together in one device.

The glass-style dashboard runs on the XIAO itself. No phone app or external web assets are needed.

> The firmware compiles successfully, but the physical device has not been tested yet.

## Features

- Clock with 12-hour and 24-hour formats
- Current weather and a three-day forecast
- Up to 10 alarms with eight buzzer sounds
- 100 animated facial expressions, with touch and dashboard controls
- Custom display text color
- Wi-Fi recovery and a local web dashboard
- Wireless firmware updates from GitHub
- Optional Home Assistant support through MQTT

## Hardware

| Component | What you need |
| --- | --- |
| Board | Seeed Studio XIAO ESP32-S3 |
| Display | 1.8-inch ST7735 SPI TFT (160 × 128) |
| Touch sensor | TTP223, active HIGH |
| Buzzer | 3-pin passive buzzer |
| Power | USB supply |

### Wiring

| Component | Signal | XIAO pin | GPIO |
| --- | --- | --- | --- |
| TFT | CS | D0 | 1 |
| TFT | DC | D1 | 2 |
| TFT | RST | D2 | 3 |
| TTP223 | OUT | D4 | 5 |
| Buzzer | SIG | D5 | 6 |
| TFT | SCLK | D8 | 7 |
| TFT | MOSI | D10 | 9 |

Connect all grounds together. Use 3.3 V-compatible GPIO signals and check each module's power requirements before connecting power. The TFT backlight needs a suitable supply for your panel. D3, D6, D7 and D9 are unused by default. The optional PWM backlight and status LED are disabled.

Set the TTP223 to active-HIGH momentary mode. The firmware uses the internal pull-down resistor on D4. No I2S speaker, microphone or amplifier is required.

## Installation

### Flash the ready-made firmware

1. Open the [latest release](https://github.com/Robonavigators/Desk-XIAO/releases/latest).
2. Download **Desk-XIAO.bin**.
3. Connect your XIAO ESP32-S3 to your computer with a USB data cable.
4. Use an ESP32 flashing tool and write the binary at address **0x0**.
5. Restart the board.

A full USB flash may overwrite settings, so back up any information you need first.

### Release files

| File | Use |
| --- | --- |
| [Desk-XIAO.bin](https://github.com/Robonavigators/Desk-XIAO/releases/latest/download/Desk-XIAO.bin) | Full firmware for USB flashing |
| [Desk-XIAO-OTA.bin](https://github.com/Robonavigators/Desk-XIAO/releases/latest/download/Desk-XIAO-OTA.bin) | Wireless update image (not for flashing at 0x0) |
| [Desk-XIAO-Full.ino](https://github.com/Robonavigators/Desk-XIAO/releases/latest/download/Desk-XIAO-Full.ino) | Complete Arduino sketch in one file |
| [SHA256SUMS.txt](https://github.com/Robonavigators/Desk-XIAO/releases/latest/download/SHA256SUMS.txt) | Checksums for all three files |

To verify the full binary, run the command below and compare the result with its entry in SHA256SUMS.txt.

~~~sh
# macOS
shasum -a 256 Desk-XIAO.bin

# Linux
sha256sum Desk-XIAO.bin
~~~

## First setup

1. Power on Desk-XIAO. The screen shows **Desk-XIAO** and **Starting...**.
2. Connect to the Wi-Fi hotspot named **Desk-XIAO-XXXX**. The last four characters come from your board's MAC address.
3. Enter the password shown on the TFT.
4. Open **http://192.168.4.1** in a browser.
5. Enter your 2.4 GHz Wi-Fi details, location and preferred settings.
6. Save the settings and wait for the device to reconnect.

You can now open the dashboard at **http://desk-xiao.local**. If that doesn't work, use the IP address assigned by your router.

To change settings later, triple tap the touch sensor, select Wi-Fi Setup and double tap to confirm. Join the setup hotspot again. Configuration and buzzer tests are restricted to that hotspot.

## Using Desk-XIAO

| Gesture | Action |
| --- | --- |
| Single tap | Next screen or menu item |
| Double tap | Perform the current action |
| Triple tap | Open or close quick actions |
| Single tap during an alarm | Stop it |
| Double tap during an alarm | Snooze for five minutes |

A double tap on the clock switches the time format. On the weather screen it refreshes the weather, on the forecast screen it selects the next day, on the alarms screen it toggles the selected alarm, and on robot eyes it moves to the next of 100 expressions.

The quick actions menu has Wi-Fi Setup, Refresh Weather, Alarms, Robot Eyes, Clock, Restart and Exit. Restart asks for confirmation.

In **Settings → Display**, set **Auto mode switching time** to 1–300 seconds to cycle through Clock, Weather, Forecast, Alarms and Robot Eyes. Set it to 0 (default) to keep manual switching. Touch interaction resets the timer, and alarms, the quick menu, Wi-Fi recovery screens and firmware installation pause it. The interval is remembered after reboot.

Your selected text color is used on every TFT screen. Deep sleep is not automatic; when the deep-sleep routine is used, the display shows **Going to Deep Sleep** and **Zzz** before switching off.

Use the eye icon beside a password field to show or hide the text you are entering. Saved passwords remain hidden.

### Emotions

Open **Emotions** in the dashboard and expand **Emotion mode** to search or scroll through all 100 expressions. Each row previews the actual face artwork; tap any row to switch the TFT to that expression immediately. The selected face uses your saved TFT color. Choose **Automatic — all 100 emotions** at the top of the list, set the emotion change interval (1–60 seconds, default 5), then press Save. Automatic mode randomly chooses a different face while Robot Eyes is visible; fixed mode holds the selected face. Fresh devices start in automatic mode and existing selections are kept during upgrades. Mode and interval are saved across reboots. Like Desk-Companion, manually tapping to move to another screen returns a fixed selection to automatic mode. Automatic screen switching is a separate setting.

Expression selection works on your regular local Wi-Fi and on the setup hotspot. The library can be browsed even when the device is offline. An active alarm or firmware installation takes priority; selecting from the setup hotspot can dismiss the recovery screen without closing the hotspot. Other settings remain setup-hotspot only.

The expressions use compact vector instructions shared by the TFT and browser, with blinking, breathing, bouncing and other motion depending on the face. The TFT targets up to 20 frames per second when the emotion screen is visible and slows down under thermal throttling.

### Weather and alarms

Set your city, state (optional) and country from the dashboard. OpenWeatherMap uses your own API key; Open-Meteo is the fallback. Both weather and the clock need internet access. Alarms need a valid clock to ring at the correct time.

### Wi-Fi recovery

If Wi-Fi disconnects, Desk-XIAO keeps trying to reconnect. You can also save a backup network. After about 30 seconds without a connection, the recovery hotspot opens.

Triple tap to hide the recovery screen without stopping recovery. Hold for one second to show it again. The hotspot closes when the connection returns; manually opened setup mode lasts up to ten minutes while connected.

## Firmware updates

1. Open Wi-Fi Setup and connect to the setup hotspot while Desk-XIAO has internet access.
2. Open **Settings** on the dashboard.
3. Select **Update firmware** when an update is available, then confirm the installation.
4. Keep the device powered until it finishes and restarts.

**Automatic Updates** is on by default. It checks GitHub periodically and shows an update notification on the dashboard. Turn it off in Settings to stop automatic checks and update pop-ups; you can still check for updates manually. The toggle saves immediately, without restarting the device. No update is installed without your approval.

The firmware verifies the downloaded update before installing it. Failed downloads leave the running firmware intact. Boot rollback depends on bootloader support.

New releases use version numbers such as **v1.00**, **v1.01** and **v1.02**. Documentation-only changes do not create a release.

**Coming from an older dev build?** Flash v1.00 or newer over USB once. The old OTA code cannot read the new version tags.

## Home Assistant (optional)

Desk-XIAO supports MQTT Discovery. Connect Home Assistant to your local MQTT broker, then enter the same broker address, port (usually 1883) and credentials in the Desk-XIAO setup dashboard. It can expose screen selection and alarm controls/status.

MQTT is not encrypted by the firmware. Use a trusted network and a private broker.

## Build from source

If you want to change the code instead of flashing a ready-made binary:

1. Clone the repository or download the source. Alternatively, download Desk-XIAO-Full.ino from Releases and place it in a folder called Desk-XIAO-Full.
2. Install the Espressif ESP32 board package in Arduino IDE and select **XIAO_ESP32S3**. If needed, add the [ESP32 boards package URL](https://espressif.github.io/arduino-esp32/package_esp32_index.json) in Preferences.
3. Install the libraries below.
4. Copy [TFT_eSPI_User_Setup.h](config/TFT_eSPI_User_Setup.h) to the TFT_eSPI library's User_Setup.h. Check that the panel driver and color order match your display.
5. Open [Firmware/Desk-XIAO/Desk-XIAO.ino](Firmware/Desk-XIAO/Desk-XIAO.ino) or the downloaded single-file sketch.
6. Verify and upload using Arduino IDE.

| Dependency | Version |
| --- | --- |
| ESP32 board package | 3.3.5 |
| TFT_eSPI | 2.5.43 |
| ArduinoJson | 7.4.3 |
| PubSubClient | 2.8 |

With the same dependencies installed, Arduino CLI users can run:

~~~sh
arduino-cli compile --fqbn esp32:esp32:XIAO_ESP32S3 Firmware/Desk-XIAO
~~~

The maintained source is in [Firmware/Desk-XIAO](Firmware/Desk-XIAO). The single-file sketch is generated automatically for releases. Edit [web/dashboard.html](web/dashboard.html) to change the interface, or [tools/generate_emotions.py](tools/generate_emotions.py) to change the emotion artwork. Then run:

~~~sh
python3 tools/generate_emotions.py
python3 tools/embed_dashboard.py
~~~

GitHub Actions builds both sketch formats before publishing a release. A release is created only when firmware source, its dashboard or display configuration differs from the previous release.

## Troubleshooting

| Problem | Try this |
| --- | --- |
| Cannot connect to Wi-Fi | Check the password and make sure 2.4 GHz Wi-Fi is available. |
| desk-xiao.local does not open | Use your router's IP list to find the XIAO. Multiple devices share the default hostname. |
| Display is blank or colors are wrong | Check wiring, power and the TFT_eSPI configuration. |
| Touch does not respond | Check D4 and active-HIGH momentary mode. |
| Wrong time or no weather | Check internet access and the configured location. |
| Alarm does not ring | Check the clock, alarm settings and buzzer on D5. |

The dashboard uses local HTTP, not HTTPS. Expression control is available to clients on the same local network; only the setup hotspot can change configuration or install updates. Wi-Fi and other credentials are stored on the XIAO without application-level NVS encryption. Weather and GitHub update downloads use HTTPS with certificate validation. Don't expose the dashboard directly to the internet.

Physical testing, including OTA, wiring, display behavior and optional thermal/backlight features, is still pending.

## Contributing

Found a bug or have an idea? [Open an issue](https://github.com/Robonavigators/Desk-XIAO/issues) or a pull request. Include the firmware version and hardware details, but remove passwords and API keys from any logs.

## Credits

Made by **Rayyan Sharfaz Sait**, one of the founders of **Robonavigators**.

Released under the [MIT License](LICENSE).
