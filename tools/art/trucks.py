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
from draw import ART, LIGHT, ROOT, Canvas, highlight, leafy, manifest, save, shadow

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

    def at(x, y):
        return (x * ca - y * sa, x * sa + y * ca)

    def dot(x, y, r):
        return c.circle(*at(x, y), r)

    chrome = dict(hi=(255, 255, 255), lo=(70, 64, 96))
    # Axles and chassis rails, then four huge tires with chunky treads.
    for fx in (-7, 7):
        c.shade(box(fx - 0.9, -7, fx + 0.9, 7), (110, 104, 130), k=0.4)
    c.paint(box(-8, -2.8, 8, 2.8), (50, 44, 62))
    for fx in (-7, 7):
        for fy in (-7.2, 7.2):
            tire = R([(fx - 4.7, fy - 2.3), (fx - 3.9, fy - 3.2), (fx + 3.9, fy - 3.2), (fx + 4.7, fy - 2.3),
                      (fx + 4.7, fy + 2.3), (fx + 3.9, fy + 3.2), (fx - 3.9, fy + 3.2), (fx - 4.7, fy + 2.3)])
            c.shade(tire, (73, 70, 86), hi=(176, 172, 200), lo=(38, 34, 76), k=0.9)
            for t in np.arange(-3.6, 4.4, 1.9):  # Lugs, staggered across the tread.
                c.tint(tire & (box(fx + t - 0.42, fy - 3.2, fx + t + 0.42, fy - 0.3) | box(fx + t + 0.5, fy + 0.3, fx + t + 1.34, fy + 3.2)), (16, 8, 24), 0.75)
    # Body: bed at the back, cab, hood and bumper. Painted in body grays so the
    # game can recolor each truck.
    for x0, x1 in ((-11.6, -10.4), (10.2, 11.5)):  # Bumpers.
        c.shade(box(x0, -4.4, x1, 4.4), (190, 188, 210), k=0.4, **chrome)
    shell = R([(-10.8, -4.4), (-10, -4.9), (8, -4.9), (10.4, -3.9), (10.8, -2), (10.8, 2), (10.4, 3.9), (8, 4.9), (-10, 4.9), (-10.8, 4.4)])
    c.shade(shell, (150, 150, 150), hi=(250, 250, 250), lo=(66, 66, 66), k=1.0, body=True)
    c.paint(R([(-9.8, -3.6), (-3.2, -3.6), (-3.2, 3.6), (-9.8, 3.6)]), (46, 38, 56))      # Bed.
    for y in (-2.2, 0, 2.2):
        c.paint(box(-9.8, y - 0.35, -3.2, y + 0.35), (84, 76, 98))
    c.shade(dot(-7, 0, 2.5), (62, 56, 76), hi=(160, 156, 184), k=0.7)                     # Spare tire.
    c.paint(dot(-7, 0, 1.0), (206, 204, 224))
    for y in (-3.8, 3.8):                                                                 # Roll cage.
        c.shade(box(-6, y - 0.4, -2.6, y + 0.4), (220, 218, 236), k=0.3, **chrome)
    c.shade(box(-3.7, -4.3, -2.7, 4.3), (220, 218, 236), k=0.3, **chrome)
    c.paint(R([(-2.7, -3.9), (-1.7, -3.5), (-1.7, 3.5), (-2.7, 3.9)]), (44, 60, 120))     # Back window.
    c.paint(R([(3.4, -3.6), (6.2, -4.0), (6.2, 4.0), (3.4, 3.6)]), (40, 110, 190))        # Windshield.
    c.paint(R([(4.0, -3.4), (6.0, -3.7), (6.0, 0.6), (4.0, 0.2)]), (130, 214, 255))
    c.paint(R([(4.6, -2.8), (5.7, -2.9), (5.7, -1.2), (4.6, -1.4)]), (246, 255, 255))
    roof = R([(-2.0, -3.9), (3.6, -3.7), (3.6, 3.7), (-2.0, 3.9)])
    c.shade(roof, (206, 206, 206), hi=(255, 255, 255), lo=(110, 110, 110), k=0.9, body=True)
    c.paint(box(-1.6, -0.7, 3.4, 0.7), (250, 250, 250), body=True)                        # Racing stripe.
    c.paint(box(6.4, -0.9, 10.6, 0.9), (250, 250, 250), body=True)
    c.shade(box(6.9, -1.5, 9.3, 1.5), (70, 70, 70), hi=(150, 150, 150), lo=(40, 40, 40), k=0.4, body=True)  # Hood scoop.
    c.paint(box(9.0, -1.1, 9.6, 1.1), (20, 14, 26))
    for y in (-2.7, -0.9, 0.9, 2.7):                                                      # Roof lamps.
        c.paint(dot(3.2, y, 0.62), (255, 226, 110))
    for side in (-1, 1):
        c.paint(dot(10.6, side * 3.0, 1.05), (255, 250, 190))
        c.paint(dot(-10.6, side * 3.6, 0.85), (255, 50, 40))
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


