#!/usr/bin/env python3
"""Makes the pictures behind the launcher and the F1 menu (launcher/art).

Nothing here comes from the game: the smoke and the bars are worked out from noise, after what the
game's own menus look like (dark smoke over the picture, a rust red bar on the chosen line). The
picture is the project's own artwork, by Jeffers. The letters are drawn when the program runs
(launcher/gameart.h).

Only needed to change them: python tools/make_menu_art.py [the project's artwork, 16:9]
Needs numpy and Pillow.
"""
import os, sys
import numpy as np
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, 'launcher', 'art')
ART = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, 'Artwork', 'With_Title', 'Spec_Ops_08.png')


def noise(w, h, cell, seed, octaves=4):
    """0..1, soft."""
    r = np.random.default_rng(seed); out = np.zeros((h, w)); total = 0
    for o in range(octaves):
        c = max(1, cell / 2 ** o)
        g = (r.random((int(h / c) + 3, int(w / c) + 3)) * 255).astype(np.uint8)
        out += np.asarray(Image.fromarray(g).resize((w, h), Image.BICUBIC), float) / 255 * 0.55 ** o; total += 0.55 ** o
    return out / total


def smooth(a, lo, hi):
    t = np.clip((a - lo) / (hi - lo), 0, 1); return t * t * (3 - 2 * t)


def grid(w, h):
    y, x = np.mgrid[0:h, 0:w].astype(float); return (x + 0.5) / w, (y + 0.5) / h


def white(alpha, name):
    a = np.full(alpha.shape + (4,), 255, np.uint8); a[..., 3] = np.clip(alpha, 0, 1) * 255
    Image.fromarray(a).save(os.path.join(OUT, name), optimize=True)


def smoke(alpha, name, ink=(17, 16, 16)):
    a = np.zeros(alpha.shape + (4,), np.uint8); a[..., :3] = ink; a[..., 3] = np.clip(alpha, 0, 1) * 255
    Image.fromarray(a).save(os.path.join(OUT, name), optimize=True)


def main():
    os.makedirs(OUT, exist_ok=True)
    # The launcher's page: smoke over the lower right, where the options are, and at the left's foot.
    w, h = 1920, 1080
    art = np.asarray(Image.open(ART).convert('RGB').resize((w, h), Image.LANCZOS), float)
    x, y = grid(w, h); n = noise(w, h, 260, 3) - 0.5
    right = smooth(x + n * 0.16, 0.40, 0.60) * smooth(y + n * 0.10, 0.25, 0.42) * 0.88
    left = (1 - smooth(x + n * 0.14, 0.13, 0.32)) * smooth(y + n * 0.10, 0.42, 0.60) * 0.72
    foot = smooth(y + n * 0.06, 0.86, 1.0) * 0.72
    a = (1 - (1 - right) * (1 - left) * (1 - foot))[..., None]
    page = art * (1 - a) + np.array([18, 17, 17]) * a
    Image.fromarray(np.clip(page, 0, 255).astype(np.uint8)).save(os.path.join(OUT, 'page.jpg'), quality=90)

    # Over the running game for the F1 menu: dark at the top (the sections) and right (the options).
    w, h = 960, 540; x, y = grid(w, h); n = noise(w, h, 150, 5) - 0.5
    right = smooth(x + n * 0.16, 0.36, 0.66) * 0.90
    top = (1 - smooth(y + n * 0.05, 0.05, 0.17)) * 0.90
    foot = smooth(y + n * 0.05, 0.86, 0.99) * 0.75
    smoke(np.maximum(1 - (1 - right) * (1 - top) * (1 - foot), 0.22), 'menu.png')

    # A pop-up's box, its edge a little soft and uneven.
    w, h = 512, 384; x, y = grid(w, h); n = noise(w, h, 40, 7) - 0.5
    d = np.minimum(np.minimum(x * w, (1 - x) * w), np.minimum(y * h, (1 - y) * h))
    smoke(smooth(d + n * 14, 3, 22) * 0.96, 'box.png')

    # The chosen line's bar, from nothing at the left to solid; a button's plate, solid. White: coloured when drawn.
    w, h = 512, 48; x, y = grid(w, h); r = np.random.default_rng(9)
    grain = 1 - 0.10 * noise(w, h, 7, 11, 3) - 0.05 * r.random((h, w)); line = 1 - 0.10 * noise(1, h, 5, 13, 2)
    edge = smooth(np.minimum(y, 1 - y) * h + (noise(w, h, 9, 15) - 0.5) * 2.4, 0.4, 2.0)
    white(np.clip(x / 0.72, 0, 1) ** 1.15 * grain * line * edge, 'stroke.png')
    side = smooth(np.minimum(x, 1 - x) * w + (noise(w, h, 9, 17) - 0.5) * 3, 0.5, 3.0)
    white(grain * line * edge * side, 'bar.png')


main()
