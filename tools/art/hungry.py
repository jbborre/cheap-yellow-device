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

from draw import ROOT, Canvas, darker, lighter, mix, save

GROUP = "HungryArt"
INK = (20, 14, 10)
SKIN, SKIN_SHADE = (255, 218, 172), (222, 145, 90)   # Display colors 0xFA and 0xD1.
HAIR_DARK, HAIR_LIGHT = (90, 90, 90), (170, 170, 170)
PANTS, SHOES = (40, 50, 90), (50, 30, 20)
MAP_W, MAP_H, TILE = 32, 24, 16
GRASS, FLOWERS, SAND, WATER, ROCK, TREE, BUSH = range(7)


def hair(c, m, shade=False):
    c.paint(m, HAIR_DARK if shade else HAIR_LIGHT, light=True)


# ---- Tributes ----------------------------------------------------------------------------
def tribute(girl, facing, frame):
    """facing: 0 down (toward the viewer), 1 up, 2 right. frame 0 stands, 1 and 2 walk."""
    c = Canvas(18, 24, 9, 22)
    step = (0, 1.6, -1.6)[frame]
    if facing == 2:
        # Legs in stride, then body, arm and head in profile.
        for k, s in ((0, -step), (1, step)):
            c.paint(c.rrect(-2 + s, -7, 3, 6, 1), PANTS if k else darker(PANTS, 0.2))
            c.paint(c.rrect(-2 + s, -2, 4, 2, 0.8), SHOES)
        c.shade(c.rrect(-3, -14, 6, 8, 1.5), (140, 140, 140), hi=(200, 200, 200), lo=(84, 84, 84), k=0.7, body=True)
        c.paint(c.rrect(-1 - step * 0.6, -13, 2.4, 6, 1), SKIN)
        c.paint(c.circle(0.5, -18, 4.3), SKIN)
        c.paint(c.circle(-1.5, -17, 2.2), SKIN_SHADE)
        hair(c, c.poly([(-4, -18), (-3.5, -21.5), (0, -23), (3.5, -22), (4.5, -19.5), (2, -20.5), (-1, -19.5), (-2, -16.5)]))
        if girl:
            hair(c, c.capsule((-3.6, -19), (-5.2, -13.5), 1.5), shade=True)
        c.paint(c.rect(2.6, -18.6, 1, 1.4), (30, 20, 20))
    else:
        back = facing == 1
        for k, side in ((0, -1), (1, 1)):
            lift = step * side
            c.paint(c.rrect(side * 2 - 1.6, -7 - max(0, lift), 3.2, 6, 1), PANTS)
            c.paint(c.rrect(side * 2 - 1.8, -2 - max(0, lift), 3.6, 2, 0.8), SHOES)
        c.shade(c.rrect(-4.5, -14, 9, 8, 2), (140, 140, 140), hi=(200, 200, 200), lo=(84, 84, 84), k=0.7, body=True)
        for side in (-1, 1):
            swing = -step * side * 0.6
            c.paint(c.rrect(side * 5.2 - 1.2, -13 + swing, 2.4, 6, 1), SKIN)
        c.paint(c.circle(0, -18, 4.5), SKIN)
        if back:
            hair(c, c.circle(0, -18.6, 4.6))
            if girl:
                hair(c, c.rrect(-3.5, -18, 7, 7, 2.5), shade=True)
        else:
            c.paint(c.rect(-3, -16, 6, 1.4), SKIN_SHADE)
            hair(c, c.poly([(-4.6, -18), (-4.2, -21.5), (0, -23.2), (4.2, -21.5), (4.6, -18), (2.5, -20.5), (-2.5, -20.5)]))
            if girl:
                hair(c, c.rrect(-5.4, -19.5, 2.2, 7, 1), shade=True)
                hair(c, c.rrect(3.2, -19.5, 2.2, 7, 1), shade=True)
            for side in (-1, 1):
                c.paint(c.rect(side * 1.8 - 0.6, -18.6, 1.2, 1.5), (30, 20, 20))
    name = f"{'girl' if girl else 'boy'}{['Down', 'Up', 'Side'][facing]}{frame}"
    save(c, GROUP, name, f"hungry/{name}.png", outline=INK)


