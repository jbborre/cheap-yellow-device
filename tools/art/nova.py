"""Nova Strike art: the player's fighter, enemy craft, the dreadnought boss,
missiles, power-ups, explosions and space scenery.

Ships are drawn from above: the player faces up the screen, enemies face
down. Every image is anchored on its center.
"""
import math
import random

import numpy as np

from draw import S, Canvas, fbm, lighter, mix, save, shadow, shift

GROUP = "NovaArt"
INK = (8, 6, 24)


def centered(w, h):
    return Canvas(w, h, w // 2, h // 2)


def mirror(pts):
    """A shape's right half plus its mirror image, as one polygon."""
    return pts + [(-x, y) for x, y in reversed(pts)]


# ---- Player ------------------------------------------------------------------------------
def seam(c, m, pts, alpha=0.55):
    """A panel line."""
    c.tint(m & c.polyline(pts, 0.5), (16, 14, 60), alpha)


def lamp(c, x, y, r, color):
    c.glow(x, y, r * 2.4, color, 0.75)
    c.paint(c.circle(x, y, r), lighter(color, 0.65))


def player(bank):
    """The Nova fighter. bank > 0 rolls it to the left: that wing looks shorter."""
    c = centered(34, 38)
    hull, trim, glass = (222, 228, 242), (24, 104, 250), (60, 200, 255)
    left, right = 1 - 0.55 * bank, 1 + 0.1 * bank

    def sx(x):
        return x * (left if x < 0 else right)

    def P(pts):
        return c.poly([(sx(x), y) for x, y in pts])

    for side in (-1, 1):
        # Engine pods, then swept wings with a blue flash and a cannon at the tip.
        c.shade(c.rrect(sx(side * 4.6) - 1.7, 5, 3.4, 10, 1.2), (108, 114, 146), k=0.7)
        wing = P([(side * 2.6, -4), (side * 6, -0.5), (side * 14, 6), (side * 14, 10.4), (side * 9, 9), (side * 4, 9.6)])
        c.shade(wing, (170, 178, 206) if side < 0 else (142, 150, 186), k=1.2)
        c.paint(P([(side * 6.6, 1.4), (side * 13.2, 7.2), (side * 13.2, 9), (side * 6.6, 4.4)]), trim)
        c.paint(P([(side * 6.6, 1.4), (side * 13.2, 7.2), (side * 13.2, 7.8), (side * 6.6, 2.2)]), (130, 200, 255))
        seam(c, wing, [(sx(side * 5), 0), (sx(side * 5), 9)])
        seam(c, wing, [(sx(side * 9.6), 3), (sx(side * 9.6), 9.4)])
        x = sx(side * 13)
        c.shade(c.capsule((x, -2), (x, 9), 1.5), (120, 128, 160), k=0.6)
        c.paint(c.rect(x - 1.5, 3, 3, 1.1), (255, 90, 60))
        lamp(c, x, -2.8, 0.9, (255, 214, 90))
    # Hull: a long arrow with a raised spine.
    body = c.poly(mirror([(0, -17.6), (1.6, -13), (3.2, -8), (4.9, 1), (5.2, 9), (3.4, 14)]))
    c.shade(body, hull, k=1.3)
    c.paint(body & c.poly(mirror([(0, -17.6), (1.4, -13.4), (0, -12.8)])), (240, 60, 60))   # Red nose.
    c.shade(c.poly(mirror([(0, 0.6), (1.9, 3), (1.6, 12), (0, 13)])), (238, 242, 252), k=0.6)  # Spine.
    c.paint(body & c.poly(mirror([(1.9, 2.6), (5.2, 5.4), (5.2, 7.8), (1.9, 5)])), trim)
    seam(c, body, [(-4, -4.6), (0, -11), (4, -4.6)], 0.35)
    # Cockpit glass with a glint.
    c.paint(c.ellipse(0, -5.6, 2.9, 5.2), (40, 50, 96))
    c.shade(c.ellipse(0, -5.8, 2.3, 4.5), glass, hi=(226, 255, 255), lo=(10, 60, 170), k=0.9)
    c.paint(c.ellipse(-0.8, -7.6, 0.55, 1.5), (255, 255, 255))
    for x in (-2, 2):
        c.shade(c.rrect(x - 1.5, 11.6, 3, 4, 0.9), (84, 90, 124), k=0.5)
        c.paint(c.ellipse(x, 15.2, 1.1, 0.7), (150, 240, 255))
    name = "playerBank" if bank else "playerLevel"
    save(c, GROUP, name, f"nova/{'player_bank' if bank else 'player_level'}.png", outline=INK)



# ---- Enemies -----------------------------------------------------------------------------
def dart():
    """Small drone: an arrowhead with a glowing core."""
    c = centered(22, 20)
    for side in (-1, 1):
        c.shade(c.poly([(side * 1, -7), (side * 9.4, -7), (side * 7.4, -1), (side * 1, 6)]), (112, 36, 176) if side < 0 else (84, 20, 140), k=0.9)
        c.paint(c.poly([(side * 3.4, -5.6), (side * 7.6, -5.8), (side * 6.6, -3.6), (side * 3.8, -2)]), (226, 90, 255))
        lamp(c, side * 8.2, -5.6, 0.7, (255, 90, 160))
    c.shade(c.poly(mirror([(0, 9), (2.6, 0), (2.2, -8), (0, -6.4)])), (176, 84, 236), k=0.9)
    c.paint(c.circle(0, -0.6, 2.4), (52, 4, 84))
    lamp(c, 0, -0.6, 1.6, (255, 60, 130))
    save(c, GROUP, "dart", "nova/dart.png", outline=INK)


def raider():
    """Fighter with forward-swept wings and twin guns."""
    c = centered(30, 28)
    hull, wingc = (214, 44, 52), (150, 24, 52)
    for side in (-1, 1):
        wing = c.poly([(side * 3, -4), (side * 13, -10.6), (side * 14.2, -6), (side * 12.4, 3.4), (side * 9.6, 1.6), (side * 4, 6.4)])
        c.shade(wing, wingc if side < 0 else shadow(wingc, 0.18), k=1.2)
        c.paint(c.poly([(side * 6, -4), (side * 12.6, -8.2), (side * 12.8, -5.8), (side * 6.2, -1.4)]), (255, 150, 40))
        c.paint(c.poly([(side * 6, -4), (side * 12.6, -8.2), (side * 12.7, -7.4), (side * 6, -3)]), (255, 228, 130))
        seam(c, wing, [(side * 9.4, -8), (side * 9, 2)])
        c.shade(c.capsule((side * 7, 2.6), (side * 7, 11), 1.5), (112, 112, 140), k=0.6)
        c.paint(c.rect(side * 7 - 1.6, 5, 3.2, 1), (40, 30, 56))
        lamp(c, side * 7, 12, 0.7, (255, 200, 70))
    body = c.poly(mirror([(0, -12.6), (2.6, -11), (4.4, -4), (4.2, 5), (2.2, 11), (0, 12.6)]))
    c.shade(body, hull, k=1.3)
    c.paint(body & c.rect(-1, -12, 2, 9), (92, 8, 34))
    c.tint(body & c.polyline([(-4.4, -2.6), (0, -1.2), (4.4, -2.6)], 0.6), (50, 0, 30), 0.6)
    c.paint(c.ellipse(0, 4, 2.7, 4.0), (60, 6, 24))  # Visor.
    c.shade(c.ellipse(0, 4, 2.1, 3.3), (255, 176, 40), hi=(255, 250, 190), lo=(200, 40, 10), k=0.7)
    for x in (-2, 2):
        c.paint(c.ellipse(x, -11.6, 1.0, 0.8), (255, 190, 90))
    save(c, GROUP, "raider", "nova/raider.png", outline=INK)


def lancer():
    """Heavy gunship with a beam emitter under its nose."""
    c = centered(46, 42)
    armor, plate = (72, 96, 134), (120, 150, 184)
    c.shade(c.poly([(-13, -9), (13, -9), (17, -4), (17, 3), (-17, 3), (-17, -4)]), shadow(armor, 0.3))  # Wing spar.
    for side in (-1, 1):
        x = side * 16
        c.shade(c.rrect(x - 3.4, -20, 6.8, 5, 1.4), (70, 72, 104), k=0.6)
        c.paint(c.ellipse(x, -19.4, 2.2, 1.2), (255, 160, 60))
        pod = c.capsule((x, -14), (x, 10), 4.7)
        c.shade(pod, armor, k=1.3)
        for y in (-12, -4):
            c.paint(c.rrect(x - 2.4, y, 4.8, 3.4, 0.8), (60, 20, 20))
            c.paint(c.rrect(x - 1.9, y + 0.5, 3.8, 2.2, 0.6), (255, 150, 30))
            c.paint(c.rect(x - 1.9, y + 0.5, 3.8, 0.7), (255, 236, 150))
        seam(c, pod, [(x - 5, 3), (x + 5, 3)])
        c.shade(c.capsule((x, 8), (x, 15), 1.3), (120, 124, 156), k=0.5)
    hull = c.poly(mirror([(0, -19), (6.6, -18), (10, -12), (10.6, 4), (8, 13), (0, 14)]))
    c.shade(hull, plate, k=1.6)
    for y in (-14, -9.4):
        c.paint(c.rrect(-5.4, y, 10.8, 2.4, 0.8), (40, 50, 84))
        for x in (-3.6, -1.2, 1.2, 3.6):
            c.paint(c.rect(x - 0.6, y + 0.6, 1.2, 1.2), (110, 220, 255))
    seam(c, hull, [(-10, -4.6), (10, -4.6)])
    for side in (-1, 1):
        seam(c, hull, [(side * 5, -4.6), (side * 6.4, 13)])
        c.paint(c.poly([(side * 7.4, -2), (side * 9.6, -2), (side * 9.2, 5), (side * 7.6, 5)]), (230, 60, 50))
    c.shade(c.ellipse(0, 1.4, 3.6, 4.2), (60, 190, 240), hi=(226, 255, 255), lo=(16, 50, 130), k=0.9)
    c.shade(c.poly([(-7.6, 9), (7.6, 9), (4.8, 18), (-4.8, 18)]), (86, 90, 124), k=0.9)
    c.paint(c.ellipse(0, 15.8, 4.2, 3.0), (70, 0, 20))
    lamp(c, 0, 16, 2.5, (255, 50, 50))
    save(c, GROUP, "lancer", "nova/lancer.png", outline=INK)


def hornet():
    """Missile carrier: a hex body with a rack of missiles on each side."""
    c = centered(40, 34)
    c.shade(c.rrect(-15, -3, 30, 6, 1.5), (92, 104, 50), k=0.7)
    for side in (-1, 1):
        rack = c.rrect(side * 15 - 4.4, -9.4, 8.8, 18.8, 2)
        c.shade(rack, (96, 112, 64), k=0.9)
        c.paint(c.rrect(side * 15 - 3.5, -7.6, 7, 15.2, 1), (34, 34, 44))
        for k in range(3):
            x = side * 15 + (k - 1) * 2.3
            c.shade(c.capsule((x, -5.6), (x, 5.4), 1.0), (236, 240, 250), k=0.4, cast=False)
            c.paint(c.ellipse(x, 5.8, 1.0, 1.7), (255, 50, 40))
            c.paint(c.rect(x - 1, -6.4, 2, 1.4), (250, 190, 50))
    body = c.poly([(math.cos(a) * 11.4, math.sin(a) * 11.4) for a in np.linspace(0, 2 * math.pi, 7)[:-1] + math.pi / 6])
    c.shade(body, (186, 202, 50), hi=(255, 255, 170), lo=(80, 84, 20), k=1.7)
    for a in np.linspace(0, 2 * math.pi, 7)[:-1] + math.pi / 6:
        seam(c, body, [(math.cos(a) * 6, math.sin(a) * 6), (math.cos(a) * 11, math.sin(a) * 11)])
    for a in (math.pi / 6, math.pi * 5 / 6, math.pi * 1.5):  # Hazard marks.
        c.paint(body & c.capsule((math.cos(a + 0.5) * 8.6, math.sin(a + 0.5) * 8.6), (math.cos(a + 0.75) * 8.6, math.sin(a + 0.75) * 8.6), 0.9), (40, 36, 30))
    c.paint(c.circle(0, 0, 6.2), (62, 66, 28))
    c.shade(c.circle(0, 0, 4.8), (240, 130, 20), hi=(255, 250, 170), lo=(150, 40, 0), k=1.2)
    lamp(c, -0.6, -0.6, 1.9, (255, 236, 110))
    save(c, GROUP, "hornet", "nova/hornet.png", outline=INK)


def carrier():
    """Supply carrier: an orange pod that drops a power-up."""
    c = centered(34, 24)
    for side in (-1, 1):
        c.shade(c.poly([(side * 11, -5), (side * 16, -9.4), (side * 16.4, 9.4), (side * 11, 5)]), (170, 92, 28), k=0.9)
        c.paint(c.rect(side * 14.4 - 1, -5, 2, 10), (255, 226, 130))
    pod = c.capsule((-9.6, 0), (9.6, 0), 7.2)
    c.shade(pod, (244, 146, 24), hi=(255, 236, 160), lo=(136, 52, 10), k=1.7)
    for k in range(-3, 4):  # Hazard stripes along the belly.
        c.paint(pod & c.poly([(k * 4 - 1, 3.4), (k * 4 + 1, 3.4), (k * 4 - 1, 6), (k * 4 - 3, 6)]), (56, 30, 30))
    for x in (-5, 5):
        seam(c, pod, [(x, -7), (x, 3)])
    c.paint(c.rrect(-12, -2.6, 24, 4.6, 2), (92, 40, 14))
    for x in (-8, 0, 8):
        lamp(c, x, -0.3, 1.6, (255, 240, 100))
    save(c, GROUP, "carrier", "nova/carrier.png", outline=INK)


def dreadnought():
    """The sector boss: a wedge-shaped battleship with wing cannons and a reactor core."""
    c = centered(164, 84)
    hull, deck, dark = (96, 78, 150), (150, 128, 204), (40, 30, 72)
    rng = random.Random(5)
    for side in (-1, 1):
        # Engine blocks behind the wing, then the wing in overlapping armor plates.
        for x in (34, 46):
            c.shade(c.rrect(side * x - 4, -27 + (x - 34) * 0.3, 8, 10, 2), (80, 78, 116), k=0.8)
            c.paint(c.rect(side * x - 2.6, -27 + (x - 34) * 0.3, 5.2, 1.6), (90, 200, 255))
        wing = c.poly([(side * 18, -26), (side * 78, -10), (side * 80.4, 4), (side * 60, 12.4), (side * 22, 18)])
        c.shade(wing, hull if side < 0 else shadow(hull, 0.12), k=2.2)
        inner = c.poly([(side * 26, -19), (side * 50, -13), (side * 48, 9), (side * 26, 13)])
        c.shade(wing & inner, mix(hull, deck, 0.55), k=1.0)
        outer = c.poly([(side * 63, -11.6), (side * 76, -7.8), (side * 77.6, 2.6), (side * 63, 8)])
        c.shade(wing & outer, mix(hull, deck, 0.4), k=0.9)
        for x0, y0, x1, y1 in ((26, -8, 50, -4), (26, 3, 49, 2), (37, -16, 37, 11), (69, -10, 70, 5), (63, -2, 78, -1)):
            seam(c, wing, [(side * x0, y0), (side * x1, y1)])
        c.paint(wing & c.poly([(side * 20, 13.6), (side * 60, 8.4), (side * 60, 10.8), (side * 20, 16.6)]), (214, 40, 76))
        for k in range(3):
            x, y = side * (31 + k * 6.5), -11.6 + k * 1.6
            c.paint(c.rrect(x - 2.6, y, 5.2, 2.2, 0.6), (70, 24, 20))
            c.paint(c.rect(x - 2, y + 0.5, 4, 1.2), (255, 176, 50))
        for _ in range(12):
            x, y = side * rng.uniform(28, 74), rng.uniform(-7, 7)
            c.paint(wing & c.rect(x, y, 1.0, 1.0), (120, 226, 255) if rng.random() < 0.6 else (24, 16, 50))
        # A wing cannon: housing, barrel with rings, glowing muzzle.
        x = side * 56
        c.shade(c.rrect(x - 7.4, -9.6, 14.8, 23, 3), (66, 56, 108), k=1.2)
        c.shade(c.rrect(x - 4.6, -6.6, 9.2, 9, 2), (112, 100, 160), k=0.8)
        c.paint(c.circle(x, -2.2, 1.9), (255, 90, 120))
        c.shade(c.capsule((x, 11), (x, 25), 3.6), (150, 152, 186), k=1.0)
        for y in (14, 18.4, 22.6):
            c.shade(c.rrect(x - 4.5, y - 0.9, 9, 1.9, 0.8), (92, 92, 130), k=0.5)
        lamp(c, x, 26, 2.3, (255, 50, 70))
    # Main hull: a wedge pointing down at the player, stepped like a fortress.
    body = c.poly(mirror([(0, -40.4), (16, -39), (24, -34), (30.4, -10), (24.6, 24), (10, 40.4)]))
    c.shade(body, deck, k=2.6)
    tier = c.poly(mirror([(0, -35), (13, -33), (22, -10), (17, 19), (6, 32)]))
    c.shade(tier, mix(deck, hull, 0.55), k=1.6)
    for side in (-1, 1):
        for pts in (((13, -33), (24, -34)), ((22, -10), (30, -10)), ((17, 19), (24.6, 24)), ((6, 32), (10, 40))):
            seam(c, body, [(side * p[0], p[1]) for p in pts])
        c.paint(body & c.poly([(side * 24, -26), (side * 26, -26), (side * 28.6, -12), (side * 26.4, -12)]), (214, 40, 76))
        for y in (-3, 2, 7, 12):
            c.paint(body & c.rect(side * (25.4 - (y + 3) * 0.16) - 0.8, y, 1.6, 2.2), (255, 214, 110))
    for y in (-29, -24.4, -19.8):  # Cooling vents.
        c.paint(c.rrect(-10, y, 20, 2.6, 1), dark)
        c.paint(c.rect(-9, y + 1.7, 18, 0.7), (214, 90, 220))
    for x, y in ((-12, 9), (12, 9), (0, 23)):  # Twin-barrel turrets.
        c.shade(c.circle(x, y, 5.4), (84, 78, 126), k=0.8)
        c.shade(c.rrect(x - 3.4, y - 3.6, 6.8, 6.4, 1.8), (172, 174, 204), k=0.9)
        for dx in (-1.6, 1.6):
            c.shade(c.capsule((x + dx, y + 2), (x + dx, y + 8), 0.95), (74, 74, 108), k=0.4)
        c.paint(c.circle(x, y - 0.6, 1.0), (255, 90, 90))
    # Reactor core: the weak spot.
    c.shade(c.circle(0, -6, 11), (70, 58, 114), k=1.2)
    c.paint(c.circle(0, -6, 8.8), (14, 30, 54))
    for k in range(8):
        a = k * math.pi / 4 + 0.39
        c.paint(c.capsule((math.cos(a) * 7.2, -6 + math.sin(a) * 7.2), (math.cos(a) * 9.6, -6 + math.sin(a) * 9.6), 0.8), (170, 170, 206))
    c.glow(0, -6, 13, (50, 255, 200), 0.8)
    c.shade(c.circle(0, -6, 5.8), (40, 232, 190), hi=(226, 255, 246), lo=(0, 110, 130), k=1.6, cast=False)
    c.paint(c.ellipse(-1.8, -8, 1.7, 1.3), (255, 255, 255))
    save(c, GROUP, "dreadnought", "nova/dreadnought.png", outline=INK)


def asteroids():
    rng = random.Random(7)
    for i, (name, r) in enumerate((("rockBig", 16), ("rockMid", 10), ("rockSmall", 6))):
        c = centered(r * 2 + 6, r * 2 + 6)
        nrng = np.random.default_rng(70 + i)
        pts = []
        for k in range(11):
            a = k / 11 * 2 * math.pi
            d = r * rng.uniform(0.78, 1.0)
            pts.append((math.cos(a) * d, math.sin(a) * d))
        rock = c.poly(pts)
        c.shade(rock, (158, 126, 104), hi=(244, 212, 166), lo=(58, 34, 56), k=r / 5)
        H, W = rock.shape
        n = fbm(nrng, H, W, max(8, r * 1.6), 3)
        c.tint(rock, (50, 24, 44), np.clip(-n, 0, 1) * 0.5)
        c.tint(rock, (255, 226, 180), np.clip(n - 0.15, 0, 1) * 0.35)
        for _ in range(max(2, r // 3)):  # Craters: dark bowl, lit far rim.
            x, y, cr = rng.uniform(-r * 0.55, r * 0.5), rng.uniform(-r * 0.55, r * 0.5), rng.uniform(r * 0.12, r * 0.27)
            hole = rock & c.ellipse(x, y, cr, cr * 0.9)
            c.tint(rock & c.ellipse(x + cr * 0.25, y + cr * 0.3, cr * 1.15, cr * 1.05), (255, 230, 190), 0.5)
            c.paint(hole, (84, 58, 66))
            c.paint(hole & ~shift(hole, int(cr * S * 0.35) + 1, int(cr * S * 0.35) + 1), (48, 28, 48))
        save(c, GROUP, name, f"nova/{name.lower()}.png", outline=INK)


# ---- Missiles ----------------------------------------------------------------------------
def missiles():
    """Homing missiles in 16 directions; direction 0 points up, then clockwise."""
    for tag, body, tip in (("Mine", (230, 235, 250), (60, 160, 255)), ("Foe", (112, 100, 128), (255, 50, 50))):
        for d in range(16):
            a = d / 16 * 2 * math.pi
            fwd = np.array([math.sin(a), -math.cos(a)])
            side = np.array([-fwd[1], fwd[0]])
            c = centered(16, 16)
            c.glow(*(-fwd * 5.6), 3.2, (255, 150, 40), 1.0)
            c.paint(c.taper(-fwd * 4.4, -fwd * 6.4, 1.3, 0.6), (255, 214, 90))  # Exhaust.
            c.paint(c.circle(*(-fwd * 4.8), 0.8), (255, 255, 230))
            for k in (-1, 1):
                fin = c.poly([tuple(-fwd * 4.2 + side * k * 3.0), tuple(-fwd * 1.2 + side * k * 0.8), tuple(-fwd * 3.6 + side * k * 0.6)])
                c.paint(fin, tip if k < 0 else shadow(tip, 0.35))
            c.shade(c.capsule(-fwd * 3.4, fwd * 2.6, 1.45), body, k=0.7)
            c.shade(c.taper(fwd * 2.4, fwd * 5.0, 1.4, 0.4), tip, hi=(255, 236, 226), k=0.5)
            c.tint(c.line(tuple(-fwd * 0.6 - side * 1.4), tuple(-fwd * 0.6 + side * 1.4), 0.6), (20, 16, 60), 0.5)
            save(c, GROUP, f"missile{tag}{d}", f"nova/missile_{tag.lower()}_{d}.png", outline=INK)


# ---- Power-ups ---------------------------------------------------------------------------
def powerups():
    for name, letter, color in (("Gun", "B", (30, 120, 255)), ("Missiles", "M", (255, 84, 24)),
                                ("Shield", "S", (30, 200, 70)), ("Laser", "L", (190, 60, 255))):
        c = centered(18, 18)
        c.glow(0, 0, 9, color, 0.8)
        c.shade(c.rrect(-6.8, -6.8, 13.6, 13.6, 3.6), (226, 230, 246), lo=(110, 110, 160), k=0.7)  # Metal frame.
        c.shade(c.rrect(-5.4, -5.4, 10.8, 10.8, 2.6), color, hi=lighter(color, 0.6), lo=shadow(color, 0.55), k=1.3)
        c.tint(c.rrect(-5.4, -5.4, 10.8, 10.8, 2.6) & c.ellipse(-1, -6, 7, 4.6), (255, 255, 255), 0.35)  # Glassy top.
        c.paint(c.text(letter, 0.7, 1.0, 10), shadow(color, 0.8))
        c.paint(c.text(letter, 0, 0.3, 10), (255, 255, 255))
        save(c, GROUP, f"power{name}", f"nova/power_{name.lower()}.png", outline=INK)



# ---- Explosions --------------------------------------------------------------------------
def explosions():
    """Six frames of a billowing fireball that cools from white to smoke."""
    fire = [(0.0, (255, 255, 240)), (0.24, (255, 246, 150)), (0.44, (255, 190, 40)), (0.62, (250, 104, 10)),
            (0.8, (190, 30, 14)), (0.93, (82, 34, 20)), (1.1, (78, 70, 84))]
    stops, cols = np.array([f[0] for f in fire]), np.array([f[1] for f in fire], float)
    n1, n2 = (fbm(np.random.default_rng(k), 44 * S, 44 * S, 9 * S, 4) for k in (31, 32))
    for f in range(6):
        t = (f + 1) / 6
        c = centered(44, 44)
        H, W = n1.shape
        yy, xx = np.mgrid[0:H, 0:W]
        x, y = (xx - 22 * S) / S, (yy - 22 * S) / S
        ang = np.arctan2(y, x)
        R = 7 + 13.4 * t ** 0.6
        # Billows: the edge bulges by angle, and noise eats in as it burns out.
        bulge = 1 + 0.1 * np.sin(ang * 5 + 1.3) + 0.07 * np.sin(ang * 8 + f * 0.5) + 0.2 * np.roll(n1, (f * 5, -f * 3), (0, 1))
        d = np.hypot(x, y) / (R * bulge)
        heat = d * (0.55 + 0.55 * t) + 0.62 * t ** 2.6 + np.roll(n2, (-f * 6, f * 4), (0, 1)) * (0.12 + 0.3 * t)
        m = (d < 1) & ~((t > 0.6) & (np.roll(n1, f * 7, 1) + d * 0.6 > 1.55 - t * 0.62))
        heat = np.clip(heat, 0, 1.1)
        rgb = np.stack([np.interp(heat, stops, cols[:, k]) for k in range(3)], -1) / 255
        c.rgba[m, :3] = rgb[m]
        c.rgba[m, 3] = 1
        for k in range(10):  # Flying sparks with short tails.
            a = k / 10 * 2 * math.pi + 0.3 + (k % 3) * 0.12
            v = np.array([math.cos(a), math.sin(a)])
            far = min(20.6, R + 1.2 + 4 * t * (1 + (k % 2) * 0.4))
            if t < 0.9:
                c.paint(c.taper(v * (far - 1.8 * (1 - t) - 0.6), v * far, 0.4, 0.95 - 0.35 * t), (255, 232, 130) if k % 2 else (255, 150, 40))
        save(c, GROUP, f"boom{f}", f"nova/boom_{f}.png", dither=0.55)



# ---- Scenery -----------------------------------------------------------------------------
def backdrop(c, group, name, path):
    """Scenery sits far behind the action, so it is dimmed and dithered."""
    c.rgba[..., :3] *= 0.74
    save(c, group, name, path, dither=0.6)


def scenery():
    rng = random.Random(11)

    def field(c, m, seed, cell, octaves=4, stretch=1.0):
        return fbm(np.random.default_rng(seed), *m.shape, cell * S, octaves, stretch=stretch)

    # A ringed gas giant, its bands stirred by storms.
    c = centered(132, 76)
    ring = c.ellipse(0, 4, 62, 13) & ~c.ellipse(0, 4, 42, 7.4)
    behind = c.rect(-70, -40, 140, 44)

    def paint_ring(part, dim):
        H, W = part.shape
        yy, xx = np.mgrid[0:H, 0:W]
        q = np.hypot((xx - 66 * S) / (62 * S), (yy - 42 * S) / (13 * S))
        for lo_, hi_, col in ((0.66, 0.74, (120, 92, 84)), (0.74, 0.83, (214, 176, 126)), (0.83, 0.86, (74, 54, 66)), (0.86, 0.95, (240, 208, 156)), (0.95, 1.01, (150, 116, 98))):
            c.paint(part & (q >= lo_) & (q < hi_), shadow(col, dim))

    paint_ring(ring & behind, 0.35)
    planet = c.circle(0, 0, 32)
    H, W = planet.shape
    yy, _ = np.mgrid[0:H, 0:W]
    n = field(c, planet, 3, 16, 4, stretch=3.5)
    v = (yy / S - 38) / 32 + n * 0.11
    bands = [(-1.1, (240, 206, 150)), (-0.72, (224, 160, 100)), (-0.5, (250, 220, 170)), (-0.3, (196, 110, 76)), (-0.12, (244, 196, 136)),
             (0.1, (214, 134, 86)), (0.3, (250, 214, 160)), (0.5, (176, 92, 74)), (0.72, (222, 160, 110)), (1.1, (150, 84, 84))]
    rgb = np.stack([np.interp(v, [q[0] for q in bands], [q[1][k] for q in bands]) for k in range(3)], -1) / 255
    c.rgba[planet, :3] = rgb[planet]
    c.rgba[planet, 3] = 1
    c.paint(planet & c.ellipse(11, 9, 6.4, 3.2), (250, 226, 190))  # The great storm.
    c.paint(planet & c.ellipse(11, 9, 5, 2.2), (206, 84, 56))
    c.tint(planet & c.ellipse(0, -1.5, 60, 9.5) & ~c.ellipse(0, -4, 56, 7), (30, 10, 40), 0.4)  # Ring's shadow.
    c.sphere(planet, 0, 0, 32, dark=(6, 0, 4))
    paint_ring(ring & ~behind, 0.0)
    backdrop(c, GROUP, "planetRinged", "nova/planet_ringed.png")

    # A small icy moon with rimmed craters and rays.
    c = centered(52, 52)
    moon = c.circle(0, 0, 24)
    c.paint(moon, (206, 216, 236))
    n = field(c, moon, 8, 11)
    c.tint(moon, (96, 112, 170), np.clip(n + 0.1, 0, 1) * 0.75)
    for k in range(16):
        x, y = rng.uniform(-19, 17), rng.uniform(-19, 17)
        r = rng.uniform(1.2, 2.6) if k > 4 else rng.uniform(3, 5)
        c.tint(moon & c.circle(x + r * 0.2, y + r * 0.2, r * 1.16), (255, 255, 255), 0.65)
        c.paint(moon & c.circle(x, y, r), (150, 162, 200))
        c.paint(moon & c.circle(x, y, r) & ~c.circle(x + r * 0.35, y + r * 0.35, r), (92, 100, 150))
    c.sphere(moon, 0, 0, 24, dark=(2, 2, 12))
    backdrop(c, GROUP, "moon", "nova/moon.png")

    # A red desert world: dark highlands, dust storms, canyons and an ice cap.
    c = centered(84, 84)
    world = c.circle(0, 0, 40)
    c.paint(world, (240, 128, 66))
    n, n2 = field(c, world, 21, 22, 5), field(c, world, 22, 12, 4, stretch=2.4)
    c.tint(world, (120, 34, 34), np.clip(n * 1.5 + 0.05, 0, 1) * 0.85)
    c.tint(world, (255, 206, 140), np.clip(n2 - 0.12, 0, 1) * 0.7)
    canyon = c.polyline([(-24, 6), (-15, 3), (-8, 6), (2, 4), (9, 8), (18, 6)], 1.3) | c.polyline([(-8, 6), (-5, 11), (1, 13)], 0.9)
    c.tint(world & shift(canyon, 2, 3), (255, 200, 140), 0.6)
    c.paint(world & canyon, (90, 20, 34))
    H, W = world.shape
    yy, xx = np.mgrid[0:H, 0:W]
    cap = world & (yy / S - 42 + 0.12 * (xx / S - 42) ** 2 * 0.1 + n * 3.4 < -33)
    c.paint(cap, (246, 246, 255))
    c.sphere(world, 0, 0, 40, dark=(8, 0, 4))
    backdrop(c, GROUP, "planetRed", "nova/planet_red.png")

    # An orbital station: a hub with docking arms, trusses and solar wings.
    c = centered(120, 56)
    for side in (-1, 1):
        for y in (-2.2, 1.4):
            c.shade(c.rect(8 if side > 0 else -44, y, 36, 1.2), (190, 192, 214), k=0.4)
        for k in range(9):
            x = side * (10 + k * 3.6)
            c.paint(c.line((x, -1.8), (x + side * 3.6, 2), 0.7), (140, 142, 172))
        x0 = side * 40 - 16
        for y0 in (-21, 3):
            c.shade(c.rect(x0, y0, 32, 18), (214, 190, 120), k=0.4)
            for gx in range(4):
                for gy in range(3):
                    cell = c.rect(x0 + 0.9 + gx * 7.75, y0 + 0.9 + gy * 5.6, 7, 4.9)
                    c.gradient(cell, (92, 150, 255), (22, 40, 140), y0 - 6, y0 + 20)
                    c.tint(cell & c.poly([(x0 + gx * 7.75, y0 + gy * 5.6 + 5), (x0 + gx * 7.75 + 4, y0 + gy * 5.6), (x0 + gx * 7.75 + 6, y0 + gy * 5.6), (x0 + gx * 7.75 + 1, y0 + gy * 5.6 + 6)]), (220, 240, 255), 0.45)
    for a in (45, 135, 225, 315):
        v = np.array([math.cos(math.radians(a)), math.sin(math.radians(a))])
        c.shade(c.capsule(v * 8, v * 15, 2.2), (170, 172, 200), k=0.8)
        c.paint(c.circle(*(v * 15.6), 1.1), (255, 90, 80))
    c.shade(c.circle(0, 0, 11.6), (206, 208, 226), k=1.6)
    c.paint(c.circle(0, 0, 8.4) & ~c.circle(0, 0, 7.6), (90, 90, 130))
    for a in range(0, 360, 30):
        x, y = math.cos(math.radians(a)) * 9.9, math.sin(math.radians(a)) * 9.9
        c.paint(c.circle(x, y, 0.75), (255, 226, 110))
    c.shade(c.circle(0, 0, 5.6), (120, 124, 164), k=1.0)
    lamp(c, 0, 0, 2.6, (90, 220, 255))
    backdrop(c, GROUP, "station", "nova/station.png")


def generate():
    player(0)
    player(1)
    dart()
    raider()
    lancer()
    hornet()
    carrier()
    dreadnought()
    asteroids()
    missiles()
    powerups()
    explosions()
    scenery()
