#!/usr/bin/env python3
"""Regenerate docs/screenshots/*.png from the widget gallery.

Drives the gallery in a detached tmux session and renders the captured
terminal cells with Pillow, so no X server is needed.

    cmake -S . -B build && cmake --build build
    python3 docs/screenshots.py build

Needs tmux, python3-pil, fonts-dejavu and the cs_CZ.UTF-8 locale.
"""

import re
import subprocess
import sys
import time
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

COLS, ROWS = 80, 25
FONT = "/usr/share/fonts/truetype/dejavu/DejaVuSansMono{}.ttf"
PALETTE = [
    (0, 0, 0), (170, 0, 0), (0, 170, 0), (170, 85, 0),
    (0, 0, 170), (170, 0, 170), (0, 170, 170), (170, 170, 170),
    (85, 85, 85), (255, 85, 85), (85, 255, 85), (255, 255, 85),
    (85, 85, 255), (255, 85, 255), (85, 255, 255), (255, 255, 255),
]
BUILD = Path(sys.argv[1] if len(sys.argv) > 1 else "build").resolve()
OUT = Path(__file__).resolve().parent / "screenshots"


def tmux(*args):
    return subprocess.run(("tmux", "-L", "tvw-shots", "-f", "/dev/null") + args,
                          check=True, capture_output=True, text=True).stdout


def pause():
    time.sleep(0.6)


def keys(*names):
    for name in names:
        tmux("send-keys", "-t", "g", name)
        pause()


def type_text(text):
    tmux("send-keys", "-t", "g", "-l", text)
    pause()


def click(row, col, button=0):
    for final in "Mm":
        tmux("send-keys", "-t", "g", "-l",
             f"\x1b[<{button};{col + 1};{row + 1}{final}")
    pause()


def find(text):
    """Screen position (row, column) of the first occurrence of text."""
    for row, line in enumerate(tmux("capture-pane", "-p", "-t", "g").split("\n")):
        col = line.find(text)
        if col >= 0:
            return row, col
    raise SystemExit(f"'{text}' is not on the screen")


