"""Hungry Games art: tributes (boy and girl, three facings, walking), mutts,
killer squirrels,
the arena's ground tiles, trees, rocks and bushes, the golden cornucopia,
the launch platforms, weapons, food, water, torches, bandages and the
sponsor's parachute.

Characters are seen from above at a slant. Shirts are painted in body grays
(recolored per tribute), hair in the two light markers, and skin in two
exact colors the game swaps for each tribute's skin tone.

The arena layout is made here too and written to include/art/HungryMap.h.
"""
import math
import os

import numpy as np

from draw import ROOT, S, Canvas, foliage, save, shadow, shift

GROUP = "HungryArt"
INK = (20, 10, 26)
SKIN, SKIN_SHADE = (255, 218, 172), (222, 145, 90)   # Display colors 0xFA and 0xD1.
HAIR_DARK, HAIR_LIGHT = (90, 90, 90), (170, 170, 170)
PANTS, SHOES = (56, 70, 140), (104, 60, 34)
MAP_W, MAP_H, TILE = 32, 24, 16
GRASS, FLOWERS, SAND, WATER, ROCK, TREE, BUSH = range(7)


def hair(c, m, shade=False):
    """Hair in its two tones: lit on top and to the left, dark below."""
    c.paint(m, HAIR_DARK, light=True)
    if not shade:
        c.paint(m & shift(m, -int(1.5 * S), -int(1.9 * S)) , HAIR_LIGHT, light=True)


def skin(c, m, d=1.0):
    """Skin in its two exact tones, shaded on the lower right."""
    c.lock(m, SKIN)
    c.lock(m & ~shift(m, -int(d * S), -int(d * 0.8 * S)), SKIN_SHADE)


def shoe(c, x, y, w):
    m = c.rrect(x, y - 2.4, w, 2.4, 0.9)
    c.shade(m, SHOES, k=0.5)
    c.paint(m & c.rect(x - 1, y - 0.7, w + 2, 1), (24, 12, 20))



# ---- Tributes ----------------------------------------------------------------------------
def tribute(girl, facing, frame):
    """facing: 0 down (toward the viewer), 1 up, 2 right. frame 0 stands, 1 and 2 walk."""
    c = Canvas(18, 24, 9, 22)
    step = (0, 1.9, -1.9)[frame]
    cloth = dict(hi=(236, 236, 236), lo=(76, 76, 76), k=0.8, body=True)
    if facing == 2:
        # Far arm and leg, near leg, body, near arm, then the head in profile.
        skin(c, c.taper((0.6, -12.5), (1.2 + step * 1.0, -8.0), 1.2, 1.1))
        for k, s in ((0, -step), (1, step)):
            c.shade(c.taper((-0.4, -7), (-0.5 + s, -2.2), 1.7, 1.3), PANTS if k else shadow(PANTS, 0.4), k=0.6)
            shoe(c, -2.2 + s, 0, 4.4)
        shirt = c.poly([(-3, -13.6), (2.6, -13.8), (3.2, -10), (2.6, -6.2), (-2.8, -6.2), (-3.4, -10)])
        c.shade(shirt, (150, 150, 150), **cloth)
        c.paint(c.rect(-2.8, -7.0, 5.6, 1.1), (96, 58, 30))  # Belt.
        c.shade(c.taper((-0.6, -13), (-0.9 - step * 0.4, -10.8), 1.6, 1.4), (150, 150, 150), **cloth)  # Sleeve.
        skin(c, c.taper((-0.9 - step * 0.45, -10.6), (-0.4 - step * 1.0, -7.6), 1.2, 1.1))
        if girl:
            hair(c, c.taper((-3.2, -19), (-5.4, -12.6), 2.0, 1.1), shade=True)
        head = c.ellipse(0.4, -17.8, 4.0, 4.2) | c.poly([(3.9, -18.4), (5.3, -16.8), (3.8, -16.2)])
        skin(c, head, 1.3)
        hair(c, c.poly([(-4.4, -16.4), (-4.7, -20), (-2.6, -22.6), (1, -23.4), (4.2, -22.2), (5.0, -19.8), (2.2, -20.2), (0.4, -19), (-0.6, -17), (-2, -15.6)]))
        c.paint(c.rect(2.6, -18.6, 1.1, 1.8), (26, 16, 30))
        c.paint(c.rect(2.6, -18.6, 0.5, 0.7), (255, 255, 255))
    else:
        back = facing == 1
        for side in (-1, 1):
            lift = max(0, step * side)
            c.shade(c.taper((side * 1.9, -7), (side * 2.0, -2.4 - lift), 1.8, 1.45), PANTS, k=0.6)
            shoe(c, side * 2 - 1.9, -lift, 3.8)
        for side in (-1, 1):
            swing = -step * side * 0.7
            skin(c, c.taper((side * 5.0, -11.4), (side * 5.3, -8.0 + swing), 1.25, 1.15), 0.8)
        shirt = c.poly([(-3.4, -14), (3.4, -14), (4.8, -12.6), (4.3, -9), (4.0, -6.2), (-4.0, -6.2), (-4.3, -9), (-4.8, -12.6)])
        c.shade(shirt, (150, 150, 150), **cloth)
        for side in (-1, 1):
            c.shade(c.taper((side * 4.2, -12.8), (side * 5.0, -11.0), 1.6, 1.4), (150, 150, 150), **cloth)
        c.paint(c.rect(-4.0, -7.0, 8.0, 1.1), (96, 58, 30))
        if not back:
            c.paint(c.rect(-0.8, -7.2, 1.6, 1.4), (240, 200, 70))
            skin(c, c.poly([(-1.6, -14.2), (1.6, -14.2), (0, -12.2)]), 0.4)  # Open collar.
            if girl:
                for side in (-1, 1):
                    hair(c, c.taper((side * 4.0, -19), (side * 4.7, -12.4), 1.7, 1.1), shade=True)
        skin(c, c.ellipse(0, -17.8, 4.3, 4.4) | c.rect(-4.8, -18.6, 9.6, 1.8), 1.2)
        if back:
            hair(c, c.ellipse(0, -18.8, 4.7, 4.6))
            if girl:
                hair(c, c.taper((0, -17), (0, -11.2), 3.9, 2.4), shade=True)
                c.paint(c.rect(-1.8, -14.8, 3.6, 1.0), (240, 60, 90))  # Hair tie.
        else:
            hair(c, c.poly([(-4.9, -17.2), (-5.0, -20), (-3.2, -22.6), (0, -23.5), (3.2, -22.6), (5.0, -20), (4.9, -17.2), (3.7, -19.2), (1.4, -20.4), (-0.8, -19.6), (-3.4, -19.6)]))
            for side in (-1, 1):
                c.paint(c.rect(side * 1.9 - 0.7, -18.4, 1.4, 2.0), (26, 16, 30))
                c.paint(c.rect(side * 1.9 - 0.7, -18.4, 0.6, 0.8), (255, 255, 255))
            c.paint(c.rect(-0.9, -14.9, 1.8, 0.6), (170, 60, 60))
    name = f"{'girl' if girl else 'boy'}{['Down', 'Up', 'Side'][facing]}{frame}"
    save(c, GROUP, name, f"hungry/{name}.png", outline=INK)


