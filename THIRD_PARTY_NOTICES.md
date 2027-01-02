# Third-party notices

MiraiPanel includes or is built with the work listed here.

## Included in this repository

### Weather icons

`tools/png2icon/weathericon/` and `tools/png2icon/codes.json` are unmodified copies from [ciscorn/jma-weather-images](https://github.com/ciscorn/jma-weather-images). `lib/WeatherModule/WeatherPngIcons.h` is generated from them. The project description states "license: CC0" (checked on 2027-01-02).

### Celsius and humidity icons

`tools/svg2icon/svg/` contains icons from [Meteocons](https://github.com/basmilius/meteocons). `lib/WeatherModule/WeatherSvgIcons.h` is generated from them.

```text
MIT License

Copyright (c) 2020-present Bas Milius

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

### Icon converter

`tools/svg2icon/svgToBmp.py` is adapted from [kotamorishi/weather-crow5.7](https://github.com/kotamorishi/weather-crow5.7).

```text
MIT License

Copyright (c) 2025 Kota Morishita

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

## Downloaded by PlatformIO when building

| Library | License |
| --- | --- |
| [GxEPD2](https://github.com/ZinggJM/GxEPD2) | GPL-3.0 |
| [Adafruit GFX](https://github.com/adafruit/Adafruit-GFX-Library) | BSD |
| [Adafruit BusIO](https://github.com/adafruit/Adafruit_BusIO) | MIT |
| [ArduinoJson](https://github.com/bblanchon/ArduinoJson) | MIT |
| [U8g2](https://github.com/olikraus/u8g2) | BSD-2-Clause; fonts have their own terms |
| [U8g2 for Adafruit GFX](https://github.com/olikraus/U8g2_for_Adafruit_GFX) | BSD; fonts have their own terms |

Compiled firmware contains GxEPD2, so anyone distributing it must follow GPL-3.0.

## Data

Forecasts come from the [Japan Meteorological Agency](https://www.jma.go.jp/). MiraiPanel is not an official JMA service.

## Acknowledgement

Versions up to v1.0.0-preview.3 contained code from [AeroDashboard](https://github.com/cuneytozseker/AeroDashboard-Public) by cuneytozseker, without crediting it. AeroDashboard was the starting point for this project. Its code was replaced in v1.0.0-preview.4.
