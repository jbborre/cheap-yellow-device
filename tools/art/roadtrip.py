"""Road Trip Rally art: sky panoramas, roadside scenery and cars.

Car bodies and neon tubes are painted in marker grays (body=True) so the
game can recolor them at runtime; tail lights use the light markers so they
can glow when braking.
"""
import math
import random

import numpy as np

from draw import (BODY_GRAYS, LIGHT_BRIGHT, LIGHT_DIM, S, Canvas, cumulus, fbm, foliage, highlight, leafy,
                  lighter, mix, save, shadow, shift)

GROUP = "RoadTripArt"
INK = (16, 10, 30)
W = 400  # Sky panoramas wrap around every 400 pixels.


def wrapped(fn):
    for dx in (-W, 0, W):
        fn(dx)


def noise(c, seed, cell, octaves=4, stretch=1.0):
    return fbm(np.random.default_rng(seed), *c.light.shape, cell * S, octaves, wrap=True, stretch=stretch)


def across(c, x):
    """Distance right of x, the short way around the panorama."""
    return (c.grid()[0] - x + W / 2) % W - W / 2


def haze(c, y0, y1, color, amount):
    """Air that thickens toward the horizon."""
    t = np.clip((c.grid()[1] - y0) / (y1 - y0), 0, 1)
    c.tint(c.everything(), color, t * amount)


def wisps(c, seed, y0, y1, color, amount, cell=9, stretch=7):
    """Thin high cloud between rows y0 and y1."""
    y = c.grid()[1]
    band = np.clip(np.minimum(y - y0, y1 - y) / ((y1 - y0) * 0.35), 0, 1)
    c.tint(c.everything(), color, np.clip(noise(c, seed, cell, 4, stretch) - 0.05, 0, 0.6) / 0.6 * band * amount)


def hill(c, x, w, h, base, grass, seed, rows=False):
    """A rolling hill, lit on its left flank, with crop rows or meadow texture."""
    dx, y = across(c, x), c.grid()[1]
    top = base - h * np.sqrt(np.clip(1 - (dx / w) ** 2, 0, 1))
    m = (y > top) & (np.abs(dx) < w)
    c.paint(m, grass)
    n = noise(c, seed, 7, 4, 3)
    c.tint(m, leafy(grass, 0.05), np.clip(0.28 * dx / w + 0.2 * n + (y - top) / (h * 3.2), 0, 0.6))
    if rows:
        fan = dx / (1.6 + np.clip(y - (base - h * 1.25), 0, None) * 0.16)
        c.tint(m, (236, 222, 90), (np.sin(fan * 2.3) > 0.1) * 0.5 * np.clip((y - top) / 3, 0, 1))
    c.tint(m & (y - top < 1.3), highlight(grass, 0.7), 0.75)


def tree_clump(c, rng, x, y, r, color):
    wrapped(lambda dx, s=rng.random(): foliage(c, c.ellipse(x + dx, y - r * 0.8, r * 1.15, r), color, random.Random(s),
                                               (x + dx - r, y - r * 1.8, x + dx + r, y), r * 0.38, 9)
            if -r * 2 < x + dx < W + r * 2 else None)


def sky_coast():
    c = Canvas(W, 120)
    rng = random.Random(1)
    c.ramp(c.everything(), c.grid()[1], [(0, (20, 92, 236)), (45, (70, 150, 255)), (80, (140, 206, 255)), (104, (226, 246, 255))])
    wisps(c, 41, 4, 46, (255, 255, 255), 0.6)
    c.glow(300, 34, 60, (255, 255, 210), 0.75)
    c.glow(300, 34, 24, (255, 255, 220), 0.9)
    c.paint(c.circle(300, 34, 11), (255, 255, 224))
    for x, y, s in ((36, 96, 9), (118, 99, 6), (246, 98, 8), (370, 97, 7)):  # Far off, by the horizon.
        cumulus(c, rng, x, y, s, mid=(236, 244, 255), dark=(176, 210, 246), wrap=W)
    for x, y, s in ((60, 48, 12), (176, 62, 15), (236, 26, 8), (366, 66, 13)):
        cumulus(c, rng, x, y, s, wrap=W)
    x, y = c.grid()
    sea = c.rect(0, 102, W, 18)
    c.gradient(sea, (52, 170, 232), (8, 84, 190), 102, 120)
    swell = noise(c, 42, 2.2, 3, 7)
    c.tint(sea, (6, 60, 160), np.clip(-swell, 0, 1) * 0.6)
    c.tint(sea, (180, 240, 255), np.clip(swell - 0.12, 0, 1) * 1.0)
    path = np.clip(1 - np.abs(across(c, 300)) / (7 + (y - 100) * 1.7), 0, 1)
    c.tint(sea, (255, 255, 224), np.clip(path * (0.75 + swell * 2.4), 0, 1))
    for ix, w, h in ((60, 40, 9), (210, 26, 6), (336, 40, 9)):  # Islands: beach, jungle, palms.
        def isl(dx, ix=ix, w=w, h=h):
            if not -w - 12 < ix + dx < W + w + 12:
                return
            r2 = random.Random(ix)
            c.shade(c.ellipse(ix + dx, 104.4, w * 1.08, 2.2), (255, 226, 160), k=0.6)
            c.paint(c.ellipse(ix + dx, 106, w * 1.1, 0.8), (230, 252, 255))
            land = c.ellipse(ix + dx, 103.6, w * 0.92, h) & c.rect(ix + dx - w, 80, 2 * w, 23.8)
            foliage(c, land, (46, 150, 60), r2, (ix + dx - w * 0.9, 103 - h, ix + dx + w * 0.9, 104), 2.4, int(w * 1.3), k=0.6)
            for px, lean, th in ((-0.3, 3, 10), (0.15, -2, 8), (0.35, 4, 9)):
                bx, by = ix + dx + px * w, 103 - h * 0.7
                c.shade(c.capsule((bx, by), (bx + lean, by - th), 0.6), (130, 84, 34), k=0.4)
                for a in (-2.9, -2.3, -1.2, -0.5, 0.1):
                    tip = (bx + lean + math.cos(a) * 6, by - th + math.sin(a) * 2.5 + 2)
                    c.paint(c.taper((bx + lean, by - th), tip, 0.9, 0.3), (30, 124, 40) if a > -1.5 else (90, 190, 60))
        wrapped(isl)
    for bx, by, k in ((154, 104, 1.0), (266, 103, 0.6), (112, 108, 1.3)):  # Sailboats.
        c.shade(c.poly([(bx - 6 * k, by), (bx + 6 * k, by), (bx + 4 * k, by + 2.6 * k), (bx - 4.4 * k, by + 2.6 * k)]), (210, 60, 50), k=0.4)
        c.shade(c.poly([(bx - 0.6 * k, by - 0.8 * k), (bx - 0.6 * k, by - 12 * k), (bx - 5.4 * k, by - 0.8 * k)]), (255, 255, 255), lo=(170, 200, 240), k=0.6)
        c.shade(c.poly([(bx + 0.4 * k, by - 0.8 * k), (bx + 0.4 * k, by - 13 * k), (bx + 6 * k, by - 0.8 * k)]), (255, 236, 200), lo=(214, 170, 150), k=0.6)
    save(c, GROUP, "skyCoast", "roadtrip/sky_coast.png", dither=True, trim=False, opaque=True)