def leaves(img, alpha, rng, x, y, r, base):
    """A tree from above: leaf clumps climbing toward the light at the top left."""
    disc(img, alpha, x + r * 0.35, y + r * 0.4, r, GRASS_SHADOW)
    disc(img, alpha, x, y, r, leafy(base, 0.02))
    for i in range(int(r * 4.5)):
        t = i / (r * 4.5)
        a, far = rng.uniform(0, 2 * math.pi), r * math.sqrt(rng.uniform(0, 1)) * (0.86 - 0.45 * t)
        cx, cy = x + math.cos(a) * far - r * 0.3 * t, y + math.sin(a) * far - r * 0.34 * t
        size = r * rng.uniform(0.2, 0.32)
        disc(img, alpha, cx + 0.7, cy + 0.8, size, leafy(base, max(0, t * 0.8 - 0.2)))
        disc(img, alpha, cx, cy, size, leafy(base, min(1, 0.12 + t * 0.8)))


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

    # How strongly a slope along the track, or across it, faces the light.
    toward = np.array(LIGHT[:2]) / np.hypot(*LIGHT[:2])
    face_s = -(tang[idx] @ toward).reshape(H, W)
    face_l = -(normal[idx] @ toward).reshape(H, W)
    deco = np.random.default_rng(spec["seed"] + 500)  # Looks only: never the terrain.

    def light(m, amount):
        """Brightens (amount > 0) or shades the ground where m is set."""
        up = np.clip(amount, 0, 1)[..., None]
        down = np.clip(-amount, 0, 1)[..., None]
        out = img + (np.array((255, 226, 160)) - img) * up
        out = out + (np.array((44, 16, 24)) - out) * down
        img[m] = out[m]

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
    # Ruts worn by the racing line, tread prints in them, and a rounded berm.
    wander = 1.4 * np.sin(2 * np.pi * s / L * 5) + n1 * 0.8
    for rut in (-7, 7):
        q = (lat - rut - wander) / 2.4
        light(on, 0.42 * 2 * q * np.exp(-q * q) * face_l - 0.12 * np.exp(-q * q))
        prints = on & (np.abs(q) < 0.8) & (np.abs((s + np.abs(lat - rut - wander) * 0.8) % 3 - 1.5) < 0.6)
        light(prints, np.full((H, W), -0.13))
    ridge = (d - HW - 1.2) / 2.6
    light(wall, -0.62 * 2 * ridge * np.exp(-ridge * ridge) * face_l * np.sign(lat))
    for _ in range(260):  # Pebbles, lit on one side.
        px, py = int(deco.uniform(1, W - 2)), int(deco.uniform(1, H - 2))
        if d[py, px] < HW + EDGE + 3:
            img[py, px] = img[py, px] * 0.5 + np.array((250, 214, 160)) * 0.5
            img[py + 1, px + 1] *= 0.62

    def along(a, b):
        return (s >= frac(a)) & (s <= frac(b))

    for f in spec["features"]:
        kind = f[0]
        if kind == "bumps":
            m = along(f[1], f[2]) & on
            wave = np.cos(2 * np.pi * s / 9)
            slope = -np.sin(2 * np.pi * s / 9)
            light(m, 0.55 * slope * face_s + 0.1 * wave - 0.03)
            code[m & (d <= HW + EDGE)] = BUMPS
        elif kind == "jump":
            s0 = frac(f[1])
            ramp = (s >= s0) & (s < s0 + 14) & on
            k = np.clip((s - s0) / 14, 0, 1)
            face = np.array((162, 110, 64)) * (1 - k)[..., None] + np.array((214, 168, 112)) * k[..., None]
            img[ramp] = face[ramp] * (1 + 0.04 * n3[ramp])[:, None]
            boards = np.where(np.floor(lat / 3.4) % 2 == 0, 0.08, -0.1) + 0.05 * n3
            light(ramp, boards + 0.3 * k * np.clip(face_s, -0.6, 1))
            light(ramp & (np.abs(lat / 3.4 - np.round(lat / 3.4)) < 0.14), np.full((H, W), -0.45))
            arrow = ramp & (np.abs(lat) < 6.4) & (np.abs((s - s0 - 3) + np.abs(lat) * 0.6 - 4.4) < 1.3)
            img[arrow] = (255, 226, 60)  # Points the way up.
            lip = (s >= s0 + 11) & (s < s0 + 14) & on
            planks = np.where((np.floor(lat / 3) % 2) == 0, 1.0, 0.8)
            img[lip] = (np.array((226, 146, 66)) * planks[..., None])[lip]
            light(lip & (s >= s0 + 13), np.full((H, W), 0.55))
            stripe = (s >= s0) & (s < s0 + 2) & on
            chevron = (np.floor((lat + 40) / 4) % 2) == 0
            img[stripe & chevron] = (250, 210, 0)
            img[stripe & ~chevron] = (30, 24, 20)
            drop = (s >= s0 + 14) & (s < s0 + 22) & on
            img[drop] *= (0.36 + 0.64 * np.clip((s - s0 - 14) / 8, 0, 1))[drop][:, None]
            code[(s >= s0) & (s < s0 + 14) & (d <= HW + EDGE)] = RAMP
        elif kind == "crush":
            # A row of flattened cars across the track to bounce over.
            s0 = frac(f[1])
            colors = [(40, 120, 220), (230, 220, 60), (40, 180, 90), (220, 60, 160)]
            for j, lc in enumerate((-10.5, 0, 10.5)):
                car = (np.abs(s - s0 - 9) <= 8) & (np.abs(lat - lc) <= 4.5) & on
                col = np.array(colors[(j + n) % 4], float)
                u, v = s - s0 - 9, lat - lc
                shade_m = on & (np.abs(u) <= 9) & (np.abs(v) <= 5.5) & ~car
                light(shade_m, np.full((H, W), -0.5))  # Pressed into the dirt.
                img[car] = col
                # Sides curve away; the roof and hood are buckled.
                light(car, 0.55 * np.sign(v) * np.clip((np.abs(v) - 2.6) / 1.9, 0, 1) * face_l * -1
                      + 0.45 * np.sign(u) * np.clip((np.abs(u) - 6) / 2, 0, 1) * face_s * -1 + 0.24 * n2 * (n3 * 0.5 + 0.8))
                roof = car & (np.abs(u - 0.4) <= 5.2) & (np.abs(v) <= 3.4)
                img[roof] = (34, 44, 84)  # Glass all round a crushed roof.
                top = car & (np.abs(u - 0.2) <= 2.8) & (np.abs(v) <= 2.7)
                img[top] = highlight(tuple(col), 0.25)
                light(top, 0.35 * n2)
                crack = (roof & ~top & (np.abs(n3) < 0.16)) | (top & (np.abs(n2) < 0.07))
                img[crack] = (206, 226, 244)
                img[car & (np.abs(u) > 7) & (np.abs(np.abs(v) - 3) <= 0.9)] = (255, 246, 190) if j % 2 else (250, 60, 50)
                img[on & (np.abs(np.abs(u) - 5) <= 1.4) & (np.abs(np.abs(v) - 4.7) <= 0.7)] = (22, 16, 26)  # Flat tires.
            code[(np.abs(s - s0 - 9) <= 8) & (d <= HW + EDGE)] = CRUSH
        elif kind == "mud":
            a, b, lo, hi = f[1:]
            mid_s, half_s = (frac(a) + frac(b)) / 2, (frac(b) - frac(a)) / 2
            mid_l, half_l = (lo + hi) / 2, (hi - lo) / 2
            shape = ((s - mid_s) / half_s) ** 2 + ((lat - mid_l) / half_l) ** 2 + 0.35 * n2
            mud = (shape < 1) & on
            gy, gx = np.gradient(n2 + 0.5 * n3)
            wet = (gx * toward[0] + gy * toward[1]) * -1.0
            img[mud] = (np.array((84, 50, 30)) * (1 + 0.12 * n3[..., None]))[mud]
            light(mud, np.clip(wet * 0.75, -0.55, 0.5) - 0.12 * np.clip(1 - shape, 0, 1))
            pool = mud & (n2 < -0.3) & (shape < 0.75)  # Standing water with sky in it.
            img[pool] = (74, 84, 110)
            img[pool & (n3 > 0.25)] = (170, 200, 226)
            rim = (shape >= 1) & (shape < 1.3) & on
            light(rim, 0.3 * face_l * np.sign(mid_l - lat) - 0.22)
            shine = mud & (n2 > 0.4) & (n3 > 0.3)
            img[shine] = (226, 190, 146)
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
            paint = (246, 246, 246) if k % 4 == 0 else (232, 40, 44) if k % 4 == 2 else (70, 64, 84)
            disc(img, alpha, x + 0.9, y + 1.1, 3.4, (20, 10, 16))
            disc(img, alpha, x, y, 3.3, shadow(paint, 0.62))
            disc(img, alpha, x - 0.35, y - 0.4, 2.8, paint)
            disc(img, alpha, x - 1.2, y - 1.3, 1.0, highlight(paint, 0.6))
            disc(img, alpha, x + 0.1, y + 0.1, 1.5, (14, 8, 18))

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
                rect(img, alpha, x, y, x + bw, y + bh, (104, 98, 128))
                skins = [(255, 214, 176), (230, 164, 116), (150, 92, 60), (104, 62, 44)]
                shirts = [(250, 60, 60), (60, 120, 250), (250, 220, 60), (250, 250, 250), (60, 200, 90), (250, 140, 200), (255, 140, 30)]
                for r in range(3):  # Each step catches the light on its edge.
                    rect(img, alpha, x, y + r * 5, x + bw, y + r * 5 + 1, (206, 202, 224))
                    rect(img, alpha, x, y + r * 5 + 4, x + bw, y + r * 5 + 5, (58, 50, 80))
                    for cx in range(x + 2, x + bw - 1, 3):
                        if rng.random() < 0.85:
                            hop = int(rng.random() < 0.3)
                            rect(img, alpha, cx, y + r * 5 + 1 - hop, cx + 2, y + r * 5 + 2 - hop, (60, 34, 30) if rng.random() < 0.6 else (220, 170, 80))
                            rect(img, alpha, cx, y + r * 5 + 2 - hop, cx + 2, y + r * 5 + 3 - hop, skins[rng.integers(0, 4)])
                            rect(img, alpha, cx, y + r * 5 + 3 - hop, cx + 2, y + r * 5 + 5 - hop, shirts[rng.integers(0, 7)])
                rect(img, alpha, x, y + bh - 1, x + bw, y + bh, (58, 50, 80))
                for px in (x, x + bw - 1):  # Pennants on the corner posts.
                    rect(img, alpha, px, y - 1, px + 1, y + bh, (240, 240, 250))
                break
    for _ in range(400):  # Trees.
        r = rng.uniform(5, 9)
        x, y = rng.uniform(0, W), rng.uniform(0, H)
        if clear(x - r - 1, y - r - 1, x + r + 4, y + r + 4):
            leaves(img, alpha, deco, x, y, r, [(44, 150, 44), (70, 160, 36), (30, 132, 56)][deco.integers(0, 3)])
    for _ in range(300):  # Hay bales.
        x, y = rng.uniform(0, W), rng.uniform(0, H)
        if clear(x - 1, y - 1, x + 10, y + 8):
            rect(img, alpha, x + 1, y + 2, x + 10, y + 8, GRASS_SHADOW)
            rect(img, alpha, x, y, x + 9, y + 6, (236, 194, 84))
            rect(img, alpha, x, y, x + 9, y + 1, (255, 238, 160))
            rect(img, alpha, x, y + 5, x + 9, y + 6, (160, 104, 44))
            for _ in range(7):  # Straw.
                sx, sy = x + deco.uniform(0, 7), y + deco.uniform(1, 5)
                rect(img, alpha, sx, sy, sx + 2, sy + 1, (255, 226, 130) if deco.random() < 0.5 else (196, 142, 60))
            for cx in (x + 2, x + 6):
                rect(img, alpha, cx, y, cx + 1, y + 6, (150, 60, 40))
    for _ in range(140):  # Grass tufts.
        x, y = int(rng.uniform(0, W - 3)), int(rng.uniform(0, H - 3))
        if free[y:y + 3, x:x + 3].all():
            rect(img, alpha, x, y, x + 1, y + 2, GRASS_TUFT)
            rect(img, alpha, x + 2, y, x + 3, y + 2, GRASS_TUFT)

    for _ in range(70):  # Wildflowers.
        x, y = int(deco.uniform(1, W - 2)), int(deco.uniform(1, H - 2))
        if free[y - 1:y + 2, x - 1:x + 2].all() and not alpha[y - 1:y + 2, x - 1:x + 2].any():
            color = [(255, 255, 255), (255, 220, 60), (255, 130, 200)][deco.integers(0, 3)]
            rect(img, alpha, x, y, x + 1, y + 1, color)
            rect(img, alpha, x, y + 1, x + 1, y + 2, GRASS_TUFT)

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
