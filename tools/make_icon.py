# make_icon.py - draws the home-screen icon (two bot eyes) and writes icon.h for the firmware.
# Run: python tools/make_icon.py   (needs Pillow)
from PIL import Image, ImageDraw
import io, os
S = 192
im = Image.new("P", (S, S), 0)
im.putpalette([12, 13, 17, 233, 242, 255] + [0] * 762)
d = ImageDraw.Draw(im)
ew, eh, r, gap, y = 50, 62, 18, 26, 60          # eyes like the bot's resting face
x0 = (S - (2 * ew + gap)) // 2
for k in range(2):
    x = x0 + k * (ew + gap)
    d.rounded_rectangle([x, y, x + ew, y + eh], radius=r, fill=1)
buf = io.BytesIO(); im.save(buf, "PNG"); b = buf.getvalue()
here = os.path.dirname(os.path.abspath(__file__))
with open(os.path.join(here, "..", "icon.h"), "w") as f:
    f.write("// icon.h - home-screen icon (PNG, %d bytes), made by tools/make_icon.py\n#pragma once\n" % len(b))
    f.write("const uint8_t ICON_PNG[] PROGMEM = {\n")
    for i in range(0, len(b), 20):
        f.write("  " + ", ".join("0x%02x" % c for c in b[i:i + 20]) + ",\n")
    f.write("};\nconst size_t ICON_PNG_LEN = sizeof(ICON_PNG);\n")
im.convert("RGB").save(os.path.join(here, "icon_preview.png"))
print(len(b), "bytes")
