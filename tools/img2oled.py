#!/usr/bin/env python3
"""img2oled.py - превращает картинку в массив C для razeOLED::drawBitmap().

Формат: по строкам, старший бит слева, 1 = светится (как в Adafruit_GFX).

Примеры:
  python img2oled.py logo.png                      # logo.h, размер как у картинки
  python img2oled.py logo.png --width 64           # масштаб до ширины 64 (высота по пропорции)
  python img2oled.py photo.jpg --width 128 --height 64 --dither
  python img2oled.py icon.png --invert --name ICON_HOME -o icon_home.h

Нужен Pillow:  pip install pillow
"""
import argparse
import os
import sys

try:
    from PIL import Image, ImageOps
except ImportError:
    sys.exit("Нужен Pillow: pip install pillow")


def to_bitmap(img, width, height, threshold, dither, invert, fit):
    img = img.convert("RGBA")
    # прозрачность -> чёрный фон
    bg = Image.new("RGBA", img.size, (0, 0, 0, 255))
    img = Image.alpha_composite(bg, img).convert("L")
    if width or height:
        w0, h0 = img.size
        if width and not height:
            height = max(1, round(h0 * width / w0))
        elif height and not width:
            width = max(1, round(w0 * height / h0))
        if fit and width and height:            # вписать с сохранением пропорций и добить чёрным
            scale = min(width / w0, height / h0)
            nw, nh = max(1, round(w0 * scale)), max(1, round(h0 * scale))
            small = img.resize((nw, nh), Image.LANCZOS)
            img = Image.new("L", (width, height), 0)
            img.paste(small, ((width - nw) // 2, (height - nh) // 2))
        else:
            img = img.resize((width, height), Image.LANCZOS)
    if invert:
        img = ImageOps.invert(img)
    if dither:
        return img.convert("1")                  # Флойд-Стейнберг
    return img.point(lambda p: 255 if p >= threshold else 0).convert("1")


def pack(bw):
    """Pillow режим '1': строки по байтам, старший бит слева - ровно формат drawBitmap."""
    return bw.tobytes()


def main():
    ap = argparse.ArgumentParser(description="Картинка -> массив C для razeOLED")
    ap.add_argument("image")
    ap.add_argument("-o", "--output", help="выходной .h (по умолчанию рядом с картинкой)")
    ap.add_argument("--name", help="имя массива (по умолчанию из имени файла)")
    ap.add_argument("--width", type=int, help="ширина в пикселях")
    ap.add_argument("--height", type=int, help="высота в пикселях")
    ap.add_argument("--fit", action="store_true", help="вписать в --width x --height с сохранением пропорций")
    ap.add_argument("--threshold", type=int, default=128, help="порог чёрного/белого 0..255 (по умолчанию 128)")
    ap.add_argument("--dither", action="store_true", help="сглаживание (Флойд-Стейнберг) для фотографий")
    ap.add_argument("--invert", action="store_true", help="поменять чёрное и белое местами")
    a = ap.parse_args()

    bw = to_bitmap(Image.open(a.image), a.width, a.height, a.threshold, a.dither, a.invert, a.fit)
    data = pack(bw)
    w, h = bw.size
    base = os.path.splitext(os.path.basename(a.image))[0]
    name = a.name or "".join(c if c.isalnum() else "_" for c in base).upper()
    out = a.output or os.path.splitext(a.image)[0] + ".h"

    lines = [f"// {os.path.basename(a.image)} -> {w}x{h}, {len(data)} байт",
             f"#define {name}_W {w}", f"#define {name}_H {h}",
             f"const uint8_t {name}[] PROGMEM = {{"]
    for i in range(0, len(data), 16):
        lines.append("  " + ", ".join(f"0x{b:02X}" for b in data[i:i + 16]) + ",")
    lines.append("};")
    lines.append(f"// Использование: oled.drawBitmap(x, y, {name}, {name}_W, {name}_H);")
    with open(out, "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")
    print(f"{out}: {w}x{h}, {len(data)} байт")


if __name__ == "__main__":
    main()
