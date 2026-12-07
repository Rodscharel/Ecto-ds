import os
import sys
import math
from PIL import Image, ImageDraw, ImageOps

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PREVIEW_DIR = os.path.join(ROOT, "docs", "screenshots")
LOGO_PNG = os.path.join(ROOT, "assets", "levelbeat_logo.png")


def rgb_to_bgr555(r, g, b):
    return 0x8000 | ((b >> 3) << 10) | ((g >> 3) << 5) | (r >> 3)


def generate_levelbeat_header():
    if not os.path.exists(LOGO_PNG):
        raise FileNotFoundError(f"Missing studio logo asset: {LOGO_PNG}")
    src_path = LOGO_PNG
    im = Image.open(src_path).convert("RGBA")

    # Dark studio obsidian canvas (#0C1014)
    bg_col = (12, 16, 20)
    canvas = Image.new("RGB", (120, 120), bg_col)

    # Fit inside 116x116 keeping aspect ratio and composite cleanly
    im.thumbnail((116, 116), Image.Resampling.LANCZOS)
    ox = (120 - im.width) // 2
    oy = (120 - im.height) // 2

    # Remove dark near-black border pixels outside the white circular emblem if JPEG was used
    px = im.load()
    cx, cy = im.width / 2.0, im.height / 2.0
    max_r = min(im.width, im.height) * 0.495
    for y in range(im.height):
        for x in range(im.width):
            r, g, b, a = px[x, y]
            dx, dy = x - cx, y - cy
            if dx * dx + dy * dy > max_r * max_r and r < 40 and g < 40 and b < 40:
                px[x, y] = (bg_col[0], bg_col[1], bg_col[2], 255)
            elif a < 128:
                px[x, y] = (bg_col[0], bg_col[1], bg_col[2], 255)

    canvas.paste(im.convert("RGB"), (ox, oy))

    # Quantize to 32 colors cleanly
    q = canvas.quantize(colors=32, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
    pal_raw = q.getpalette()[: 32 * 3]
    pal_555 = []
    for i in range(32):
        r = pal_raw[i * 3 + 0]
        g = pal_raw[i * 3 + 1]
        b = pal_raw[i * 3 + 2]
        pal_555.append(rgb_to_bgr555(r, g, b))

    pixels = list(q.getdata())
    out_h = os.path.join(ROOT, "source", "ui", "levelbeat_logo.h")
    with open(out_h, "w", encoding="ascii") as f:
        f.write("#ifndef LEVELBEAT_LOGO_H_GUARD\n#define LEVELBEAT_LOGO_H_GUARD\n\n")
        f.write("#include <stdint.h>\n\n")
        f.write("#define LEVELBEAT_LOGO_W 120\n")
        f.write("#define LEVELBEAT_LOGO_H 120\n\n")
        f.write("static const uint16_t LEVELBEAT_PAL[32] = {\n    ")
        for i, c in enumerate(pal_555):
            f.write(f"0x{c:04X}u")
            if i < 31:
                f.write(", " if (i % 8) != 7 else ",\n    ")
        f.write("\n};\n\n")
        f.write("static const uint8_t LEVELBEAT_PIXELS[120 * 120] = {\n")
        for row in range(120):
            f.write("    ")
            base = row * 120
            vals = [str(pixels[base + x]) for x in range(120)]
            f.write(",".join(vals))
            if row < 119:
                f.write(",")
            f.write("\n")
        f.write("};\n\n#endif /* LEVELBEAT_LOGO_H_GUARD */\n")
    print(f"Generated {out_h} from {src_path}")


def generate_synth_icon():
    # Exact 16-color shared palette (index 0 = transparent)
    PALETTE = [
        (0, 0, 0),        # 0: Transparent / Mask
        (19, 27, 26),     # 1: Obsidian Outline / Black Keys (#131B1A)
        (224, 190, 58),   # 2: Mustard Chassis (#E0BE3A)
        (184, 152, 36),   # 3: Mustard Shadow (#B89824)
        (242, 214, 96),   # 4: Mustard Highlight (#F2D660)
        (66, 160, 152),   # 5: Teal Frame / Bezel (#42A098)
        (34, 96, 90),     # 6: Dark Teal (#22605A)
        (116, 214, 204),  # 7: Bright Cyan Wave (#74D6CC)
        (235, 80, 74),    # 8: Coral Knob / Active LED (#EB504A)
        (248, 184, 58),   # 9: Amber Knob / Accent (#F8B83A)
        (30, 42, 41),     # 10: Slate Panel (#1E2A29)
        (245, 246, 240),  # 11: Cream White Keys (#F5F6F0)
        (184, 192, 188),  # 12: Key Shadow (#B8C0BC)
        (255, 134, 128),  # 13: Coral Hi (#FF8680)
        (52, 72, 70),     # 14: Dark Grey Accent (#344846)
        (255, 255, 255),  # 15: Pure White LED
    ]

    flat_pal = []
    for r, g, b in PALETTE:
        flat_pal.extend([r, g, b])
    while len(flat_pal) < 256 * 3:
        flat_pal.extend([0, 0, 0])

    frames = []
    for fidx in range(4):
        im = Image.new("P", (32, 32), 0)
        im.putpalette(flat_pal)
        px = im.load()

        # Draw rounded mustard chassis (x=1..30, y=1..30) with r=3 corners
        for y in range(1, 31):
            for x in range(1, 31):
                if (x in (1, 30) and y in (1, 2, 29, 30)) or (x in (2, 29) and y in (1, 30)):
                    continue
                is_border = (
                    y == 1 or y == 30 or x == 1 or x == 30 or
                    (x in (2, 29) and y in (2, 29)) or
                    (x == 3 and y in (1, 30)) or (x == 28 and y in (1, 30)) or
                    (y == 3 and x in (1, 30)) or (y == 28 and x in (1, 30))
                )
                if is_border:
                    px[x, y] = 1
                elif y == 2:
                    px[x, y] = 4
                elif y >= 28:
                    px[x, y] = 3
                else:
                    px[x, y] = 2

        # Top OLED Screen with Teal Bezel (x=3..28, y=3..14)
        for y in range(3, 15):
            for x in range(3, 29):
                if (x in (3, 28) and y in (3, 14)):
                    px[x, y] = 1
                elif y in (3, 14) or x in (3, 28):
                    px[x, y] = 1
                elif y in (4, 13) or x in (4, 27):
                    px[x, y] = 5
                else:
                    px[x, y] = 10

        # Animated synth waveform inside screen (x=5..26, y=5..12)
        phase = fidx * (math.pi / 2.0)
        for x in range(5, 27):
            t = (x - 5) / 21.0 * 2.0 * math.pi + phase
            wy = int(round(8.5 - 2.6 * math.sin(t) - 0.8 * math.sin(2.0 * t)))
            wy = max(5, min(12, wy))
            col = 7 if (fidx % 2 == 0 or (x + fidx) % 4 != 0) else 15
            px[x, wy] = col
            if wy + 1 <= 12:
                px[x, wy + 1] = 5

        # Middle control strip: 3 tactile knobs/LEDs at y=16..18
        knob_cols = [
            8 if fidx == 0 else 13 if fidx == 1 else 8,
            7 if fidx == 1 else 5,
            9 if fidx == 2 else 8 if fidx == 3 else 9,
        ]
        knob_xs = [5, 13, 21]
        for ki, kx in enumerate(knob_xs):
            c_hi = knob_cols[ki]
            for yy in range(16, 19):
                for xx in range(kx, kx + 6):
                    if yy == 16 and xx == kx:
                        px[xx, yy] = 1
                    elif yy == 18:
                        px[xx, yy] = 1
                    else:
                        px[xx, yy] = 10 if (xx == kx or xx == kx + 5) else c_hi

        # Bottom mini piano keyboard (x=3..28, y=20..28)
        # 6 white keys: each 4px wide (x=4..27, inside dark border x=3..28)
        for y in range(20, 29):
            px[3, y] = 1
            px[28, y] = 1
        for x in range(3, 29):
            px[x, 19] = 1
            px[x, 28] = 1

        active_key = fidx % 6
        for wk in range(6):
            kx0 = 4 + wk * 4
            for y in range(20, 28):
                for dx in range(4):
                    if dx == 3 and wk < 5:
                        px[kx0 + dx, y] = 1
                    else:
                        if wk == active_key:
                            px[kx0 + dx, y] = 8 if y < 26 else 13
                        else:
                            px[kx0 + dx, y] = 12 if y >= 26 else 11

        # Black sharp keys (between 0-1, 1-2, 3-4, 4-5)
        for bk_x in (6, 10, 18, 22):
            for y in range(20, 25):
                px[bk_x, y] = 1
                px[bk_x + 1, y] = 14 if y < 23 else 1

        frames.append(im)

    os.makedirs(PREVIEW_DIR, exist_ok=True)
    icon_path = os.path.join(ROOT, "icon.gif")
    frames[0].save(
        icon_path,
        save_all=True,
        append_images=frames[1:],
        duration=220,
        loop=0,
        transparency=0,
        disposal=2,
    )

    # Also save 4x side-by-side PNG preview of all 4 animated frames for visual verification
    sheet = Image.new("RGB", (32 * 4 * 4, 32 * 4), (24, 30, 34))
    for i, fr in enumerate(frames):
        rgb_fr = fr.convert("RGB").resize((128, 128), Image.Resampling.NEAREST)
        sheet.paste(rgb_fr, (i * 128, 0))
    prev_path = os.path.join(PREVIEW_DIR, "icon_preview.png")
    sheet.save(prev_path)
    print(f"Generated {icon_path} (4 frames, 16 colors) and {prev_path}")


def generate_ecto_bottom_splash():
    src_path = os.path.join(ROOT, "assets", "ecto_clay_3.jpg")
    im = Image.open(src_path).convert("RGB")
    fitted = ImageOps.fit(im, (256, 192), method=Image.Resampling.LANCZOS)

    # Quantize to 128 colors with Floyd-Steinberg dithering for smooth clay gradients
    q = fitted.quantize(colors=128, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.FLOYDSTEINBERG)
    pal_raw = q.getpalette()[: 128 * 3]
    pal_555 = []
    for i in range(128):
        r = pal_raw[i * 3 + 0]
        g = pal_raw[i * 3 + 1]
        b = pal_raw[i * 3 + 2]
        pal_555.append(rgb_to_bgr555(r, g, b))

    pixels = list(q.get_flattened_data()) if hasattr(q, "get_flattened_data") else list(q.getdata())
    out_h = os.path.join(ROOT, "source", "ui", "ecto_splash_bot.h")
    with open(out_h, "w", encoding="ascii") as f:
        f.write("#ifndef ECTO_SPLASH_BOT_H_GUARD\n#define ECTO_SPLASH_BOT_H_GUARD\n\n")
        f.write("#include <stdint.h>\n\n")
        f.write("#define ECTO_SPLASH_W 256\n")
        f.write("#define ECTO_SPLASH_H 192\n\n")
        f.write("static const uint16_t ECTO_SPLASH_PAL[128] = {\n    ")
        for i, c in enumerate(pal_555):
            f.write(f"0x{c:04X}u")
            if i < 127:
                f.write(", " if (i % 8) != 7 else ",\n    ")
        f.write("\n};\n\n")
        f.write("static const uint8_t ECTO_SPLASH_PIXELS[256 * 192] = {\n")
        for row in range(192):
            f.write("    ")
            base = row * 256
            vals = [str(pixels[base + x]) for x in range(256)]
            f.write(",".join(vals))
            if row < 191:
                f.write(",")
            f.write("\n")
        f.write("};\n\n#endif /* ECTO_SPLASH_BOT_H_GUARD */\n")
    print(f"Generated {out_h} from {src_path} (256x192, 128 colors)")


if __name__ == "__main__":
    if "--all" in sys.argv:
        generate_levelbeat_header()
        generate_synth_icon()
    generate_ecto_bottom_splash()
