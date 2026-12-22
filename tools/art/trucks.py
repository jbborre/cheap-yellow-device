"""Mud Stompers art: monster trucks seen from above in 32 headings, and the
dirt tracks with their bumps, jumps, crushed cars, mud and tire walls.

Each track also gets a terrain map and its racing line, written straight to
include/art/TruckTracks.h, so the game knows where the dirt, walls, bumps,
ramps and mud are. Track shapes and features are set in TRACKS below; after
changing them, run generate.py (or this module's generate()) and then
png2header.py. Grass is not in the track images: the game paints mowed
stripes behind them, which saves flash.
"""
import math
import os

import numpy as np
from PIL import Image

import rgb332
from draw import ART, ROOT, Canvas, darker, lighter, manifest, mix, save

GROUP = "TruckArt"
W, H = 320, 240
HW = 17      # Half the dirt's width.
EDGE = 4     # Soft berm beside the dirt; past it is the wall.
WALL = 10    # The tire wall is drawn out to here from the racing line.
CELL = 2     # Terrain map cell size in pixels.
WAYPOINTS = 40

# Terrain codes, as the game reads them.
SOLID, DIRT, BERM, BUMPS, RAMP, MUD, CRUSH = range(7)

# Grass the game paints behind the tracks (two mowed stripes); shadows and
# tufts in the art are drawn to sit on it.
GRASS_SHADOW = (0, 73, 0)
GRASS_TUFT = (36, 109, 0)

# Feature positions are fractions of a lap from the start line.
TRACKS = [
    {
        "name": "DUST BOWL",
        "seed": 3,
        "points": [(70, 42), (160, 40), (250, 42), (288, 80), (288, 150), (262, 205), (215, 210),
                   (180, 172), (140, 172), (105, 210), (58, 205), (32, 150), (32, 82)],
        "features": [("bumps", 0.20, 0.30), ("jump", 0.56), ("mud", 0.83, 0.90, -14, 6)],
    },
    {
        "name": "FIGURE EIGHT",
        "seed": 8,
        "points": [(292, 110), (280, 175), (225, 192), (160, 128), (108, 64), (52, 52), (28, 110),
                   (45, 178), (105, 188), (160, 128), (212, 80), (262, 58)],
        # The first jump launches trucks right over the crossing.
        "features": [("bumps", 0.06, 0.13), ("jump", 0.205), ("bumps", 0.40, 0.48), ("crush", 0.60),
                     ("mud", 0.88, 0.95, -12, 8)],
    },
    {
        "name": "CANYON CRAWL",
        "seed": 21,
        "points": [(90, 40), (200, 40), (268, 44), (290, 70), (268, 98), (200, 100), (140, 100), (112, 128),
                   (140, 156), (220, 156), (262, 160), (288, 186), (262, 212), (160, 212), (60, 210), (32, 170),
                   (36, 110), (38, 62)],
        "features": [("crush", 0.09), ("bumps", 0.27, 0.34), ("mud", 0.37, 0.41, -12, 10), ("bumps", 0.43, 0.49),
                     ("jump", 0.63), ("crush", 0.76), ("bumps", 0.88, 0.94)],
    },
]