def mesa(c, x, w, h, seed, far):
    """A flat-topped butte: banded cliffs standing on a slope of rubble."""
    dx, y = across(c, x), c.grid()[1]
    n, cracks = noise(c, seed, 7, 4), noise(c, seed + 1, 9, 4, 0.16)
    e, out = 120 - y, np.abs(dx) - w / 2 + cracks * 2.6
    cliff = (e < h + np.round(n * 1.4)) & (out < 0) | (e < h * 0.8) & (out < 4)
    slope = (e < h * 0.52 - (out - 4) * 0.8 + n * 3) & (out > -3)
    m = cliff | slope
    bands = [(0.0, (150, 58, 40)), (0.2, (196, 84, 48)), (0.4, (170, 62, 40)), (0.52, (222, 118, 66)), (0.62, (182, 70, 42)),
             (0.74, (236, 140, 82)), (0.82, (190, 76, 46)), (0.92, (240, 156, 96)), (1.0, (255, 196, 130))]
    v = e / h + n * 0.03
    c.ramp(m, v, bands)
    c.tint(m & ~(slope & (e < h * 0.5)), (70, 14, 44), np.clip(-cracks * 1.3, 0, 0.75))
    c.tint(m, (72, 16, 60), np.clip((dx / w + 0.02) * 1.5, 0, 0.62))  # Away from the sun.
    c.tint(m, (255, 214, 140), np.clip((-dx / w - 0.1) * 1.1 + cracks * 0.2, 0, 0.45))
    c.tint(m & (e > h - 2.2) & (out < 0), (255, 226, 160), 0.7)
    c.tint(m, (255, 146, 100), far * np.clip(1.15 - 0.4 * e / h, 0, 1))  # Dusty air.


def sky_canyon():
    c = Canvas(W, 120)
    c.ramp(c.everything(), c.grid()[1], [(0, (120, 60, 130)), (26, (226, 92, 90)), (58, (255, 146, 72)), (92, (255, 206, 120)), (120, (255, 232, 170))])
    wisps(c, 51, 4, 60, (255, 214, 160), 0.85)
    wisps(c, 52, 20, 74, (190, 60, 90), 0.5, cell=6, stretch=10)
    c.glow(110, 62, 70, (255, 236, 150), 0.8)
    c.paint(c.circle(110, 62, 16), (255, 246, 190))
    for i, (x, w, h) in enumerate(((10, 60, 30), (164, 70, 24), (282, 90, 34), (226, 34, 40))):
        mesa(c, x, w, h, 60 + i * 3, 0.34)
    for i, (x, w, h) in enumerate(((78, 54, 48), (236, 60, 26), (346, 46, 60), (382, 16, 44), (150, 12, 34))):
        mesa(c, x, w, h, 80 + i * 3, 0.12)
    haze(c, 100, 120, (255, 182, 110), 0.4)
    save(c, GROUP, "skyCanyon", "roadtrip/sky_canyon.png", dither=True, trim=False, opaque=True)


def mountain(c, x, h, w, seed, rock, far):
    """A jagged peak with a sunlit and a shaded face, snow lying in its gullies."""
    dx, y = across(c, x), c.grid()[1]
    n, fine = noise(c, seed, 16, 5), noise(c, seed + 1, 5, 3)
    e = 120 - y
    down = h - e  # How far below the summit.
    m = down > np.abs(dx) * h / w * (1 + 0.3 * n) + fine * 2.2 * np.clip(np.abs(dx) / 8, 0, 1)
    spine = dx - (0.1 * down + n * 9 * np.clip(down / 20, 0, 1))
    lit = spine < 0
    ribs = np.sin((dx + np.where(lit, 1, -1) * down * 0.55 + n * 9) * 0.42)
    c.paint(m & lit, highlight(rock, 0.3))
    c.paint(m & ~lit, shadow(rock, 0.3))
    c.tint(m, shadow(rock, 0.62), np.clip(ribs * 0.4 + fine * 0.5, 0, 0.6))
    snow = m & (down / h < 0.42 + 0.26 * ribs * 0.6 + 0.22 * n + 0.12 * fine)
    c.paint(snow & lit, (255, 255, 255))
    c.paint(snow & ~lit, (146, 182, 255))
    c.tint(snow & lit, (170, 200, 244), np.clip(ribs, 0, 1) * 0.55)
    c.tint(snow & ~lit, (226, 238, 255), np.clip(-ribs, 0, 1) * 0.45)
    c.tint(m, (150, 190, 255), far * np.clip(1.2 - 0.55 * e / h, 0, 1))


def sky_peaks():
    c = Canvas(W, 120)
    rng = random.Random(4)
    c.ramp(c.everything(), c.grid()[1], [(0, (40, 116, 236)), (50, (112, 184, 255)), (100, (222, 246, 255))])
    wisps(c, 71, 2, 44, (255, 255, 255), 0.7)
    for x, y, s in ((96, 34, 9), (206, 48, 7), (300, 30, 10)):
        cumulus(c, rng, x, y, s, wrap=W)
    for i, (x, h, w) in enumerate(((30, 68, 56), (108, 54, 46), (176, 84, 68), (262, 62, 54), (352, 80, 62))):
        mountain(c, x, h, w, 90 + i * 2, (109, 124, 196), 0.3)
    for i, (x, h, w) in enumerate(((72, 48, 50), (218, 56, 52), (318, 44, 46), (392, 36, 40))):
        mountain(c, x, h, w, 110 + i * 2, (84, 90, 160), 0.05)
    haze(c, 94, 116, (182, 219, 255), 0.45)
    for tone, count, lo, hi_, y in (((52, 116, 116), 74, 6, 10, 116), ((16, 84, 56), 60, 8, 15, 121)):  # Two rows of firs.
        for i in range(count):
            x, h = i * W / count + rng.uniform(-2, 2), rng.uniform(lo, hi_)
            def tree(dx, x=x, h=h, y=y, tone=tone):
                if not -6 < x + dx < W + 6:
                    return
                for k in range(3):
                    ty, half = y - h + k * h * 0.26, 1.5 + k * 0.9
                    c.paint(c.poly([(x + dx - half, ty + h * 0.42), (x + dx, ty), (x + dx + half, ty + h * 0.42)]), shadow(tone, 0.3))
                    c.paint(c.poly([(x + dx - half, ty + h * 0.42), (x + dx, ty), (x + dx - half * 0.1, ty + h * 0.36)]), highlight(tone, 0.2 + 0.12 * (2 - k)))
            wrapped(tree)
    c.paint(c.rect(0, 118.6, W, 2), (12, 60, 44))
    save(c, GROUP, "skyPeaks", "roadtrip/sky_peaks.png", dither=True, trim=False, opaque=True)


def sky_farm():
    c = Canvas(W, 120)
    rng = random.Random(6)
    c.ramp(c.everything(), c.grid()[1], [(0, (238, 126, 110)), (34, (255, 176, 112)), (74, (255, 224, 140)), (110, (255, 250, 190))])
    wisps(c, 121, 2, 50, (255, 236, 200), 0.8)
    c.glow(250, 48, 66, (255, 250, 190), 0.85)
    c.paint(c.circle(250, 48, 12), (255, 255, 220))
    warm = dict(lit=(255, 250, 226), mid=(255, 214, 176), dark=(222, 132, 130), wrap=W)
    for x, y, s in ((58, 42, 12), (164, 30, 8), (186, 66, 9), (338, 52, 14)):
        cumulus(c, rng, x, y, s, **warm)
    for i, (x, w, h, col) in enumerate(((50, 120, 28, (150, 186, 110)), (222, 130, 34, (136, 178, 96)), (362, 96, 24, (150, 186, 110)))):
        hill(c, x, w, h, 120, col, 130 + i)
    haze(c, 84, 116, (255, 232, 160), 0.32)
    for x, y, r in ((26, 97, 4), (170, 98, 4), (262, 90, 4), (270, 91, 5), (352, 99, 4)):
        tree_clump(c, rng, x, y, r, (70, 146, 50))
    for i, (x, w, h, col, rows) in enumerate(((120, 130, 18, (96, 168, 48), True), (304, 124, 16, (110, 174, 50), True), (214, 60, 14, (84, 158, 44), False), (10, 60, 12, (84, 158, 44), False))):
        hill(c, x, w, h, 121, col, 140 + i, rows)
    wx, wy = 212, 94  # Windmill on the hill.
    c.shade(c.poly([(wx - 4, wy + 14), (wx + 4, wy + 14), (wx + 2, wy - 8), (wx - 2, wy - 8)]), (244, 232, 214), lo=(170, 130, 130), k=1.0)
    c.shade(c.poly([(wx - 3, wy - 7.6), (wx + 3, wy - 7.6), (wx, wy - 12)]), (190, 60, 44), k=0.6)
    c.paint(c.rect(wx - 1, wy + 9.6, 2, 4.4) | c.rect(wx - 0.7, wy, 1.4, 1.8), (100, 56, 40))
    for k in range(4):
        a = k * math.pi / 2 + 0.3
        v, u = np.array([math.cos(a), math.sin(a)]), np.array([-math.sin(a), math.cos(a)])
        hub = np.array([wx, wy - 7.5])
        c.paint(c.poly([tuple(hub + v * 3), tuple(hub + v * 13), tuple(hub + v * 13 + u * 3), tuple(hub + v * 3 + u * 3)]), (255, 252, 238))
        c.paint(c.line(tuple(hub), tuple(hub + v * 13.4), 0.9), (128, 84, 56))
    bx, by = 66, 107  # A little farm.
    c.shade(c.rect(bx - 8, by - 9, 16, 9), (206, 48, 40), k=0.7)
    c.shade(c.poly([(bx - 10, by - 8.6), (bx + 10, by - 8.6), (bx + 6, by - 14), (bx - 6, by - 14)]), (120, 84, 90), k=0.8)
    c.paint(c.rect(bx - 2.4, by - 5.4, 4.8, 5.4), (255, 240, 220))
    c.paint(c.rect(bx - 1.6, by - 4.6, 3.2, 4.6), (120, 24, 30))
    c.shade(c.rrect(bx + 10, by - 16, 6, 16, 2.6), (214, 214, 226), k=0.8)
    for x, y, r in ((42, 108, 5), (92, 108, 4), (112, 106, 4), (330, 108, 5), (340, 109, 4), (384, 110, 5), (286, 107, 3.6)):
        tree_clump(c, rng, x, y, r, (52, 134, 40))
    save(c, GROUP, "skyFarm", "roadtrip/sky_farm.png", dither=True, trim=False, opaque=True)


