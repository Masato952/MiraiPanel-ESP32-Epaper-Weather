# MiraiPanel

A DIY ESP32-S3 e-paper weather dashboard for Japan, using Japan Meteorological Agency (JMA) forecast data.

[日本語](README.ja.md) | [Roadmap](doc/ROADMAP.md) | [Release checks](doc/RELEASE_CHECKLIST.md)

> **v1.1.0-preview.1 · Source preview**
> Phone setup, forecast display and web settings were tested on a CrowPanel. iPhone setup and 24-hour operation are still to be checked. The photo was taken with v1.0.0-preview.2, before the issue time was added to the screen. No prebuilt firmware is included.

![MiraiPanel device](doc/png/screenphoto.jpg)

## What it does

- Three-day weather forecast from JMA, with a local Japanese city mapping database.
- Wi-Fi and city setup from a phone, using a QR code on the screen.
- Issue time of the forecast, and a notice when a newer one should have arrived.
- Monochrome 792 × 272 display with full and partial refresh.
- Local browser interface for settings, display screenshots and logs.
- Optional Arduino OTA firmware updates.
- PNG and SVG bitmap-generation tools for the e-paper display.

The firmware runs continuously. Battery life and deep sleep have not been validated. See the release checklist for remaining verification.

## Hardware and software

| Item | Configuration |
| --- | --- |
| Board | Elecrow CrowPanel ESP32-S3 5.79-inch E-Paper HMI |
| Display | 792 × 272, monochrome |
| PlatformIO environment | esp32-s3-devkitc1-n8r8 (8 MB flash, PSRAM) |
| Framework | Arduino |
| Filesystem | LittleFS |
| Serial | 115200 baud |

The project includes the [N8R8 board definition](boards/esp32-s3-devkitc1-n8r8.json). Open the repository root so PlatformIO can find it. The ESP32 platform and library versions are pinned in [platformio.ini](platformio.ini).

The display pin mapping is defined in [Board.h](lib/Board/Board.h). Check your board revision before using different hardware.

## Quick start (USB)

1. Install VS Code with PlatformIO or the PlatformIO CLI.
2. Clone this repository and open its root folder.
3. To set up the device from a phone, skip to step 5; no configuration file is needed.
4. To store the settings beforehand, or to enable OTA, copy `data/config.json.example` to `data/config.json`. Set your Wi-Fi SSID/password and city. For the local web interface and OTA, set separate passwords in `security.web_password` and `security.ota_password`. Use at least 12 printable ASCII characters for each. The firmware disables each service if its password is shorter than 12 bytes. Do not commit your local configuration.
5. Back up your existing settings. Connect the board by USB and run these commands in order.

```bash
pio run
pio run -t upload
pio run -t uploadfs
pio device monitor -b 115200
```

**Upload the firmware first.** Older firmware can serve the entire configuration file over HTTP. Writing the new credentials while that firmware is running could expose them. Then upload the matching LittleFS image with `uploadfs`, which replaces all files on the device. Reset the board. Without a working Wi-Fi configuration, the screen shows the phone setup described below.

For a build check without hardware, run `pio run` and `pio run -t buildfs`. Keep LittleFS images private when they include `data/config.json`.

## Wi-Fi setup from a phone

If no Wi-Fi is configured, or the device cannot connect within 30 seconds of starting, the screen shows how to set it up.

1. Scan the QR code on the screen to join `MiraiPanel-Setup`.
2. If the settings page does not open by itself, go to `http://192.168.4.1/`.
3. Save your Wi-Fi and city. The device restarts and connects.

The page can also set the password for the web interface. A saved network is retried every minute while nobody is using the setup. The access point password and the Bluetooth number change on every start and appear only on the screen.

### Bluetooth LE

There is no companion app. Use a BLE app such as nRF Connect, pair with the six-digit number on the screen and write JSON in this form. After five wrong numbers, Bluetooth stays off until the next restart.

| | |
| --- | --- |
| Device name | `MiraiPanel` |
| Service | `7e57a000-4f9b-4b85-9b25-2c3f8f2d7001` |
| Settings (write) | `7e57a001-4f9b-4b85-9b25-2c3f8f2d7001` |
| Status (read, notify) | `7e57a002-4f9b-4b85-9b25-2c3f8f2d7001` |

```json
{"wifi_ssid": "YourWiFi", "wifi_password": "YourPassword", "weather_city": "川崎市"}
```

`refresh_interval`, `full_refresh_every_n`, `timezone_offset` and `web_password` are accepted too.

## Local web interface

On a trusted home LAN, open the address shown at the bottom of the screen, for example `http://192.168.1.12/`, and sign in with username `admin` and the configured web password. `http://miraipanel.local/` works too, but not every computer or phone finds that name reliably.

| URL | Purpose |
| --- | --- |
| `/` | Current display snapshot |
| `/settings` | Wi-Fi and weather/display settings |
| `/logs` | Device logs |

![Screenshot page](doc/png/screenshot.png)

![Settings page](doc/png/settings.png)

Leave the Wi-Fi password field blank to keep the existing password. With a new network name, a blank password means an open network. The device restarts when the Wi-Fi settings change.

The web interface sends credentials over unencrypted HTTP. Do not expose it or OTA (port 3232) to the internet or use them on an untrusted LAN. OTA is disabled unless a local password is configured; use USB as the recovery path.

## Weather data

Source: [Japan Meteorological Agency](https://www.jma.go.jp/). Example forecast JSON: [Kanagawa](https://www.jma.go.jp/bosai/forecast/data/forecast/140000.json). This project is not an official JMA product. The data format/availability may change; the forecast is regional, not a guarantee of exact city-level conditions.

`data/citymap.json` is a local city-to-forecast-office mapping generated by `tools/generate_citymap.py`. Cities with identical names and regional forecast selection have limitations. If a city is unsupported, inspect the log and select another supported city name.

## Source structure

```text
src/                     Firmware entry point
lib/Board/                Wiring, panel size and version
lib/Panel/                Drawing and e-paper refresh
lib/WeatherModule/        Forecast, layout and icons
lib/WifiLink/             Wi-Fi connection and recovery
lib/WebConsole/           Local web pages
lib/OtaUpdate/            Wireless firmware updates
lib/Settings/             Local configuration
lib/SettingsForm/         Checks for submitted settings
lib/SetupMode/            Phone setup over Wi-Fi and Bluetooth
lib/FileSystemManage/     LittleFS mounting
lib/AppLog/               Serial and web log
data/                    Local filesystem assets
tools/                   City map and icon conversion
doc/                     Screenshots and documentation
```

## Credits and licensing

- Weather icons: [ciscorn/jma-weather-images](https://github.com/ciscorn/jma-weather-images) (CC0)
- Celsius and humidity icons: [Meteocons](https://github.com/basmilius/meteocons) by Bas Milius (MIT)
- Icon converter: adapted from [kotamorishi/weather-crow5.7](https://github.com/kotamorishi/weather-crow5.7) (MIT)
- Display driver: [GxEPD2](https://github.com/ZinggJM/GxEPD2) (GPL-3.0)

MiraiPanel started from [AeroDashboard](https://github.com/cuneytozseker/AeroDashboard-Public) by cuneytozseker. Versions up to preview.3 contained its code; preview.4 replaced it.

See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) for license texts and libraries. MiraiPanel's own code is available under the [MIT License](LICENSE). Compiled firmware also contains GPL-3.0 code, so distributing it means following GPL-3.0.

## Feedback

Issues describing hardware revision, firmware version, reproducible steps and sanitized logs are welcome. Please remove passwords, private network details and personal information before sharing.