# ---- Trucks ------------------------------------------------------------------------------
def truck(k):
    """A monster truck heading k * 360/32 degrees clockwise from facing right."""
    a = math.radians(k * 360 / 32)
    ca, sa = math.cos(a), math.sin(a)
    c = Canvas(34, 34, 17, 17)

    def R(pts):
        return c.poly([(x * ca - y * sa, x * sa + y * ca) for x, y in pts])

    def box(x0, y0, x1, y1):
        return R([(x0, y0), (x1, y0), (x1, y1), (x0, y1)])

    body = (140, 140, 140)
    # Four huge tires with chunky treads.
    for fx in (-7, 7):
        for fy in (-7, 7):
            tire = box(fx - 4.5, fy - 3, fx + 4.5, fy + 3)
            c.shade(tire, (40, 40, 44), hi=(85, 85, 92), lo=(15, 15, 18), k=0.8)
            for t in range(-4, 5, 2):
                c.paint(box(fx + t - 0.4, fy - 3, fx + t + 0.4, fy + 3), (12, 12, 14))
    # Chassis rails between the wheels.
    c.paint(box(-8, -2.5, 8, 2.5), (60, 60, 66))
    # Body: bed at the back, cab, hood and bumper. Painted in body grays so the
    # game can recolor each truck.
    shell = R([(-10.5, -4.6), (8, -4.6), (10.5, -3.6), (10.5, 3.6), (8, 4.6), (-10.5, 4.6)])
    c.shade(shell, body, hi=(205, 205, 205), lo=(80, 80, 80), k=0.9, body=True)
    c.paint(R([(-9.5, -3.4), (-3, -3.4), (-3, 3.4), (-9.5, 3.4)]), (84, 84, 84), body=True)  # Bed floor.
    c.paint(box(-3.6, -4.2, -2.6, 4.2), (210, 210, 220))                                   # Roll bar.
    c.shade(R([(-2.4, -4.1), (4, -4.1), (4, 4.1), (-2.4, 4.1)]), (200, 200, 200), hi=(245, 245, 245),
            lo=(140, 140, 140), k=0.7, body=True)                                         # Roof.
    c.paint(R([(4, -4), (6.2, -3.6), (6.2, 3.6), (4, 4)]), (90, 200, 255))                # Windshield.
    c.paint(R([(4.4, -2.6), (5.4, -2.2), (5.4, -0.8), (4.4, -1.2)]), (220, 250, 255))
    c.paint(box(-2.6, -3.4, -2.0, 3.4), (40, 90, 140))                                    # Back window.
    c.paint(box(6.4, -0.5, 10.2, 0.5), (245, 245, 245), body=True)                        # Hood stripe.
    for side in (-1, 1):
        c.paint(c.circle(10.3 * ca - side * 2.7 * sa, 10.3 * sa + side * 2.7 * ca, 0.9), (255, 240, 140))
        c.paint(c.circle(-10.4 * ca - side * 3.4 * sa, -10.4 * sa + side * 3.4 * ca, 0.7), (230, 30, 30))
    save(c, GROUP, f"truck{k}", f"trucks/truck_{k:02d}.png", outline=(10, 8, 6))


# ---- Tracks ------------------------------------------------------------------------------
def spline(points, step=1.0):
    """Closed Catmull-Rom curve through the points, resampled every step pixels."""
    pts = np.array(points, float)
    n = len(pts)
    out = []
    for i in range(n):
        p0, p1, p2, p3 = pts[(i - 1) % n], pts[i], pts[(i + 1) % n], pts[(i + 2) % n]
        k = max(4, int(np.linalg.norm(p2 - p1) * 3))
        for t in np.arange(k) / k:
            out.append(0.5 * (2 * p1 + (p2 - p0) * t + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t * t
                              + (3 * p1 - p0 - 3 * p2 + p3) * t ** 3))
    closed = np.vstack([out, out[:1]])
    d = np.r_[0, np.cumsum(np.linalg.norm(np.diff(closed, axis=0), axis=1))]
    s = np.arange(0, d[-1], step)
    return np.stack([np.interp(s, d, closed[:, 0]), np.interp(s, d, closed[:, 1])], 1), d[-1]


def tangents(center):
    t = np.roll(center, -2, 0) - np.roll(center, 2, 0)
    return t / np.linalg.norm(t, axis=1)[:, None]


def nearest(center, P):
    """Index of and distance to the nearest racing-line point for each point in P."""
    idx = np.empty(len(P), int)
    dist = np.empty(len(P))
    for a in range(0, len(P), 2048):
        d2 = ((P[a:a + 2048, None, :] - center[None, :, :]) ** 2).sum(2)
        i = d2.argmin(1)
        idx[a:a + 2048] = i
        dist[a:a + 2048] = np.sqrt(d2[np.arange(len(i)), i])
    return idx, dist