def sky_night():
    c = Canvas(W, 120)
    rng = random.Random(8)
    c.ramp(c.everything(), c.grid()[1], [(0, (4, 0, 40)), (50, (38, 6, 92)), (90, (120, 16, 140)), (118, (240, 70, 170))])
    x, y = c.grid()
    milky = np.exp(-((y - 34 + 16 * np.sin(x / W * 2 * math.pi)) / 15) ** 2)
    c.tint(c.everything(), (110, 90, 220), np.clip(milky * (0.35 + noise(c, 151, 13, 5) * 0.8), 0, 1) * 0.6)
    for _ in range(150):
        sx, sy = rng.uniform(0, W), rng.uniform(0, 84)
        c.paint(c.circle(sx, sy, rng.uniform(0.3, 0.62)), rng.choice([(255, 255, 255), (190, 220, 255), (255, 226, 200)]), alpha=rng.uniform(0.4, 1))
    for sx, sy in ((26, 20), (148, 14), (238, 36), (338, 16)):  # A few bright twinklers.
        c.glow(sx, sy, 4, (200, 220, 255), 0.7)
        c.paint(c.line((sx - 2, sy), (sx + 2, sy), 0.4) | c.line((sx, sy - 2), (sx, sy + 2), 0.4) | c.circle(sx, sy, 0.8), (255, 255, 255))
    c.glow(70, 30, 34, (190, 200, 255), 0.55)
    moon = c.circle(70, 30, 11)
    c.paint(moon, (255, 252, 226))
    for dx, dy, r in ((-4, -3, 2.6), (3, 4, 3.0), (5, -4, 1.8), (-3, 5, 1.4), (0, -7, 1.3)):
        c.paint(moon & c.circle(70 + dx, 30 + dy, r), (216, 208, 200))
    c.sphere(moon, 70, 30, 11, dark=(60, 40, 120), strength=0.55, ambient=0.4)
    for lx, a in ((130, -1.9), (300, -1.2), (318, -1.75)):  # Searchlights.
        tip = (lx + math.cos(a) * 130, 110 + math.sin(a) * 130)
        beam = c.poly([(lx - 1, 112), (lx + 1, 112), (tip[0] + 9, tip[1]), (tip[0] - 9, tip[1])])
        c.tint(beam, (255, 200, 255), np.clip((y - 10) / 100, 0, 1) * 0.3)

    def skyline(tone, lo, hi, widths, lit, near):
        x0 = 0
        while x0 < W:
            w, h = rng.randint(*widths), rng.randint(lo, hi)
            if W - x0 - w < widths[0]:
                w = W - x0
            top, r2, kind = 120 - h, random.Random(rng.random()), rng.random()
            tower = c.rect(x0, top, w, h)
            c.paint(tower, tone)
            if near and kind < 0.3:  # Stepped crown.
                c.paint(c.rect(x0 + w * 0.2, top - 6, w * 0.6, 7) | c.rect(x0 + w * 0.36, top - 11, w * 0.28, 12), tone)
                c.paint(c.rect(x0 + w * 0.49, top - 20, 0.8, 10), tone)
                c.paint(c.circle(x0 + w * 0.5, top - 20, 1.1), (255, 60, 80))
            elif near and kind < 0.5:  # Slanted roof.
                c.paint(c.poly([(x0, top + 1), (x0, top - 9), (x0 + w, top + 1)]), tone)
            c.tint(c.rect(x0, top, 1.3, h), (255, 130, 230), 0.5 if near else 0.25)  # Moonlit and shaded edges.
            c.tint(c.rect(x0 + w * 0.7, top, w * 0.3, h), (10, 0, 30), 0.4)
            c.tint(tower, (255, 60, 180), np.clip((y - 84) / 36, 0, 1) * 0.35)
            step_x, step_y = (4, 5) if near else (3, 4)
            glow = r2.choice([(255, 224, 120), (255, 224, 120), (255, 190, 90), (130, 240, 255)])
            for wy in range(top + 4, 118, step_y):
                floor = r2.random() < 0.12
                for wx in range(int(x0) + 3, int(x0 + w) - 3, step_x):
                    if floor or r2.random() < lit:
                        c.paint(c.rect(wx, wy, 2 if near else 1, 2.4 if near else 1.2), glow if r2.random() < 0.85 else (255, 130, 210))
                    elif near:
                        c.paint(c.rect(wx, wy, 2, 2.4), lighter(tone, 0.08))
            if near and r2.random() < 0.4:  # Neon trim.
                neon = r2.choice([(0, 255, 255), (255, 60, 190), (120, 255, 90)])
                c.glow(x0 + w / 2, top, w * 0.55, neon, 0.35)
                c.paint(c.rect(x0, top - 0.6, w, 1.3), neon)
            x0 += w
    skyline((74, 20, 116), 24, 62, (12, 22), 0.22, False)
    haze(c, 60, 118, (255, 80, 190), 0.38)
    skyline((30, 4, 62), 16, 58, (20, 34), 0.3, True)
    save(c, GROUP, "skyNight", "roadtrip/sky_night.png", dither=True, trim=False, opaque=True)


