"""Black Knight backgrounds: the shipwreck deck and the run-down city street."""
import math
import random

import numpy as np

from draw import S, Canvas, fbm, highlight, lighter, mix, save, shadow, shift

GROUP = "BlackKnightArt"
INK = (20, 10, 26)


def field(c, seed, cell, octaves=4, stretch=1.0, wrap=False):
    return fbm(np.random.default_rng(seed), *c.light.shape, cell * S, octaves, wrap=wrap, stretch=stretch)


def wood(c, m, base, seed, up=False, wrap=False, strength=1.0):
    """Weathered timber: long grain, darker veins and worn, pale ridges."""
    c.paint(m, base)
    st = 0.09 if up else 11
    cell = 9 if up else 1.5
    n, broad = field(c, seed, cell, 3, st, wrap), field(c, seed + 1, 14 if up else 4, 2, 0.3 if up else 5, wrap)
    c.tint(m, shadow(base, 0.7), np.clip(-n - 0.05, 0, 1) * 0.8 * strength)
    c.tint(m, highlight(base, 0.6), np.clip(n - 0.15, 0, 1) * 0.75 * strength)
    c.tint(m, shadow(base, 0.55), np.clip(broad, 0, 1) * 0.45 * strength)


# ---- Shipwreck ----------------------------------------------------------------
def ship_sky():
    c = Canvas(400, 124)
    rng = random.Random(3)
    x, y = c.grid()
    c.ramp(c.everything(), y, [(0, (4, 4, 44)), (40, (14, 30, 92)), (76, (40, 78, 140)), (98, (104, 140, 176))])
    for _ in range(110):  # Stars.
        sx, sy = rng.uniform(0, 400), rng.uniform(0, 74)
        c.paint(c.circle(sx, sy, rng.uniform(0.3, 0.65)), rng.choice([(255, 255, 230), (200, 220, 255)]), alpha=rng.uniform(0.35, 1))
    for r, k in ((70, 0.4), (30, 0.7)):
        c.glow(300, 34, r, (170, 190, 236), k)
    moon = c.circle(300, 34, 14)
    c.paint(moon, (255, 253, 228))
    for dx, dy, r in ((-5, -4, 3), (5, 4, 3.6), (3, -7, 2), (-4, 6, 1.8), (8, -2, 1.4), (-9, 1, 1.5)):
        c.tint(moon & c.circle(300 + dx, 34 + dy, r), (176, 170, 176), 0.55)
    c.sphere(moon, 300, 34, 14, dark=(70, 70, 130), strength=0.4, ambient=0.45)
    # Torn storm clouds, silvered where they face the moon.
    n = field(c, 5, 15, 5, 3.2, True)
    lift = np.roll(n, (2 * S, 3 * S), (0, 1))
    band = np.exp(-((y - 26) / 11) ** 2) * 0.35 + np.exp(-((y - 62) / 13) ** 2) * 0.55 - 0.36
    cover = np.clip((n + band) * 3.4, 0, 1) * np.clip((np.hypot(x - 300, y - 34) - 9) / 14, 0.12, 1)  # The moon shines through.
    near = np.clip(1 - np.hypot(((x - 300 + 200) % 400 - 200) / 1.5, y - 40) / 90, 0, 1)
    c.tint(c.everything(), (24, 26, 66), cover * 0.9)
    c.tint(c.everything(), (150, 164, 214), cover * np.clip((n - lift) * 2.6, 0, 1) * (0.3 + 0.7 * near))
    # Far headlands and another wreck on the horizon.
    ridge = field(c, 9, 20, 4, 2, True)[60 * S]
    for tone, base, tall in (((46, 74, 124), 97, 9), ((26, 44, 92), 99, 5)):
        c.paint((y > base - tall * np.clip(np.roll(ridge, int(tall * 90))[None] + 0.15, 0, 1) * 1.5) & (y < 99), tone)
    hull = c.poly([(58, 99), (64, 91), (76, 93), (118, 94), (134, 89), (130, 99)])
    dark = (16, 20, 52)
    c.paint(hull | c.line((84, 95), (80, 66), 1.8) | c.line((110, 95), (114, 72), 1.6) | c.line((72, 74), (92, 71), 1.2) | c.line((104, 80), (122, 82), 1.1)
            | c.line((130, 90), (142, 84), 1.2) | c.poly([(74, 75), (90, 72), (92, 84), (84, 82), (77, 88)]), dark)
    c.tint(c.line((64, 91.4), (134, 89.6), 0.8) & hull, (130, 150, 200), 0.6)
    # The sea: swells, moonlight and a little foam.
    sea = c.rect(0, 98, 400, 26)
    c.gradient(sea, (52, 92, 146), (6, 22, 78), 98, 124)
    swell = field(c, 12, 2.6, 3, 8, True)
    c.tint(sea, (4, 10, 54), np.clip(-swell, 0, 1) * 0.8)
    c.tint(sea, (120, 166, 214), np.clip(swell - 0.16, 0, 1) * 1.1)
    path = np.clip(1 - np.abs(x - 300) / (8 + (y - 98) * 1.3), 0, 1)
    c.tint(sea, (255, 250, 220), np.clip(path * (0.6 + swell * 2.6), 0, 1))
    save(c, GROUP, "shipSky", "blackknight/ship_sky.png", dither=True, trim=False, opaque=True)


