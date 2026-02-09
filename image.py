from PIL import Image
import numpy as np
import os

# ================= CONFIG =================
INPUT_IMAGE = "cat.jpg"
OUTPUT_HEADER = "main/bitmap.h"

TARGET_WIDTH = 128
TARGET_HEIGHT = 64
THRESHOLD = 128

HEADER_GUARD = "BITMAP_H"

# ================= IMAGE PROCESSING =================
# Load image as grayscale
img = Image.open(INPUT_IMAGE).convert("L")

# Resize while keeping aspect ratio
img.thumbnail(
    (TARGET_WIDTH, TARGET_HEIGHT),
    resample=Image.Resampling.LANCZOS
)

# Convert to binary (0/1)
arr = np.array(img)
binary = np.where(arr < THRESHOLD, 0, 1)

# Create black background and center image
canvas = Image.new("L", (TARGET_WIDTH, TARGET_HEIGHT), color=0)
canvas.paste(
    Image.fromarray((binary * 255).astype(np.uint8)),
    ((TARGET_WIDTH - img.width) // 2,
     (TARGET_HEIGHT - img.height) // 2)
)

# Final binary array (guaranteed 128x64)
binary = np.where(np.array(canvas) < THRESHOLD, 0, 1)

# ================= BITMAP CONVERSION =================
def to_c_bitmap(binary):
    height, width = binary.shape
    bytes_per_row = (width + 7) // 8
    data = []

    for y in range(height):
        for bx in range(bytes_per_row):
            byte = 0
            for bit in range(8):
                x = bx * 8 + bit
                if x < width:
                    byte |= (binary[y, x] & 1) << (7 - bit)
            data.append(byte)

    return data, width, height

bitmap_data, width, height = to_c_bitmap(binary)

# ================= C HEADER GENERATION =================
os.makedirs(os.path.dirname(OUTPUT_HEADER), exist_ok=True)

with open(OUTPUT_HEADER, "w") as f:
    f.write(f"""#ifndef {HEADER_GUARD}
#define {HEADER_GUARD}

#include <stdint.h>

typedef struct {{
    uint16_t width;
    uint16_t height;
    const uint8_t *data;
}} Bitmap;

static const uint8_t bitmap_data[] = {{
    {", ".join(f"0x{b:02X}" for b in bitmap_data)}
}};

static const Bitmap bitmap = {{
    {width},
    {height},
    bitmap_data
}};

#endif // {HEADER_GUARD}
""")

print(f"Bitmap header generated: {OUTPUT_HEADER}")