# ---- Roadside props (anchor: bottom center) --------------------------------------
def prop_palm(c, k):
    trunk = []
    x, y = 0, 0
    for i in range(7):
        nx, ny = x + 2.2 * k * (1 + i * 0.25), y - 15 * k
        trunk.append(((x, y), (nx, ny)))
        x, y = nx, ny
    c.shade(c.ellipse(0, -1 * k, 9 * k, 3 * k), (222, 184, 120), k=0.5 * k)
    for i, (a, b) in reversed(list(enumerate(trunk))):  # Rings of old bark, each tucked into the one below.
        for t in (0.75, 0.25):
            p = (a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t)
            r = (4.6 - (i + t) * 0.32) * k
            c.shade(c.poly([(p[0] - r * 1.12, p[1] - 4.6 * k), (p[0] + r * 1.12, p[1] - 4.6 * k), (p[0] + r * 0.86, p[1] + 4 * k), (p[0] - r * 0.86, p[1] + 4 * k)]),
                    (176, 122, 62), lo=(82, 44, 26), k=1.2 * k)
    top = (x, y)
    for ang, ln, tone in ((-1.35, 26, 0.2), (-2.05, 32, 0.25), (-0.65, 34, 0.2), (-3.0, 36, 0.42), (-0.1, 36, 0.34),
                          (-2.45, 41, 0.62), (-0.95, 40, 0.5), (-1.65, 31, 0.8)):
        spine = []
        for t in np.linspace(0, 1, 13):
            spine.append(np.array([top[0] + math.cos(ang) * ln * k * t, top[1] + math.sin(ang) * ln * k * t * 0.5 + (t ** 2) * 17 * k]))
        frond = np.zeros_like(c.light, bool)
        for i in range(1, 13):  # Leaflets hanging from the spine.
            p, d = spine[i], spine[i] - spine[i - 1]
            d = d / max(1e-6, np.hypot(*d))
            w = 9.5 * k * math.sin(math.pi * min(0.97, (i + 0.8) / 13.5)) + 1.2 * k
            frond |= c.taper(p, p + d * 3.4 * k + np.array([0, w]), 1.5 * k, 0.35 * k)
            frond |= c.taper(p, p + d * 4.4 * k - np.array([0, w * 0.42]), 1.3 * k, 0.3 * k)
        c.shade(frond, leafy((44, 164, 52), tone), hi=leafy((44, 164, 52), min(1, tone + 0.35)), lo=leafy((44, 164, 52), max(0, tone - 0.3)), k=0.8 * k)
        c.paint(c.polyline([tuple(q) for q in spine], 0.8 * k), leafy((44, 164, 52), min(1, tone + 0.4)))
    for dx, dy in ((-3, 3), (3, 3.6), (0, 5.4)):
        c.shade(c.circle(top[0] + dx * k, top[1] + dy * k, 3 * k), (140, 84, 30), k=0.7 * k)


def prop_umbrella(c, k):
    c.shade(c.ellipse(0, -1 * k, 24 * k, 4.4 * k), (255, 222, 150), k=0.6 * k)
    c.shade(c.poly([(-20 * k, -2 * k), (0, -2 * k), (4 * k, -6 * k), (-15 * k, -6 * k)]), (60, 160, 255), k=0.5 * k)  # Towel.
    for x in (-15, -9, -3):
        c.paint(c.poly([(x * k, -2 * k), ((x + 2.6) * k, -2 * k), ((x + 7) * k, -6 * k), ((x + 4.4) * k, -6 * k)]), (240, 250, 255))
    c.shade(c.circle(13 * k, -5 * k, 5 * k), (255, 90, 60), k=1.0 * k)  # Beach ball.
    c.paint(c.ellipse(13 * k, -5 * k, 1.6 * k, 4.9 * k), (255, 250, 230))
    c.shade(c.capsule((0, -1 * k), (2 * k, -58 * k), 1.0 * k), (236, 236, 244), k=0.5 * k)
    cx, cy = 2 * k, -51 * k
    dome = c.ellipse(cx, cy, 30 * k, 18 * k) & c.rect(-40 * k, -80 * k, 84 * k, 29 * k)
    for i in range(6):  # Scalloped hem.
        dome |= c.ellipse(cx + (-25 + i * 10) * k, cy, 5 * k, 2.8 * k)
    under = c.ellipse(cx, cy, 29 * k, 3 * k)
    c.paint(under, (140, 24, 84))
    x, y = c.grid()
    u = (x - cx) / np.maximum(1e-3, 30 * k * np.sqrt(np.clip(1 - ((y - cy) / (18.5 * k)) ** 2, 0.02, 1)))
    stripe = np.floor(np.arcsin(np.clip(u, -1, 1)) / math.pi * 8 + 8).astype(int) % 2 == 0
    c.cast(dome)
    c.paint(dome & stripe, (255, 62, 146))
    c.paint(dome & ~stripe, (255, 252, 244))
    c.relief(dome, 3.2 * k, 0.75, lo=(90, 10, 90), cast=False)
    c.shade(c.circle(cx, cy - 18.6 * k, 1.8 * k), (255, 220, 90), k=0.5 * k)


def prop_cactus(c, k):
    g = (72, 160, 56)
    c.shade(c.ellipse(0, -1 * k, 15 * k, 3 * k), (214, 150, 90), k=0.5 * k)

    def limb(m, x0, x1):
        """A ribbed column between x0 and x1."""
        c.shade(m, g, hi=(176, 226, 96), lo=(12, 78, 40), k=2 * k)
        n = max(2, int(round((x1 - x0) / 3.2)))
        for i in range(1, n):
            x = (x0 + (x1 - x0) * i / n) * k
            c.tint(m & c.rect(x - 0.45 * k, -100 * k, 0.9 * k, 100 * k), (8, 70, 34), 0.55)

    for elbow, arm, x0, x1 in (((-24, -66, 22, 9), (-24, -85, 9, 27), -24, -15), ((2, -50, 22, 9), (15, -77, 9, 35), 15, 24)):
        c.shade(c.rrect(elbow[0] * k, elbow[1] * k, elbow[2] * k, elbow[3] * k, 4.5 * k), g, hi=(150, 210, 90), lo=(12, 78, 40), k=1.2 * k)
        limb(c.rrect(arm[0] * k, arm[1] * k, arm[2] * k, arm[3] * k, 4.5 * k), x0, x1)
    limb(c.rrect(-6.5 * k, -96 * k, 13 * k, 96 * k, 6.5 * k), -6.5, 6.5)
    rng = random.Random(2)
    solid = c.rgba[..., 3] > 0.5
    for _ in range(int(60 * k) + 4):
        x, y = rng.uniform(-24, 24) * k, rng.uniform(-94, -8) * k
        c.paint(solid & c.line((x, y), (x + 1.4 * k, y - 1.4 * k), 0.5 * k), (255, 250, 200))
    for x, y, r in ((0, -97, 3.6), (-19.5, -86, 2.6), (19.5, -78, 2.4)):  # Blossoms.
        for a in range(5):
            c.shade(c.circle((x + math.cos(a * 1.257) * r * 0.7) * k, (y + math.sin(a * 1.257) * r * 0.55) * k, r * 0.62 * k), (255, 96, 170), k=0.4 * k, cast=False)
        c.paint(c.circle(x * k, y * k, r * 0.4 * k), (255, 230, 90))


def prop_rock(c, k):
    base = (196, 92, 50)

    def boulder(pts, facets, seed):
        m = c.poly([(x * k, y * k) for x, y in pts])
        c.shade(m, base, hi=(255, 186, 120), lo=(92, 30, 40), k=2.6 * k)
        for tone, f in facets:  # Flat planes catch or lose the light.
            c.tint(m & c.poly([(x * k, y * k) for x, y in f]), (255, 204, 140) if tone > 0 else (66, 14, 40), abs(tone))
        n = fbm(np.random.default_rng(seed), *m.shape, max(3, 9 * k * S), 3, stretch=3)
        c.tint(m, (100, 30, 30), np.clip(-n, 0, 1) * 0.5)
        c.tint(m, (255, 206, 150), np.clip(n - 0.2, 0, 1) * 0.4)

    boulder([(-31, 0), (-29, -13), (-20, -25), (-6, -29), (6, -23), (13, -10), (14, 0)],
            [(0.35, [(-29, -13), (-20, -25), (-6, -29), (-10, -18), (-22, -11)]), (-0.4, [(-2, -18), (6, -23), (13, -10), (14, 0), (0, 0)])], 5)
    boulder([(0, 0), (3, -10), (10, -18), (20, -17), (28, -8), (29, 0)],
            [(0.35, [(3, -10), (10, -18), (20, -17), (13, -10)]), (-0.4, [(17, -10), (28, -8), (29, 0), (16, 0)])], 6)
    c.paint(c.polyline([(-16 * k, -24 * k), (-13 * k, -17 * k), (-16 * k, -10 * k), (-12 * k, -4 * k)], 0.9 * k), (84, 24, 34))
    c.shade(c.ellipse(-24 * k, -2 * k, 5 * k, 3 * k) | c.ellipse(2 * k, -1.6 * k, 4 * k, 2.4 * k), (180, 84, 50), k=0.6 * k)
    for x in (-33, 24, 31):  # Dry grass.
        for d in (-3, 0, 3):
            c.paint(c.taper((x * k, 0), ((x + d) * k, -7 * k), 0.8 * k, 0.3 * k), (214, 178, 80))


