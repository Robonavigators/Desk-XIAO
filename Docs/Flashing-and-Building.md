# Flashing and building

[Back to Desk-XIAO](../README.md)

## Flash a precompiled binary

1. Visit [GitHub Releases](https://github.com/Robonavigators/Desk-XIAO/releases/latest).
2. Download `desk-xiao-s3-full.bin` and its `SHA256SUMS.txt`.
3. Connect the XIAO ESP32-S3 over USB.
4. Select the correct ESP32-S3 board and serial port in your flashing tool. Flash the merged image at address `0x0`.
5. Reset the board and follow the [first boot instructions](User-Guide.md).

This is a full flash image containing the bootloader, partition table and application. Flashing it can overwrite existing settings and other flash data. Back up anything you need before proceeding. The newest build is marked Latest, but it is development firmware, not hardware-validated stable firmware.

If the serial port does not appear, check the USB cable and try the board's documented bootloader procedure.

On Linux, you can verify the downloaded file from the directory containing it:

```sh
sha256sum -c SHA256SUMS.txt
```

On macOS you can use `shasum -a 256 -c SHA256SUMS.txt`.

## Build with Arduino IDE

1. Clone the repository or download its source.
2. Install the **esp32 by Espressif Systems** board package. Add the Espressif package index to Arduino IDE's Boards Manager URLs if necessary: `https://espressif.github.io/arduino-esp32/package_esp32_index.json`.
3. Select **XIAO_ESP32S3**.
4. Install the libraries listed below with the Library Manager.
5. Copy [TFT_eSPI_User_Setup.h](../config/TFT_eSPI_User_Setup.h) to the TFT_eSPI library's `User_Setup.h`. Verify the display variant.
6. Open [Desk-XIAO.ino](../Firmware/Desk-XIAO/Desk-XIAO.ino). Keep the .ino file and all companion C++ files in the same folder.
7. Select the USB port, verify the sketch, and upload.

### Dependency versions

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

## Build with Arduino CLI

With the board package and libraries installed, and TFT_eSPI configured, run from the repository root:

```sh
arduino-cli compile --fqbn esp32:esp32:XIAO_ESP32S3 Firmware/Desk-XIAO
```

The [GitHub Actions workflow](../.github/workflows/build.yml) installs the required packages, caches dependencies, checks that the embedded dashboard matches its HTML source, compiles the firmware and publishes the merged binary and checksum after a successful main-branch build. Pull request builds do not publish releases.
