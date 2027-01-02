# SVG / PNG Icon Converter

Convert SVG or PNG icons into monochrome bitmap arrays for ESP32 / E-Paper projects.

Generated files:
- WeatherSvgIcons.h
- previews/weather_icons_complete_preview.png

---

# Install

```bash
pip install CairoSVG cairocffi pillow
```

Windows also requires GTK runtime:

https://github.com/tschoonj/GTK-for-Windows-Runtime-Environment-Installer/releases

Add to PATH:

C:\Program Files\GTK3-Runtime Win64\bin

---

# Config

Edit:

svgToBmp_config.json

---

# Run

```bash
python svgToBmp.py
```

---

# Notes

- Supports .svg and .png
- Icons are automatically centered
- scale controls icon size
- label becomes part of icon name

Example:

- rain_xs
- cloud_sm
- sun_lg

# Sources

- `svgToBmp.py` is adapted from [kotamorishi/weather-crow5.7](https://github.com/kotamorishi/weather-crow5.7) (MIT).
- The SVG icons are from [Meteocons](https://github.com/basmilius/meteocons) (MIT).

See [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md).
