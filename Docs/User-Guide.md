# User guide

[Back to Desk-XIAO](../README.md)

## First boot

The display shows **Desk-XIAO** while the device starts and waits for Wi-Fi or the setup hotspot.

With no saved Wi-Fi configuration, Desk-XIAO opens its own setup access point. Its name is `Desk-XIAO-XXXX`, with the last four hexadecimal characters of the Wi-Fi station MAC address.

Join this hotspot using the random password shown on the display and open [http://192.168.4.1](http://192.168.4.1). Choose a 2.4 GHz Wi-Fi network, enter the password, and configure your location. You can also save a backup Wi-Fi network. Save and let the device restart.

## Dashboard

On the regular network, open [http://desk-xiao.local](http://desk-xiao.local) or use the IP address assigned by your router. The dashboard shows live status information. Configuration changes and physical buzzer tests are restricted to the setup hotspot.

The selected display color applies to all TFT text, including startup, alarms, status and recovery screens. Dark colors use a light background for readability; other colors use a dark background.

To change Wi-Fi or other settings, triple tap the touch sensor to open quick actions, select Wi-Fi Setup with single taps and confirm with a double tap. The device restarts into a setup session.

## Screens and touch controls

| Screen | Double-tap action |
| --- | --- |
| Clock | Switch between 12-hour and 24-hour time |
| Weather | Refresh the weather |
| Forecast | Move to the next forecast day |
| Alarms | Toggle the selected alarm |
| Robot eyes | Change expression |

A single tap moves through screens or through the saved alarms. A triple tap opens or closes quick actions during normal operation. While that menu is open, single taps move the selection and a double tap confirms it.

The quick actions menu includes Wi-Fi Setup, Refresh Weather, an alarm master toggle, Robot Eyes, Clock, Restart and Exit. Restart requires confirmation.

During an active alarm, a single tap stops it and a double tap snoozes it for five minutes. Alarm controls take priority over normal screen shortcuts.

## Weather and alarms

Configure your city, optional state/region and country from the setup portal. OpenWeatherMap can be enabled with an API key; Open-Meteo is used as a fallback. Weather data depends on an internet connection and the providers being available.

The clock synchronizes via internet time servers. Alarms need a valid clock, and up to ten alarms can be configured. The device uses eight original PWM alert patterns through a passive buzzer.

## Wi-Fi recovery

If the saved network disconnects, the device tries to reconnect. A backup network can be used if configured.

After roughly 30 seconds offline, the recovery hotspot opens while reconnection attempts continue. The hotspot closes once connectivity is restored. A manually requested setup session stays open for up to ten minutes while connected.

While the recovery display is visible during an offline or setup-required state, triple tap to dismiss it without stopping recovery. Hold the touch sensor for about one second to bring it back and see the password again.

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
