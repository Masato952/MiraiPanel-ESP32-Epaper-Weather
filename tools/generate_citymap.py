import json
import os
import requests

# =========================================
# Config
# =========================================

AREA_JSON_URL = (
    "https://www.jma.go.jp/bosai/common/const/area.json"
)

BASE_DIR = os.path.dirname(__file__)

OUTPUT_PATH = os.path.join(
    BASE_DIR,
    "../data/citymap.json"
)

# =========================================
# Download area.json
# =========================================

print("Downloading area.json...")

response = requests.get(
    AREA_JSON_URL,
    timeout=30
)

response.raise_for_status()

area = response.json()

print("Download complete")

# =========================================
# Tables
# =========================================

offices = area["offices"]

class10s = area["class10s"]

class15s = area["class15s"]

class20s = area["class20s"]

# =========================================
# Build city map
# =========================================

city_map = {}

for cityCode, cityObj in class20s.items():

    # =====================================
    # Original city name
    # =====================================

    cityName = cityObj["name"]

    # =====================================
    # Convert:
    #
    # 神戸市中央区
    # ↓
    # 神戸市
    # =====================================

    if "市" in cityName:

        cityName = (
            cityName.split("市")[0]
            + "市"
        )

    # =====================================
    # Skip duplicates
    # =====================================

    if cityName in city_map:
        continue

    # =====================================
    # class20 -> class15
    # =====================================

    class15Code = cityObj["parent"]

    if class15Code not in class15s:
        continue

    # =====================================
    # class15 -> class10
    # =====================================

    class10Code = (
        class15s[class15Code]["parent"]
    )

    if class10Code not in class10s:
        continue

    # =====================================
    # class10 -> office
    # =====================================

    officeCode = (
        class10s[class10Code]["parent"]
    )

    # =====================================
    # Save
    # =====================================

    city_map[cityName] = {
        "officeCode": officeCode
    }

# =========================================
# Sort
# =========================================

city_map = dict(
    sorted(city_map.items())
)

# =========================================
# Output directory
# =========================================

os.makedirs(
    os.path.dirname(OUTPUT_PATH),
    exist_ok=True
)

# =========================================
# Save JSON
# =========================================

with open(
    OUTPUT_PATH,
    "w",
    encoding="utf-8"
) as f:

    json.dump(
        city_map,
        f,
        ensure_ascii=False,
        indent=4
    )

# =========================================
# Result
# =========================================

print()

print("===================================")
print("Generated citymap.json")
print("===================================")

print(
    f"Output : {OUTPUT_PATH}"
)

print(
    f"Cities : {len(city_map)}"
)

print("===================================")

# =========================================
# Test
# =========================================

testCities = [
    "川崎市",
    "横浜市",
    "大阪市",
    "神戸市",
    "札幌市",
    "福岡市"
]

print()

for name in testCities:

    if name in city_map:

        print(
            f"[OK] {name} -> "
            f"{city_map[name]['officeCode']}"
        )

    else:

        print(
            f"[NG] {name}"
        )

print()

print("Done.")