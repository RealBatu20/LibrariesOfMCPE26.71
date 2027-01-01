#!/usr/bin/env python3
"""Builds a stand-in client.jar with original art in Java's file layout."""
import io
import sys
import zipfile
from PIL import Image, ImageDraw, ImageFont


def box(w, h, fill, light, dark):
    image = Image.new("RGBA", (w, h), (0, 0, 0, 255))
    draw = ImageDraw.Draw(image)
    draw.rectangle((1, 1, w - 2, h - 2), fill=fill)
    draw.line((1, 1, w - 2, 1), fill=light)
    draw.line((1, h - 2, w - 2, h - 2), fill=dark)
    return image


font = Image.new("RGBA", (128, 128))
face = ImageFont.load_default(size=8)
for c in range(33, 127):
    glyph = Image.new("L", (8, 8))
    ImageDraw.Draw(glyph).text((0, -1), chr(c), fill=255, font=face)
    mask = glyph.point(lambda v: 255 if v > 90 else 0)
    font.paste((255, 255, 255, 255), (c % 16 * 8, c // 16 * 8), mask)
button = box(200, 20, (110, 110, 110), (170, 170, 170), (80, 80, 80))
files = {
    "gui/sprites/widget/button.png": button.convert("P"),
    "gui/sprites/widget/button_highlighted.png": box(200, 20, (120, 130, 180), (255,) * 3, (90,) * 3),
    "gui/sprites/widget/button_disabled.png": box(200, 20, (44, 44, 44), (50,) * 3, (40,) * 3).convert("L"),
    "gui/sprites/widget/slider.png": box(200, 20, (44, 44, 44), (30,) * 3, (60,) * 3).convert("RGB"),
    "gui/sprites/widget/slider_handle.png": box(8, 20, (130,) * 3, (190,) * 3, (90,) * 3),
    "gui/sprites/widget/slider_handle_highlighted.png": box(8, 20, (140, 150, 200), (255,) * 3, (90,) * 3),
    "gui/inworld_menu_background.png": Image.new("RGBA", (16, 16), (0, 0, 0, 120)),
    "gui/inworld_header_separator.png": Image.new("RGBA", (32, 2), (0, 0, 0, 200)),
    "gui/inworld_footer_separator.png": Image.new("RGBA", (32, 2), (255, 255, 255, 50)),
    "font/ascii.png": font,
}
with zipfile.ZipFile(sys.argv[1], "w", zipfile.ZIP_DEFLATED) as jar:
    for name, image in files.items():
        data = io.BytesIO()
        image.save(data, "PNG")
        method = zipfile.ZIP_STORED if "handle" in name else zipfile.ZIP_DEFLATED
        jar.writestr("assets/minecraft/textures/" + name, data.getvalue(), method)