def color(index):
    if index < 16:
        return PALETTE[index]
    if index < 232:
        index -= 16
        level = (0, 95, 135, 175, 215, 255)
        return level[index // 36], level[index // 6 % 6], level[index % 6]
    gray = 8 + 10 * (index - 232)
    return gray, gray, gray


def cells():
    """Parse the captured screen into rows of (char, fg, bg, bold)."""
    screen = []
    fg, bg, bold = 7, 0, False
    text = tmux("capture-pane", "-e", "-p", "-N", "-t", "g")
    for line in text.split("\n")[:ROWS]:
        row = []
        for sgr, char in re.findall(r"\x1b\[([0-9;]*)m|([^\x1b\x0e\x0f])", line):
            if char:
                fore = color(fg) if isinstance(fg, int) else fg
                back = color(bg) if isinstance(bg, int) else bg
                row.append((char, fore, back, bold))
                continue
            codes = iter(int(c or 0) for c in sgr.split(";"))
            for code in codes:
                if code == 0:
                    fg, bg, bold = 7, 0, False
                elif code == 1:
                    bold = True
                elif code == 22:
                    bold = False
                elif 30 <= code <= 37:
                    fg = code - 30
                elif 90 <= code <= 97:
                    fg = code - 82
                elif code == 39:
                    fg = 7
                elif 40 <= code <= 47:
                    bg = code - 40
                elif 100 <= code <= 107:
                    bg = code - 92
                elif code == 49:
                    bg = 0
                elif code in (38, 48):
                    if next(codes) == 5:
                        value = next(codes)
                    else:
                        value = (next(codes), next(codes), next(codes))
                    if code == 38:
                        fg = value
                    else:
                        bg = value
        row += [(" ", color(7), color(0), False)] * (COLS - len(row))
        screen.append(row)
    return screen


def save(name, top, left, height, width):
    """Render a rectangle of screen cells to screenshots/<name>.png."""
    fonts = [ImageFont.truetype(FONT.format(s), 16) for s in ("", "-Bold")]
    cell_w = round(fonts[0].getlength("M"))
    cell_h = sum(fonts[0].getmetrics())
    image = Image.new("RGB", (width * cell_w, height * cell_h))
    draw = ImageDraw.Draw(image)
    screen = cells()
    for y, row in enumerate(screen[top:top + height]):
        for x, (char, fore, back, bold) in enumerate(row[left:left + width]):
            px, py = x * cell_w, y * cell_h
            box = (px, py, px + cell_w - 1, py + cell_h - 1)
            draw.rectangle(box, fill=back)
            # Block elements are drawn as rectangles so that they join up.
            if char == "█":
                draw.rectangle(box, fill=fore)
            elif char == "▄":
                draw.rectangle((px, py + cell_h // 2) + box[2:], fill=fore)
            elif char == "▀":
                draw.rectangle(box[:3] + (py + cell_h // 2 - 1,), fill=fore)
            else:
                draw.text((px, py), char, font=fonts[bold], fill=fore)
    image.save(OUT / f"{name}.png", optimize=True)
    print(OUT / f"{name}.png")


class Gallery:
    """A fresh gallery showing the form dialog (F2) or another one (F3, F4, F5)."""

    def __init__(self, dialog="F2"):
        self.dialog = dialog

    def __enter__(self):
        tmux("new-session", "-d", "-s", "g", "-x", str(COLS), "-y", str(ROWS),
             f"LANG=cs_CZ.UTF-8 LC_ALL=cs_CZ.UTF-8 LANGUAGE=cs "
             f"TVWIDGETS_LOCALEDIR='{BUILD}/locale' '{BUILD}/tvwidgets-gallery'")
        time.sleep(1.5)
        if self.dialog != "F2":
            keys("Escape", self.dialog)

    def __exit__(self, *exc):
        tmux("kill-session", "-t", "g")


def main():
    OUT.mkdir(exist_ok=True)

    # The form dialog: its title row is 4, its left column 12.
    with Gallery():
        save("form", 4, 12, 16, 58)
    with Gallery():
        row, col = find("Česko")
        click(row, find("▼")[1])
        keys("Down")
        save("combobox", 4, 12, 16, 58)
    with Gallery():
        row, col = find("Záznam")
        click(row, col + 19)
        type_text("12")
        save("editablecombobox", 4, 12, 18, 58)

    # The second dialog: its title row is 2, its left column 4.
    with Gallery("F3"):
        save("more", 2, 4, 21, 74)
    with Gallery("F3"):
        row, col = find("Počet")
        click(row, col + 12)
        keys("Up", "Up", "Up")
        row, col = find("Cena")
        click(row, col + 12)
        keys("Up")
        save("spinbox", 4, 6, 2, 36)
    with Gallery("F3"):
        row, col = find("Datum")
        click(row, find("▼")[1])
        save("dateedit", 4, 6, 14, 40)
    with Gallery("F3"):
        row, col = find("Heslo")
        click(row, col + 12)
        type_text("tajne-heslo")
        row, col = find("hledaný")
        click(row, col)
        type_text("faktura")
        save("lineedit", 8, 6, 2, 36)
    with Gallery("F3"):
        row, col = find("Poznámka")
        click(row, col + 14, button=2)
        save("contextmenu", 9, 6, 8, 40)
    with Gallery("F3"):
        row, col = find("Akce")
        click(row, col)
        save("dropdownbutton", 16, 6, 7, 56)
    with Gallery("F3"):
        for label in ("Aktivní", "Faktury", "Sklad"):
            row, col = find(label)
            click(row, col - 3)
        save("checks", 4, 43, 10, 31)
    with Gallery("F3"):
        save("progressbar", 15, 6, 1, 68)
    # The pill dialog: its title row is 3, its left column 5.
    with Gallery("F4"):
        save("pillbox", 5, 6, 8, 68)
    # The tab dialog: its title row is 3, its left column 10.
    with Gallery("F5"):
        save("tabwidget", 3, 10, 17, 60)
    with Gallery("F5"):
        keys("Enter")  # OK is refused while the name is empty
        save("field", 8, 13, 2, 54)
    # Toasts appear over the desktop; they last a few seconds.
    with Gallery("F6"):
        save("toast", 1, 36, 10, 44)


if __name__ == "__main__":
    try:
        main()
    finally:
        subprocess.run(("tmux", "-L", "tvw-shots", "kill-server"),
                       capture_output=True)