def mutt(frame):
    """A shaggy wolf-like beast facing right; frames 0 and 1 run."""
    c = Canvas(28, 20, 13, 17)
    fur, dark, pale = (104, 92, 116), (62, 50, 78), (170, 158, 170)
    reach = (0.6, 2.8)[frame]
    for x, s in ((-5.5, -reach), (5.5, reach)):  # Far legs.
        c.shade(c.taper((x, -6), (x + s, -1.2), 1.7, 0.9), shadow(dark, 0.45), k=0.5)
    c.shade(c.taper((-7.5, -9.6), (-12.4, -13.0 + frame * 1.6), 1.6, 0.6), dark, k=0.6)  # Tail.
    for i in range(6):  # Spiky mane, front to back.
        x = -6.5 + i * 2.5
        c.shade(c.poly([(x - 1.4, -10.6), (x - 1.6, -14.4 - (i % 2)), (x + 1.8, -11)]), dark, k=0.4)
    body = c.ellipse(0.8, -8, 7.6, 4.2) | c.circle(4.5, -9, 4.2) | c.circle(-5, -8, 3.6)
    c.shade(body, fur, hi=(176, 164, 190), k=1.2)
    for x, y in ((-5, -8.6), (-2, -7), (1, -8.8), (3.6, -6.6), (-1, -10)):  # Shaggy fur.
        c.tint(c.line((x, y), (x - 1.4, y + 1.6), 0.6), (30, 16, 50), 0.5)
    for x, s in ((-7, reach), (4, -reach)):  # Near legs with paws.
        c.shade(c.taper((x, -6.5), (x + s, -1.2), 2.0, 1.1), fur, k=0.7)
        c.shade(c.ellipse(x + s + 0.6, -0.7, 1.5, 0.8), dark, k=0.3)
    c.shade(c.poly([(6.4, -12.6), (6.6, -16.6), (9.2, -13)]), dark, k=0.5)  # Ear.
    c.shade(c.ellipse(9, -10.6, 3.8, 3.3), fur, hi=(176, 164, 190), k=0.9)
    c.shade(c.poly([(10.4, -11.4), (14.6, -9.8), (14.8, -8.6), (10.6, -8.2)]), pale, k=0.6)   # Snout.
    c.paint(c.poly([(10, -8.2), (14.4, -8.4), (13.4, -6.6), (10, -6.8)]), (120, 20, 40))       # Open jaw.
    for x in (11.2, 12.6, 13.8):
        c.paint(c.poly([(x - 0.5, -8.4), (x + 0.5, -8.4), (x, -7.2)]), (255, 255, 255))
    c.paint(c.circle(14.4, -9.5, 0.7), (16, 8, 20))
    c.paint(c.ellipse(10, -11.4, 1.1, 0.8), (255, 220, 60))
    c.paint(c.circle(10.3, -11.4, 0.6), (255, 30, 20))
    save(c, GROUP, f"mutt{frame}", f"hungry/mutt{frame}.png", outline=INK)