def value_noise(rng, cell):
    gw, gh = W // cell + 3, H // cell + 3
    g = (rng.random((gh, gw)) * 255).astype(np.uint8)
    img = Image.fromarray(g).resize((gw * cell, gh * cell), Image.BICUBIC)
    return np.asarray(img, float)[:H, :W] / 127.5 - 1


def disc(img, alpha, x, y, r, color):
    """Anti-aliased filled circle painted into a float image."""
    x0, x1 = max(0, int(x - r - 1)), min(W, int(x + r + 2))
    y0, y1 = max(0, int(y - r - 1)), min(H, int(y + r + 2))
    if x0 >= x1 or y0 >= y1:
        return
    yy, xx = np.mgrid[y0:y1, x0:x1]
    cov = np.clip(r + 0.5 - np.hypot(xx + 0.5 - x, yy + 0.5 - y), 0, 1)[..., None]
    img[y0:y1, x0:x1] = img[y0:y1, x0:x1] * (1 - cov) + np.array(color, float) * cov
    alpha[y0:y1, x0:x1] = np.maximum(alpha[y0:y1, x0:x1], cov[..., 0])


def rect(img, alpha, x0, y0, x1, y1, color):
    x0, y0, x1, y1 = max(0, int(x0)), max(0, int(y0)), min(W, int(x1)), min(H, int(y1))
    if x0 < x1 and y0 < y1:
        img[y0:y1, x0:x1] = color
        alpha[y0:y1, x0:x1] = 1


