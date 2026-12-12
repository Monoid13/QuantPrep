"""Generates the Toilet Trading app icon: a gold "13" on a blue background.

Usage: python3 tools/make_icon.py /path/to/DejaVuSans-Bold.ttf
Writes Android launcher icons (legacy, round and adaptive) under app/android/res, the iOS icon under
app/ios/Assets.xcassets, the desktop icon app/icons/icon.png and the Windows exe icon app/windows/icon.ico.
"""
import os
import sys

from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FONT = sys.argv[1] if len(sys.argv) > 1 else "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
BLUE_LIGHT = (42, 98, 230)
BLUE_DARK = (10, 36, 112)
GOLD_TOP = (255, 228, 140)
GOLD_MID = (232, 182, 52)
GOLD_BOTTOM = (176, 124, 16)
SS = 4  # supersampling for smooth edges


def lerp(a, b, t):
    return tuple(int(a[i] + (b[i] - a[i]) * t) for i in range(len(a)))


def blue_background(size):
    """Radial blue gradient, lighter towards the top left."""
    img = Image.new("RGB", (size, size))
    px = img.load()
    cx, cy = size * 0.35, size * 0.3
    maxd = ((size - cx) ** 2 + (size - cy) ** 2) ** 0.5
    for y in range(size):
        for x in range(size):
            d = ((x - cx) ** 2 + (y - cy) ** 2) ** 0.5 / maxd
            px[x, y] = lerp(BLUE_LIGHT, BLUE_DARK, min(1.0, d))
    return img


def gold_fill(size):
    """Vertical gold gradient."""
    img = Image.new("RGB", (size, size))
    draw = ImageDraw.Draw(img)
    for y in range(size):
        t = y / max(1, size - 1)
        c = lerp(GOLD_TOP, GOLD_MID, t / 0.5) if t < 0.5 else lerp(GOLD_MID, GOLD_BOTTOM, (t - 0.5) / 0.5)
        draw.line([(0, y), (size, y)], fill=c)
    return img


def gold_text_layer(size, text_height_frac):
    """Transparent layer with a gold "13" centred, about text_height_frac of the size tall."""
    big = size * SS
    font = ImageFont.truetype(FONT, int(big * text_height_frac * 1.35))
    mask = Image.new("L", (big, big), 0)
    draw = ImageDraw.Draw(mask)
    l, t, r, b = draw.textbbox((0, 0), "13", font=font)
    draw.text(((big - (r - l)) / 2 - l, (big - (b - t)) / 2 - t), "13", font=font, fill=255)

    layer = Image.new("RGBA", (big, big), (0, 0, 0, 0))
    shadow = Image.new("RGBA", (big, big), (4, 12, 40, 150))
    shadow_mask = mask.filter(ImageFilter.GaussianBlur(big * 0.012)).transform(
        (big, big), Image.AFFINE, (1, 0, -big * 0.012, 0, 1, -big * 0.018))
    layer.paste(shadow, (0, 0), shadow_mask)
    gold = gold_fill(big).convert("RGBA")
    layer.paste(gold, (0, 0), mask)
    return layer.resize((size, size), Image.LANCZOS)


def rounded_mask(size, radius_frac, circle=False):
    big = size * SS
    m = Image.new("L", (big, big), 0)
    d = ImageDraw.Draw(m)
    if circle:
        d.ellipse([0, 0, big - 1, big - 1], fill=255)
    else:
        d.rounded_rectangle([0, 0, big - 1, big - 1], radius=int(big * radius_frac), fill=255)
    return m.resize((size, size), Image.LANCZOS)


def full_icon(size, circle=False):
    bg = blue_background(size).convert("RGBA")
    # thin gold rim just inside the edge
    big = size * SS
    rim = Image.new("L", (big, big), 0)
    d = ImageDraw.Draw(rim)
    inset, width = int(big * 0.045), max(SS, int(big * 0.018))
    if circle:
        d.ellipse([inset, inset, big - inset, big - inset], outline=255, width=width)
    else:
        d.rounded_rectangle([inset, inset, big - inset, big - inset], radius=int(big * 0.17), outline=255, width=width)
    rim = rim.resize((size, size), Image.LANCZOS)
    bg.paste(gold_fill(size).convert("RGBA"), (0, 0), rim)
    bg.alpha_composite(gold_text_layer(size, 0.42))
    out = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    out.paste(bg, (0, 0), rounded_mask(size, 0.22, circle))
    return out


def save(img, *parts):
    path = os.path.join(ROOT, *parts)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    img.save(path, optimize=True)


densities = {"mdpi": 1, "hdpi": 1.5, "xhdpi": 2, "xxhdpi": 3, "xxxhdpi": 4}
for name, scale in densities.items():
    legacy = int(48 * scale)
    save(full_icon(legacy), "app", "android", "res", f"mipmap-{name}", "ic_launcher.png")
    save(full_icon(legacy, circle=True), "app", "android", "res", f"mipmap-{name}", "ic_launcher_round.png")
    # Adaptive icon foreground: 108dp canvas, the launcher shows the middle 66dp or so.
    fg = int(108 * scale)
    save(gold_text_layer(fg, 0.27), "app", "android", "res", f"mipmap-{name}", "ic_launcher_foreground.png")
    save(blue_background(fg), "app", "android", "res", f"mipmap-{name}", "ic_launcher_background.png")

save(full_icon(512), "app", "icons", "icon.png")

# Windows: the exe's icon, several sizes in one .ico (see app/windows/QuantPrep.rc).
ico_path = os.path.join(ROOT, "app", "windows", "icon.ico")
os.makedirs(os.path.dirname(ico_path), exist_ok=True)
full_icon(256).save(ico_path, sizes=[(16, 16), (24, 24), (32, 32), (48, 48), (64, 64), (128, 128), (256, 256)])

# iOS: one opaque, square 1024px icon; iOS rounds the corners itself.
ios = blue_background(1024).convert("RGBA")
ios.alpha_composite(gold_text_layer(1024, 0.42))
save(ios.convert("RGB"), "app", "ios", "Assets.xcassets", "AppIcon.appiconset", "icon-1024.png")
print("icons written")