def mutt(frame):
    """A shaggy wolf-like beast facing right; frames 0 and 1 run."""
    c = Canvas(26, 18, 12, 16)
    fur, dark = (70, 66, 78), (40, 36, 48)
    reach = (0, 2)[frame]
    for x, s in ((-7, reach), (-4, -reach), (4, -reach), (7, reach)):
        c.paint(c.capsule((x, -6), (x + s, -1), 1.3), dark)
    c.shade(c.ellipse(0, -8, 8.5, 4.5), fur, k=0.8)
    c.paint(c.poly([(-8, -9), (-13, -12), (-12, -8)]), dark)  # Tail.
    for i in range(-6, 6, 3):
        c.paint(c.poly([(i, -12), (i + 1.5, -14.5), (i + 3, -12)]), dark)  # Spiky back.
    c.shade(c.ellipse(8, -10, 4, 3.4), fur, k=0.7)
    c.paint(c.poly([(10, -9.5), (14.5, -8.5), (14, -7), (10, -7.5)]), dark)  # Snout.
    c.paint(c.poly([(6, -12.5), (7, -16), (8.6, -12.5)]), dark)  # Ear.
    c.paint(c.circle(9.6, -10.8, 0.9), (255, 40, 30))
    c.paint(c.rect(12.5, -7.4, 0.8, 1.2), (240, 240, 240))
    save(c, GROUP, f"mutt{frame}", f"hungry/mutt{frame}.png", outline=INK)


def squirrel(frame):
    """A small, mean squirrel facing right with a huge bushy tail; frames 0 and 1 run."""
    c = Canvas(16, 14, 7, 12)
    fur, dark, belly = (150, 80, 30), (90, 45, 20), (230, 180, 120)
    lift = (0, 1.5)[frame]
    # The tail curls up behind it.
    c.shade(c.ellipse(-4.5, -7.5 - lift, 2.8, 4.5), fur, k=0.9)
    c.paint(c.ellipse(-4.2, -9.5 - lift, 1.5, 2.2), lighter(fur))
    for x, s in ((-2, lift), (2.5, -lift)):
        c.paint(c.capsule((x, -2), (x + s, 0), 0.9), dark)
    c.shade(c.ellipse(0.5, -3.5, 3.6, 2.4), fur, k=0.8)
    c.paint(c.ellipse(1.2, -2.6, 2, 1), belly)
    c.shade(c.circle(3.6, -5.2, 2), fur, k=0.7)
    c.paint(c.poly([(2.6, -6.6), (3.2, -9), (4, -6.8)]), dark)  # Ear.
    c.paint(c.circle(4.3, -5.6, 0.7), (255, 30, 20))          # Angry red eye.
    c.paint(c.rect(5.2, -4.6, 0.7, 1), (250, 250, 250))       # Buck tooth.
    save(c, GROUP, f"squirrel{frame}", f"hungry/squirrel{frame}.png", outline=INK)


# ---- Arena pieces -----------------------------------------------------------------------
def noise(rng, w, h, amount):
    return 1 + (rng.random((h, w, 1)) - 0.5) * amount


def tile_canvas():
    return Canvas(TILE, TILE, 0, 0)


def grass_tile(flowers, rng):
    c = tile_canvas()
    c.paint(c.everything(), (60, 150, 50))
    for _ in range(14):
        x, y = rng.uniform(0, 16), rng.uniform(0, 16)
        c.paint(c.line((x, y), (x + rng.uniform(-1, 1), y - 2.5), 0.7), (40, 115, 35) if rng.random() < 0.6 else (95, 185, 70))
    if flowers:
        for _ in range(4):
            x, y = rng.uniform(2, 14), rng.uniform(2, 14)
            col = [(250, 240, 120), (250, 140, 190), (240, 240, 250)][rng.integers(0, 3)]
            c.paint(c.circle(x, y, 1.0), col)
            c.paint(c.circle(x, y, 0.4), (240, 160, 40))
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
    c.paint(c.everything(), (60, 150, 50))
    m = edged(c, mask, 3, True, rng)
    c.paint(m, (230, 200, 120))
    for _ in range(8):
        c.paint(c.circle(rng.uniform(0, 16), rng.uniform(0, 16), 0.5) & m, (190, 165, 110))
    save(c, GROUP, f"sand{mask}", f"hungry/sand{mask:02d}.png", trim=False, opaque=True)