def ship_mast():
    c = Canvas(140, 140, ax=92, ay=136)
    rope = (150, 112, 70)
    for a, b, w in (((-36, -97), (-72, 0), 1.0), ((-30, -97), (-60, 0), 0.8), ((30, -97), (44, 0), 0.9)):
        c.paint(c.line(a, b, w), rope)
    for i in range(1, 11):  # Ratlines between the shrouds.
        t = i / 11
        c.paint(c.line((-36 - 36 * t, -97 + 97 * t), (-30 - 30 * t, -97 + 97 * t), 0.7), (110, 78, 50))
    mast = c.poly([(-5, -122), (-3, -132), (0, -126), (2, -134), (5, -124), (5.6, 0), (-5.6, 0)])
    wood(c, mast, (150, 98, 52), 5, up=True)
    c.relief(mast, 1.6, 0.8)
    for y in (-82, -42, -10):  # Iron bands.
        c.shade(c.rrect(-6.6, y, 13.2, 3.4, 1), (92, 92, 120), k=0.6)
        c.paint(c.circle(-3, y + 1.7, 0.6) | c.circle(3, y + 1.7, 0.6), (30, 24, 44))
    x, y = c.grid()
    sail = c.poly([(-38, -100), (38, -100), (34, -76), (33, -60), (27, -37), (20, -43), (12, -41), (4, -46), (-4, -35), (-12, -43), (-20, -39), (-26, -47), (-34, -43), (-35, -66)])
    holes = c.poly([(-14, -80), (-4, -79), (2, -74), (-3, -68), (-8, -60), (-10, -70)]) | c.poly([(14, -88), (24, -82), (21, -76), (18, -70)]) | c.ellipse(-24, -62, 4, 3.4)
    sail &= ~holes
    c.cast(sail, 1.4, 2.2, 0.5)
    c.ramp(sail, y, [(-100, (214, 196, 160)), (-70, (236, 220, 180)), (-36, (182, 160, 134))])
    folds = np.cos((x + (y + 100) * 0.06 * np.sign(x)) * 0.42 + field(c, 15, 22, 2) * 1.4)  # Cloth hanging in folds.
    c.tint(sail, (112, 84, 96), np.clip(-folds, 0, 1) * 0.55 * np.clip((y + 104) / 30, 0.25, 1))
    c.tint(sail, (255, 248, 220), np.clip(folds, 0, 1) * 0.5)
    c.tint(sail, (124, 88, 60), np.clip(field(c, 16, 14, 4) - 0.22, 0, 1) * 0.75)  # Stains.
    for sx in (-19, 0, 19):
        c.tint(sail & c.line((sx, -100), (sx * 0.92, -36), 0.6), (120, 96, 90), 0.6)
    c.tint(sail & (shift(holes, 4, 4) | shift(~sail, 0, -5)), (110, 80, 80), 0.4)  # Frayed edges.
    for px, py in ((22, -58), (-24, -84)):  # Patches, crudely stitched.
        patch = sail & c.poly([(px - 5, py - 4), (px + 5, py - 5), (px + 4, py + 4), (px - 4, py + 5)])
        c.tint(patch, (150, 104, 76), 0.7)
        c.paint(patch & (c.line((px - 5, py - 3), (px + 5, py - 4), 0.5) | c.line((px - 4, py + 4), (px + 4, py + 3), 0.5)), (90, 56, 50))
    yard = c.rrect(-43, -105, 86, 5.6, 2.6)
    wood(c, yard, (124, 80, 42), 7)
    c.relief(yard, 0.9, 0.8)
    for lx in range(-36, 40, 9):  # Lashings.
        if abs(lx) > 5:
            c.shade(c.rrect(lx - 1, -105.6, 2, 7, 0.8), (214, 178, 116), k=0.4)
    c.paint(c.line((-5.4, -106), (5.4, -98), 1.6) | c.line((5.4, -106), (-5.4, -98), 1.6), rope)
    save(c, GROUP, "shipMast", "blackknight/ship_mast.png", outline=INK)


def ship_railing():
    c = Canvas(168, 20)
    for k in range(7):
        x = k * 24
        if k == 3:  # Snapped off.
            stub = c.poly([(x - 0.4, 20), (x - 0.4, 13), (x + 1, 10), (x + 2, 14), (x + 3.4, 11.4), (x + 4.6, 20)])
            c.shade(stub, (132, 82, 40), k=0.8)
            c.paint(c.poly([(x + 0.6, 13), (x + 1, 10.4), (x + 2, 14.2)]), (232, 188, 120))
            continue
        for y0, half in ((5, 1.4), (8, 2.4), (11, 2.6), (14, 1.8), (16, 2.6)):  # A turned baluster.
            c.shade(c.rrect(x + 2 - half, y0, half * 2, 4, 1.2), (128, 78, 38), k=0.7)
    beam = c.rect(-1, 1.4, 170, 4.8)
    wood(c, beam, (154, 102, 52), 21, wrap=True)
    c.tint(c.rect(0, 1.4, 168, 1.2), (255, 224, 160), 0.6)
    c.tint(c.rect(0, 4.6, 168, 1.6), (40, 10, 30), 0.55)
    save(c, GROUP, "shipRailing", "blackknight/ship_railing.png", trim=False, outline=None)


def ship_deck():
    c = Canvas(120, 74)
    rng = random.Random(11)
    x, y = c.grid()
    for row in range(7):
        y0 = row * 11
        off = (row % 2) * 30 + (row % 3) * 6
        for j in range(2):  # Two boards per row, each its own shade.
            x0 = (off + j * 60) % 120
            board = c.rect(x0, y0, 60, 11) | c.rect(x0 - 120, y0, 60, 11)
            base = mix(mix((190, 134, 78), (96, 50, 26), row / 6), (60, 30, 30) if rng.random() < 0.5 else (226, 176, 110), rng.uniform(0, 0.22))
            wood(c, board, base, 30 + row * 2 + j, wrap=True)
            if rng.random() < 0.6:  # A knot, grain curling around it.
                kx, ky = (x0 + rng.uniform(14, 46)) % 120, y0 + rng.uniform(3.6, 6.4)
                for r, t in ((3.6, 0.3), (2.4, 0.5), (1.2, 0.8)):
                    c.tint(board & c.ellipse(kx, ky, r * 1.6, r * 0.7), shadow(base, 0.8), t)
            c.tint(board & c.rect(0, y0, 120, 1.1), highlight(base, 0.7), 0.6)
            c.tint(board & c.rect(0, y0 + 8.6, 120, 1.6), shadow(base, 0.8), 0.45)
            for xx in (x0, x0 + 60):
                xx %= 120
                c.paint(c.rect(xx, y0, 1, 10.4), shadow(base, 0.86))
                c.tint(c.rect(xx + 1, y0, 0.8, 10), highlight(base, 0.6), 0.5)
                for ny in (3, 7.4):
                    c.paint(c.circle((xx + 3) % 120, y0 + ny, 0.85), (50, 36, 50))
                    c.paint(c.circle((xx + 2.7) % 120, y0 + ny - 0.3, 0.35), (196, 180, 190))
        c.paint(c.rect(0, y0 + 10.2, 120, 0.9), (30, 10, 22))
    c.tint(c.everything(), (30, 60, 110), np.clip(field(c, 47, 16, 3, 2, True) - 0.16, 0, 1) * 0.45)  # Damp patches.
    c.tint(c.everything(), (24, 6, 40), np.clip((y - 40) / 34, 0, 1) * 0.22)
    save(c, GROUP, "shipDeck", "blackknight/ship_deck.png", dither=0.7, trim=False, opaque=True)