def squirrel(frame):
    """A small, mean squirrel facing right with a huge bushy tail; frames 0 and 1 run."""
    c = Canvas(16, 15, 7, 13)
    fur, dark, belly = (192, 98, 34), (112, 48, 22), (246, 206, 146)
    lift = (0, 1.4)[frame]
    tail = c.taper((-2.2, -3), (-4.6, -7 - lift), 1.3, 2.7) | c.circle(-4.2, -9.4 - lift, 2.4) | c.circle(-2.8, -11 - lift, 1.5)
    c.shade(tail, fur, hi=(255, 178, 90), k=1.0)
    c.tint(c.polyline([(-2.6, -4), (-4.6, -7.4 - lift), (-3.8, -10.4 - lift)], 0.7), (90, 20, 0), 0.45)
    for x, s in ((-1.6, lift), (2.6, -lift)):
        c.shade(c.taper((x, -2.6), (x + s, -0.4), 1.2, 0.8), dark, k=0.3)
    c.shade(c.ellipse(0.6, -3.7, 3.5, 2.5), fur, hi=(255, 168, 80), k=0.8)
    c.paint(c.ellipse(1.8, -2.7, 1.7, 1.1), belly)
    c.shade(c.poly([(2.4, -6.6), (2.7, -9.6), (4.4, -7)]), dark, k=0.3)  # Ear.
    c.shade(c.circle(3.9, -5.6, 2.2), fur, hi=(255, 168, 80), k=0.7)
    c.paint(c.ellipse(5.3, -4.8, 0.9, 0.7), belly)
    c.paint(c.circle(4.5, -6.1, 0.85), (255, 236, 90))          # Angry eye.
    c.paint(c.circle(4.8, -6.0, 0.5), (230, 0, 0))
    c.paint(c.rect(5.3, -4.4, 0.9, 1.1), (255, 255, 255))       # Buck teeth.
    save(c, GROUP, f"squirrel{frame}", f"hungry/squirrel{frame}.png", outline=INK)



# ---- Arena pieces -----------------------------------------------------------------------
def noise(rng, w, h, amount):
    return 1 + (rng.random((h, w, 1)) - 0.5) * amount


def tile_canvas():
    return Canvas(TILE, TILE, 0, 0)


def lawn(c, rng):
    """Soft grass that repeats without visible seams. It is quiet on purpose:
    the tributes and supplies have to stand out against it."""
    c.paint(c.everything(), (70, 150, 52))
    for k in range(20):
        x, y = rng.uniform(0, 16), rng.uniform(0, 16)
        dark = k % 5 < 3
        for dx in (-16, 0, 16):  # Blades wrap around the tile's edges.
            for dy in (-16, 0, 16):
                c.paint(c.poly([(x + dx - 0.7, y + dy), (x + dx + rng_lean(k), y + dy - 2.8), (x + dx + 0.7, y + dy)]),
                        (52, 126, 40) if dark else (104, 178, 60))


def rng_lean(k):
    return ((k * 7) % 5 - 2) * 0.45


def grass_tile(flowers, rng):
    c = tile_canvas()
    lawn(c, rng)
    if flowers:
        for x, y, col in ((3.5, 4, (255, 236, 90)), (11.5, 3, (255, 130, 190)), (6.5, 11, (250, 250, 255)), (13, 12, (255, 170, 60))):
            c.paint(c.line((x, y), (x + 0.3, y + 3), 0.6), (36, 98, 30))
            for a in range(4):
                c.paint(c.circle(x + math.cos(a * math.pi / 2) * 0.95, y + math.sin(a * math.pi / 2) * 0.95, 0.75), col)
            c.paint(c.circle(x, y, 0.55), (226, 120, 20))
    save(c, GROUP, f"grass{int(flowers)}", f"hungry/grass{int(flowers)}.png", trim=False, opaque=True)