def water_tile(mask, rng):
    c = tile_canvas()
    c.paint(c.everything(), (230, 200, 120))
    m = edged(c, mask, 3, False, rng)
    c.paint(m, (40, 110, 200))
    deep = edged(c, mask, 5, False, rng)
    c.paint(deep, (30, 85, 175))
    for _ in range(2):
        x, y = rng.uniform(3, 12), rng.uniform(3, 12)
        c.paint(c.line((x, y), (x + 3, y), 0.6) & deep, (120, 180, 240))
    save(c, GROUP, f"water{mask}", f"hungry/water{mask:02d}.png", trim=False, opaque=True)


def tree(k):
    c = Canvas(34, 42, 17, 39)
    c.paint(c.ellipse(1, -1, 7, 2.5), (30, 80, 30), alpha=0.6)
    c.shade(c.rrect(-2.5, -12, 5, 12, 1.5), (110, 70, 40), k=0.8)
    leaf = [(40, 120, 45), (50, 135, 60), (35, 105, 55)][k]
    for x, y, r in ((0, -26, 11), (-7, -20, 8), (7, -20, 8), (-4, -31, 7), (5, -30, 7)):
        c.shade(c.circle(x, y, r), leaf, hi=lighter(leaf, 0.3), lo=darker(leaf, 0.35), k=1.4)
    for x, y in ((-3, -29), (4, -24), (-6, -21)):
        c.paint(c.circle(x, y, 1.6), lighter(leaf, 0.45))
    save(c, GROUP, f"tree{k}", f"hungry/tree{k}.png", outline=INK)


def rock():
    c = Canvas(20, 18, 10, 15)
    c.shade(c.poly([(-8, 0), (-9, -6), (-4, -11), (3, -12), (8, -7), (9, -1), (3, 1)]), (140, 135, 130), k=1.3)
    c.paint(c.line((-2, -8), (2, -4), 0.7), (90, 85, 85))
    save(c, GROUP, "rock", "hungry/rock.png", outline=INK)


def bush():
    c = Canvas(22, 18, 11, 15)
    for x, y, r in ((-5, -5, 5), (5, -5, 5), (0, -8, 6), (0, -3, 6)):
        c.shade(c.circle(x, y, r), (45, 130, 50), k=1.1)
    for x, y in ((-4, -8), (3, -9), (5, -4)):
        c.paint(c.circle(x, y, 0.9), (220, 40, 60))
    save(c, GROUP, "bush", "hungry/bush.png", outline=INK)


def cornucopia():
    """A big golden horn lying on its side, mouth to the south, spilling supplies."""
    c = Canvas(70, 48, 35, 40)
    gold, lip = (230, 180, 40), (250, 220, 90)
    c.paint(c.ellipse(0, -1, 30, 6), (30, 80, 30), alpha=0.6)
    # The horn curls from a tip at the top right down to a wide mouth.
    pts = [(-22, -6), (-26, -16), (-20, -28), (-6, -34), (10, -34), (22, -30), (28, -24), (24, -21),
           (14, -26), (2, -26), (-6, -22), (-6, -14), (6, -6)]
    c.shade(c.poly(pts), gold, hi=lip, lo=(170, 120, 20), k=1.8)
    for i in range(5):
        x = -18 + i * 9
        c.paint(c.line((x, -32 + i * 1.5), (x - 4, -10 + i * 0.8), 0.9), (190, 140, 30))
    c.shade(c.ellipse(-14, -9, 11, 6), (60, 40, 20), hi=(90, 60, 30), lo=(30, 20, 10))
    c.paint(c.ellipse(-14, -9, 11, 6) & ~c.ellipse(-14, -9, 9.5, 4.8), lip)
    save(c, GROUP, "cornucopia", "hungry/cornucopia.png", outline=INK)


def platform():
    c = Canvas(24, 14, 12, 7)
    c.shade(c.ellipse(0, 0, 10, 5), (150, 160, 175), k=0.9)
    c.paint(c.ellipse(0, -0.5, 7, 3.2), (110, 120, 135))
    c.paint(c.ellipse(0, -0.5, 2, 1), (230, 60, 50))
    save(c, GROUP, "platform", "hungry/platform.png", outline=INK)


