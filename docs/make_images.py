#!/usr/bin/env python3
"""make_images.py - draws the pictures in README.md and docs/ from the plugin itself (needs Pillow and a C++ compiler).

    python3 plugins/MIDIsidechain/docs/make_images.py          (run from the SDK root, after tools/build.py)

  images/page-curve.png, page-level.png, page-midi.png   the three touch pages (tools/preview_ui.py), with the graph
                                                          columns the plugin computes (tests/graph_dump.cpp)
  images/curves.png                                       the six curves, drawn as the plugin's graph draws them
  images/tile.png                                         Sounds mode tile and Track Edit icon
"""
import os
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
PROJ = os.path.dirname(HERE)
SDK = os.path.dirname(os.path.dirname(PROJ))
OUT = os.path.join(HERE, "images")
sys.path.insert(0, os.path.join(SDK, "tools"))
import skin_art as A  # noqa: E402
from PIL import Image  # noqa: E402

DUMP = "/tmp/midisc_graph_dump"
CURVES = ["Linear", "Exp", "Log", "S-Curve", "Sine", "Gate"]
SYNC = ["1/64", "1/32", "1/16T", "1/16", "1/8T", "1/8", "1/8D", "1/4T", "1/4", "1/4D", "1/2", "1 Bar"]


def compile_dump():
    subprocess.check_call(["g++", "-std=c++17", "-O1", "-DMIDISC_TEST", "-I" + os.path.join(SDK, "framework"),
                           "-I" + os.path.join(PROJ, "src"), os.path.join(PROJ, "tests", "graph_dump.cpp"),
                           "-ldl", "-lpthread", "-o", DUMP])


def levels(**settings):
    args = [DUMP] + ["%s=%s" % (k.replace("_", " "), v) for k, v in settings.items()]
    out = subprocess.run(args, capture_output=True, text=True, check=True).stdout.strip()
    return [int(x) for x in out.split(",")]


def preview(page_file, out_name, lv, sets):
    args = ["python3", os.path.join(SDK, "tools", "preview_ui.py"), PROJ]
    for i, v in enumerate(lv):
        args += ["--set", "G%02d=%.4f" % (i + 1, v / 24.0)]
    for s in sets:
        args += ["--set", s]
    subprocess.run(args, check=True, capture_output=True)
    shutil.copy(os.path.join(PROJ, "build", "preview", page_file), os.path.join(OUT, out_name))


def graph_image(lv):
    """The graph area exactly as the page shows it: graph_bg.png with 48 graph_bar.png frames over it."""
    bg = Image.open(os.path.join(PROJ, "assets", "graph_bg.png")).convert("RGBA")
    strip = Image.open(os.path.join(PROJ, "assets", "graph_bar.png")).convert("RGBA")
    fw, fh = 24, 212
    scale = strip.width // fw            # strips may be drawn at 2x
    for i, v in enumerate(lv):
        frame = strip.crop((0, v * fh * scale, fw * scale, (v + 1) * fh * scale)).resize((fw, fh), Image.LANCZOS)
        bg.alpha_composite(frame, (60 + i * fw, 34))
    return bg


def curves_sheet():
    tiles = []
    for c, name in enumerate(CURVES):
        sync = 5 if name == "Gate" else 10           # 1/8 for Gate, 1/2 for the others
        g = graph_image(levels(Curve=c, Len_Sync=sync)).resize((619, 129), Image.LANCZOS)
        tiles.append((name, SYNC[sync], g))
    W, H = 1280, 3 * 175 + 20
    sheet = A.Canvas(W, H, background=A.rgba("ff1e1d1e"))
    sheet.save("/tmp/midisc_sheet_bg.png")
    img = Image.open("/tmp/midisc_sheet_bg.png").convert("RGBA")
    for k, (name, sync, g) in enumerate(tiles):
        x, y = 14 + (k % 2) * 633, 46 + (k // 2) * 175
        img.alpha_composite(g, (x, y))
    lab = A.Canvas(W, H)
    for k, (name, sync, g) in enumerate(tiles):
        x, y = 14 + (k % 2) * 633, 46 + (k // 2) * 175
        lab.text(name, x + 4, y - 34, size=24, colour="ffe9a23b", weight="Bold")
        lab.text("Len Sync %s  ·  Min 0  ·  Max 100" % sync, x + 615, y - 30, size=18, colour="ff9a9a9e", anchor="ra")
    lab.save("/tmp/midisc_sheet_lab.png")
    img.alpha_composite(Image.open("/tmp/midisc_sheet_lab.png").convert("RGBA"))
    img.save(os.path.join(OUT, "curves.png"))


def tile():
    t = Image.open(os.path.join(PROJ, "browser_images", "soundsmode.png")).convert("RGBA").resize((540, 220), Image.LANCZOS)
    i = Image.open(os.path.join(PROJ, "browser_images", "trackedit.png")).convert("RGBA").resize((160, 160), Image.LANCZOS)
    out = Image.new("RGBA", (760, 240), (30, 29, 30, 255))
    out.alpha_composite(t, (10, 10))
    out.alpha_composite(i, (580, 40))
    out.save(os.path.join(OUT, "tile.png"))


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    compile_dump()
    preview("TUI-1-CURVE.png", "page-curve.png", levels(), [])
    preview("TUI-2-LEVEL.png", "page-level.png", levels(Curve=3, Len_Sync=10, Min=30, Max=110, Depth=80),
            ["Curve=S-Curve", "Len Sync=1/2", "Min=%.4f" % (30 / 127), "Max=%.4f" % (110 / 127), "Depth=0.8"])
    preview("TUI-3-MIDI.png", "page-midi.png", levels(), [])
    curves_sheet()
    tile()
    print("wrote", sorted(os.listdir(OUT)))