def track(n, spec):
    rng = np.random.default_rng(spec["seed"])
    center, L = spline(spec["points"])
    tang = tangents(center)
    normal = np.stack([-tang[:, 1], tang[:, 0]], 1)  # The driver's right.
    ys, xs = np.mgrid[0:H, 0:W]
    P = np.stack([xs.ravel() + 0.5, ys.ravel() + 0.5], 1)
    idx, dist = nearest(center, P)
    s = (idx * 1.0).reshape(H, W)
    d = dist.reshape(H, W)
    lat = ((P - center[idx]) * normal[idx]).sum(1).reshape(H, W)

    def frac(f):
        return f * L

    n1, n2, n3 = value_noise(rng, 14), value_noise(rng, 5), value_noise(rng, 2)
    img = np.zeros((H, W, 3))
    alpha = np.zeros((H, W))
    code = np.full((H, W), SOLID, np.uint8)

    # Packed ground under the tire wall, the soft berm, then the dirt.
    wall = d <= HW + WALL
    ground = np.array((96, 74, 52)) * (1 + 0.08 * n2[..., None])
    img[wall] = ground[wall]
    alpha = np.clip(HW + WALL + 0.5 - d, 0, 1)
    t = np.clip((d - HW) / EDGE, 0, 1)
    berm = np.array((132, 92, 54)) * (1.14 - 0.34 * t)[..., None] * (1 + 0.06 * n2[..., None])
    m = d <= HW + EDGE + 0.5
    cov = np.clip(HW + EDGE + 0.5 - d, 0, 1)[..., None]
    img[m] = (img * (1 - cov) + berm * cov)[m]
    code[d <= HW + EDGE] = BERM
    groove = 1 - 0.11 * np.exp(-((np.abs(lat) - 7) / 2.2) ** 2)
    loose = 1 + 0.07 * np.clip((d - (HW - 5)) / 5, 0, 1)
    dirt = np.array((162, 110, 64)) * (groove * loose * (1 + 0.07 * n1 + 0.05 * n2 + 0.03 * n3))[..., None]
    cov = np.clip(HW + 0.5 - d, 0, 1)[..., None]
    m = d <= HW + 0.5
    img[m] = (img * (1 - cov) + dirt * cov)[m]
    code[d <= HW] = DIRT
    on = d <= HW + 1

    def along(a, b):
        return (s >= frac(a)) & (s <= frac(b))

    for f in spec["features"]:
        kind = f[0]
        if kind == "bumps":
            m = along(f[1], f[2]) & on
            wave = np.cos(2 * np.pi * s / 9)
            img[m] *= (1 + 0.2 * wave + 0.08 * np.sin(2 * np.pi * s / 9))[m][:, None]
            code[m & (d <= HW + EDGE)] = BUMPS
        elif kind == "jump":
            s0 = frac(f[1])
            ramp = (s >= s0) & (s < s0 + 14) & on
            k = np.clip((s - s0) / 14, 0, 1)
            face = np.array((162, 110, 64)) * (1 - k)[..., None] + np.array((214, 168, 112)) * k[..., None]
            img[ramp] = face[ramp] * (1 + 0.04 * n3[ramp])[:, None]
            lip = (s >= s0 + 11) & (s < s0 + 14) & on
            planks = np.where((np.floor(lat / 3) % 2) == 0, 1.0, 0.8)
            img[lip] = (np.array((176, 104, 40)) * planks[..., None])[lip]
            stripe = (s >= s0) & (s < s0 + 2) & on
            chevron = (np.floor((lat + 40) / 4) % 2) == 0
            img[stripe & chevron] = (250, 210, 0)
            img[stripe & ~chevron] = (30, 24, 20)
            drop = (s >= s0 + 14) & (s < s0 + 22) & on
            img[drop] *= (0.55 + 0.45 * np.clip((s - s0 - 14) / 8, 0, 1))[drop][:, None]
            code[(s >= s0) & (s < s0 + 14) & (d <= HW + EDGE)] = RAMP
        elif kind == "crush":
            # A row of flattened cars across the track to bounce over.
            s0 = frac(f[1])
            colors = [(40, 120, 220), (230, 220, 60), (40, 180, 90), (220, 60, 160)]
            for j, lc in enumerate((-10.5, 0, 10.5)):
                car = (np.abs(s - s0 - 9) <= 8) & (np.abs(lat - lc) <= 4.5) & on
                col = np.array(colors[(j + n) % 4], float)
                dent = 1 + 0.18 * n3 - 0.12 * (np.abs(lat - lc) > 3.2)
                img[car] = (col * dent[..., None])[car]
                glass = car & (np.abs(s - s0 - 9 - 1.5) <= 2.5) & (np.abs(lat - lc) <= 3)
                img[glass] = (70, 90, 110)
                roof_crack = car & (np.abs(s - s0 - 9 - 1.5) <= 0.6) & (np.abs(lat - lc) <= 3)
                img[roof_crack] = (200, 220, 230)
            code[(np.abs(s - s0 - 9) <= 8) & (d <= HW + EDGE)] = CRUSH
        elif kind == "mud":
            a, b, lo, hi = f[1:]
            mid_s, half_s = (frac(a) + frac(b)) / 2, (frac(b) - frac(a)) / 2
            mid_l, half_l = (lo + hi) / 2, (hi - lo) / 2
            shape = ((s - mid_s) / half_s) ** 2 + ((lat - mid_l) / half_l) ** 2 + 0.35 * n2
            mud = (shape < 1) & on
            img[mud] = (np.array((70, 46, 26)) * (1 + 0.15 * n3[..., None]))[mud]
            rim = (shape >= 1) & (shape < 1.25) & on
            img[rim] *= 0.7
            shine = mud & (n2 > 0.45) & (n3 > 0.2)
            img[shine] = (140, 110, 80)
            code[(shape < 1.1) & (d <= HW + EDGE)] = MUD

    # Checkered start line.
    line = (s < 4) & on
    check = ((np.floor(s / 2) + np.floor((lat + 40) / 2.5)) % 2) == 0
    img[line & check] = (245, 245, 245)
    img[line & ~check] = (20, 20, 20)
    # Grid boxes behind the line.
    for row in (16, 44):
        for side in (-10, 10):
            box = (np.abs(s - (L - row)) <= 0.6) & (np.abs(lat - side) <= 5)
            img[box & on] = (220, 210, 190)

    # Tire walls along both sides, skipped where another stretch of track runs.
    dgrid = d
    k = 0
    for i in range(0, len(center), 6):
        for side in (-1, 1):
            x, y = center[i] + normal[i] * side * (HW + 7.5)
            xi, yi = int(x), int(y)
            if not (0 <= xi < W and 0 <= yi < H) or dgrid[yi, xi] < HW + 6:
                continue
            k += 1
            paint = (230, 200, 30) if k % 7 == 0 else (235, 235, 235) if k % 7 == 3 else None
            disc(img, alpha, x + 0.6, y + 0.8, 3.4, (12, 10, 8))
            disc(img, alpha, x, y, 3.2, (36, 36, 40))
            disc(img, alpha, x - 0.7, y - 0.7, 2.0, paint or (72, 72, 78))
            disc(img, alpha, x, y, 1.3, (10, 10, 12))

    # Scenery on the grass: trees, hay bales, bleachers and tufts.
    free = d > HW + WALL + 2
    placed = []

    def clear(x0, y0, x1, y1):
        x0, y0, x1, y1 = int(max(0, x0)), int(max(0, y0)), int(min(W, x1)), int(min(H, y1))
        if x0 >= x1 or y0 >= y1 or not free[y0:y1, x0:x1].all():
            return False
        if y0 < 16 and (x0 < 100 or x1 > 220):  # Keep the HUD corners plain.
            return False
        for a in placed:
            if x0 < a[2] and x1 > a[0] and y0 < a[3] and y1 > a[1]:
                return False
        placed.append((x0, y0, x1, y1))
        return True

    for _ in range(4):  # Bleachers full of fans.
        for _ in range(200):
            bw, bh = rng.integers(40, 70), 14
            x, y = rng.integers(0, W - bw), rng.integers(0, H - bh)
            if clear(x - 2, y - 2, x + bw + 2, y + bh + 4):
                rect(img, alpha, x + 2, y + 3, x + bw + 2, y + bh + 3, GRASS_SHADOW)
                rect(img, alpha, x, y, x + bw, y + bh, (120, 120, 130))
                for r in range(3):
                    rect(img, alpha, x, y + r * 5, x + bw, y + r * 5 + 1, (170, 170, 180))
                    for cx in range(x + 2, x + bw - 1, 3):
                        if rng.random() < 0.8:
                            fan = [(250, 60, 60), (60, 120, 250), (250, 220, 60), (250, 250, 250), (60, 200, 90),
                                   (250, 140, 200)][rng.integers(0, 6)]
                            rect(img, alpha, cx, y + r * 5 + 2, cx + 2, y + r * 5 + 4, fan)
                break
    for _ in range(400):  # Trees.
        r = rng.uniform(5, 9)
        x, y = rng.uniform(0, W), rng.uniform(0, H)
        if clear(x - r - 1, y - r - 1, x + r + 4, y + r + 4):
            disc(img, alpha, x + 3, y + 3, r, GRASS_SHADOW)
            disc(img, alpha, x, y, r, (24, 96, 30))
            disc(img, alpha, x - r * 0.25, y - r * 0.25, r * 0.72, (40, 140, 44))
            disc(img, alpha, x - r * 0.4, y - r * 0.4, r * 0.35, (90, 190, 80))
    for _ in range(300):  # Hay bales.
        x, y = rng.uniform(0, W), rng.uniform(0, H)
        if clear(x - 1, y - 1, x + 10, y + 8):
            rect(img, alpha, x + 1, y + 2, x + 10, y + 8, GRASS_SHADOW)
            rect(img, alpha, x, y, x + 9, y + 6, (225, 190, 90))
            for cx in (x + 3, x + 6):
                rect(img, alpha, cx, y, cx + 1, y + 6, (170, 130, 50))
    for _ in range(140):  # Grass tufts.
        x, y = int(rng.uniform(0, W - 3)), int(rng.uniform(0, H - 3))
        if free[y:y + 3, x:x + 3].all():
            rect(img, alpha, x, y, x + 1, y + 2, GRASS_TUFT)
            rect(img, alpha, x + 2, y, x + 3, y + 2, GRASS_TUFT)

    # Snap to the display colors (lightly dithered for texture) and save.
    index = rgb332.dithered(np.clip(img, 0, 255), strength=0.7)
    solid = alpha >= 0.5
    rgba = np.dstack([rgb332.to_rgb(index), np.where(solid, 255, 0).astype(np.uint8)])
    path = f"trucks/track_{n}.png"
    full = os.path.join(ART, path)
    os.makedirs(os.path.dirname(full), exist_ok=True)
    Image.fromarray(rgba, "RGBA").save(full)
    manifest.setdefault(GROUP, []).append({"file": path, "name": f"track{n}", "anchor": [0, 0]})

    # The game's data: terrain cells, the racing line and the starting grid.
    cells = code[CELL // 2::CELL, CELL // 2::CELL]
    packed = (cells[:, 0::2] | (cells[:, 1::2] << 4)).astype(np.uint8).ravel()
    way = [center[int((2 + i * L / WAYPOINTS)) % len(center)] for i in range(WAYPOINTS)]
    grid = []
    for row, side in ((16, -10), (16, 10), (44, -10), (44, 10)):
        i = int(L - row) % len(center)
        grid.append(center[i] + normal[i] * side)
    i0 = int(L - 20) % len(center)
    heading = math.atan2(tang[i0, 1], tang[i0, 0])
    return {"name": spec["name"], "map": packed, "way": way, "grid": grid, "heading": heading,
            "length": L}


def write_tracks(tracks):
    lines = [
        "#pragma once",
        "// Generated by tools/art/trucks.py. Do not edit; change TRACKS there and run",
        "// tools/art/generate.py. Terrain cells are 2x2 pixels, two per byte (low nibble",
        "// first): 0 wall, 1 dirt, 2 berm, 3 bumps, 4 ramp, 5 mud, 6 crushed cars.",
        "#include <stdint.h>",
        "namespace TruckTracks {",
        f"constexpr int cellSize = {CELL}, mapWidth = {W // CELL}, mapHeight = {H // CELL}, waypointCount = {WAYPOINTS};",
        "struct Track {",
        "  const char *name;",
        "  const uint8_t *map;",
        "  int16_t waypoints[waypointCount][2];",
        "  int16_t grid[4][2];",
        "  float heading;",
        "  uint16_t length;",
        "};",
    ]
    for n, t in enumerate(tracks):
        vals = ",".join(str(int(v)) for v in t["map"])
        lines.append(f"const uint8_t map{n}[{len(t['map'])}] = {{{vals}}};")
    lines.append("const Track tracks[] = {")
    for n, t in enumerate(tracks):
        way = ",".join(f"{{{int(round(x))},{int(round(y))}}}" for x, y in t["way"])
        grid = ",".join(f"{{{int(round(x))},{int(round(y))}}}" for x, y in t["grid"])
        lines.append(f'  {{"{t["name"]}", map{n}, {{{way}}}, {{{grid}}}, {t["heading"]:.4f}f, {int(t["length"])}}},')
    lines.append("};")
    lines.append(f"constexpr int trackCount = {len(tracks)};")
    lines.append("} // namespace TruckTracks\n")
    path = os.path.join(ROOT, "include", "art", "TruckTracks.h")
    with open(path, "w") as f:
        f.write("\n".join(lines))


def generate():
    for k in range(32):
        truck(k)
    write_tracks([track(n, spec) for n, spec in enumerate(TRACKS)])
