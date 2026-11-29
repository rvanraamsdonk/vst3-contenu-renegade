#!/usr/bin/env python3
"""Builds the Renegade manual: screenshots from ui_snapshot, crops, then HTML -> PDF with Playwright.

usage: build.py [--snapshot path/to/ui_snapshot] [--no-shots]
Needs Pillow, Node with Playwright (Chromium), pdftotext, and xvfb-run for the snapshots (Linux).
The snapshot tool: cmake -DRENEGADE_BUILD_SNAPSHOT=ON, target ui_snapshot.
Output: docs/Renegade-Manual.pdf
"""
import json, os, re, subprocess, sys, shutil
from PIL import Image, ImageOps, ImageEnhance

HERE = os.path.dirname(os.path.abspath(__file__))
SHOTS = os.path.join(HERE, "shots")
OUT = os.path.join(os.path.dirname(HERE), "Renegade-Manual.pdf")
SCALE = 2  # snapshot scale; crop boxes below are in editor units (the window is 1100 wide)

SCENES = ["default", "keys", "settings", "about", "story"]

# name: (scene, x, y, w, h) in editor units
CROPS = {
    "topbar":      ("default", 0, 0, None, 40),
    "controllers": ("default", 10, 46, 267, 286),
    "modulation":  ("default", 276, 46, 168, 286),
    "oscillators": ("default", 443, 46, 240, 286),
    "filter":      ("default", 683, 46, 222, 286),
    "mixer":       ("default", 904, 46, 186, 286),
    "sheet":       ("settings", 788, 44, 304, 166),
}


def snapshots(tool):
    os.makedirs(SHOTS, exist_ok=True)
    for s in SCENES:
        cmd = [tool, os.path.join(SHOTS, f"raw-{s}.png"), s, str(SCALE)]
        if shutil.which("xvfb-run"):
            cmd = ["xvfb-run", "-a"] + cmd
        subprocess.run(cmd, check=True)


def crops():
    unit = SCALE
    shutil.copy(os.path.join(SHOTS, "raw-keys.png"), os.path.join(SHOTS, "full.png"))
    for s in ["settings", "about", "story"]:
        shutil.copy(os.path.join(SHOTS, f"raw-{s}.png"), os.path.join(SHOTS, f"{s}.png"))
    for name, (scene, x, y, w, h) in CROPS.items():
        im = Image.open(os.path.join(SHOTS, f"raw-{scene}.png"))
        w = im.width / unit - x if w is None else w
        im.crop((int(x * unit), int(y * unit), int((x + w) * unit), int((y + h) * unit))).save(os.path.join(SHOTS, f"{name}.png"))
    # blank sound chart: the panel without bar, grey and light
    nk = Image.open(os.path.join(SHOTS, "raw-default.png")).convert("RGB")
    nk = nk.crop((0, 40 * unit, nk.width, nk.height))
    g = ImageOps.grayscale(nk)
    g = ImageEnhance.Contrast(g).enhance(0.55)
    g = ImageEnhance.Brightness(g).enhance(1.35)
    g.save(os.path.join(SHOTS, "chart.png"))


def render(numbers):
    js = """
const { chromium } = require('playwright');
(async () => {
  const b = await chromium.launch();
  const p = await b.newPage();
  await p.goto('file://%s', { waitUntil: 'networkidle' });
  await p.evaluate(() => document.fonts.ready);
  await p.evaluate((n) => {
    for (const a of document.querySelectorAll('.toc-list a')) {
      const id = a.getAttribute('href').slice(1);
      const s = document.createElement('i'); s.className = 'pg'; s.textContent = n[id] || '';
      a.appendChild(s);
    }
  }, %s);
  await p.pdf({ path: '%s', format: 'A4', printBackground: true, preferCSSPageSize: true });
  await b.close();
})();
""" % (os.path.join(HERE, "manual.html"), json.dumps(numbers), OUT)
    subprocess.run(["node", "-e", js], check=True)


def page_numbers():
    """Which printed page each Contents entry starts on: find its first h2 in the PDF text."""
    html = open(os.path.join(HERE, "manual.html"), encoding="utf-8").read()
    ids = re.findall(r'<section class="page(?: cont)?" id="([^"]+)">\s*<h2[^>]*>([^<]+)</h2>', html)
    text = subprocess.run(["pdftotext", "-layout", OUT, "-"], capture_output=True, text=True).stdout.split("\f")
    out, start = {}, 0
    for id_, title in ids:
        t = title.replace("&amp;", "&").upper()
        for i in range(start, len(text)):
            if any(line.strip() == t for line in text[i].splitlines()) and "CONTENTS" not in text[i]:
                out[id_] = str(i + 1)
                start = i
                break
    return out


def pdf():
    render({})
    render(page_numbers())
    print("wrote", OUT)


if __name__ == "__main__":
    args = sys.argv[1:]
    if "--no-shots" not in args:
        tool = args[args.index("--snapshot") + 1] if "--snapshot" in args else "ui_snapshot"
        snapshots(tool)
    crops()
    pdf()