def edged(c, mask, inset, wobble, rng):
    """A tile-shaped region pulled in on the sides whose neighbors differ, with
    the outside corners rounded. mask bits: 1 north, 2 east, 4 south, 8 west
    are the same kind of ground."""
    x0 = 0 if mask & 8 else inset
    x1 = 16 if mask & 2 else 16 - inset
    y0 = 0 if mask & 1 else inset
    y1 = 16 if mask & 4 else 16 - inset
    m = c.rect(x0, y0, x1 - x0, y1 - y0)
    r = inset + 1.5
    for sx, sy, bits in ((0, 0, 1 | 8), (1, 0, 1 | 2), (0, 1, 4 | 8), (1, 1, 4 | 2)):
        if mask & bits:
            continue  # Only round a corner where both of its sides are open.
        cx = x0 + r if sx == 0 else x1 - r
        cy = y0 + r if sy == 0 else y1 - r
        box = c.rect(cx - (r if sx == 0 else 0), cy - (r if sy == 0 else 0), r, r)
        m &= ~box | c.circle(cx, cy, r)
    if wobble:
        # Nibble the open edges so the shoreline isn't ruler-straight.
        bumps = np.zeros_like(m)
        for _ in range(6):
            bumps |= c.circle(rng.uniform(0, 16), rng.uniform(0, 16), rng.uniform(0.8, 1.6))
        inner = c.rect(x0 + 1.5, y0 + 1.5, x1 - x0 - 3, y1 - y0 - 3)
        m &= ~(bumps & ~inner)
    return m


def sand_tile(mask, rng):
    c = tile_canvas()
    lawn(c, np.random.default_rng(5))
    m = edged(c, mask, 3, True, rng)
    # A worn dark lip where the turf ends, then warm sand with ripples.
    c.tint(shift(m, int(0.9 * S), int(0.9 * S)) & ~m, (150, 190, 70), 0.35)
    c.paint(m, (236, 204, 128))
    lip = m & ~(shift(m, int(1.0 * S), int(1.3 * S)))
    if mask != 15:
        inner = c.rect(0.3, 0.3, 15.4, 15.4)
        c.tint(lip & inner, (150, 92, 40), 0.5)
    for k in range(5):
        x, y = rng.uniform(1, 12), rng.uniform(1, 15)
        c.tint(m & c.polyline([(x, y), (x + 1.8, y - 0.7), (x + 3.6, y)], 0.7), (196, 146, 70), 0.55)
    for _ in range(5):
        c.paint(c.circle(rng.uniform(1, 15), rng.uniform(1, 15), 0.45) & m, (255, 240, 190))
    save(c, GROUP, f"sand{mask}", f"hungry/sand{mask:02d}.png", trim=False, opaque=True)


def water_tile(mask, rng):
    c = tile_canvas()
    c.paint(c.everything(), (236, 204, 128))
    m = edged(c, mask, 2.4, False, rng)
    c.paint(m, (176, 142, 84))                                       # Wet sand.
    c.paint(edged(c, mask, 3.2, False, rng), (236, 250, 255))        # Foam.
    c.paint(edged(c, mask, 4.0, False, rng), (72, 176, 226))         # Shallows.
    deep = edged(c, mask, 5.6, False, rng)
    c.paint(deep, (32, 112, 204))
    for k in range(2):
        x, y = rng.uniform(3, 11), rng.uniform(4, 12) if k else rng.uniform(4, 8)
        c.paint(c.polyline([(x, y), (x + 1.5, y - 0.8), (x + 3, y), (x + 4.5, y - 0.8)], 0.7) & deep, (140, 214, 255))
    save(c, GROUP, f"water{mask}", f"hungry/water{mask:02d}.png", trim=False, opaque=True)


def tree(k):
    c = Canvas(34, 42, 17, 39)
    rng = np.random.default_rng(40 + k)
    # Roots flare out of a barky trunk.
    trunk = c.poly([(-2.4, -13), (2.4, -13), (2.6, -4), (5.4, 0), (1.6, -0.4), (0, 0.8), (-1.8, -0.4), (-5.2, 0.2), (-2.8, -4)])
    c.shade(trunk, (124, 76, 40), k=1.0)
    for x in (-0.9, 1.0):
        c.tint(trunk & c.line((x, -12), (x * 1.4, -1), 0.6), (40, 14, 20), 0.5)
    leaf = [(48, 134, 20), (84, 150, 20), (20, 116, 50)][k]
    crown = np.zeros_like(trunk)
    for x, y, r in ((0, -25, 11.5), (-7, -20, 8.2), (7, -20, 8.2), (-4.5, -31, 7), (5, -30.5, 7)):
        crown |= c.circle(x, y, r)
    foliage(c, crown, leaf, rng, (-14, -37, 14, -12), 2.9, 34)
    save(c, GROUP, f"tree{k}", f"hungry/tree{k}.png", outline=INK)