def ship_props():
    # Splintered hole in the deck.
    c = Canvas(70, 24, ax=35, ay=12)
    hole = c.poly([(-29, -2), (-20, -3), (-12, -7), (-3, -4), (6, -6), (16, -3), (27, -1), (18, 1), (10, 5), (2, 4), (-4, 9), (-11, 5), (-19, 6), (-22, 2)])
    c.paint(hole, (24, 6, 22))
    c.tint(hole & shift(~hole, 0, 9), (110, 60, 40), 0.7)  # The broken planks' thickness.
    for x in (-14, 2, 15):  # Ribs below deck.
        c.tint(hole & c.rect(x, -10, 3, 22), (96, 50, 40), 0.55)
    c.paint(c.polyline([(-29, -2), (-20, -3), (-12, -7), (-3, -4), (6, -6), (16, -3), (27, -1)], 0.8), (90, 48, 26))
    for a, b, r in (((-27, -1.6), (-33, -6), 1.3), ((25, -0.6), (32, 3), 1.2), ((6, -5), (10, -11), 1.3), ((-4, 8), (-7, 11.6), 1.2),
                    ((-12, -6), (-15, -11), 1.1), ((-20, 5), (-13, 0), 1.2), ((11, 5), (6, 0), 1.2), ((17, -2.6), (13, 1.4), 1.0)):
        c.shade(c.taper(a, b, r, 0.35), (224, 170, 98), k=0.5)
    save(c, GROUP, "shipHole", "blackknight/ship_hole.png", outline=None)

    c = Canvas(30, 34, ax=15, ay=32)
    barrel = c.poly([(-8.6, -28), (8.6, -28), (10.8, -21), (11.6, -14), (10.8, -7), (8.6, 0), (-8.6, 0), (-10.8, -7), (-11.6, -14), (-10.8, -21)])
    wood(c, barrel, (186, 108, 44), 51, up=True, strength=0.7)
    x, y = c.grid()
    bulge = 1 - 0.0011 * (y + 14) ** 2
    for u in (-8, -4.8, -1.6, 1.6, 4.8, 8):  # Staves follow the barrel's curve.
        c.tint(barrel & (np.abs(x - u * bulge) < 0.42), (60, 20, 20), 0.75)
    for y0 in (-26, -20, -10, -4):
        c.paint(barrel & c.rect(-12, y0, 24, 2.4), (120, 116, 140))
        c.tint(barrel & c.rect(-12, y0 + 1.7, 24, 1.2), (20, 10, 30), 0.6)
    c.relief(barrel, 2.4, 0.95)
    c.shade(c.ellipse(0, -28, 8.6, 2.2), (150, 92, 44), lo=(80, 40, 30), k=0.6)
    c.shade(c.circle(0, -15, 1.4), (70, 40, 30), k=0.4)
    save(c, GROUP, "shipBarrel", "blackknight/ship_barrel.png", outline=INK)

    c = Canvas(52, 30, ax=26, ay=28)
    carriage = c.poly([(-17, -3), (-17, -9), (-10, -9), (-10, -13), (12, -13), (16, -8), (16, -3)])
    wood(c, carriage, (158, 98, 46), 53)
    c.relief(carriage, 1.0, 0.85)
    iron = dict(hi=(176, 180, 214), lo=(16, 12, 28))
    c.shade(c.circle(-21, -16.6, 2.2), (62, 60, 82), k=0.7, **iron)
    c.shade(c.taper((-15, -16.4), (17, -14.6), 5.6, 4.0), (62, 60, 82), k=1.8, gloss=0.5, **iron)
    for x, r in ((-12, 5.9), (-3, 5.6), (6, 5.1)):  # Reinforcing rings.
        c.shade(c.rrect(x - 1.2, -15.8 - r, 2.4, r * 2, 1), (92, 90, 116), k=0.5, **iron)
    c.shade(c.ellipse(20, -14.4, 3.4, 5.8), (76, 74, 98), k=1.0, **iron)
    c.paint(c.ellipse(20.9, -14.4, 2.0, 3.8), (10, 6, 16))
    c.paint(c.line((-13, -22), (-10, -25), 0.8), (222, 190, 130))  # Fuse.
    for x in (-10, 9):
        c.shade(c.circle(x, -4.8, 5.2), (138, 82, 38), k=1.0)
        for a in range(4):
            v = (math.cos(a * math.pi / 4) * 4, math.sin(a * math.pi / 4) * 4)
            c.tint(c.line((x - v[0], -4.8 - v[1]), (x + v[0], -4.8 + v[1]), 0.5), (60, 24, 20), 0.7)
        c.shade(c.circle(x, -4.8, 1.8), (120, 118, 146), k=0.5)
    save(c, GROUP, "shipCannon", "blackknight/ship_cannon.png", outline=INK)

    c = Canvas(34, 32, ax=17, ay=30)
    crate = c.rect(-13, -24, 26, 24)
    wood(c, crate, (206, 154, 84), 55)
    for y0 in (-18, -12, -6):
        c.paint(crate & c.rect(-13, y0, 26, 0.8), (80, 40, 30))
    c.tint(crate & c.rect(-10, -21, 20, 2.4), (30, 8, 30), 0.45)
    brace = c.poly([(-10, -21), (-6.6, -21), (10, -4.6), (10, -3), (6.6, -3), (-10, -19.4)])
    for i, m in enumerate((brace, c.rect(-13, -24, 3.4, 24), c.rect(9.6, -24, 3.4, 24), c.rect(-13.6, -24.6, 27.2, 3.6), c.rect(-13.6, -3.4, 27.2, 3.6))):
        c.cast(m)
        wood(c, m, (164, 106, 54), 57 + i * 2, up=i in (1, 2))
        c.relief(m, 0.7, 0.8, cast=False)
    for x in (-11.4, 11.4):
        for y0 in (-22.8, -1.7):
            c.paint(c.circle(x, y0, 0.8), (50, 40, 60))
            c.paint(c.circle(x - 0.3, y0 - 0.3, 0.35), (220, 214, 230))
    save(c, GROUP, "shipCrate", "blackknight/ship_crate.png", outline=INK)

    c = Canvas(54, 74, ax=27, ay=72)
    post = c.poly([(-3.4, -34), (3.4, -34), (3, -6), (7, 0), (-7, 0), (-3, -6)])
    wood(c, post, (130, 78, 38), 61, up=True)
    c.relief(post, 1.2, 0.85)
    oak = (184, 106, 44)
    for i in range(8):  # Turned spokes ending in handles.
        a = i * math.pi / 4
        v = np.array([math.cos(a), math.sin(a)])
        o = np.array([0, -36])
        c.shade(c.taper(o + v * 2, o + v * 13, 1.0, 1.5), oak, k=0.6)
        c.shade(c.capsule(o + v * 17, o + v * 21.4, 1.6), (206, 130, 58), k=0.7)
        c.shade(c.capsule(o + v * 15, o + v * 17, 0.9), oak, k=0.4)
    ring = c.circle(0, -36, 16.4) & ~c.circle(0, -36, 12.2)
    c.shade(ring, oak, k=1.1)
    c.tint(c.circle(0, -36, 14.8) & ~c.circle(0, -36, 13.9), (255, 214, 110), 0.7)  # Brass inlay.
    for i in range(8):
        a = i * math.pi / 4 + math.pi / 8
        c.paint(c.line((math.cos(a) * 12.4, -36 + math.sin(a) * 12.4), (math.cos(a) * 16.2, -36 + math.sin(a) * 16.2), 0.6), (90, 40, 24))
    c.shade(c.circle(0, -36, 4.6), (156, 88, 38), k=1.0)
    c.shade(c.circle(0, -36, 2.4), (246, 200, 60), k=0.8, gloss=0.6)
    save(c, GROUP, "shipWheel", "blackknight/ship_wheel.png", outline=INK)

    c = Canvas(20, 70, ax=10, ay=66)
    c.shade(c.rect(-1.5, -50, 3, 50), (74, 70, 96), k=0.6)
    c.shade(c.poly([(-4, 0), (4, 0), (1.6, -4), (-1.6, -4)]), (74, 70, 96), k=0.6)
    c.shade(c.rrect(-2.4, -30, 4.8, 2, 0.8), (110, 106, 136), k=0.4)
    glass = c.rrect(-4.4, -63, 8.8, 11.4, 1.6)
    c.gradient(glass, (255, 226, 110), (246, 140, 30), -63, -51)
    c.paint(c.ellipse(0, -56, 2.7, 4), (255, 246, 160))
    c.paint(c.ellipse(0, -55, 1.3, 2.6), (255, 255, 246))
    for x in (-4.6, -0.3, 3.8):  # Cage bars.
        c.paint(c.rect(x, -63, 0.8, 11.4), (60, 44, 60))
    c.shade(c.poly([(-5.4, -62), (5.4, -62), (2, -65.4), (-2, -65.4)]) | c.rrect(-5.2, -52.4, 10.4, 2.6, 0.8), (90, 84, 112), k=0.6)
    save(c, GROUP, "shipLantern", "blackknight/ship_lantern.png", outline=INK)


