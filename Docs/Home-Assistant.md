# Home Assistant

[Back to Desk-XIAO](../README.md)

Home Assistant integration is optional. Desk-XIAO uses MQTT Discovery, so it does not require a separate custom integration.

## Setup

1. Run an MQTT broker on the local network.
2. Enable the MQTT integration in Home Assistant and connect it to that broker.
3. Open Desk-XIAO's setup hotspot and enter the MQTT broker address, port and credentials, where required.
4. Save the configuration and reconnect the device to Wi-Fi.
5. Check the MQTT integration in Home Assistant for discovered devices and entities.

The default MQTT port is 1883. Use your own broker's settings rather than a public broker.

## Supported entities

The firmware provides discovery for room temperature, humidity, screen selection, alarm enable/disable and alarm activity. Backlight control is available only when the optional PWM hardware and firmware configuration are enabled.

## Compatibility and security

The internal MQTT topic prefix and NVS namespace still use `deskbuddy` for compatibility with earlier firmware. The public-facing device name is Desk-XIAO.

MQTT currently uses an ordinary TCP connection, not TLS. Keep the broker and device on a trusted local network, use appropriate broker authentication, and do not expose the broker or dashboard directly to the internet.

Actual entity behavior still needs physical device testing.
