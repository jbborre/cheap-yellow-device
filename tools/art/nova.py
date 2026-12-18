"""Nova Strike art: the player's fighter, enemy craft, the dreadnought boss,
missiles, power-ups, explosions and space scenery.

Ships are drawn from above: the player faces up the screen, enemies face
down. Every image is anchored on its center.
"""
import math
import random

import numpy as np

from draw import Canvas, darker, lighter, mix, save

GROUP = "NovaArt"
INK = (8, 6, 24)


def centered(w, h):
    return Canvas(w, h, w // 2, h // 2)


def mirror(pts):
    """A shape's right half plus its mirror image, as one polygon."""
    return pts + [(-x, y) for x, y in reversed(pts)]


# ---- Player ------------------------------------------------------------------------------
def player(bank):
    """The Nova fighter. bank > 0 rolls it to the left: that wing looks shorter."""
    c = centered(34, 38)
    hull, trim, glass = (215, 225, 240), (30, 110, 255), (90, 230, 255)
    left, right = 1 - 0.55 * bank, 1 + 0.1 * bank

    def sx(x):
        return x * (left if x < 0 else right)

    def P(pts):
        return c.poly([(sx(x), y) for x, y in pts])

    # Wings and wingtip cannons behind the hull.
    wing = P([(3, -3), (14, 6), (14, 10), (4, 8)]) | P([(-3, -3), (-14, 6), (-14, 10), (-4, 8)])
    c.shade(wing, (170, 180, 200))
    c.paint(P([(5, 2), (13, 8), (13, 9), (5, 6)]) | P([(-5, 2), (-13, 8), (-13, 9), (-5, 6)]), trim)
    for side in (-1, 1):
        x = sx(side * 13)
        c.shade(c.capsule((x, -2), (x, 9), 1.4), (120, 130, 150))
        c.paint(c.circle(x, -2.5, 0.9), (255, 230, 120))
    # Hull: a long arrow with a raised spine.
    body = c.poly(mirror([(0, -17), (3, -9), (5, 2), (5, 11), (3, 14)]))
    c.shade(body, hull, k=1.0)
    c.paint(c.poly(mirror([(0, -15), (1.2, -8), (1.2, 10)])), lighter(hull, 0.5))
    c.paint(c.poly(mirror([(0, 0), (4, 4), (4, 6), (0, 3)])), trim)
    # Cockpit glass with a glint.
    c.shade(c.ellipse(0, -6, 2.4, 4.5), glass, hi=(220, 255, 255), lo=(20, 120, 200), k=0.6)
    c.paint(c.ellipse(-0.6, -8, 0.7, 1.3), (255, 255, 255))
    # Twin engine nozzles.
    for side in (-1, 1):
        c.shade(c.rrect(side * 2.4 - 1.5, 10, 3, 4, 0.8), (70, 70, 90))
    save(c, GROUP, "playerBank" if bank else "playerLevel", f"nova/player_{'bank' if bank else 'level'}.png", outline=INK)


# ---- Enemies -----------------------------------------------------------------------------
def dart():
    """Small drone: an arrowhead with a glowing core."""
    c = centered(22, 20)
    c.shade(c.poly([(0, 9), (9, -6), (4, -4), (0, -8), (-4, -4), (-9, -6)]), (120, 40, 170))
    c.paint(c.poly([(0, 7), (6, -4), (0, -2), (-6, -4)]), (170, 70, 220))
    c.paint(c.poly([(0, 6), (2, 0), (0, -5), (-2, 0)]), (60, 10, 90))
    c.glow(0, 0, 4, (255, 60, 120), 0.9)
    c.paint(c.circle(0, 0, 1.6), (255, 120, 170))
    save(c, GROUP, "dart", "nova/dart.png", outline=INK)


def raider():
    """Fighter with forward-swept wings and twin guns."""
    c = centered(30, 28)
    hull, wingc = (180, 50, 60), (130, 30, 50)
    wing = c.poly(mirror([(3, -3), (13, -10), (14, -6), (12, 3), (4, 6)]))
    c.shade(wing, wingc)
    c.paint(c.poly(mirror([(5, -2), (12, -7), (12, -5), (6, 1)])), (230, 120, 60))
    for side in (-1, 1):
        c.shade(c.capsule((side * 7, 4), (side * 7, 12), 1.3), (90, 90, 100))
    c.shade(c.capsule((0, -11), (0, 9), 4.2), hull)
    c.shade(c.ellipse(0, 3, 2.2, 3.2), (255, 60, 40), hi=(255, 200, 150), k=0.6)  # Visor.
    c.paint(c.rect(-1, -11, 2, 5), (90, 20, 30))
    save(c, GROUP, "raider", "nova/raider.png", outline=INK)


def lancer():
    """Heavy gunship with a beam emitter under its nose."""
    c = centered(46, 42)
    armor, plate = (70, 90, 110), (110, 135, 160)
    for side in (-1, 1):
        c.shade(c.capsule((side * 16, -14), (side * 16, 10), 4.5), armor)
        c.paint(c.rect(side * 16 - 2, -10, 4, 3), (255, 140, 40))
        c.paint(c.rect(side * 16 - 2, -2, 4, 3), (255, 140, 40))
    c.shade(c.poly([(-12, -8), (12, -8), (16, -4), (16, 2), (-16, 2), (-16, -4)]), darker(armor, 0.2))  # Wing spar.
    c.shade(c.rrect(-10, -18, 20, 32, 4), plate)
    c.paint(c.rect(-6, -14, 12, 2), darker(plate, 0.3))
    c.paint(c.rect(-6, -9, 12, 2), darker(plate, 0.3))
    c.shade(c.poly([(-8, 10), (8, 10), (5, 18), (-5, 18)]), armor)
    c.glow(0, 17, 7, (255, 40, 40), 0.9)
    c.paint(c.circle(0, 16, 2.6), (255, 150, 150))
    save(c, GROUP, "lancer", "nova/lancer.png", outline=INK)


def hornet():
    """Missile carrier: a hex body with a rack of missiles on each side."""
    c = centered(40, 34)
    body = c.poly([(math.cos(a) * 11, math.sin(a) * 11) for a in np.linspace(0, 2 * math.pi, 7)[:-1] + math.pi / 6])
    for side in (-1, 1):
        c.shade(c.rrect(side * 15 - 4, -9, 8, 18, 2), (80, 100, 70))
        for k in range(3):
            c.shade(c.capsule((side * 15 + (k - 1) * 2.2, -6), (side * 15 + (k - 1) * 2.2, 6), 0.9), (230, 60, 40), k=0.5)
    c.shade(body, (150, 170, 60))
    c.paint(c.circle(0, 0, 6), (70, 80, 30))
    c.glow(0, 0, 5, (255, 230, 60), 0.9)
    c.paint(c.circle(0, 0, 2.5), (255, 255, 150))
    save(c, GROUP, "hornet", "nova/hornet.png", outline=INK)


def carrier():
    """Supply carrier: an orange pod that drops a power-up."""
    c = centered(34, 24)
    c.shade(c.capsule((-11, 0), (11, 0), 7), (230, 140, 30))
    c.paint(c.rect(-12, -1, 24, 2), (120, 60, 10))
    for x in (-8, 0, 8):
        c.glow(x, 0, 4, (255, 255, 120), 0.8)
        c.paint(c.circle(x, 0, 1.6), (255, 255, 200))
    for side in (-1, 1):
        c.shade(c.poly([(side * 12, -4), (side * 16, -9), (side * 16, 9), (side * 12, 4)]), (150, 90, 30))
    save(c, GROUP, "carrier", "nova/carrier.png", outline=INK)


def dreadnought():
    """The sector boss: a wedge-shaped battleship with wing cannons and a reactor core."""
    c = centered(164, 84)
    hull, deck, dark = (90, 70, 120), (130, 110, 170), (50, 36, 70)
    # Wings and the two wing cannons.
    wing = c.poly(mirror([(20, -26), (78, -10), (80, 4), (60, 12), (24, 18)]))
    c.shade(wing, hull, k=1.5)
    for side in (-1, 1):
        x = side * 56
        c.shade(c.rrect(x - 7, -8, 14, 22, 3), dark)
        c.shade(c.capsule((x, 10), (x, 26), 3.5), (150, 150, 170))
        c.glow(x, 26, 6, (255, 50, 50), 0.9)
        c.paint(c.circle(x, 26, 2.2), (255, 170, 170))
        for k in range(3):
            c.paint(c.rect(side * (28 + k * 14), -14 + k * 4, 8, 2), (255, 160, 40))
    # Main hull: a wedge pointing down at the player.
    body = c.poly(mirror([(0, -40), (22, -36), (30, -10), (24, 24), (10, 40)]))
    c.shade(body, deck, k=1.5)
    c.paint(c.poly(mirror([(0, -34), (14, -30), (18, -10), (12, 18), (4, 30)])), mix(deck, hull, 0.5))
    for y in (-26, -18, -10):
        c.paint(c.rect(-16, y, 32, 2), dark)
    # Turrets along the hull.
    for x, y in ((-12, 8), (12, 8), (0, 24)):
        c.shade(c.circle(x, y, 4.5), (160, 160, 180))
        c.paint(c.capsule((x, y), (x, y + 7), 1.2), (60, 60, 70))
    # Reactor core: the weak spot.
    c.paint(c.circle(0, -6, 10), dark)
    c.glow(0, -6, 12, (60, 255, 200), 0.9)
    c.shade(c.circle(0, -6, 6), (80, 255, 210), hi=(220, 255, 240), k=0.8)
    save(c, GROUP, "dreadnought", "nova/dreadnought.png", outline=INK)


def asteroids():
    rng = random.Random(7)
    for name, r in (("rockBig", 16), ("rockMid", 10), ("rockSmall", 6)):
        c = centered(r * 2 + 6, r * 2 + 6)
        pts = []
        for k in range(11):
            a = k / 11 * 2 * math.pi
            d = r * rng.uniform(0.78, 1.0)
            pts.append((math.cos(a) * d, math.sin(a) * d))
        rock = c.poly(pts)
        c.shade(rock, (130, 110, 95), hi=(185, 165, 140), lo=(70, 58, 50), k=r / 6)
        for _ in range(max(2, r // 4)):
            x, y, cr = rng.uniform(-r * 0.5, r * 0.5), rng.uniform(-r * 0.5, r * 0.5), rng.uniform(r * 0.12, r * 0.25)
            c.paint(rock & c.circle(x, y, cr), (90, 75, 65))
            c.paint(rock & c.circle(x - cr * 0.3, y - cr * 0.3, cr * 0.6), (75, 62, 55))
        save(c, GROUP, name, f"nova/{name.lower()}.png", outline=INK)


# ---- Missiles ----------------------------------------------------------------------------
def missiles():
    """Homing missiles in 16 directions; direction 0 points up, then clockwise."""
    for tag, body, tip in (("Mine", (230, 235, 250), (60, 160, 255)), ("Foe", (90, 90, 100), (255, 60, 60))):
        for d in range(16):
            a = d / 16 * 2 * math.pi
            fwd = np.array([math.sin(a), -math.cos(a)])
            side = np.array([-fwd[1], fwd[0]])
            c = centered(16, 16)
            c.glow(*(-fwd * 5.5), 3, (255, 200, 80), 1.0)
            c.paint(c.circle(*(-fwd * 5.2), 1.4), (255, 240, 180))  # Exhaust.
            fins = c.poly([tuple(-fwd * 3.5 + side * 2.6), tuple(-fwd * 1 + side * 0.8), tuple(-fwd * 1 - side * 0.8), tuple(-fwd * 3.5 - side * 2.6)])
            c.paint(fins, darker(body, 0.3))
            c.shade(c.capsule(-fwd * 3.5, fwd * 3.2, 1.25), body, k=0.4)
            c.paint(c.circle(*(fwd * 3.4), 1.1), tip)
            save(c, GROUP, f"missile{tag}{d}", f"nova/missile_{tag.lower()}_{d}.png", outline=INK)


# ---- Power-ups ---------------------------------------------------------------------------
def powerups():
    for name, letter, color in (("Gun", "B", (40, 140, 255)), ("Missiles", "M", (255, 90, 40)),
                                ("Shield", "S", (40, 220, 90)), ("Laser", "L", (200, 80, 255))):
        c = centered(18, 18)
        c.glow(0, 0, 9, color, 0.8)
        c.shade(c.rrect(-6, -6, 12, 12, 3), color, hi=lighter(color, 0.6), k=0.8)
        c.paint(c.text(letter, 0, 0.3, 9), (255, 255, 255))
        save(c, GROUP, f"power{name}", f"nova/power_{name.lower()}.png", outline=INK)


# ---- Explosions --------------------------------------------------------------------------
def explosions():
    rng = random.Random(3)
    puffs = [(rng.uniform(0, 2 * math.pi), rng.uniform(0.3, 1.0), rng.uniform(0.35, 0.6)) for _ in range(9)]
    for f in range(6):
        t = (f + 1) / 6
        c = centered(44, 44)
        R = 6 + 14 * t ** 0.7
        fire = mix((255, 240, 160), (200, 40, 20), t)
        smoke = mix((120, 60, 40), (50, 40, 50), t)
        if t > 0.3:
            for a, d, s in puffs:
                c.paint(c.circle(math.cos(a) * d * R * 0.8, math.sin(a) * d * R * 0.8, R * s), smoke)
        for a, d, s in puffs:
            r = R * s * (1.1 - t * 0.6)
            if r > 0.6:
                c.paint(c.circle(math.cos(a) * d * R * 0.6, math.sin(a) * d * R * 0.6, r), fire)
        core = R * max(0.0, 0.55 - t * 0.5)
        if core > 0.6:
            c.paint(c.circle(0, 0, core), (255, 255, 230))
        for k in range(8):  # Flying sparks.
            a = k / 8 * 2 * math.pi + 0.3
            p = np.array([math.cos(a), math.sin(a)]) * (R + 3 + 4 * t)
            if t < 0.9:
                c.paint(c.circle(*p, 1.0), (255, 220, 120))
        save(c, GROUP, f"boom{f}", f"nova/boom_{f}.png")


# ---- Scenery -----------------------------------------------------------------------------
def backdrop(c, group, name, path):
    """Scenery sits far behind the action, so it is dimmed and dithered."""
    c.rgba[..., :3] *= 0.72
    save(c, group, name, path, dither=True)


def scenery():
    rng = random.Random(11)
    # A ringed gas giant.
    c = centered(132, 76)
    ring = c.ellipse(0, 4, 62, 13) & ~c.ellipse(0, 4, 46, 8)
    back = ring & c.rect(-70, -40, 140, 44)
    c.paint(back, (150, 120, 90))
    planet = c.circle(0, 0, 32)
    c.gradient(planet, (200, 150, 110), (110, 60, 60), -32, 32)
    for y, col in ((-18, (220, 180, 130)), (-6, (170, 100, 80)), (8, (190, 140, 100)), (20, (140, 80, 70))):
        c.paint(planet & c.ellipse(0, y, 40, 3.5), col)
    c.paint(planet & ~c.circle(-8, -8, 32), (70, 40, 50), alpha=0.6)
    c.paint(ring & ~back, (200, 170, 130))
    c.paint(ring & ~back & c.ellipse(0, 4, 54, 10) & ~c.ellipse(0, 4, 50, 9), (120, 100, 80))
    backdrop(c, GROUP, "planetRinged", "nova/planet_ringed.png")
    # A small icy moon.
    c = centered(52, 52)
    moon = c.circle(0, 0, 24)
    c.gradient(moon, (200, 210, 230), (90, 100, 140), -24, 24)
    for _ in range(7):
        x, y, r = rng.uniform(-14, 14), rng.uniform(-14, 14), rng.uniform(2, 5)
        c.paint(moon & c.circle(x, y, r), (130, 140, 175))
        c.paint(moon & c.circle(x + r * 0.25, y + r * 0.25, r * 0.7), (160, 170, 200))
    c.paint(moon & ~c.circle(-6, -6, 24), (40, 40, 80), alpha=0.7)
    backdrop(c, GROUP, "moon", "nova/moon.png")
    # A red desert planet.
    c = centered(84, 84)
    world = c.circle(0, 0, 40)
    c.gradient(world, (230, 120, 70), (120, 40, 40), -40, 40)
    for _ in range(9):
        x, y = rng.uniform(-28, 28), rng.uniform(-28, 28)
        c.paint(world & c.ellipse(x, y, rng.uniform(5, 12), rng.uniform(2, 5)), (170, 70, 50))
    c.paint(world & c.ellipse(-10, -34, 12, 5), (255, 240, 230))  # Ice cap.
    c.paint(world & ~c.circle(-10, -10, 40), (50, 20, 40), alpha=0.65)
    backdrop(c, GROUP, "planetRed", "nova/planet_red.png")
    # An orbital station: a hub with truss arms and solar panels.
    c = centered(120, 56)
    for side in (-1, 1):
        c.paint(c.rect(side * 8 if side > 0 else -40, -2, 32, 4), (120, 120, 130))
        for k in range(4):
            x = side * (12 + k * 8)
            c.paint(c.line((x, -2), (x + side * 4, 2), 0.8), (80, 80, 90))
        panel = c.rect(side * 40 - 16 if side > 0 else -56, -20, 32, 40)
        c.paint(panel, (30, 50, 110))
        for k in range(1, 4):
            c.paint(panel & c.rect(-60, -20 + k * 10, 120, 1), (80, 110, 190))
        c.paint(panel & c.rect(side * 40 - 0.5, -20, 1, 40), (80, 110, 190))
    c.shade(c.circle(0, 0, 11), (170, 170, 185), k=1.2)
    c.paint(c.circle(0, 0, 5), (70, 70, 90))
    for a in range(0, 360, 60):
        x, y = math.cos(math.radians(a)) * 8, math.sin(math.radians(a)) * 8
        c.paint(c.circle(x, y, 1), (255, 220, 120))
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