def rock():
    c = Canvas(22, 18, 11, 15)
    rng = np.random.default_rng(9)
    m = c.poly([(-8, 0), (-9, -6), (-4, -11), (3, -12), (8, -7), (9, -1), (3, 1)])
    c.shade(m, (142, 136, 142), k=1.6)
    # Facets: a lit top, a dark right side, cracks and a little moss.
    c.tint(m & c.poly([(-9, -6), (-4, -11), (3, -12), (1, -7), (-5, -5)]), (240, 236, 226), 0.42)
    c.tint(m & c.poly([(3, -12), (8, -7), (9, -1), (3, 1), (2.6, -5), (1, -7)]), (40, 26, 64), 0.36)
    c.grain(m, rng, 0.14, 0.8)
    c.tint(c.polyline([(-5, -5), (-2.6, -3.4), (-3, 0)], 0.6), (30, 16, 44), 0.7)
    c.tint(c.polyline([(1, -7), (2.6, -5), (3, 0)], 0.6), (30, 16, 44), 0.5)
    c.shade(m & c.ellipse(-6.6, -0.6, 3.6, 1.8), (82, 148, 50), k=0.5)
    save(c, GROUP, "rock", "hungry/rock.png", outline=INK)


def bush():
    c = Canvas(24, 18, 12, 15)
    rng = np.random.default_rng(17)
    body = c.circle(-5, -5, 5) | c.circle(5, -5, 5) | c.circle(0, -8, 6) | c.circle(0, -4, 6)
    foliage(c, body, (52, 142, 24), rng, (-10, -14, 10, 1), 2.2, 24, k=0.6)
    for x, y in ((-4.5, -7.5), (3, -9), (5.4, -4), (-1, -3)):  # Berries.
        c.shade(c.circle(x, y, 1.15), (232, 34, 62), hi=(255, 190, 190), k=0.5)
    save(c, GROUP, "bush", "hungry/bush.png", outline=INK)


def cornucopia():
    """A big golden horn lying on its side, mouth to the south, spilling supplies."""
    c = Canvas(70, 48, 35, 40)
    gold, lip = (222, 160, 30), (255, 226, 110)
    # Worn earth and straw under it.
    c.paint(c.ellipse(0, -1, 30, 6), (150, 122, 62))
    c.paint(c.ellipse(-2, -1.4, 26, 4.6), (186, 150, 78))
    rng = np.random.default_rng(3)
    for _ in range(40):
        x, y = rng.uniform(-26, 24), rng.uniform(-5, 3)
        c.paint(c.ellipse(0, -1, 29, 5.4) & c.line((x, y), (x + rng.uniform(-3, 3), y + rng.uniform(-1, 1)), 0.6), (232, 198, 110) if rng.random() < 0.5 else (120, 88, 44))
    # The horn: ribs strung along a curve, from the curled tip to the wide mouth.
    ctrl = np.array([(24, -18), (30, -25), (18, -31), (2, -30), (-12, -25.5), (-16, -16), (-14, -10.5)], float)
    path = []
    for i in range(len(ctrl) - 1):
        p0, p1, p2, p3 = ctrl[max(i - 1, 0)], ctrl[i], ctrl[i + 1], ctrl[min(i + 2, len(ctrl) - 1)]
        for t in np.arange(12) / 12:
            path.append(0.5 * (2 * p1 + (p2 - p0) * t + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t * t + (3 * p1 - p0 - 3 * p2 + p3) * t ** 3))
    path = np.array(path)
    d = np.r_[0, np.cumsum(np.hypot(*np.diff(path, axis=0).T))]
    n = 17
    for i in range(n):
        t = i / (n - 1)
        q = np.array([np.interp(t * d[-1], d, path[:, 0]), np.interp(t * d[-1], d, path[:, 1])])
        r = 1.5 + 8.8 * t ** 1.05
        col = gold if i % 3 else (240, 188, 60)
        c.shade(c.circle(q[0], q[1], r), col, hi=(255, 232, 130), lo=(124, 62, 14), k=2.2)
    # The mouth: a rolled lip around a dark, warm inside.
    c.shade(c.ellipse(-14, -9.4, 12.4, 7.2), lip, hi=(255, 255, 225), lo=(170, 100, 20), k=1.0)
    c.paint(c.ellipse(-14, -9.1, 10.2, 5.4), (66, 26, 16))
    c.paint(c.ellipse(-13.4, -7.6, 8.2, 3.6), (116, 58, 20))
    for x, y, r, col in ((-19, -6.4, 2.2, (226, 40, 40)), (-15.6, -5.6, 2.5, (244, 150, 30)), (-11.6, -6.2, 2.1, (120, 60, 170)), (-9, -5.4, 1.8, (110, 180, 50)), (-13.4, -3.4, 2.0, (232, 60, 50))):
        c.shade(c.circle(x, y, r), col, k=0.8)  # Fruit tumbling out.
    save(c, GROUP, "cornucopia", "hungry/cornucopia.png", outline=INK)


