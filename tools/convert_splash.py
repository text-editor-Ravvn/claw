"""
Converts assets/claw-splash.png into high-resolution 24-bit True-Color Unicode half-block art
for assets/claw-splash.ansi, doubling vertical pixel resolution inside the terminal fallback.
"""
import os
import sys

SOURCE = "assets/claw-splash.png"
OUTPUT = "assets/claw-splash.ansi"
COLS = 110
ROWS = 42
PIXEL_ROWS = ROWS * 2
TAGLINE = "Terminal-First Lightweight IDE & Text Editor"
BLACK_LUM_CUTOFF = 18


def sample_cell_rgb(pixels, x0, y0, x1, y1, width, height):
    sum_r = 0
    sum_g = 0
    sum_b = 0
    max_lum = -1
    peak_rgb = (0, 0, 0)
    count = 0

    for py in range(y0, min(y1, height)):
        for px in range(x0, min(x1, width)):
            r, g, b = pixels[px, py]
            sum_r += r
            sum_g += g
            sum_b += b
            count += 1
            lum = (r * 299 + g * 587 + b * 114) // 1000
            if lum > max_lum:
                max_lum = lum
                peak_rgb = (r, g, b)

    if count == 0:
        return (0, 0, 0)

    mean_r = sum_r / count
    mean_g = sum_g / count
    mean_b = sum_b / count

    # Blend mean + local peak so thin 1px ASCII strokes remain sharp instead of blurring out
    r = int(round(0.65 * mean_r + 0.35 * peak_rgb[0]))
    g = int(round(0.65 * mean_g + 0.35 * peak_rgb[1]))
    b = int(round(0.65 * mean_b + 0.35 * peak_rgb[2]))

    lum = (r * 299 + g * 587 + b * 114) // 1000
    if lum < BLACK_LUM_CUTOFF:
        return (0, 0, 0)

    # Slight contrast stretch to keep pure silver/cyan strokes vivid
    r = min(255, int(r * 1.12))
    g = min(255, int(g * 1.12))
    b = min(255, int(b * 1.12))
    return (r, g, b)


def main():
    if not os.path.exists(SOURCE):
        print(f"Error: {SOURCE} not found", file=sys.stderr)
        return 1

    try:
        from PIL import Image
    except ImportError:
        print("Pillow not installed, cannot convert image.", file=sys.stderr)
        return 1

    im = Image.open(SOURCE).convert("RGBA")
    bg = Image.new("RGBA", im.size, (0, 0, 0, 255))
    bg.alpha_composite(im)
    im = bg.convert("RGB")

    # Crop tight to the non-black artwork so no terminal rows/cols are wasted on empty borders
    mask = im.point(lambda p: 255 if p > 24 else 0)
    bbox = mask.getbbox()
    if bbox:
        pad = 4
        x0 = max(0, bbox[0] - pad)
        y0 = max(0, bbox[1] - pad)
        x1 = min(im.size[0], bbox[2] + pad)
        y1 = min(im.size[1], bbox[3] + pad)
        im = im.crop((x0, y0, x1, y1))

    width, height = im.size
    pixels = im.load()

    xs = [round(x * width / COLS) for x in range(COLS + 1)]
    ys = [round(y * height / PIXEL_ROWS) for y in range(PIXEL_ROWS + 1)]

    grid = []
    for py_idx in range(PIXEL_ROWS):
        y0, y1 = ys[py_idx], ys[py_idx + 1]
        if y1 <= y0:
            y1 = y0 + 1
        row_rgb = []
        for px_idx in range(COLS):
            x0, x1 = xs[px_idx], xs[px_idx + 1]
            if x1 <= x0:
                x1 = x0 + 1
            row_rgb.append(sample_cell_rgb(pixels, x0, y0, x1, y1, width, height))
        grid.append(row_rgb)

    lines = []
    for r in range(ROWS):
        top_row = grid[r * 2]
        bot_row = grid[r * 2 + 1]
        sb = []
        last_sgr = ""
        for x in range(COLS):
            top = top_row[x]
            bot = bot_row[x]
            if top == (0, 0, 0) and bot == (0, 0, 0):
                if last_sgr:
                    sb.append("\033[0m")
                    last_sgr = ""
                sb.append(" ")
            elif bot == (0, 0, 0):
                sgr = f"\033[0;38;2;{top[0]};{top[1]};{top[2]}m"
                if sgr != last_sgr:
                    sb.append(sgr)
                    last_sgr = sgr
                sb.append("▀")
            elif top == (0, 0, 0):
                sgr = f"\033[0;38;2;{bot[0]};{bot[1]};{bot[2]}m"
                if sgr != last_sgr:
                    sb.append(sgr)
                    last_sgr = sgr
                sb.append("▄")
            elif top == bot:
                sgr = f"\033[0;38;2;{top[0]};{top[1]};{top[2]}m"
                if sgr != last_sgr:
                    sb.append(sgr)
                    last_sgr = sgr
                sb.append("█")
            else:
                sgr = (
                    f"\033[38;2;{top[0]};{top[1]};{top[2]};"
                    f"48;2;{bot[0]};{bot[1]};{bot[2]}m"
                )
                if sgr != last_sgr:
                    sb.append(sgr)
                    last_sgr = sgr
                sb.append("▀")

        if last_sgr:
            sb.append("\033[0m")
        lines.append("".join(sb))

    lines.append("")
    pad_left = max(0, (COLS - len(TAGLINE)) // 2)
    lines.append((" " * pad_left) + f"\033[1;38;2;0;225;255m{TAGLINE}\033[0m")

    with open(OUTPUT, "w", encoding="utf-8") as f:
        for line in lines:
            f.write(line + "\n")

    print(
        f"Created {OUTPUT} with 24-bit half-block pixels "
        f"({COLS} cols x {ROWS} rows = {COLS}x{PIXEL_ROWS} effective px)"
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())
