#!/usr/bin/env python3
"""Makes the pictures behind the launcher and the F1 menu (launcher/art).

Nothing here comes from the game: the ink is worked out from noise, after what the game's own
menus look like (torn black ink over a dark picture, off-white and red letters). The picture is
the project's own artwork. The letters are the game's, read from the player's disc when the
program runs (launcher/gameart.h).

Only needed to change them: python tools/make_menu_art.py [the project's artwork, 16:9]
Needs numpy and Pillow.
"""
import os, sys
import numpy as np
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, 'launcher', 'art')
ART = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, 'q9wj9tk', 'Dead_to_Rights_Retribution_02.png')


def sample(a, y, x):
    """a at (y, x), between its points."""
    h, w = a.shape; y, x = np.clip(y, 0, h - 1.001), np.clip(x, 0, w - 1.001); i, j = y.astype(int), x.astype(int); v, u = y - i, x - j
    return (a[i, j] * (1 - u) + a[i, j + 1] * u) * (1 - v) + (a[i + 1, j] * (1 - u) + a[i + 1, j + 1] * u) * v


def grid(w, h):
    return np.meshgrid(np.arange(h, dtype=float), np.arange(w, dtype=float), indexing='ij')


def noise(w, h, cell, seed, octaves=4, stretch=1.0):
    """0..1; stretch > 1: long along x."""
    r = np.random.default_rng(seed); out = np.zeros((h, w)); total = 0; yy, xx = grid(w, h)
    for o in range(octaves):
        cx, cy = max(1.0, cell * stretch / 2 ** o), max(1.0, cell / 2 ** o)
        g = r.random((int(h / cy) + 4, int(w / cx) + 4))
        out += sample(g, yy / cy + 1, xx / cx + 1) * 0.55 ** o; total += 0.55 ** o
    return out / total


def smooth(a, lo, hi):
    t = np.clip((a - lo) / (hi - lo), 0, 1); return t * t * (3 - 2 * t)


def swipe(w, h, x0, y0, x1, y1, thick, seed):
    """One pull of a wide dry brush from one point to another: flat, square ends, hairs at its edges."""
    yy, xx = grid(w, h); long = np.hypot(x1 - x0, y1 - y0); c, s = (x1 - x0) / long, (y1 - y0) / long
    u, v = (xx - x0) * c + (yy - y0) * s, -(xx - x0) * s + (yy - y0) * c
    near = (u > -thick) & (u < long + thick) & (np.abs(v) < thick)
    if not near.any(): return np.zeros((h, w))
    nw, nh = int(long + 2 * thick) + 4, int(2 * thick) + 4
    hair = noise(nw, nh, max(2.0, thick / 22), seed, 3, 26); lump = noise(nw, nh, thick / 3, seed + 1, 3, 2.5)
    i, j = (v[near] + thick).astype(int), (u[near] + thick).astype(int); n, m = hair[i, j], lump[i, j]
    side = (thick / 2 - np.abs(v[near])) / (thick * 0.09) + (n - 0.5) * 3.6 + (m - 0.5) * 2.4
    ends = np.minimum(u[near], long - u[near]) / (thick * 0.22) + (n - 0.5) * 7.0 + (m - 0.5) * 1.2
    out = np.zeros((h, w)); out[near] = smooth(np.minimum(side, ends), 0.0, 0.55)
    return out


def drops(w, h, seed, spots):
    """Ink thrown round (x, y, spread, how many, largest), in pixels."""
    out = np.zeros((h, w)); r = np.random.default_rng(seed)
    for x, y, spread, n, big in spots:
        for _ in range(n):
            a, q = r.random() * 6.283, abs(r.normal()) * spread; rad = big * r.random() ** 3.5 + 0.8; k = 1 + r.random() * 0.5
            px, py = x + np.cos(a) * q, y + np.sin(a) * q; b = int(rad * 2 + 3)
            xa, xb, ya, yb = max(0, int(px) - b), min(w, int(px) + b), max(0, int(py) - b), min(h, int(py) + b)
            if xa >= xb or ya >= yb: continue
            Y, X = np.mgrid[ya:yb, xa:xb]; d = np.hypot((X - px) / k, Y - py) - rad
            out[ya:yb, xa:xb] = np.maximum(out[ya:yb, xa:xb], 1 - smooth(d, -0.6, 0.8))
    return out


def ink(w, h, seed, pulls, spots=()):
    m = drops(w, h, seed, spots)
    for i, p in enumerate(pulls): m = np.maximum(m, swipe(w, h, *p, seed + 10 * (i + 1)))
    return m


def torn(w, h, edge, seed):
    """1 inside a box with the edges of dried ink."""
    yy, xx = grid(w, h); d = np.minimum(np.minimum(xx, w - 1 - xx), np.minimum(yy, h - 1 - yy))
    big, fine = noise(w, h, edge * 3.0, seed, 2), noise(w, h, edge * 0.45, seed + 1, 3)
    return smooth(d / edge + (big - 0.5) * 1.7 + (fine - 0.5) * 1.3, 0.50, 0.60)