def platform():
    c = Canvas(24, 14, 12, 7)
    c.shade(c.ellipse(0, 1.2, 10, 4.8), (76, 80, 112), k=0.6)
    c.shade(c.ellipse(0, -0.2, 10, 4.6), (168, 174, 196), k=0.8)
    c.paint(c.ellipse(0, -0.4, 7.6, 3.3), (92, 98, 130))
    for k in range(8):  # Lights around the rim.
        a = k * math.pi / 4 + 0.39
        c.paint(c.circle(math.cos(a) * 8.7, -0.3 + math.sin(a) * 3.9, 0.6), (110, 236, 255))
    c.shade(c.ellipse(0, -0.5, 5.4, 2.2), (138, 144, 172), k=0.5)
    c.paint(c.ellipse(0, -0.6, 2.4, 1.1), (255, 70, 50))
    c.paint(c.ellipse(-0.4, -0.8, 1.0, 0.5), (255, 200, 160))
    save(c, GROUP, "platform", "hungry/platform.png", outline=INK)


def items():
    c = Canvas(24, 11, 12, 5)  # Sword lying flat.
    c.shade(c.poly([(-5.4, -1.6), (6, -1.5), (9.2, 0), (6, 1.5), (-5.4, 1.6)]), (190, 200, 224), hi=(255, 255, 255), lo=(84, 92, 134), k=0.7)
    c.paint(c.line((-5, -0.1), (6.4, -0.1), 0.6), (255, 255, 255))
    c.shade(c.taper((-10, 0), (-6.6, 0), 1.0, 1.0), (124, 70, 36), k=0.4)
    c.shade(c.capsule((-6.2, -3.2), (-6.2, 3.2), 0.9), (236, 184, 40), k=0.5)
    c.shade(c.circle(-10.4, 0, 1.3), (232, 50, 60), hi=(255, 190, 190), k=0.4)
    save(c, GROUP, "itemSword", "hungry/item_sword.png", outline=INK)
    c = Canvas(14, 20, 7, 10)  # Bow with a nocked arrow.
    pts = [(math.cos(t) * 5 - 1.4, math.sin(t) * 8.4) for t in np.linspace(-1.35, 1.35, 13)]
    c.paint(c.line(pts[0], pts[-1], 0.6), (246, 246, 236))
    c.shade(c.polyline(pts, 1.9), (170, 96, 36), hi=(246, 178, 96), k=0.5)
    c.shade(c.capsule((3.4, -1.4), (3.4, 1.4), 1.2), (204, 40, 40), k=0.4)
    for q in (pts[0], pts[-1]):
        c.paint(c.circle(*q, 0.9), (244, 200, 70))
    save(c, GROUP, "itemBow", "hungry/item_bow.png", outline=INK)
    c = Canvas(26, 13, 13, 6)  # Trident.
    c.shade(c.capsule((-10.5, 0), (4.5, 0), 0.9), (156, 100, 52), k=0.4)
    for x in (-6, -4.6, -3.2):
        c.paint(c.line((x, -1), (x + 0.4, 1), 0.6), (226, 60, 50))
    head = c.polyline([(9, -3.8), (5.6, -3.6), (4.6, 0), (5.6, 3.6), (9, 3.8)], 1.3) | c.capsule((4, 0), (9, 0), 0.7)
    for y, x in ((-3.8, 9), (0, 9.6), (3.8, 9)):
        head |= c.poly([(x - 0.6, y - 1.3), (x + 2.2, y), (x - 0.6, y + 1.3)])
    c.shade(head, (244, 196, 70), hi=(255, 250, 200), lo=(150, 80, 20), k=0.5)
    save(c, GROUP, "itemTrident", "hungry/item_trident.png", outline=INK)
    c = Canvas(16, 13, 8, 6)  # A loaf of bread.
    loaf = c.ellipse(0, 0.6, 6.6, 3.8) | c.ellipse(-2, -0.4, 4, 3.6) | c.ellipse(2.4, -0.4, 4, 3.6)
    c.shade(loaf, (214, 140, 58), hi=(255, 214, 130), lo=(130, 60, 24), k=1.2)
    for x in (-3.4, 0, 3.4):
        c.paint(c.taper((x - 1.0, -2.6), (x + 0.8, 0.2), 0.7, 0.4), (255, 232, 170))
        c.tint(c.line((x - 0.5, -2.5), (x + 1.4, 0.3), 0.5), (110, 44, 14), 0.6)
    save(c, GROUP, "itemFood", "hungry/item_food.png", outline=INK)
    c = Canvas(11, 17, 5, 9)  # A water bottle.
    bottle = c.rrect(-3.6, -4, 7.2, 11, 2) | c.poly([(-3.4, -2.6), (-1.7, -5.6), (1.7, -5.6), (3.4, -2.6)])
    c.shade(bottle, (186, 228, 250), k=0.8)
    c.shade(bottle & c.rect(-5, -1.4, 10, 10), (52, 150, 236), hi=(150, 220, 255), lo=(16, 60, 170), k=0.9, cast=False)
    c.paint(bottle & c.rect(-5, -1.6, 10, 0.7), (210, 244, 255))
    c.paint(c.capsule((-2, -0.4), (-2, 4.4), 0.55), (240, 252, 255))
    c.shade(c.rrect(-2.1, -8, 4.2, 2.8, 0.7), (226, 50, 60), k=0.5)
    save(c, GROUP, "itemWater", "hungry/item_water.png", outline=INK)
    c = Canvas(13, 14, 6, 7)  # An apple.
    c.shade(c.circle(-1.5, 1, 4.0) | c.circle(1.5, 1, 4.0) | c.ellipse(0, 2, 4, 3.8), (226, 32, 40), hi=(255, 140, 110), lo=(110, 0, 34), k=1.2)
    c.tint(c.ellipse(0, -2.2, 1.5, 0.7), (70, 0, 20), 0.6)
    c.paint(c.line((0, -2.2), (0.9, -5.6), 0.9), (116, 66, 30))
    c.shade(c.poly([(1, -4), (2.6, -6.2), (5.2, -5.8), (3.4, -3.8)]), (96, 190, 60), k=0.5)
    c.paint(c.ellipse(-2.4, -0.4, 1.0, 1.4), (255, 224, 214))
    save(c, GROUP, "itemApple", "hungry/item_apple.png", outline=INK)
    c = Canvas(11, 20, 5, 11)  # A torch: a stick with a burning wrap.
    c.shade(c.taper((0, 7), (0, -3), 0.8, 1.1), (146, 92, 46), k=0.4)
    c.shade(c.rrect(-2.2, -5.4, 4.4, 3.8, 1), (120, 84, 58), k=0.5)
    c.tint(c.line((-2, -3), (2, -4.4), 0.5), (40, 14, 20), 0.6)
    c.paint(c.poly([(-2.8, -5.2), (-3, -7.6), (-1.6, -9.4), (-0.8, -8.2), (0.4, -13), (1.6, -8.8), (2.4, -9.6), (3, -7), (2.6, -5.2)]), (246, 74, 10))
    c.paint(c.poly([(-2, -5.2), (-1.6, -7.8), (0.3, -11), (1.8, -7.6), (2, -5.2)]), (255, 162, 20))
    c.paint(c.poly([(-1.1, -5.2), (0.2, -8.8), (1.2, -5.2)]), (255, 250, 170))
    save(c, GROUP, "itemTorch", "hungry/item_torch.png", outline=INK)
    c = Canvas(15, 13, 7, 6)  # A first-aid box with a red cross.
    c.shade(c.rrect(-2.4, -5.6, 4.8, 3, 1) & ~c.rect(-1.3, -4.7, 2.6, 2), (150, 154, 178), k=0.4)
    c.shade(c.rrect(-6, -3.8, 12, 8.4, 1.4), (246, 246, 244), lo=(150, 150, 186), k=0.8)
    c.tint(c.rect(-6, -1.6, 12, 0.6), (60, 60, 110), 0.35)
    c.paint(c.rect(-1.0, -2.6, 2.0, 6), (226, 24, 32))
    c.paint(c.rect(-3, -0.6, 6, 2.0), (226, 24, 32))
    save(c, GROUP, "itemBandage", "hungry/item_bandage.png", outline=INK)
    c = Canvas(26, 32, 13, 30)  # A sponsor's gift floating down.
    canopy = c.ellipse(0, -21, 11, 7) & c.rect(-14, -30, 28, 9.8)
    for x in range(-9, 10, 6):
        canopy |= c.circle(x, -21, 2.9) & c.rect(-14, -22, 28, 3)
    c.shade(canopy, (240, 240, 248), lo=(140, 140, 190), k=1.6)
    for x0, x1, b0, b1 in ((-3.4, 3.4, -2.6, 2.6), (-12, -8.4, -8, -5.2), (8.4, 12, 5.2, 8)):
        c.tint(canopy & c.poly([(b0 * 0.3, -28.4), (b1 * 0.3, -28.4), (x1, -19), (x0, -19)]), (226, 24, 48), 0.85)
    for x in (-10, -4, 4, 10):
        c.paint(c.line((x, -19), (x * 0.3, -7), 0.55), (214, 214, 226))
    c.shade(c.rrect(-4.2, -7.4, 8.4, 7.4, 1), (188, 124, 56), k=0.8)
    c.shade(c.rect(-0.9, -7.4, 1.8, 7.4) | c.rect(-4.2, -4.6, 8.4, 1.5), (255, 216, 70), k=0.4)
    c.shade(c.circle(-1.5, -8, 1.2) | c.circle(1.5, -8, 1.2), (255, 216, 70), k=0.4)
    save(c, GROUP, "parachute", "hungry/parachute.png", outline=INK)