def prop_pine(c, k):
    c.shade(c.ellipse(0, -1 * k, 16 * k, 3 * k), (232, 242, 255), lo=(150, 176, 226), k=0.6 * k)
    c.shade(c.rect(-4 * k, -20 * k, 8 * k, 20 * k), (124, 78, 40), k=1 * k)
    rng = random.Random(3)
    green = (30, 124, 62)
    for i in reversed(range(6)):  # Drooping tiers from the bottom up, snow on each.
        top, half, tall = (-114 + i * 15.5) * k, (10 + i * 5.8) * k, (24 + i * 1.6) * k
        base = top + tall
        n = 5 + i
        pts = [(0, top)]
        hem = []
        for j in range(n + 1):
            u = 1 - 2 * j / n
            hem.append((half * u, base - abs(u) ** 1.5 * 3 * k + rng.uniform(-1, 1) * k))
            if j < n:
                hem.append((half * (u - 1 / n), base - 5.5 * k))
        tier = c.poly(pts + hem)
        c.shade(tier, green, hi=(110, 190, 92), lo=(4, 58, 44), k=2.2 * k)
        for j in range(n * 2):  # Needles.
            u = rng.uniform(-0.8, 0.8)
            q = (half * u, base - rng.uniform(4, 13) * k)
            c.tint(tier & c.taper(q, (q[0] + u * 5 * k, q[1] + 5 * k), 0.8 * k, 0.3 * k), (140, 210, 110) if u < 0 else (0, 50, 40), 0.55)
        for j in range(n):  # Snow resting on the branches.
            u = 1 - 2 * (j + 0.5) / n
            y = base - (6.5 + 4 * (1 - abs(u))) * k
            c.shade(tier & c.ellipse(half * u * 0.8, y, half / n * 1.05, 2.2 * k), (240, 246, 255), hi=(255, 255, 255), lo=(140, 170, 226), k=0.6 * k)
    c.shade(c.poly([(-4 * k, -104 * k), (0, -116 * k), (4 * k, -104 * k), (0, -106 * k)]), (246, 250, 255), lo=(150, 180, 230), k=0.6 * k)


def prop_snowman(c, k):
    snow = dict(hi=(255, 255, 255), lo=(126, 156, 220))
    c.shade(c.ellipse(0, -1 * k, 22 * k, 3.4 * k), (228, 238, 255), k=0.6 * k, **snow)
    for side in (-1, 1):  # Twig arms.
        c.shade(c.capsule((side * 8 * k, -40 * k), (side * 22 * k, -49 * k), 1.0 * k), (120, 72, 32), k=0.4 * k)
        for tx, ty in ((26, -56), (28, -49), (21, -57)):
            c.paint(c.line((side * 21 * k, -48.5 * k), (side * tx * k, ty * k), 1.0 * k), (120, 72, 32))
    for cy, r in ((-14, 14.5), (-37, 11), (-56, 8.4)):
        c.shade(c.circle(0, cy * k, r * k), (232, 240, 255), k=2.2 * k, **snow)
    brim, crown = c.rrect(-10 * k, -65.6 * k, 20 * k, 3 * k, 1.2 * k), c.poly([(-6.4 * k, -78 * k), (6.4 * k, -78 * k), (5.6 * k, -64 * k), (-5.6 * k, -64 * k)])
    c.shade(crown, (44, 40, 62), hi=(150, 150, 190), k=1.2 * k)
    c.paint(crown & c.rect(-8 * k, -69 * k, 16 * k, 3.4 * k), (226, 36, 44))
    c.shade(brim, (44, 40, 62), hi=(150, 150, 190), k=0.7 * k)
    scarf = c.capsule((-8.4 * k, -47.6 * k), (8.4 * k, -47 * k), 2.8 * k) | c.taper((5 * k, -47 * k), (9 * k, -33 * k), 2.4 * k, 3.0 * k)
    c.shade(scarf, (232, 36, 44), k=0.9 * k)
    for t in (0.35, 0.6, 0.85):
        c.paint(scarf & c.line(((2 + 4 * t) * k, (-47 + 14 * t) * k), ((9 + 4 * t) * k, (-48 + 14 * t) * k), 1.3 * k), (255, 236, 220))
    for x in (-3.2, 3.2):
        c.paint(c.circle(x * k, -58.4 * k, 1.4 * k), (24, 20, 36))
        c.paint(c.circle((x - 0.4) * k, -58.9 * k, 0.45 * k), (255, 255, 255))
    for i in range(5):
        a = 0.5 + i * 0.53
        c.paint(c.circle(math.cos(a) * 4.6 * k, (-54.6 + math.sin(a) * 2.8) * k, 0.7 * k), (24, 20, 36))
    c.shade(c.poly([(-0.6 * k, -57.4 * k), (11 * k, -54.6 * k), (-0.6 * k, -54 * k)]), (255, 136, 24), k=0.5 * k)
    for y in (-41, -35, -29):
        c.shade(c.circle(0, y * k, 1.4 * k), (40, 36, 56), k=0.4 * k)


def prop_barn(c, k):
    w, h = 110 * k, 62 * k
    rng = random.Random(9)
    white = (255, 250, 240)
    gable = c.poly([(-w / 2, 0), (-w / 2, -h), (-w / 2 + 11 * k, -h - 23 * k), (0, -h - 35 * k), (w / 2 - 11 * k, -h - 23 * k), (w / 2, -h), (w / 2, 0)])
    c.paint(gable, (206, 44, 40))
    x = -w / 2
    while x < w / 2:  # Weathered boards, each its own red.
        bw = rng.uniform(4.2, 6) * k
        c.paint(gable & c.rect(x, -h - 40 * k, bw, h + 40 * k), mix((206, 44, 40), (120, 14, 34) if rng.random() < 0.55 else (250, 110, 80), rng.uniform(0, 0.3)))
        c.paint(gable & c.rect(x, -h - 40 * k, 0.8 * k, h + 40 * k), (112, 14, 30))
        x += bw
    gx, gy = c.grid()
    c.tint(gable, (50, 4, 40), np.clip(gx / w + 0.1, 0, 1) * 0.55)
    c.tint(gable, (50, 4, 40), np.clip(1 - (gy + h + 34 * k - np.abs(gx) * 0.45) / (14 * k), 0, 1) * 0.6)  # Under the eaves.
    c.shade(c.rect(-w / 2, -4 * k, w, 4 * k), (150, 140, 150), k=0.6 * k)  # Stone footing.
    eave = [(-w / 2 - 5 * k, -h + 2 * k), (-w / 2 + 10 * k, -h - 26 * k), (0, -h - 38 * k), (w / 2 - 10 * k, -h - 26 * k), (w / 2 + 5 * k, -h + 2 * k)]
    c.shade(c.polyline(eave, 5.4 * k), (104, 92, 116), hi=(214, 210, 230), k=0.9 * k)
    c.shade(c.polyline([(p[0] * 0.965, p[1] + 3 * k) for p in eave], 2.2 * k), white, lo=(190, 170, 190), k=0.5 * k)
    c.shade(c.rect(-0.7 * k, -h - 48 * k, 1.4 * k, 10 * k), (100, 90, 110), k=0.3 * k)  # Weather vane.
    c.paint(c.poly([(-6 * k, -h - 45 * k), (5 * k, -h - 47 * k), (5 * k, -h - 43 * k)]), (240, 190, 60))

    def framed(x0, y0, dw, dh, fill, bars, t=2.4):
        c.paint(c.rect(x0 * k, y0, dw * k, dh * k), fill)
        frame = c.rect(x0 * k, y0, dw * k, t * k) | c.rect(x0 * k, y0 + (dh - t) * k, dw * k, t * k) | c.rect(x0 * k, y0, t * k, dh * k) | c.rect((x0 + dw - t) * k, y0, t * k, dh * k)
        for (ax, ay), (bx, by) in bars:
            frame |= c.line(((x0 + ax * dw) * k, y0 + ay * dh * k), ((x0 + bx * dw) * k, y0 + by * dh * k), t * k)
        c.shade(frame, white, lo=(190, 170, 190), k=0.5 * k)

    for x0 in (-17, 0):
        framed(x0, -42 * k, 17, 42, (170, 26, 36), [((0, 0), (1, 1)), ((1, 0), (0, 1))])
    framed(-9, -h - 17 * k, 18, 15, (50, 14, 26), [])
    c.shade(c.ellipse(0, -h - 5.4 * k, 6.4 * k, 4 * k) & c.rect(-7 * k, -h - 12 * k, 14 * k, 7.8 * k), (244, 206, 90), k=0.8 * k)  # Hay peeking out.
    for x0 in (-46, 32):
        framed(x0, -44 * k, 14, 15, (70, 110, 160), [((0.5, 0), (0.5, 1)), ((0, 0.5), (1, 0.5))], 1.8)


