#!/usr/bin/env python3
"""art.py - draws MIDIsidechain's graph pictures into assets/ (needs Pillow; the PNGs are committed).

    python3 plugins/MIDIsidechain/art.py

  graph_bg.png    1238 x 258  the frame of the graph: beats 1-4 of one bar, CC scale 0 / 64 / 127, the trigger mark
  graph_bar.png   25 frames of 24 x 212: one column of the curve, height 0..24 (follows one of G01..G48)

The geometry must match src/MIDIsidechain.cpp (kGraphCols = 48, kGraphLevels = 24) and ui.json (art entries).
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "..", "tools"))
import skin_art as A  # noqa: E402

OUT = os.path.join(HERE, "assets")
AMBER = "ffe9a23b"
INK = "ffe6e4e0"
MUTED = "ff8a8a8e"
GRID = "ff3a393b"

GX, GY, GW, GH = 23, 45, 1238, 258      # graph area on the page (rows 1-2, all four columns)
PX = 60                                  # plot left edge inside the area
PT, PB = 34, 12                          # plot top / bottom margins
COLS, COLW, LEVELS = 48, 24, 24
PW = COLS * COLW                         # 1152
PH = GH - PT - PB                        # 212


def background():
    c = A.Canvas(GW, GH)
    c.panel((0, 0, GW, GH), radius=10, fill="ff171617", outline="ff2c2b2d", width=1.0)
    x0, y0 = PX, PT
    # CC scale
    for v, label in ((127, "127"), (64, "64"), (0, "0")):
        y = y0 + PH - v / 127.0 * PH
        c.line([(x0, y), (x0 + PW, y)], GRID, 1.0)
        c.text(label, x0 - 10, y, size=17, colour=MUTED, anchor="rm")
    # beats of the bar (4/4 drawn; the curve itself follows the MPC's time signature)
    for b in range(5):
        x = x0 + b * PW / 4
        c.line([(x, y0), (x, y0 + PH)], GRID if 0 < b < 4 else "ff4a494b", 1.0)
        if b < 4:
            c.text(str(b + 1), x + 6, 8, size=18, colour=INK if b == 0 else MUTED, anchor="la")
    for s in range(16):                      # sixteenths as ticks
        x = x0 + s * PW / 16
        c.line([(x, y0 + PH), (x, y0 + PH + 5)], "ff4a494b", 1.0)
    # trigger mark at the start of the bar
    c.polygon([(x0 - 7, 6), (x0 + 7, 6), (x0, 20)], fill=AMBER)
    c.text("1 BAR", GW - 14, 8, size=17, colour=MUTED, anchor="ra")
    c.save(os.path.join(OUT, "graph_bg.png"))


def bars():
    frames = []
    for lv in range(LEVELS + 1):
        c = A.Canvas(COLW, PH)
        h = lv / LEVELS * PH
        if lv > 0:
            c.rect((2, PH - h, COLW - 2, PH), A.with_alpha(AMBER, 120))
            c.rect((2, PH - h, COLW - 2, PH - h + 3), AMBER)
        frames.append(c)
    A.film_strip(frames, os.path.join(OUT, "graph_bar.png"))


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    background()
    bars()
    print("wrote", os.listdir(OUT))