# ---- The arena map ------------------------------------------------------------------------
def make_map():
    rng = np.random.default_rng(12)
    t = np.full((MAP_H, MAP_W), GRASS, np.uint8)
    t[rng.random((MAP_H, MAP_W)) < 0.12] = FLOWERS
    yy, xx = np.mgrid[0:MAP_H, 0:MAP_W]
    cx, cy = MAP_W / 2, MAP_H / 2
    centre = np.hypot((xx + 0.5 - cx) / 1.0, (yy + 0.5 - cy) / 1.0)
    # Two lakes, ringed with sand.
    for lx, ly, rx, ry in ((6.5, 6.0, 4.0, 2.6), (25.0, 17.5, 4.5, 2.8), (24.5, 4.5, 2.2, 1.6)):
        d = ((xx + 0.5 - lx) / rx) ** 2 + ((yy + 0.5 - ly) / ry) ** 2
        t[d <= 1.6] = SAND
        t[d <= 1.0] = WATER
    # Woods along the edges, thinning toward the middle; rocks and bushes.
    edge = np.minimum.reduce([xx, yy, MAP_W - 1 - xx, MAP_H - 1 - yy])
    open_ground = (t == GRASS) | (t == FLOWERS)
    trees = open_ground & ((edge == 0) | ((edge <= 2) & (rng.random(t.shape) < 0.45)) |
                           ((edge <= 5) & (centre > 9) & (rng.random(t.shape) < 0.10)))
    t[trees] = TREE
    open_ground = (t == GRASS) | (t == FLOWERS)
    t[open_ground & (centre > 7) & (rng.random(t.shape) < 0.035)] = ROCK
    open_ground = (t == GRASS) | (t == FLOWERS)
    t[open_ground & (centre > 6) & (rng.random(t.shape) < 0.05)] = BUSH
    # Keep only ground reachable from the middle; anything cut off becomes woods.
    walk = (t != WATER) & (t != ROCK) & (t != TREE)
    seen = np.zeros_like(walk)
    stack = [(int(cy), int(cx))]
    while stack:
        y, x = stack.pop()
        if not (0 <= y < MAP_H and 0 <= x < MAP_W) or seen[y, x] or not walk[y, x]:
            continue
        seen[y, x] = True
        stack += [(y + 1, x), (y - 1, x), (y, x + 1), (y, x - 1)]
    t[walk & ~seen] = TREE
    lines = [
        "#pragma once",
        "// Generated by tools/art/hungry.py. Do not edit; change make_map() there and run",
        "// tools/art/generate.py. Tiles: 0 grass, 1 flowers, 2 sand, 3 water, 4 rock,",
        "// 5 tree, 6 bush. Rocks and trees stand on grass; water, rocks and trees block.",
        "#include <stdint.h>",
        "namespace HungryMap {",
        f"constexpr int width = {MAP_W}, height = {MAP_H}, tile = {TILE};",
        "const uint8_t tiles[height][width] = {",
    ]
    for row in t:
        lines.append("  {" + ",".join(str(int(v)) for v in row) + "},")
    lines += ["};", "} // namespace HungryMap", ""]
    with open(os.path.join(ROOT, "include", "art", "HungryMap.h"), "w") as f:
        f.write("\n".join(lines))
    return t


def generate():
    rng = np.random.default_rng(5)
    for girl in (0, 1):
        for facing in range(3):
            for frame in range(3):
                tribute(girl, facing, frame)
    mutt(0)
    mutt(1)
    squirrel(0)
    squirrel(1)
    grass_tile(False, rng)
    grass_tile(True, rng)
    for mask in range(16):
        sand_tile(mask, rng)
    for mask in range(16):
        water_tile(mask, rng)
    for k in range(3):
        tree(k)
    rock()
    bush()
    cornucopia()
    platform()
    items()
    make_map()