# ---- City street ----------------------------------------------------------------
def city_sky():
    c = Canvas(400, 134)
    rng = random.Random(17)
    x, y = c.grid()
    c.ramp(c.everything(), y, [(0, (30, 4, 74)), (36, (98, 24, 104)), (70, (206, 78, 92)), (104, (255, 156, 84)), (134, (255, 206, 120))])
    for _ in range(46):
        sx, sy = rng.uniform(0, 400), rng.uniform(0, 40)
        c.paint(c.circle(sx, sy, rng.uniform(0.3, 0.55)), (255, 236, 230), alpha=rng.uniform(0.3, 0.9))
    c.glow(60, 28, 40, (255, 196, 190), 0.55)
    moon = c.circle(60, 28, 11)
    c.paint(moon, (255, 236, 206))
    for dx, dy, r in ((-4, -3, 2.6), (4, 3, 3), (3, -6, 1.6), (-3, 5, 1.5)):
        c.tint(moon & c.circle(60 + dx, 28 + dy, r), (196, 140, 150), 0.6)
    c.sphere(moon, 60, 28, 11, dark=(110, 40, 110), strength=0.5, ambient=0.4)
    n = field(c, 71, 9, 5, 6, True)  # Smog lit from below by the sunset.
    under = np.roll(n, -2 * S, 0)
    cover = np.clip((n + np.exp(-((y - 50) / 26) ** 2) * 0.45 - 0.32) * 3, 0, 1)
    c.tint(c.everything(), (110, 34, 100), cover * 0.75)
    c.tint(c.everything(), (255, 150, 100), cover * np.clip((n - under) * 3, 0, 1) * 0.9)

    def skyline(tone, edge, lo, hi, widths, base, lit, near):
        """A row of towers that ends exactly where the panorama wraps."""
        x0 = 0
        while x0 < 400:
            w, h = rng.randint(*widths), rng.randint(lo, hi)
            if 400 - x0 - w < widths[0]:
                w = 400 - x0
            top = base - h
            body = c.rect(x0, top, w, 140 - top)
            kind = rng.random()
            if kind < 0.3:  # Setback crown.
                body |= c.rect(x0 + w * 0.2, top - 6, w * 0.6, 7)
            elif kind < 0.45 and near:  # Water tower.
                tx = x0 + w * 0.5
                for lx in (-4, 3):
                    c.paint(c.line((tx + lx * 1.2, top), (tx + lx, top - 5), 0.9), tone)
                c.paint(c.rect(tx - 5, top - 13, 10, 8) | c.poly([(tx - 6, top - 13), (tx + 6, top - 13), (tx, top - 18)]), tone)
                c.tint(c.rect(tx - 5, top - 13, 2, 8), edge, 0.6)
            elif kind < 0.65:  # Antenna.
                c.paint(c.rect(x0 + w * 0.6, top - 13, 0.9, 13) | c.rect(x0 + w * 0.6 - 2, top - 9, 5, 0.7), tone)
                c.paint(c.circle(x0 + w * 0.6 + 0.4, top - 13, 1.1), (255, 70, 60))
            c.paint(body, tone)
            c.tint(body & c.rect(x0, top - 6, 1.4, 150), edge, 0.65)
            c.tint(body & c.rect(x0 + w * 0.72, top - 6, w * 0.28 + 1, 150), (20, 0, 40), 0.4)
            c.tint(body & c.rect(x0, top, w, 1.2), edge, 0.5)
            sx, sy = (5, 6) if near else (3, 4)
            for wy in range(top + 4, 130, sy):
                for wx in range(int(x0) + 4, int(x0 + w) - 4, sx):
                    q = rng.random()
                    if q < lit:
                        c.paint(c.rect(wx, wy, 2.4 if near else 1, 3 if near else 1.4), (255, 220, 110) if rng.random() < 0.8 else (255, 150, 80))
                    elif near:
                        c.paint(c.rect(wx, wy, 2.4, 3), shadow(tone, 0.5) if q < 0.8 else lighter(tone, 0.12))
            x0 += w
    skyline((176, 70, 104), (255, 170, 120), 34, 78, (12, 22), 126, 0.1, False)
    c.tint(c.everything(), (255, 150, 96), np.clip((y - 74) / 60, 0, 1) * 0.55)
    skyline((84, 26, 84), (236, 110, 110), 18, 64, (22, 40), 130, 0.2, True)
    c.tint(c.everything(), (226, 96, 90), np.clip((y - 108) / 26, 0, 1) * 0.4)
    save(c, GROUP, "citySky", "blackknight/city_sky.png", dither=True, trim=False, opaque=True)