def frame(w, h, seed, k):
    """Ink dragged over the edges of a page, thick at the lower left, as behind the game's menus. k: pixels per unit of 1920."""
    P = lambda *v: tuple(q * k for q in v)
    W, H = w / k, h / k
    pulls = [P(-60, H - 40, W * 0.62, H + 6, 150), P(-80, H - 10, W * 0.40, H - 70, 130), P(-20, H + 40, -8, H * 0.30, 100), P(-40, 20, W * 0.30, -26, 80),
             P(W * 0.55, H + 22, W + 60, H - 14, 90), P(W + 6, H * 0.35, W + 26, H + 30, 90), P(W * 0.55, -30, W + 40, 2, 70), P(W + 20, -20, W + 4, H * 0.5, 70)]
    spots = [(q[0] * k, q[1] * k, q[2] * k, q[3], q[4] * k) for q in ((W * 0.40, H - 130, 60, 60, 13), (W * 0.62, H - 70, 60, 40, 9), (90, H * 0.36, 50, 40, 11), (W * 0.3, 40, 50, 40, 9), (W - 90, H * 0.45, 40, 40, 10), (W - 160, 60, 60, 40, 12))]
    return ink(w, h, seed, pulls, spots)


def save(name, a, alpha=None, grey=False):
    a = np.clip(a, 0, 255).astype('uint8')
    if grey: im = Image.fromarray(np.dstack([np.full_like(a, 255)] * 3 + [a]), 'RGBA')
    elif alpha is not None: im = Image.fromarray(np.dstack([a, (np.clip(alpha, 0, 1) * 255).astype('uint8')]), 'RGBA')
    else: im = Image.fromarray(a, 'RGB')
    im.save(os.path.join(OUT, name), **({'quality': 90} if name.endswith('.jpg') else {'optimize': True}))
    print(name, im.size, os.path.getsize(os.path.join(OUT, name)) // 1024, 'KB')


def page():
    w, h = 1920, 1080; rgb = np.asarray(Image.open(ART).convert('RGB').resize((w, h), Image.LANCZOS), float)
    yy, xx = grid(w, h)
    dim = 1 - 0.55 * smooth(yy, 280, 620); rgb = rgb * dim[..., None]
    # Where the sections are listed: solid ink, its upper edge falling to the right.
    left = ink(w, h, 70, [(-60, 500, 610, 452, 130), (-60, 590, 660, 548, 150), (-60, 690, 640, 664, 170), (-60, 800, 672, 772, 170), (-60, 920, 650, 900, 180), (-60, 1030, 700, 1012, 170)],
               [(640, 470, 40, 50, 10), (660, 700, 30, 50, 9), (690, 960, 40, 50, 11), (300, 420, 60, 40, 8)])
    soft = ink(w, h, 170, [(-60, 470, 670, 416, 130), (-60, 620, 700, 600, 220), (-60, 840, 712, 810, 240), (-60, 1000, 760, 980, 200)])
    m = np.maximum(np.maximum(left * 0.93, soft * 0.55), frame(w, h, 300, 1.0))
    rgb *= (1 - m)[..., None]
    save('page.jpg', rgb)


def menu():
    """The F1 menu's page: ink the game shows through a little."""
    w, h = 1360, 800; a = torn(w, h, 30, 77); stain = noise(w, h, w / 5, 90, 4)
    yy, xx = grid(w, h); wet = noise(w, h, 260, 95, 4, 3)
    save('menu.png', np.dstack([4 + 9 * stain, 4 + 8 * stain, 5 + 9 * stain]), a * (0.80 + 0.14 * wet))


def small():
    w, h = 960, 560; stain = noise(w, h, w / 5, 90, 4)
    save('box.png', np.dstack([3 + 8 * stain, 3 + 7 * stain, 4 + 8 * stain]), torn(w, h, 22, 91) * 0.86)
    # Two pulls of the brush, white to be coloured: a slider's bar (nearly clean) and the one behind a word.
    w, h = 768, 64; yy, xx = np.meshgrid(np.linspace(-1, 1, h), np.linspace(0, 1, w), indexing='ij'); n = noise(w, h, 5, 101, 3, 3)
    save('bar.png', smooth(np.minimum((0.46 - np.abs(yy)) * 9, np.minimum(xx, 1 - xx) * 220) + (n - 0.5) * 2.0, 0.1, 0.8) * (1 - 0.35 * smooth(noise(w, h, 4, 107, 2), 0.66, 0.74)) * 255, grey=True)
    w, h = 768, 128; save('stroke.png', swipe(w, h, 20, 66, 748, 60, 104, 111) * 255, grey=True)


def job(f):
    f()


if __name__ == '__main__':
    from multiprocessing import Pool
    os.makedirs(OUT, exist_ok=True)
    with Pool(3) as pool: pool.map(job, [page, menu, small], chunksize=1)
