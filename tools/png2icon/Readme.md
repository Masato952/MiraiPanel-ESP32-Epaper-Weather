# Mirai Weather Icons

Based on:

https://github.com/ciscorn/jma-weather-images

---

# Original Project

The original project generates weather icons dynamically from multiple image assets.

Workflow:

```text
srcimgs_refs/
    base weather assets

        ↓

generate.py + codes.json

        ↓

output/
output_m/
    generated weather icons
```

`output_m/` already contains generated PNG weather icons.

---

# Current Project Workflow

```text
weathericon/*.png
    ↓
make_icons.py
    ↓
WeatherPngIcons.h
```

The generated header is used for:

- ESP32
- E-Paper displays
- PROGMEM bitmap rendering

---

# Features

- PNG → monochrome bitmap conversion
- Automatic resize + centering
- md / lg / sm icon generation
- Weather code → icon table generation
- Weather code → text table generation