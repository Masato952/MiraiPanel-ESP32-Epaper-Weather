# MiraiPanel

ESP32 E-Paper Weather Dashboard using Japan Meteorological Agency (JMA) forecast data.

---

## Overview

MiraiPanel is a lightweight ESP32-S3 weather dashboard designed for E-Paper displays.

It uses weather data from the Japan Meteorological Agency (JMA) and provides:

* 3-day weather forecast
* E-Paper optimized rendering
* Web configuration interface
* Web screenshot viewer
* Web log viewer
* OTA firmware updates
* Local city mapping for Japanese cities

The project is designed to run on low-power ESP32 hardware with a clean monochrome UI.

---

## Hardware

* ESP32-S3
* 5.79" E-Paper display
* WiFi connection

Display resolution:

```text
792 x 272
```

---

## Features

* JMA weather forecast support
* ESP32-S3 support
* E-Paper optimized layout
* Web-based settings page
* Live screenshot page
* Web log viewer
* OTA firmware update support
* Dynamic city selection
* PNG/SVG weather icon pipeline
* Monochrome bitmap rendering

---

## Screenshots

### E-Paper Device

![Device](doc/png/screenphoto.jpg)

---

### Screenshot Page

![Screenshot Page](doc/png/screenshot.png)

---

### Settings Page

![Settings Page](doc/png/settings.png)

---

### Logs Page

![Logs Page](doc/png/Logs.png)

---

### Serial Output

![Serial Output](doc/png/Logs_serial.png)

---

## Web Interface

MiraiPanel includes a built-in web interface.

Available pages:

| Page        | Description               |
| ----------- | ------------------------- |
| `/`         | Live E-Paper screenshot   |
| `/settings` | WiFi and weather settings |
| `/logs`     | Device logs               |

---

## Weather Source

Weather data is provided by:

Japan Meteorological Agency (JMA)

[https://www.jma.go.jp/](https://www.jma.go.jp/)

Forecast API example:

```text
https://www.jma.go.jp/bosai/forecast/data/forecast/140000.json
```

---

## City Mapping

The project includes a local Japanese city mapping database.

Example:

```text
川崎市 -> 140000
神戸市 -> 280000
大阪市 -> 270000
```

This avoids downloading and parsing the large JMA area database on every boot.

---

## Project Structure

```text
lib/
├── ConfigManager
├── DebugServer
├── DisplayManager
├── FileSystemManager
├── Logger
├── NetworkManager
├── OTAManager
├── SharedConfig
├── WeatherModule

src/
web/
tools/
```

---

## Weather Icons

Weather icons are converted into monochrome bitmap arrays for ESP32 rendering.

Workflow:

```text
PNG / SVG
    ↓
svgToBmp.py
    ↓
WeatherSvgIcons.h
```

Generated icons are optimized for:

* PROGMEM storage
* E-Paper rendering
* Low memory usage

---

## Setup

### Install PlatformIO

VSCode + PlatformIO is recommended.

---

### Upload filesystem

```bash
pio run --target uploadfs
```

---

### Upload firmware

```bash
pio run --target upload
```

---

## Configuration

Example:

```json
{
    "wifi": {
        "ssid": "YourWiFi",
        "password": "YourPassword"
    },

    "weather": {
        "city": "川崎市"
    },

    "display": {
        "refresh_interval_minutes": 10,
        "full_refresh_every_n": 6,
        "timezone_offset_hours": 9
    }
}
```

---

## OTA Update

MiraiPanel supports OTA firmware updates.

Default OTA port:

```text
3232
```

---

## Development Notes

The project originally started as a larger dashboard system and was later simplified into a dedicated JMA weather display.

The current focus is:

* clean architecture
* lightweight rendering
* stable networking
* E-Paper optimization

---

## License

MIT License