def brick_wall(c, m, base, rng, x0, y0, w, h, brick=True, seed=1):
    grime, soot = field(c, seed, 18, 4), field(c, seed + 1, 12, 3, 0.18)
    if brick:
        c.paint(m, shadow(base, 0.55))  # Mortar.
        for row, y in enumerate(np.arange(y0, y0 + h, 4)):
            off = 4 if row % 2 else 0
            for x in np.arange(x0 - off, x0 + w, 8):
                tone = mix(base, shadow(base, 0.5) if rng.random() < 0.5 else highlight(base, 0.4), rng.uniform(0, 0.5))
                c.paint(m & c.rect(x + 0.4, y + 0.4, 7.2, 3.2), tone)
                c.tint(m & c.rect(x + 0.4, y + 0.4, 7.2, 0.8), highlight(base, 0.8), 0.4)
        for _ in range(5):  # Newer bricks and holes where some fell out.
            bx, by = x0 + 8 * rng.randrange(int(w // 8)), y0 + 8 * rng.randrange(int(h // 8))
            c.paint(m & c.rect(bx + 0.4, by + 0.4, 7.2, 3.2), (40, 14, 26) if rng.random() < 0.5 else highlight(base, 0.45))
    else:
        c.paint(m, base)
        c.tint(m, highlight(base, 0.5), np.clip(field(c, seed + 2, 5, 3) - 0.1, 0, 1) * 0.5)
        for yy in range(int(y0) + 18, int(y0 + h), 18):  # Poured concrete panels.
            c.paint(m & c.rect(x0, yy, w, 0.9), shadow(base, 0.55))
            c.tint(m & c.rect(x0, yy + 0.9, w, 0.8), highlight(base, 0.7), 0.5)
        for xx in range(int(x0) + 44, int(x0 + w) - 10, 44):
            c.paint(m & c.rect(xx, y0, 0.9, h), shadow(base, 0.45))
    x, y = c.grid()
    c.tint(m, (34, 8, 34), np.clip(grime - 0.05, 0, 1) * 0.55)
    c.tint(m, (30, 6, 30), np.clip(soot - 0.05, 0, 1) * np.clip(1 - (y - y0) / (h * 0.75), 0, 1) * 0.8)  # Streaks from the roof.
    c.tint(m, (255, 180, 120), np.clip(1 - (y - y0) / 26, 0, 1) * 0.16)  # Last light on top.
    c.tint(m, (20, 4, 44), np.clip((y + 34) / 34, 0, 1) * 0.35)
    c.tint(m, (20, 4, 44), np.clip((x - x0 - w * 0.86) / (w * 0.14), 0, 1) * 0.4)


def window(c, x, y, w, h, kind, rng):
    stone = (176, 160, 156)
    pane = c.rect(x, y, w, h)
    c.shade(c.rect(x - 2, y - 2, w + 4, h + 4), (92, 74, 84), k=0.6)
    c.shade(c.rect(x - 3, y - 4.4, w + 6, 3), stone, k=0.6)  # Lintel.
    sash = (124, 104, 104)

    def streaks(a):
        c.tint(pane & c.poly([(x + 2, y + h), (x + 6, y + h), (x + w, y + 5), (x + w, y)]), (190, 220, 255), a)
        c.tint(pane & c.poly([(x, y + 9), (x + 8, y), (x + 10, y), (x, y + 12)]), (190, 220, 255), a)

    def bars(cross=True):
        c.paint(c.rect(x, y + h / 2 - 0.6, w, 1.3), sash)
        if cross:
            c.paint(c.rect(x + w / 2 - 0.5, y, 1, h), sash)

    if kind in (0, 1):  # Dark, whole, reflecting the sunset.
        c.gradient(pane, (120, 70, 130), (18, 18, 62), y, y + h)
        streaks(0.4)
        bars(kind == 0)
    elif kind in (2, 3):  # Smashed, shards left in the frame.
        c.paint(pane, (10, 4, 18))
        glass = (96, 130, 186)
        for pts in ([(x, y), (x + w * 0.65, y), (x + w * 0.3, y + h * 0.18), (x + w * 0.24, y + h * 0.36), (x, y + h * 0.55)],
                    [(x + w, y + h), (x + w * 0.35, y + h), (x + w * 0.56, y + h * 0.82), (x + w * 0.7, y + h * 0.86), (x + w, y + h * 0.3)]):
            c.gradient(c.poly(pts), (164, 190, 232), glass, y, y + h)
            c.paint(c.polyline(pts[1:], 0.6), (236, 246, 255))
    elif kind == 4:  # Boarded up.
        c.paint(pane, (14, 6, 16))
        for i, (a, b) in enumerate((((x - 1.6, y + 3), (x + w + 1.6, y + h - 4)), ((x - 1.6, y + h - 3), (x + w + 1.6, y + 4)), ((x - 1.6, y + h / 2), (x + w + 1.6, y + h / 2 - 1)))):
            c.shade(c.line(a, b, 3.8), ((184, 132, 76), (160, 108, 60), (204, 154, 94))[i], k=0.7)
            for q in (a, b):
                c.paint(c.circle(q[0] + (1.6 if q is a else -1.6), q[1], 0.55), (44, 30, 44))
    elif kind == 5:  # Cracked like a spider web.
        c.gradient(pane, (110, 80, 140), (24, 24, 70), y, y + h)
        streaks(0.25)
        cx, cy = x + w * 0.38, y + h * 0.38
        for tx, ty in ((x, y + h), (x + w, y + h * 0.5), (x + w * 0.5, y), (x, y + 2), (x + w, y + h), (x + w * 0.45, y + h), (x + w, y + 2)):
            c.paint(pane & c.line((cx, cy), (tx, ty), 0.55), (216, 224, 250))
        for r in (2.6, 5):
            c.paint(pane & c.circle(cx, cy, r) & ~c.circle(cx, cy, r - 0.6), (200, 210, 244))
    elif kind == 6:  # Someone's still home.
        c.gradient(pane, (255, 244, 160), (255, 176, 70), y, y + h)
        c.glow(x + w / 2, y + h / 2, w * 0.95, (255, 200, 90), 0.4)
        for side in (0, 1):
            cx = x if side == 0 else x + w
            d = 1 if side == 0 else -1
            c.shade(pane & c.rect(min(cx, cx + d * w * 0.27), y, w * 0.27, h), (206, 84, 66), k=0.5)
            c.paint(pane & c.rect(cx + d * w * 0.13 - 0.3, y, 0.7, h), (140, 40, 50))
        c.paint(c.circle(x + w * 0.56, y + h * 0.62, 2.1) | c.ellipse(x + w * 0.56, y + h * 0.98, 3.6, 4.6) & pane, (90, 34, 50))  # Silhouette.
        c.paint(c.rect(x, y + h / 2 - 0.5, w, 1), (150, 84, 60))
    else:  # Empty frame, the glass long gone.
        c.gradient(pane, (6, 2, 14), (34, 12, 38), y, y + h)
        bars()
    c.tint(pane & c.rect(x, y, w, 1.8), (10, 0, 20), 0.5)  # The frame's shadow.
    c.shade(c.rect(x - 3.4, y + h + 1.4, w + 6.8, 2.6), stone, k=0.6)  # Sill.


def building(name, w, h, wall, brick, seed, tag=None, brock=False):
    rng = random.Random(seed)
    c = Canvas(w + 6, h + 8, ax=3, ay=h + 8)
    top = -h
    m = c.rect(0, top, w, h)
    brick_wall(c, m, wall, rng, 0, top, w, h, brick, seed=seed * 5)
    # Crumbling cornice with a chunk missing.
    trim = mix(wall, (176, 150, 140), 0.55)
    gap = rng.uniform(20, w - 40)
    c.paint(m & c.poly([(gap - 2, top), (gap + 16, top), (gap + 12, top + 5), (gap + 8, top + 11), (gap + 5, top + 6)]), (34, 12, 28))
    for x0, x1 in ((-2.6, gap), (gap + 14, w + 2.6)):
        for x in np.arange(x0 + 3, x1 - 3, 7):  # Brackets under the ledge.
            c.shade(c.rect(x, top + 1, 3, 3.6), shadow(trim, 0.25), k=0.4)
        c.shade(c.rect(x0, top - 4.4, x1 - x0, 5.6), trim, k=0.9)
        c.tint(c.rect(x0, top - 4.4, x1 - x0, 1), (255, 206, 160), 0.6)
        c.tint(c.rect(x0, top - 1.6, x1 - x0, 0.6), (30, 8, 30), 0.6)
    # Windows above the ground floor.
    cols = int((w - 12) // 26)
    x0 = (w - (cols * 26 - 10)) / 2
    r = 0
    while top + 12 + r * 30 + 20 < -34:
        for col in range(cols):
            kind = rng.randrange(8)
            wx, wy = x0 + col * 26, top + 12 + r * 30
            window(c, wx, wy, 16, 20, kind, rng)
            if kind in (0, 1, 7) and rng.random() < 0.3:  # Rusty AC unit.
                c.shade(c.rrect(wx + 1.6, wy + 14.6, 12.8, 8.4, 1), (190, 180, 170), k=0.7)
                for k in range(4):
                    c.paint(c.rect(wx + 3, wy + 16.4 + k * 1.5, 7, 0.7), (84, 70, 84))
                c.tint(m & c.taper((wx + 4, wy + 24), (wx + 4.4, wy + 32), 1.3, 0.4), (150, 66, 20), 0.75)
        r += 1
    # A long crack.
    cx, cy = rng.uniform(w * 0.2, w * 0.8), top + 8
    pts = [(cx, cy)]
    for i in range(6):
        cx += rng.uniform(-4, 4); cy += rng.uniform(6, 11)
        pts.append((cx, cy))
    c.tint(m & c.polyline([(p[0] + 0.9, p[1]) for p in pts], 0.8), (255, 210, 170), 0.35)
    c.paint(c.polyline(pts, 0.9), (30, 10, 24))
    # Rusty fire escape.
    if seed % 2:
        fx = w - 24
        y = top + 34
        rust = (156, 68, 44)
        while y < -40:
            c.tint(m & c.rect(fx - 3, y + 2, 26, 4), (16, 0, 24), 0.45)
            for k in range(8):  # Stairs down to the next landing.
                t = k / 7
                c.paint(c.rect(fx + 15 * t - 1, y + 3 + 25 * t, 3.4, 0.9), shadow(rust, 0.2))
            for d in (0, 3.4):
                c.paint(c.line((fx + d - 1, y + 2), (fx + 15 + d - 1, y + 28), 0.8), rust)
            c.shade(c.rect(fx - 4, y, 26, 2.2), rust, k=0.4)
            for xx in range(int(fx - 4), int(fx + 22), 3):
                c.paint(c.rect(xx, y - 8, 0.8, 8), shadow(rust, 0.25))
            c.shade(c.rect(fx - 4.4, y - 8.6, 26.8, 1.4), highlight(rust, 0.15), k=0.3)
            y += 30
    # Torn posters.
    for i in range(2):
        px, py = rng.uniform(4, w - 20), rng.uniform(-30, -24)
        poster = c.poly([(px, py - 10), (px + 12, py - 11), (px + 13, py), (px + 9, py - 1), (px + 6, py + 2), (px, py)])
        c.shade(poster, (244, 226, 180) if i else (120, 200, 210), k=0.5)
        c.paint(poster & c.rect(px + 1.6, py - 8.4, 9, 2.4), (220, 50, 60))
        c.paint(poster & c.circle(px + 6, py - 3, 2.2), (60, 40, 80))
        c.paint(c.poly([(px + 12, py - 11), (px + 8.6, py - 10.6), (px + 11.4, py - 7.6)]), (255, 250, 230))
    # Ground floor: a dented roll-down shutter with graffiti, and a door.
    sx = w / 2 - 22
    c.shade(c.rect(sx - 3, -34, 50, 34), (112, 96, 104), k=0.8)
    c.shade(c.rrect(sx - 1, -33, 46, 4.6, 1), (150, 140, 150), k=0.7)
    shutter = c.rect(sx, -28.4, 44, 28.4)
    c.gradient(shutter, (190, 184, 200), (122, 112, 136), -30, 0)
    for y in np.arange(-28.4, 0, 3):
        c.tint(c.rect(sx, y, 44, 0.9), (244, 240, 255), 0.6)
        c.tint(c.rect(sx, y + 2.1, 44, 0.9), (40, 24, 60), 0.7)
    c.tint(shutter & c.rect(sx, -28.4, 44, 3), (20, 4, 40), 0.55)
    c.tint(shutter & c.circle(sx + 32, -9, 4.6), (40, 24, 60), 0.4)  # Dent.
    c.tint(shutter & c.circle(sx + 33, -8, 3.2), (240, 236, 250), 0.4)
    paint_c = [(255, 70, 180), (70, 220, 255), (150, 255, 70), (255, 220, 40)]
    tagc = paint_c[seed % 4]
    pts = [(sx + 5, -10)]
    for i in range(6):
        pts.append((sx + 9 + i * 6, -18 + (i % 2) * 10 + rng.uniform(-2, 2)))
    c.paint(c.polyline(pts, 4.4), (40, 10, 50))
    c.paint(c.polyline(pts, 2.9), tagc)
    c.paint(c.polyline([(p[0] - 0.4, p[1] - 0.6) for p in pts], 0.9), lighter(tagc, 0.7))
    for i in (1, 3, 5):  # Paint runs.
        c.paint(c.taper(pts[i + 1] if i < 5 else pts[5], (pts[min(i + 1, 5)][0], pts[min(i + 1, 5)][1] + 5), 0.7, 0.4), tagc)
    if tag:
        tx = w * 0.79
        c.paint(c.text(tag, tx + 1.2, -38.8, 17), (40, 0, 16))
        c.paint(c.text(tag, tx, -40, 17), (246, 34, 40))
        c.paint(c.text(tag, tx, -40, 17) & c.rect(tx - 40, -48, 80, 4.6), (255, 130, 90))
        for dx in (-12, -1, 9):
            c.paint(c.taper((tx + dx, -36), (tx + dx, -36 + rng.uniform(5, 9)), 0.8, 0.5), (230, 24, 34))  # Drips.
    dx = 8 if sx > 30 else w - 22
    c.shade(c.rect(dx - 1.6, -28, 17.2, 28), (110, 90, 92), k=0.6)
    door = c.rect(dx, -26, 14, 26)
    wood(c, door, (112, 60, 44), seed * 7, up=True)
    for py, ph in ((-24, 9), (-12.6, 10)):
        for px in (dx + 1.8, dx + 7.8):
            c.shade(c.rect(px, py, 4.4, ph), (136, 76, 52), k=0.5)
    c.shade(c.circle(dx + 12, -13.4, 1.1), (250, 206, 60), k=0.4)
    c.shade(c.rect(dx - 2.6, -2, 19.2, 2), (164, 152, 150), k=0.5)  # Step.
    save(c, GROUP, name, f"blackknight/{name}.png", outline=None, trim=False)


CITY_BUILDINGS = [
    # name, width, height, wall color, brick?
    ("cityBuilding0", 140, 106, (150, 74, 40), True),
    ("cityBuilding1", 150, 86, (110, 70, 70), True),
    ("cityBuilding2", 130, 116, (132, 118, 142), False),
    ("cityBuilding3", 140, 94, (125, 60, 50), True),
    ("cityBuilding4", 150, 108, (170, 140, 90), True),
    ("cityBuilding5", 140, 76, (110, 124, 112), False),
]


def city_street():
    c = Canvas(300, 74)
    rng = random.Random(23)
    x, y = c.grid()
    walk = c.rect(0, 0, 300, 12)
    c.gradient(walk, (150, 138, 150), (196, 184, 180), 0, 12)
    c.tint(walk, (90, 72, 100), np.clip(field(c, 81, 8, 4, 2, True), 0, 1) * 0.55)
    for sx in range(0, 300, 25):  # Paving slabs.
        c.paint(c.rect(sx, 0, 0.9, 12), (92, 78, 100))
        c.tint(c.rect(sx + 0.9, 0, 0.8, 12), (255, 240, 226), 0.5)
    for _ in range(6):  # Cracks and weeds in the sidewalk.
        sx = rng.uniform(5, 290)
        c.paint(c.polyline([(sx, 0), (sx + 3, 4), (sx + 1, 8), (sx + 5, 12)], 0.7), (76, 60, 84))
    for _ in range(6):
        sx = rng.uniform(5, 290)
        for k in range(5):
            c.paint(c.taper((sx + k * 0.6, 12.4), (sx + (k - 2) * 1.9, 12 - rng.uniform(3, 6)), 0.7, 0.3), rng.choice([(70, 150, 40), (130, 190, 60), (30, 96, 36)]))
    for sx in (66, 214):  # Litter.
        c.shade(c.poly([(sx, 6), (sx + 5, 4.6), (sx + 6, 8), (sx + 1.4, 9)]), (244, 236, 214), k=0.4)
    c.shade(c.rect(-2, 11.6, 304, 4), (196, 186, 190), k=0.8, cast=False)  # Curb.
    for sx in range(0, 300, 50):
        c.paint(c.rect(sx, 11.6, 0.8, 4), (92, 78, 100))
    road = c.rect(0, 15.6, 300, 59)
    c.gradient(road, (86, 84, 104), (64, 62, 80), 15, 74)
    c.tint(road, (28, 18, 60), np.clip(1 - (y - 15.6) / 4, 0, 1) * 0.6)  # Gutter.
    c.tint(road, (36, 36, 72), np.clip(field(c, 83, 14, 4, 3.5, True), 0, 1) * 0.4)
    c.tint(road, (146, 146, 170), np.clip(field(c, 85, 1.5, 2, 1, True) - 0.62, 0, 1) * 1.2)  # Gravel in the tar.
    c.tint(road, (16, 8, 30), np.clip(field(c, 86, 1.5, 2, 1, True) - 0.62, 0, 1) * 1.2)
    for _ in range(4):  # Patched asphalt.
        px, py = rng.uniform(4, 268), rng.uniform(22, 62)
        pw, ph = rng.uniform(14, 28), rng.uniform(5, 9)
        c.tint(c.rrect(px, py, pw, ph, 1), (24, 16, 36), 0.55)
        c.tint(c.rrect(px, py, pw, 0.8, 0.3), (160, 150, 166), 0.5)
    for sx in (0, 50, 150, 200):  # Faded center line: two dashes, then a gap.
        dash = c.rect(sx + 4, 59.4, 22, 3.6)
        c.tint(dash, (240, 206, 90), np.clip(0.95 - np.clip(field(c, 88, 3, 3, 1.5, True) + 0.1, 0, 1) * 1.2, 0, 1))
    for sx in (40, 180):
        pts = [(sx, 18)]
        for i in range(6):
            pts.append((pts[-1][0] + rng.uniform(6, 10), pts[-1][1] + (6 if i % 2 == 0 else -2.6)))
        c.tint(c.polyline([(p[0], p[1] + 0.9) for p in pts], 0.7), (150, 140, 156), 0.6)
        c.paint(c.polyline(pts, 0.9), (16, 8, 24))
        c.paint(c.polyline([pts[2], (pts[2][0] - 5, pts[2][1] + 7), (pts[2][0] - 3, pts[2][1] + 12)], 0.7), (16, 8, 24))
    puddle = c.ellipse(112, 44, 17, 4) | c.ellipse(124, 46, 11, 3)  # A puddle holding the evening sky.
    c.tint(shift(puddle, 0, -2), (18, 10, 32), 0.6)
    c.gradient(puddle, (44, 40, 96), (110, 124, 200), 40, 50)
    c.tint(puddle & (np.sin(y * 3.4 + field(c, 89, 5, 2, 3, True) * 2) > 0.8), (220, 226, 255), 0.7)
    c.shade(c.ellipse(240, 42, 13, 4.6), (74, 66, 86), k=0.4)  # Manhole.
    man = c.ellipse(240, 42, 11.6, 3.8)
    c.shade(man, (126, 116, 138), k=0.7)
    for sx in range(231, 251, 3):
        c.paint(man & c.rect(sx, 38, 1.1, 8), (56, 46, 70))
    c.paint(man & c.rect(228, 41.6, 26, 0.9), (56, 46, 70))
    save(c, GROUP, "cityStreet", "blackknight/city_street.png", dither=0.45, trim=False, opaque=True)


def flame(c, x, y, w, h, sway, tongue):
    """One tongue of fire: red outside, white-hot at its root."""
    for color, k, hh in (((236, 60, 14), 1.0, 1.0), ((255, 134, 16), 0.76, 0.82), ((255, 214, 50), 0.5, 0.62), ((255, 255, 206), 0.26, 0.38)):
        pts = []
        for t in np.linspace(0, 1, 9):
            half = w * k * math.sin(math.pi * min(1, 0.32 + 0.68 * t)) ** 0.9
            cx = x + sway * t * t + math.sin(t * 5 + tongue) * w * 0.22 * t
            pts.append((cx, y - h * hh * t, half))
        c.paint(c.poly([(px - q, py) for px, py, q in pts] + [(px + q, py) for px, py, q in reversed(pts)]), color)


def city_props():
    c = Canvas(48, 14, ax=24, ay=7)
    rim = c.poly([(-20, 0), (-15, -4), (-6, -5.4), (4, -6), (13, -4.6), (20, -0.6), (15, 3.6), (6, 5.6), (-5, 5.8), (-14, 4)])
    c.shade(rim, (128, 116, 134), k=0.6)
    hole = c.poly([(-17, 0), (-12, -3.2), (-4, -4), (5, -4.6), (12, -3.2), (16.6, -0.2), (12, 2.8), (4, 4.4), (-5, 4.4), (-12, 2.8)])
    c.gradient(hole, (12, 4, 20), (52, 40, 64), -5, 5)
    c.gradient(hole & c.ellipse(0, 1.8, 11, 2.2), (120, 70, 130), (90, 110, 190), 0, 4)  # Rainwater.
    c.paint(hole & c.rect(-6, 1.2, 7, 0.7), (230, 220, 255))
    for x, y in ((-21, 3), (18, 4), (21, -3)):
        c.shade(c.circle(x, y, 1.3), (128, 116, 134), k=0.4)
    save(c, GROUP, "cityPothole", "blackknight/city_pothole.png", outline=None)

    c = Canvas(44, 40, ax=20, ay=36)
    bag = c.ellipse(15, -4.6, 7, 5.4) | c.poly([(12, -8), (13, -12), (15, -10.4), (17.4, -12.4), (18, -8)])
    c.shade(bag, (52, 46, 70), hi=(176, 174, 214), lo=(12, 6, 22), k=1.6, gloss=0.4)
    for a, b in (((13, -8), (11, -3)), ((16, -8), (18, -3)), ((15, -8), (15, -5))):
        c.tint(bag & c.line(a, b, 0.7), (150, 146, 190), 0.6)
    c.shade(c.poly([(-18, -0.6), (-17, -4), (-12, -3.4), (-12, 0)]), (244, 240, 210), k=0.5)
    c.paint(c.rect(-17, -2.4, 4, 0.8), (220, 60, 60))
    can = c.poly([(-10.6, -24), (10.6, -24), (9, 0), (-9, 0)])
    c.shade(can, (158, 156, 178), hi=(246, 246, 255), lo=(48, 40, 68), k=2.4)
    for x in (-6.4, -3.2, 0, 3.2, 6.4):  # Fluted steel.
        c.tint(can & c.line((x * 1.12, -22), (x * 0.95, -2), 0.9), (52, 44, 74), 0.55)
        c.tint(can & c.line((x * 1.12 + 1, -22), (x * 0.95 + 1, -2), 0.6), (255, 255, 255), 0.4)
    for y in (-24.4, -13, -2.4):
        c.shade(c.rrect(-10.8 + (y + 24) * 0.07, y, 21.6 - (y + 24) * 0.14, 2.2, 0.9), (176, 174, 198), k=0.5)
    c.tint(can & c.circle(4.4, -17, 3.4), (50, 40, 70), 0.45)  # Dent and rust.
    c.tint(can & c.ellipse(-6, -4, 3, 3), (170, 80, 30), 0.6)
    lid = c.taper((-13, -26), (10, -31.4), 1.7, 2.1)
    c.shade(lid, (190, 188, 212), k=0.8)
    c.shade(c.capsule((-3, -30.6), (1, -31.6), 1.2), (120, 116, 140), k=0.4)
    save(c, GROUP, "cityTrashCan", "blackknight/city_trashcan.png", outline=INK)

    for frame in range(3):
        c = Canvas(30, 52, ax=15, ay=50)
        r2 = random.Random(31 + frame)
        for i in (-1, 1, 0):
            flame(c, i * 5, -20, 4.4 if i else 5.6, (15 if i else 21) + r2.uniform(0, 5), r2.uniform(-3, 3), frame * 2.1 + i)
        for k in range(3):  # Sparks.
            c.paint(c.circle(r2.uniform(-8, 8), r2.uniform(-45, -36), 0.8), (255, 210, 80))
        barrel = c.rrect(-10, -24, 20, 24, 2)
        c.shade(barrel, (178, 88, 40), hi=(255, 186, 110), lo=(70, 22, 26), k=2.4)
        c.tint(barrel, (84, 30, 24), np.clip(field(c, 91, 5, 4), 0, 1) * 0.7)
        for y in (-17.6, -8):
            c.shade(c.rrect(-10.7, y, 21.4, 2.2, 1), (166, 78, 36), k=0.5)
        for hx, hy, r in ((-4, -12.6, 1.6), (3.6, -13, 1.8), (-0.4, -4, 1.5), (6.6, -4.4, 1.2)):  # Holes glowing from within.
            c.paint(c.circle(hx, hy, r + 0.5), (70, 20, 20))
            c.paint(c.circle(hx, hy, r), (255, 150, 30))
            c.paint(c.circle(hx, hy + 0.3, r * 0.55), (255, 240, 130))
        c.paint(c.ellipse(0, -23.6, 10, 1.6), (255, 176, 50))
        c.paint(c.ellipse(0, -23.4, 7, 0.9), (255, 250, 180))
        save(c, GROUP, f"cityFireBarrel{frame}", f"blackknight/city_firebarrel_{frame}.png", outline=INK)

    iron = dict(hi=(170, 170, 204), lo=(16, 10, 28))

    def post(c):
        c.shade(c.taper((0, -1), (0, -82), 1.8, 1.3), (70, 64, 90), k=0.7, **iron)
        c.shade(c.poly([(-4, 0), (4, 0), (2.6, -7), (-2.6, -7)]), (76, 70, 96), k=0.6, **iron)
        for y in (-9, -40, -78):
            c.shade(c.rrect(-2.6, y, 5.2, 2, 0.8), (96, 90, 118), k=0.4, **iron)

    for lit in (True, False):
        c = Canvas(36, 90, ax=6, ay=86)
        post(c)
        c.shade(c.polyline([(0, -81), (2, -84), (7, -86.4), (14, -86)], 2.2), (70, 64, 90), k=0.6, **iron)
        c.shade(c.poly([(8, -84), (10, -88), (20, -88), (23, -83), (21, -81.6), (9, -81.6)]), (92, 86, 114), k=0.8, **iron)
        c.paint(c.ellipse(15.4, -81.4, 5.6, 1.9), (255, 220, 110) if lit else (110, 104, 110))
        c.paint(c.ellipse(15.4, -81.5, 3.6, 1.1), (255, 255, 230) if lit else (150, 146, 150))
        save(c, GROUP, "cityLamp" + ("On" if lit else "Off"), f"blackknight/city_lamp_{'on' if lit else 'off'}.png", outline=INK)
    c = Canvas(40, 90, ax=26, ay=86)
    post(c)
    c.shade(c.polyline([(0, -82), (-5, -80), (-10, -75), (-14, -68)], 2.2), (70, 64, 90), k=0.6, **iron)
    c.shade(c.poly([(-18, -71), (-9, -67), (-11, -60), (-20, -64)]), (92, 86, 114), k=0.8, **iron)
    c.paint(c.line((-19.4, -63.4), (-11.4, -59.8), 1.2), (40, 30, 50))
    c.paint(c.line((-14, -60), (-13, -56), 0.7) | c.line((-16, -61), (-17.4, -57), 0.7), (240, 180, 60))  # Loose wires.
    save(c, GROUP, "cityLampBroken", "blackknight/city_lamp_broken.png", outline=INK)


def generate():
    ship_sky(); ship_mast(); ship_railing(); ship_deck(); ship_props()
    city_sky(); city_street(); city_props()
    for i, (name, w, h, wall, brick) in enumerate(CITY_BUILDINGS):
        building(name, w, h, wall, brick, seed=40 + i)
    building("cityBuildingBrock", 180, 110, (140, 70, 50), True, seed=47, tag="BROCK")