def prop_haybale(c, k):
    rng = random.Random(12)
    straw = (236, 190, 76)
    roll = c.rrect(-16 * k, -30 * k, 30 * k, 30 * k, 3 * k) | c.ellipse(14 * k, -15 * k, 9 * k, 15 * k)
    c.shade(roll, straw, hi=(255, 240, 160), lo=(140, 78, 26), k=3.4 * k)
    for _ in range(int(150 * k) + 10):  # Loose stalks.
        x, y = rng.uniform(-16, 12) * k, rng.uniform(-30, 0) * k
        c.tint(roll & c.line((x, y), (x + rng.uniform(3, 7) * k, y + rng.uniform(-1, 1) * k), 0.6 * k), rng.choice([(255, 244, 170), (150, 90, 30)]), 0.6)
    for x in (-9, 0):  # Twine.
        c.tint(roll & c.rect(x * k, -30 * k, 1.1 * k, 30 * k), (110, 56, 24), 0.75)
    face = c.ellipse(14 * k, -15 * k, 8.6 * k, 14.4 * k)
    c.shade(face, (248, 214, 110), hi=(255, 246, 180), lo=(176, 110, 40), k=1.4 * k)
    gx, gy = c.grid()
    d = np.hypot((gx - 14 * k) / 8.6, (gy + 15 * k) / 14.4) / k + np.arctan2(gy + 15 * k, (gx - 14 * k) * 1.7) / (2 * math.pi) * 0.24
    c.tint(face, (150, 86, 30), (np.sin(d * 2 * math.pi / 0.24) > 0.25) * 0.62)  # The rolled spiral.
    for x in (-15, -4, 6, 20):
        c.paint(c.taper((x * k, 0), ((x - 4) * k, -3 * k), 0.8 * k, 0.4 * k), (255, 226, 120))


def prop_streetlight(c, k):
    steel = (116, 112, 146)
    c.shade(c.taper((0, -2 * k), (0, -112 * k), 2.7 * k, 1.8 * k), steel, hi=(222, 222, 250), k=1 * k)
    c.shade(c.poly([(-6 * k, 0), (6 * k, 0), (4 * k, -12 * k), (-4 * k, -12 * k)]), (90, 84, 118), k=1 * k)
    for y in (-14, -60):
        c.shade(c.rrect(-3.6 * k, y * k, 7.2 * k, 3 * k, 1 * k), (140, 136, 170), k=0.5 * k)
    c.shade(c.polyline([(0, -110 * k), (3 * k, -116 * k), (9 * k, -119 * k), (22 * k, -119.5 * k)], 3 * k), steel, hi=(222, 222, 250), k=0.7 * k)
    c.shade(c.poly([(15 * k, -119 * k), (18 * k, -123 * k), (32 * k, -123 * k), (36 * k, -117 * k), (15 * k, -117 * k)]), (96, 90, 126), k=1 * k)
    c.paint(c.ellipse(25.5 * k, -116.6 * k, 9 * k, 2.6 * k), (255, 214, 110))
    c.paint(c.ellipse(25.5 * k, -116.8 * k, 6.4 * k, 1.7 * k), (255, 255, 226))


def prop_neon(c, k, word):
    for x in (-20, 20):
        c.shade(c.rect((x - 1.6) * k, -52 * k, 3.2 * k, 52 * k), (112, 104, 140), k=0.8 * k)
        c.shade(c.rect((x - 4) * k, -4 * k, 8 * k, 4 * k), (84, 78, 110), k=0.6 * k)
    for y0, y1 in ((-50, -30), (-30, -50)):
        c.paint(c.line((-20 * k, y0 * k), (20 * k, y1 * k), 1.1 * k), (96, 90, 124))
    board = c.rrect(-35 * k, -91 * k, 70 * k, 42 * k, 7 * k)
    c.shade(board, (120, 112, 150), k=0.8 * k)
    face = c.rrect(-33 * k, -89 * k, 66 * k, 38 * k, 5.4 * k)
    c.gradient(face, (64, 8, 104), (22, 0, 52), -89 * k, -51 * k)
    c.tint(c.rrect(-30.6 * k, -86.6 * k, 61.2 * k, 33.2 * k, 4 * k), (150, 60, 200), 0.3)  # The tubes light up the board.
    c.tint(c.rrect(-26 * k, -82 * k, 52 * k, 24 * k, 3 * k), (22, 0, 52), 0.55)
    tube = c.rrect(-31.4 * k, -87.4 * k, 62.8 * k, 34.8 * k, 4.4 * k) & ~c.rrect(-29 * k, -85 * k, 58 * k, 30 * k, 3 * k)
    c.paint(tube, BODY_GRAYS[2], body=True)
    c.paint(tube & shift(tube, int(1.2 * k * S), int(1.2 * k * S)), BODY_GRAYS[3], body=True)
    word_m = c.text(word, 0, -72 * k, 15.5 * k)
    c.paint(c.text(word, 1.2 * k, -70.6 * k, 15.5 * k), (12, 0, 30))
    c.paint(word_m, BODY_GRAYS[3], body=True)
    c.paint(word_m & c.rect(-34 * k, -69 * k, 68 * k, 20 * k), BODY_GRAYS[2], body=True)
    c.paint(c.capsule((-18 * k, -58.6 * k), (18 * k, -58.6 * k), 0.8 * k), BODY_GRAYS[2], body=True)  # Underline.
    for x in range(-28, 29, 8):  # Marquee bulbs along the top.
        c.paint(c.circle(x * k, -91 * k, 1.5 * k), (255, 236, 130))



PROPS = [
    ("Palm", prop_palm, 140, 128), ("Umbrella", prop_umbrella, 80, 80), ("Cactus", prop_cactus, 70, 110),
    ("Rock", prop_rock, 70, 44), ("Pine", prop_pine, 90, 124), ("Snowman", prop_snowman, 70, 84),
    ("Barn", prop_barn, 130, 120), ("Haybale", prop_haybale, 50, 40), ("Streetlight", prop_streetlight, 60, 132),
]


def props():
    for size, k in (("Big", 1.0), ("Small", 0.34)):
        for name, fn, w, h in PROPS:
            c = Canvas(int(w * k) + 12, int(h * k) + 8, ax=int(w * k / 2) + 6, ay=int(h * k) + 4)
            fn(c, k)
            save(c, GROUP, f"prop{name}{size}", f"roadtrip/prop_{name.lower()}_{size.lower()}.png", outline=INK)
        for word in ("DINER", "MOTEL"):
            c = Canvas(int(80 * k) + 12, int(100 * k) + 8, ax=int(40 * k) + 6, ay=int(100 * k) + 4)
            prop_neon(c, k, word)
            save(c, GROUP, f"prop{word.capitalize()}{size}", f"roadtrip/prop_{word.lower()}_{size.lower()}.png", outline=INK)


# ---- Cars, seen from behind (anchor: bottom center) -------------------------------
STYLES = ["Roadster", "Muscle", "Offroad", "Sedan", "Van", "Truck"]
HEIGHT = {"Roadster": 0.5, "Muscle": 0.52, "Offroad": 0.74, "Sedan": 0.56, "Van": 0.82, "Truck": 1.0}


