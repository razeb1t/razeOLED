#!/usr/bin/env python3
"""video2oled.py - превращает видео или GIF в бинарный файл кадров для razeOLED::playFile().

Формат файла: кадры подряд, каждый кадр (ширина/8) x высота байт, по строкам, старший бит слева, 1 = светится.

Примеры:
  python video2oled.py clip.gif data/video.bin
  python video2oled.py clip.mp4 data/video.bin --fps 15            # нужен ffmpeg в PATH
  python video2oled.py clip.mp4 data/video.bin --fps 12 --dither --width 128 --height 64 --max-frames 600

Дальше: положи data/video.bin в папку data проекта и залей: pio run -t uploadfs
В коде: oled.playFile(LittleFS, "/video.bin", 15, true);

Нужны: pip install pillow  (для GIF); для MP4/AVI/MOV и прочих - ещё ffmpeg.
"""
import argparse
import shutil
import subprocess
import sys

try:
    from PIL import Image, ImageOps, ImageSequence
except ImportError:
    sys.exit("Нужен Pillow: pip install pillow")


def frame_to_bytes(img, w, h, threshold, dither, invert):
    img = img.convert("L").resize((w, h), Image.LANCZOS)
    if invert:
        img = ImageOps.invert(img)
    if dither:
        bw = img.convert("1")
    else:
        bw = img.point(lambda p: 255 if p >= threshold else 0).convert("1")
    return bw.tobytes()


def gif_frames(path):
    im = Image.open(path)
    for fr in ImageSequence.Iterator(im):
        yield fr.convert("RGB")


def ffmpeg_frames(path, w, h, fps):
    if not shutil.which("ffmpeg"):
        sys.exit("Для этого формата нужен ffmpeg (https://ffmpeg.org). GIF работает и без него.")
    cmd = ["ffmpeg", "-v", "error", "-i", path, "-vf", f"fps={fps},scale={w}:{h}:flags=lanczos",
           "-f", "rawvideo", "-pix_fmt", "gray", "-"]
    p = subprocess.Popen(cmd, stdout=subprocess.PIPE)
    size = w * h
    while True:
        buf = p.stdout.read(size)
        if len(buf) < size:
            break
        yield Image.frombytes("L", (w, h), buf)
    p.wait()


def main():
    ap = argparse.ArgumentParser(description="Видео/GIF -> файл кадров для razeOLED::playFile")
    ap.add_argument("input")
    ap.add_argument("output")
    ap.add_argument("--width", type=int, default=128)
    ap.add_argument("--height", type=int, default=64)
    ap.add_argument("--fps", type=int, default=15, help="кадров в секунду (для видео через ffmpeg)")
    ap.add_argument("--threshold", type=int, default=128)
    ap.add_argument("--dither", action="store_true", help="сглаживание (лучше для видео с градациями серого)")
    ap.add_argument("--invert", action="store_true")
    ap.add_argument("--max-frames", type=int, default=0, help="ограничить число кадров (0 - без ограничения)")
    a = ap.parse_args()

    if a.width % 8:
        sys.exit("Ширина должна делиться на 8 (обычно 128).")

    frames = gif_frames(a.input) if a.input.lower().endswith(".gif") else ffmpeg_frames(a.input, a.width, a.height, a.fps)
    n = 0
    with open(a.output, "wb") as out:
        for fr in frames:
            out.write(frame_to_bytes(fr, a.width, a.height, a.threshold, a.dither, a.invert))
            n += 1
            if a.max_frames and n >= a.max_frames:
                break
    size = n * (a.width // 8) * a.height
    print(f"{a.output}: {n} кадров, {size} байт ({size / 1024:.1f} КБ). Проверь, что раздел LittleFS достаточно большой.")


if __name__ == "__main__":
    main()
