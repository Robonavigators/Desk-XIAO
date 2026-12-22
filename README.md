# Desk-XIAO

![Hardware](https://img.shields.io/badge/Hardware-XIAO%20ESP32--S3-0484f8)
![Framework](https://img.shields.io/badge/Framework-Arduino--ESP32%203.x-0484f8)
![Status](https://img.shields.io/badge/Status-Beta-blue)
![License](https://img.shields.io/badge/License-MIT-yellow)

**Desk-XIAO** is a compact, locally controlled smart desk companion developed by **Robonavigators**. Built around the Seeed Studio XIAO ESP32-S3 and a landscape TFT display, it combines a customizable clock, weather forecasts, room monitoring, alarms, animated robot eyes, and optional Home Assistant connectivity.

Originally developed as Smart_Xiao_Hub, the project has evolved into Desk-XIAO, with an emphasis on a compact form factor, simple controls, and reliable local operation.

> **Development status:** The current firmware is a beta prototype. The features below describe the implemented firmware design; final Arduino compilation, electrical verification, and physical hardware testing are still pending. Firmware source and binaries are not distributed in this repository.

## Features

| Feature | Description |
| --- | --- |
| Clock | 12-hour or 24-hour time, synchronized over NTP |
| Weather | Current conditions and three-day forecast, with separate city, state/region, and country configuration |
| Weather providers | OpenWeatherMap, with Open-Meteo fallback and location verification |
| Room monitoring | DHT11 temperature and humidity readings |
| Alarms | Create, edit, enable, disable, and delete up to ten alarms; snooze and selectable melodies |
| Audio | Eight original monophonic PWM alert sounds through a passive buzzer; no I2S amplifier or speaker |
| Display | 160 × 128 landscape ST7735 TFT, customizable accent color, and animated robot eyes |
| Touch | Single, double, and triple tap shortcuts with contextual hold support |
| Local dashboard | Device-hosted, responsive white interface with live telemetry and separate configuration pages |
| Wi-Fi recovery | Automatic network discovery, primary and backup networks, reconnection, and recovery access point |
| Home Assistant | MQTT Discovery, local device status, and supported controls |
| OTA | Password-protected ArduinoOTA updates when configured |
| Thermal management | Experimental staged CPU frequency reduction with temperature hysteresis |

## Hardware

| Component | Specification |
| --- | --- |
| Microcontroller | Seeed Studio XIAO ESP32-S3 |
| Display | 1.8-inch ST7735 SPI TFT LCD, 160 × 128 landscape |
| Environmental sensor | DHT11 |
| Touch input | One active-HIGH TTP223 capacitive touch module |
| Audio | Three-pin passive buzzer module (PWM capable) |
| Power | USB power and appropriate module supplies |

### Pin connections

The firmware uses the XIAO board's **D0–D10 pin labels**, not raw GPIO numbers.

| Component | Signal | XIAO pin | ESP32-S3 GPIO |
| --- | --- | --- | --- |
| ST7735 | CS | D0 | GPIO1 |
| ST7735 | DC / A0 | D1 | GPIO2 |
| ST7735 | RST / RES | D2 | GPIO3 |
| DHT11 | DATA | D3 | GPIO4 |
| TTP223 | OUT | D4 | GPIO5 |
| Passive buzzer | S / SIG | D5 | GPIO6 |
| ST7735 | SCK / CLK | D8 | GPIO7 |
| ST7735 | SDA / DIN / MOSI | D10 | GPIO9 |

**Available pins:** D6 (GPIO43), D7 (GPIO44), D9 (GPIO8). The TFT does not require MISO. A discrete status LED and PWM backlight driver are disabled in the current configuration.

All modules must share a common ground. Verify each module's voltage requirements and pin labels before wiring. Use compatible 3.3 V logic; do not connect 5 V signals directly to the XIAO GPIOs. The TFT backlight requires a suitable supply and current handling circuit.

### Firmware architecture

The current prototype uses Arduino-ESP32 3.x, TFT_eSPI, ArduinoJson, PubSubClient, DHT, and WebSocketsClient. Device settings are stored using ESP32 Preferences (NVS), while passive buzzer output uses LEDC PWM.

TFT_eSPI requires a matching library-level display and pin configuration. The exact ST7735 panel variant and rotation must be verified on hardware.

## Local configuration dashboard

Desk-XIAO serves its own interface directly from the ESP32. It does not require an external web application or a preview server.

| Page | Function |
| --- | --- |
| Overview | Live CPU frequency, chip temperature, uptime, memory, Wi-Fi strength, and connection status |
| Wi-Fi | Discover and select nearby networks, enter credentials, and configure a backup network |
| Display & weather | Configure clock format, accent color, city, state/region, country, and weather API key |
| Alarms | Manage up to ten alarms and test the selected tone on the physical buzzer |
| Integrations | Configure MQTT broker details and optional legacy Home Assistant connection |
| Firmware | Configure ArduinoOTA access |

The interface uses a clean white theme with a blue accent. Telemetry is retrieved from the device rather than generated from sample data. The regular local dashboard provides status monitoring; configuration writes and sound tests require setup/recovery mode in the current beta.

## Wi-Fi setup and recovery

1. Connect to the device's setup access point, named `Desk_Buddy-XXXX`.
2. Open the captive portal or visit `http://192.168.4.1/`.
3. Select a discovered 2.4 GHz Wi-Fi network or enter its SSID manually.
4. Optionally configure a secondary network.
5. Save the settings and allow the device to reconnect.

The recovery logic retries saved networks at roughly 15-second intervals and starts the recovery hotspot after 30 seconds offline. Once connectivity is restored and stable, the recovery hotspot can close automatically. A local hostname such as `desk-buddy-a3f2.local` provides an alternative to the device IP on networks supporting mDNS.

## Weather and persistent settings

Location configuration uses three fields: **city**, **state/region**, and **country**. The firmware resolves the requested location and checks the administrative area and country before retrieving weather. If the location cannot be resolved, weather is marked unavailable instead of silently reusing coordinates for a different city.

An optional OpenWeatherMap API key is entered in the local configuration portal and stored in NVS. Leaving the key blank preserves the stored key; the clear-key option removes it. The dashboard never returns a saved key to the browser.

Wi-Fi credentials, weather settings, clock preferences, alarm schedules, and integration settings persist across reboots. NVS is not a secure vault; physical or firmware-level access may expose stored credentials. Use trusted local networks and never publish personal keys, passwords, or access tokens.

## Alarm management and passive buzzer

Create up to ten alarms, edit their times, enable or disable them individually, and delete unwanted entries. A disabled alarm keeps its settings; a deleted alarm is removed from the list.

| Sound | Character |
| --- | --- |
| Platformer | Original upbeat retro game-inspired motif |
| Quest | Original adventure fanfare |
| Classic Beep | Repeating alarm beeps |
| Space | Sci-fi alert |
| Sunrise | Gentle rising melody |
| Digital Bell | Digital ringtone |
| Retro Sprint | Fast arcade-style alert |
| Gentle Chime | Soft melodic alert |

All sounds are generated as PWM tones on the passive buzzer, without recorded audio, I2S, or a speaker amplifier. The dashboard's sound-test action plays a selected tone for approximately five seconds; a scheduled alarm takes priority over the test. Game-inspired motifs are original compositions, not reproductions of game soundtracks.

## Touch controls

A single TTP223 module provides gesture-based navigation. The firmware expects an active-HIGH signal with `INPUT_PULLDOWN`.

| Gesture | Function |
| --- | --- |
| Single tap | Navigate to the next screen or item |
| Double tap | Contextual action, such as changing clock format, refreshing weather, cycling forecast days, or toggling an alarm |
| Triple tap | Open system quick actions; dismiss the recovery information screen when applicable |
| Hold | Exit the optional legacy Smart Home screen; no hold action on other normal screens |
| Single tap during alarm | Stop the alarm |
| Double tap during alarm | Snooze for five minutes |

The quick actions menu includes Wi-Fi setup, weather refresh, master alarm control, robot eyes, clock navigation, and restart. Normal touch operation does not enter deep sleep because the software alarm scheduler must remain active.

## Home Assistant integration

Desk-XIAO uses **MQTT Discovery** rather than requiring a custom Home Assistant integration or ESPHome YAML firmware.

### Setup

1. Set up an MQTT broker, such as Mosquitto, reachable from Desk-XIAO and Home Assistant.
2. Configure the MQTT integration in Home Assistant and enable discovery.
3. Open Desk-XIAO's setup portal and enter the broker hostname/IP address, port (commonly 1883), and credentials if required.
4. Save and reconnect. When the broker connection succeeds, the firmware publishes MQTT discovery configuration so Home Assistant can register the supported entities.

| Entity | Purpose |
| --- | --- |
| Room Temperature | DHT11 temperature |
| Room Humidity | DHT11 humidity |
| Display Screen | Select a TFT screen |
| Alarms Enabled | Master alarm switch |
| Alarm Ringing | Alarm activity status |
| Home Assistant Link | Optional legacy Home Assistant connection status |
| TFT Backlight | Optional PWM brightness control, only when enabled in hardware and firmware |

MQTT discovery and controls are independent of the core clock and alarm functions. The current prototype also retains a legacy optional Home Assistant WebSocket screen for compatibility; MQTT is the preferred integration path.

Home Assistant documentation: [MQTT integration and discovery](https://www.home-assistant.io/integrations/mqtt/).

## Experimental thermal management

The firmware monitors the ESP32-S3 chip-temperature reading, separately from room temperature:

| Software thermal level | CPU target |
| --- | --- |
| Normal | Configured normal CPU frequency, up to 240 MHz |
| Reduced performance | 160 MHz |
| High temperature | 80 MHz |

The current experimental policy reduces performance at approximately 65°C and 75°C and restores it gradually at lower thresholds (68°C and 57°C). It includes smoothing and hysteresis. These are software policy values, not certified safety limits or proof of thermal protection. The scheduler is intended to continue running during throttling; hardware validation remains pending.

## Backlight brightness

The current build uses fixed backlighting. Optional inverted PWM through a BC558 PNP transistor remains an experimental feature for compatible low-current backlights. Verify the display circuit and current requirements before enabling it. Some modules require a different driver or a suitable logic-level MOSFET.

## Development status

Desk-XIAO remains in active development. The current beta is not a public firmware release; source and binaries are intentionally withheld from this repository. No personal credentials or weather API keys are included here.

## Credits

Developed by **Rayyan Sharfaz Sait**, one of the founders of **Robonavigators**.

Robonavigators builds robotics, embedded systems, IoT devices, and open-source technology projects.

## License

The published repository content is licensed under the [MIT License](LICENSE).