def items():
    c = Canvas(18, 10, 9, 5)  # Sword lying flat.
    c.paint(c.poly([(-7, -1), (5, -1), (8, 0), (5, 1), (-7, 1)]), (215, 220, 230))
    c.paint(c.line((-7, -3), (-7, 3), 1.2), (200, 160, 40))
    c.paint(c.line((-11, 0), (-7.5, 0), 1.6), (110, 70, 40))
    save(c, GROUP, "itemSword", "hungry/item_sword.png", outline=INK)
    c = Canvas(14, 20, 7, 10)  # Bow.
    pts = [(math.cos(t) * 4 - 1, math.sin(t) * 8) for t in np.linspace(-1.35, 1.35, 9)]
    for a, b in zip(pts, pts[1:]):
        c.paint(c.line(a, b, 1.6), (150, 90, 40))
    c.paint(c.line(pts[0], pts[-1], 0.5), (235, 235, 235))
    save(c, GROUP, "itemBow", "hungry/item_bow.png", outline=INK)
    c = Canvas(24, 12, 12, 6)  # Trident.
    c.paint(c.line((-10, 0), (5, 0), 1.2), (120, 90, 60))
    c.paint(c.line((5, -3.5), (5, 3.5), 1.0), (200, 200, 210))
    for y in (-3.5, 0, 3.5):
        c.paint(c.poly([(5, y - 0.6), (10, y), (5, y + 0.6)]), (220, 225, 235))
    save(c, GROUP, "itemTrident", "hungry/item_trident.png", outline=INK)
    c = Canvas(14, 12, 7, 6)  # A loaf of bread.
    c.shade(c.ellipse(0, 0, 6, 4), (200, 140, 70), k=1)
    for x in (-2.5, 0, 2.5):
        c.paint(c.line((x - 0.8, -2.5), (x + 0.8, -0.5), 0.6), (240, 200, 130))
    save(c, GROUP, "itemFood", "hungry/item_food.png", outline=INK)
    c = Canvas(10, 16, 5, 8)  # A water bottle.
    c.shade(c.rrect(-3.5, -4, 7, 11, 2), (120, 190, 240), k=0.8)
    c.paint(c.rect(-2, -7, 4, 3), (40, 90, 200))
    c.paint(c.rect(-2.5, -1, 1.2, 6), (220, 245, 255))
    save(c, GROUP, "itemWater", "hungry/item_water.png", outline=INK)
    c = Canvas(12, 14, 6, 7)  # An apple.
    c.shade(c.circle(0, 1, 4.6), (220, 40, 40), k=1)
    c.paint(c.line((0, -3), (0.8, -6), 0.8), (100, 60, 30))
    c.paint(c.ellipse(2.4, -4.6, 2, 1), (70, 170, 60))
    c.paint(c.circle(-1.6, -0.6, 1), (255, 170, 170))
    save(c, GROUP, "itemApple", "hungry/item_apple.png", outline=INK)
    c = Canvas(10, 18, 5, 9)  # A torch: a stick with a burning wrap.
    c.paint(c.line((0, 7), (0, -3), 1.4), (120, 80, 40))
    c.shade(c.rrect(-2, -5, 4, 3, 1), (90, 70, 50), k=0.6)
    c.paint(c.poly([(-2.2, -5), (0, -12), (2.2, -5)]), (255, 120, 20))
    c.paint(c.poly([(-1.1, -5), (0, -9.5), (1.1, -5)]), (255, 230, 80))
    save(c, GROUP, "itemTorch", "hungry/item_torch.png", outline=INK)
    c = Canvas(14, 12, 7, 6)  # A roll of bandage with a red cross.
    c.shade(c.rrect(-5.5, -3.5, 11, 7, 2), (245, 245, 240), k=0.8)
    c.paint(c.rect(-0.8, -2.6, 1.6, 5.2), (220, 30, 30))
    c.paint(c.rect(-2.6, -0.8, 5.2, 1.6), (220, 30, 30))
    save(c, GROUP, "itemBandage", "hungry/item_bandage.png", outline=INK)
    c = Canvas(24, 30, 12, 28)  # A sponsor's gift floating down.
    c.shade(c.ellipse(0, -21, 11, 6), (235, 235, 245), k=1)
    c.paint(c.ellipse(0, -21, 11, 6) & c.rect(-3, -30, 6, 12), (220, 60, 60))
    for x in (-10, -4, 4, 10):
        c.paint(c.line((x, -18), (x * 0.25, -6), 0.5), (200, 200, 200))
    c.shade(c.rrect(-4, -7, 8, 7, 1), (170, 120, 60), k=0.8)
    c.paint(c.rect(-4, -4, 8, 1), (230, 200, 60))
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
