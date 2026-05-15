import os
import json
from PIL import Image

# =========================================================
# Paths
# =========================================================

BASE_DIR = os.path.dirname(__file__)

INPUT_DIR = os.path.join(
    BASE_DIR,
    "weathericon"
)

CODES_JSON = os.path.join(
    BASE_DIR,
    "codes.json"
)

OUTPUT_FILE = os.path.join(
    BASE_DIR,
    "../../lib/WeatherModule/WeatherPngIcons.h"
)

# =========================================================
# Target Icon Sizes
# =========================================================

ICON_SIZES = {
    "md": (130, 72)
}

# =========================================================
# Tables
# =========================================================

icon_entries = []

weather_text_entries = []

# =========================================================
# Resize + Center into fixed canvas
# =========================================================

def prepare_image(
    img,
    target_width,
    target_height
):

    img = img.convert("RGBA")

    w, h = img.size

    scale_w = target_width / w
    scale_h = target_height / h

    scale = min(
        scale_w,
        scale_h
    )

    new_w = int(w * scale)
    new_h = int(h * scale)

    img = img.resize(
        (new_w, new_h),
        Image.LANCZOS
    )

    canvas = Image.new(
        "RGBA",
        (target_width, target_height),
        (255, 255, 255, 255)
    )

    offset_x = (
        target_width - new_w
    ) // 2

    offset_y = (
        target_height - new_h
    ) // 2

    canvas.paste(
        img,
        (offset_x, offset_y),
        img
    )

    canvas = canvas.convert("L")

    canvas = canvas.point(
        lambda p: 0 if p < 180 else 255,
        "1"
    )

    return canvas

# =========================================================
# Convert bitmap -> C array
# =========================================================

def image_to_cpp_array(
    img,
    name
):

    width, height = img.size

    pixels = img.load()

    bytes_per_row = (
        width + 7
    ) // 8

    data = []

    for y in range(height):

        for byte_x in range(bytes_per_row):

            byte = 0

            for bit in range(8):

                x = (
                    byte_x * 8 + bit
                )

                if x >= width:
                    continue

                pixel = pixels[x, y]

                if pixel == 0:

                    byte |= (
                        0x80 >> bit
                    )

            data.append(byte)

    cpp = []

    cpp.append(
        f'// {name}: '
        f'{width}x{height}\n'
    )

    cpp.append(
        f'const unsigned char '
        f'icon_{name}[] PROGMEM = {{'
    )

    # width / height header

    cpp.append(
        f'\n    '
        f'0x{width & 0xFF:02X}, '
        f'0x{(width >> 8) & 0xFF:02X}, '
        f'0x{height & 0xFF:02X}, '
        f'0x{(height >> 8) & 0xFF:02X}, '
    )

    for i, b in enumerate(data):

        if i % 12 == 0:
            cpp.append('\n    ')

        cpp.append(
            f'0x{b:02X}, '
        )

    cpp.append('\n};\n\n')

    return ''.join(cpp)

# =========================================================
# Main
# =========================================================

output = []

output.append('#pragma once\n')
output.append('#include <pgmspace.h>\n\n')

# =========================================================
# Structs
# =========================================================

output.append(
    'struct WeatherText\n'
    '{\n'
    '    int code;\n'
    '    const char* text;\n'
    '};\n\n'
)

# =========================================================
# Load codes.json
# =========================================================

with open(
    CODES_JSON,
    encoding='utf-8'
) as f:

    code_data = json.load(f)

print("INPUT_DIR :", INPUT_DIR)
print("OUTPUT_FILE :", OUTPUT_FILE)

# =========================================================
# Generate icons
# =========================================================

for filename in os.listdir(INPUT_DIR):

    if not filename.endswith(".png"):
        continue

    filepath = os.path.join(
        INPUT_DIR,
        filename
    )

    print(
        f'Processing {filename}'
    )

    base_name = os.path.splitext(
        filename
    )[0]

    original = Image.open(filepath)

    for size_name, (
        target_width,
        target_height
    ) in ICON_SIZES.items():

        print(
            f'  -> {size_name} '
            f'({target_width}x{target_height})'
        )

        img = prepare_image(
            original,
            target_width,
            target_height
        )

        cpp = image_to_cpp_array(
            img,
            f'{base_name}_{size_name}'
        )

        output.append(cpp)

        # icon table

        if size_name == "md":

            icon_entries.append(
                (
                    int(base_name),
                    f"icon_{base_name}_md"
                )
            )

# =========================================================
# Generate iconTable[]
# =========================================================

max_code = max(
    code for code, _ in icon_entries
)

icon_dict = {
    code: icon_name
    for code, icon_name in icon_entries
}

output.append(
    "static const unsigned char* iconTable[] = {\n"
)

for i in range(max_code + 1):

    if i in icon_dict:

        output.append(
            f"    {icon_dict[i]},\n"
        )

    else:

        output.append(
            "    nullptr,\n"
        )

output.append(
    "};\n\n"
)

# =========================================================
# Generate weather text table
# =========================================================

output.append(
    "static const WeatherText weatherTextTable[] PROGMEM = {\n"
)

for code_str, spec in code_data.items():

    desc = spec.get(
        "desc",
        ""
    )

    output.append(
        f'    {{{code_str}, "{desc}"}},\n'
    )

output.append(
    "};\n\n"
)

# =========================================================
# Write header
# =========================================================

with open(
    OUTPUT_FILE,
    "w",
    encoding="utf-8"
) as out:

    out.write(
        ''.join(output)
    )

print("DONE")