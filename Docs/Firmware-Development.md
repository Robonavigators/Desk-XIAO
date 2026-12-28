# Firmware development

[Back to Desk-XIAO](../README.md)

## Source layout

The Arduino sketch is kept in [Firmware/Desk-XIAO](../Firmware/Desk-XIAO). It contains the main startup and control loop and separate C++ modules.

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
| Utilities | Common helpers and device identity |

The `App.h` header brings the module declarations together. Each module has its own header. Weather HTTP operations run in a background FreeRTOS task; the main loop polls the result rather than blocking on a network request.

## Dashboard changes

Edit [web/dashboard.html](../web/dashboard.html). The firmware serves this page from flash. After editing, regenerate the embedded C++ source from the repository root:

```sh
python3 tools/embed_dashboard.py
```

Do not change the generated `Dashboard.cpp` by hand. The CI workflow verifies it is synchronized with the source HTML.

## Network and storage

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

## Testing and contributing

Build using the [documented versions](Flashing-and-Building.md). Test the affected features on hardware where available, including reboot and Wi-Fi recovery when changing network or settings code.

When reporting a problem, include the exact firmware tag, hardware board and display variant, steps to reproduce and useful serial messages. Remove credentials, setup hotspot passwords and API keys from logs. The setup password may appear in serial output.