def body_paint(c, m, u, base=150):
    """Glossy recolorable paint: lit from the top left, sky reflected on top."""
    c.shade(m, (base,) * 3, hi=(250, 250, 250), lo=(62, 62, 62), k=1.7 * u, body=True)


def panel_line(c, m, line):
    """A dark seam that keeps the paint recolorable."""
    c.paint(m & line, BODY_GRAYS[0], body=True)


def reflect(c, glass, x, y0, y1, w):
    """Slanted streaks of sky across a window."""
    c.tint(glass & c.poly([(x, y1), (x + w, y1), (x + w + (y1 - y0) * 0.6, y0), (x + (y1 - y0) * 0.6, y0)]), (236, 250, 255), 0.6)
    c.tint(glass & c.poly([(x + w * 1.5, y1), (x + w * 1.9, y1), (x + w * 1.9 + (y1 - y0) * 0.6, y0), (x + w * 1.5 + (y1 - y0) * 0.6, y0)]), (236, 250, 255), 0.45)


def car(c, style, w, lean):
    h = w * HEIGHT[style]
    u = w / 92  # Detail scale.
    roll = lean * w * 0.02
    glass_top, glass_low = (150, 214, 246), (24, 44, 92)
    chrome = dict(hi=(255, 255, 255), lo=(84, 80, 116))
    tw, th = w * 0.17, h * 0.3
    c.paint(c.rrect(-w * 0.42, -h * 0.17, w * 0.84, h * 0.12, 2 * u), (22, 16, 32))  # Underside.
    c.shade(c.rrect(-w * 0.12, -h * 0.11, w * 0.24, h * 0.06, 1 * u), (76, 72, 96), k=0.6 * u)
    for side in (-1, 1):
        x = side * (w / 2 - tw / 2)
        tire = c.rrect(x - tw / 2, -th, tw, th, tw * 0.28)
        c.shade(tire, (46, 42, 58), hi=(124, 120, 146), lo=(12, 8, 20), k=1.4 * u)
        for yy in np.arange(-th + 1.4 * u, -1 * u, 2.9 * u):  # Tread blocks.
            c.tint(tire & (c.rect(x - tw / 2, yy, tw * 0.42, 1.1 * u) | c.rect(x + tw * 0.08, yy + 1.3 * u, tw * 0.42, 1.1 * u)), (8, 4, 16), 0.75)
        c.tint(tire & c.rect(x - 0.5 * u, -th, 1.0 * u, th), (8, 4, 16), 0.75)
    if style in ("Van", "Truck"):
        bw = w * (1.04 if style == "Truck" else 1.0)
        box = c.rrect(-bw / 2 + roll, -h, bw, h * 0.86, 3 * u if style == "Truck" else 7 * u)
        body_paint(c, box, u, 158)
        panel_line(c, box, c.rect(-0.6 * u + roll, -h + 3 * u, 1.2 * u, h * 0.8))
        if style == "Van":
            panel_line(c, box, c.rect(-bw / 2 + roll, -h * 0.56, bw, 1.0 * u))
            for side in (-1, 1):
                x0 = roll + side * w * 0.22 - w * 0.17
                c.paint(c.rrect(x0 - 1.4 * u, -h + h * 0.09, w * 0.34 + 2.8 * u, h * 0.28, 3 * u), (26, 20, 38))
                win = c.rrect(x0, -h + h * 0.105, w * 0.34, h * 0.25, 2 * u)
                c.gradient(win, glass_top, glass_low, -h + h * 0.08, -h + h * 0.36)
                reflect(c, win, x0 + w * 0.04, -h + h * 0.1, -h + h * 0.36, w * 0.07)
                c.shade(c.rrect(roll + side * w * 0.05 - 1.4 * u, -h * 0.5, 2.8 * u, h * 0.1, 1 * u), (200, 200, 220), k=0.5 * u, **chrome)
                for yy in (0.14, 0.5, 0.78):  # Hinges.
                    c.shade(c.rect(roll + side * (bw / 2 - 2 * u) - 1.2 * u, -h + h * yy, 2.4 * u, 3 * u), (190, 190, 210), k=0.4 * u, **chrome)
            c.paint(c.rrect(roll - w * 0.14, -h + 2.4 * u, w * 0.28, 2 * u, 1 * u), LIGHT_DIM, light=True)
        else:
            inset = box & ~c.rrect(-bw / 2 + roll + 3.4 * u, -h + 3.4 * u, bw - 6.8 * u, h * 0.86 - 6.8 * u, 1.5 * u)
            c.paint(inset, BODY_GRAYS[2], body=True)
            panel_line(c, box, shift(inset, int(1.1 * u * S), int(1.1 * u * S)) & ~inset & c.rrect(-bw / 2 + roll + 3 * u, -h + 3 * u, bw - 6 * u, h * 0.8, 1.5 * u))
            for side in (-1, 1):
                for x in (0.14, 0.32):  # Locking bars.
                    c.shade(c.rect(roll + side * w * x - u, -h + 4 * u, 2 * u, h * 0.76), (190, 190, 212), k=0.6 * u, **chrome)
                    c.shade(c.rrect(roll + side * w * x - 2.4 * u, -h * 0.46, 4.8 * u, 2.6 * u, 0.8 * u), (150, 150, 176), k=0.4 * u, **chrome)
                for i in range(3):  # Marker lights along the roof edge.
                    c.paint(c.rect(roll + side * (w * 0.2 + i * 4 * u) - u, -h + 1.0 * u, 2 * u, 1.4 * u), LIGHT_DIM, light=True)
            stripe = c.rect(-bw / 2 + roll, -h * 0.245, bw, 2.8 * u)
            gx = c.grid()[0]
            c.paint(stripe, (255, 255, 255))
            c.paint(stripe & (np.floor((gx - roll + 200 * u) / (7 * u)) % 2 == 0), (230, 40, 50))
        lights_y = -h * 0.36
    else:
        lower_top = -h * 0.62
        cab_w0, cab_w1 = w * (0.86 if style == "Offroad" else 0.78), w * (0.8 if style == "Offroad" else 0.58)
        top_shift = lean * w * 0.05
        if style == "Roadster":
            sx = roll + top_shift
            shield = c.poly([(roll - w * 0.34, lower_top + 1), (sx - w * 0.27, lower_top - h * 0.52), (sx + w * 0.27, lower_top - h * 0.52), (roll + w * 0.34, lower_top + 1)])
            c.gradient(shield, (200, 240, 255), (96, 150, 206), lower_top - h * 0.5, lower_top)
            reflect(c, shield, sx - w * 0.06, lower_top - h * 0.5, lower_top, w * 0.09)
            c.shade(c.polyline([(roll - w * 0.35, lower_top), (sx - w * 0.28, lower_top - h * 0.52), (sx + w * 0.28, lower_top - h * 0.52), (roll + w * 0.35, lower_top)], 2.4 * u), (206, 206, 226), k=0.6 * u, **chrome)
            for side in (-1, 1):
                x = sx + side * w * 0.2
                c.shade(c.rrect(x - w * 0.05, lower_top - h * 0.4, w * 0.1, h * 0.14, 2 * u), (74, 66, 96), hi=(190, 186, 220), k=1.0 * u)  # Headrest.
                seat = c.rrect(x - w * 0.1, lower_top - h * 0.3, w * 0.2, h * 0.4, 4 * u)
                c.shade(seat, (82, 74, 106), hi=(190, 186, 220), k=1.4 * u)
                for d in (-0.04, 0.04):
                    c.tint(seat & c.rect(x + d * w - 0.4 * u, lower_top - h * 0.28, 0.9 * u, h * 0.3), (50, 16, 20), 0.6)
            hd = (sx - w * 0.2, lower_top - h * 0.4)  # The driver, scarf flying.
            for side in (-1, 1):
                c.paint(c.circle(hd[0] + side * w * 0.08, hd[1] + w * 0.012, w * 0.02), (255, 190, 140))  # Ears.
            c.shade(c.circle(*hd, w * 0.082), (124, 66, 26), hi=(214, 142, 70), lo=(56, 22, 22), k=1.4 * u)
            c.shade(c.rrect(hd[0] - w * 0.075, hd[1] + w * 0.045, w * 0.15, w * 0.045, 2 * u), (255, 70, 60), k=0.6 * u)
            c.shade(c.taper((hd[0] + w * 0.05, hd[1] + w * 0.06), (hd[0] + w * 0.15, hd[1] + w * (0.03 - lean * 0.03)), 2 * u, 2.8 * u), (255, 70, 60), k=0.6 * u)
        else:
            cab = c.poly([(roll - cab_w0 / 2, lower_top + 1), (roll + top_shift - cab_w1 / 2, -h), (roll + top_shift + cab_w1 / 2, -h), (roll + cab_w0 / 2, lower_top + 1)])
            if style == "Offroad":
                cab = c.rrect(roll + top_shift / 2 - cab_w0 / 2, -h, cab_w0, h - h * 0.62 + 2, 4 * u)
            body_paint(c, cab, u, 172)
            inset = 3.5 * u
            pts = [(roll - cab_w0 / 2 + inset * 1.6, lower_top - 1), (roll + top_shift - cab_w1 / 2 + inset, -h + inset),
                   (roll + top_shift + cab_w1 / 2 - inset, -h + inset), (roll + cab_w0 / 2 - inset * 1.6, lower_top - 1)]
            glass = c.poly(pts)
            c.gradient(glass, glass_top, glass_low, -h, lower_top + 2 * u)
            for side in (-1, 1):  # Headrests seen through the glass.
                c.tint(glass & c.rrect(roll + top_shift * 0.5 + side * w * 0.15 - w * 0.055, lower_top - h * 0.17, w * 0.11, h * 0.2, 2.5 * u), (14, 8, 34), 0.65)
            reflect(c, glass, roll - w * 0.22, -h, lower_top, w * 0.09)
            c.paint(c.polyline(pts + pts[:1], 1.0 * u), (22, 16, 34))
            if style == "Offroad":
                rx = roll + top_shift / 2
                c.shade(c.rect(rx - cab_w0 / 2, -h - 3 * u, cab_w0, 2 * u), (66, 60, 84), k=0.5 * u)  # Roof rack.
                for i in range(5):
                    lx = rx + (i - 2) * w * 0.1
                    c.shade(c.rrect(lx - w * 0.042, -h - 6.6 * u, w * 0.084, 4.6 * u, 1.4 * u), (80, 74, 100), k=0.5 * u)
                    c.paint(c.rrect(lx - w * 0.03, -h - 5.8 * u, w * 0.06, 3 * u, 1 * u), (255, 214, 80))
        lower = c.rrect(-w / 2 + roll, lower_top, w, h * 0.5, 6 * u)
        body_paint(c, lower, u)
        # Sky along the top of the tailgate, and a crease below the lights.
        c.paint(lower & c.rrect(-w / 2 + roll + 4 * u, lower_top + 1 * u, w - 8 * u, 1.8 * u, 0.9 * u), BODY_GRAYS[3], body=True)
        panel_line(c, lower, c.rect(-w / 2 + roll, lower_top + h * 0.27, w, 0.9 * u))
        for side in (-1, 1):
            panel_line(c, lower, c.line((roll + side * w * 0.29, lower_top + 2 * u), (roll + side * w * 0.26, lower_top + h * 0.27), 0.9 * u))
        if style == "Muscle":
            for dx in (-6.5, 2.5):
                c.paint((lower | cab) & ~glass & c.rect(roll + dx * u, -h, 4 * u, h * 0.94), (255, 252, 244))
            wing = c.rrect(-w / 2 + roll + 1 * u, lower_top - 5 * u, w - 2 * u, 3.6 * u, 1.6 * u)
            for side in (-1, 1):
                c.shade(c.rect(roll + side * w * 0.36 - 1.4 * u, lower_top - 2 * u, 2.8 * u, 3.4 * u), (44, 38, 58), k=0.4 * u)
            c.shade(wing, (56, 50, 72), hi=(180, 180, 214), k=0.8 * u)
        if style == "Offroad":  # Spare wheel.
            cx, cy = roll, lower_top + h * 0.2
            c.shade(c.circle(cx, cy, w * 0.14), (48, 44, 60), hi=(130, 126, 152), lo=(12, 8, 20), k=1.4 * u)
            for i in range(12):
                a = i * math.pi / 6
                c.tint(c.line((cx + math.cos(a) * w * 0.115, cy + math.sin(a) * w * 0.115), (cx + math.cos(a) * w * 0.14, cy + math.sin(a) * w * 0.14), 1 * u), (8, 4, 16), 0.8)
            c.shade(c.circle(cx, cy, w * 0.082), (190, 190, 212), k=0.9 * u, **chrome)
            for i in range(5):
                a = i * 2 * math.pi / 5 - math.pi / 2
                c.paint(c.circle(cx + math.cos(a) * w * 0.05, cy + math.sin(a) * w * 0.05, w * 0.016), (40, 34, 54))
            c.shade(c.circle(cx, cy, w * 0.024), (230, 230, 246), k=0.4 * u, **chrome)
        lights_y = lower_top + h * 0.1
    # Tail lights, bumper, plate and exhaust.
    lw, lh = w * 0.19, max(2.5 * u, h * 0.11)
    for side in (-1, 1):
        x0 = roll + (side * (w / 2 - 2 * u - lw / 2)) - lw / 2
        c.shade(c.rrect(x0 - 1.1 * u, lights_y - 1.1 * u, lw + 2.2 * u, lh + 2.2 * u, 2.4 * u), (60, 54, 80), hi=(220, 220, 240), k=0.4 * u)
        c.paint(c.rrect(x0, lights_y, lw, lh, 1.5 * u), LIGHT_DIM, light=True)
        for part in ((0.1, 0.36), (0.54, 0.36)) if style in ("Muscle", "Sedan") else ((0.2, 0.6),):
            c.paint(c.rrect(x0 + lw * part[0], lights_y + lh * 0.22, lw * part[1], lh * 0.52, 1 * u), LIGHT_BRIGHT, light=True)
    bumper = c.rrect(-w / 2 + roll + 0.5 * u, -h * 0.22, w - 1 * u, h * 0.115, 1.8 * u)
    if style in ("Roadster", "Sedan"):
        c.shade(bumper, (196, 196, 218), k=0.9 * u, **chrome)
    else:
        c.shade(bumper, (62, 56, 78), hi=(168, 166, 196), k=0.8 * u)
    py, ph = -h * 0.225 - h * 0.125, h * 0.125
    c.shade(c.rrect(roll - w * 0.13, py - 0.8 * u, w * 0.26, ph + 1.6 * u, 1 * u), (90, 84, 110), k=0.4 * u)
    c.paint(c.rect(roll - w * 0.12, py, w * 0.24, ph), (252, 250, 240))
    for i in range(5):  # Plate number.
        c.paint(c.rect(roll - w * 0.09 + i * w * 0.038, py + ph * 0.3, w * 0.026, ph * 0.45), (36, 50, 150))
    for side in ((-1, 1) if style in ("Muscle", "Roadster") else (1,)):
        ex = roll + side * w * 0.29
        c.shade(c.ellipse(ex, -h * 0.09, 3.4 * u, 2.6 * u), (190, 190, 212), k=0.6 * u, **chrome)
        c.paint(c.ellipse(ex, -h * 0.085, 2.1 * u, 1.5 * u), (16, 10, 22))


def cars():
    for style in STYLES:
        player = style in ("Roadster", "Muscle", "Offroad")
        sizes = [(92, 0), (46, 0), (22, 0)] + ([(92, -1), (92, 1)] if player else [])
        for w, lean in sizes:
            h = int(w * HEIGHT[style]) + 16
            c = Canvas(w + 16, h, ax=w // 2 + 8, ay=h - 2)
            car(c, style, w, lean)
            tag = {0: "", -1: "L", 1: "R"}[lean]
            save(c, GROUP, f"car{style}{w}{tag}", f"roadtrip/car_{style.lower()}_{w}{tag.lower()}.png", outline=INK)


def generate():
    sky_coast(); sky_canyon(); sky_peaks(); sky_farm(); sky_night()
    props()
    cars()
