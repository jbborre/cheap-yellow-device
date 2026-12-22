"""Black Knight fighters: heroes, pirates, thugs and the two bosses.

Every figure is built on one jointed skeleton (side view, facing right, feet
on y=0) so each pose is a real frame rather than a squashed shape.
"""
import math

import numpy as np

from draw import Canvas, ang, lighter, S, save, shadow, shift

INK = (20, 10, 26)
GROUP = "BlackKnightArt"

# lean: torso tilt forward (deg). Legs: (hip angle, knee bend). Arms: (shoulder angle, elbow bend).
# Angles are measured from straight down; positive points forward.
POSES = {
    "idle":   dict(lean=3,   fl=(12, 14),  bl=(-10, 6),  fa=(25, 70),  ba=(-5, 60),  weapon=62),
    "walk1":  dict(lean=5,   fl=(28, 18),  bl=(-24, 28), fa=(-18, 35), ba=(28, 45),  weapon=40),
    "walk2":  dict(lean=5,   fl=(-22, 28), bl=(26, 16),  fa=(28, 45),  ba=(-18, 35), weapon=75),
    "punch":  dict(lean=10,  fl=(24, 10),  bl=(-28, 6),  fa=(88, 4),   ba=(15, 115), weapon=92, grip=0),
    "kick":   dict(lean=-12, fl=(100, 8),  bl=(-4, 6),   fa=(50, 60),  ba=(-35, 50), weapon=125),
    "windup": dict(lean=-6,  fl=(16, 12),  bl=(-16, 8),  fa=(165, 25), ba=(20, 70),  weapon=205),
    "raise":  dict(lean=-4,  fl=(14, 10),  bl=(-14, 8),  fa=(176, 6),  ba=(150, 30), weapon=182, grip=0),
    "hurt":   dict(lean=-16, fl=(20, 22),  bl=(-6, 14),  fa=(-40, 30), ba=(-70, 20), weapon=15, head=(-2, 1)),
    "dash":   dict(lean=24,  fl=(40, 25),  bl=(-42, 35), fa=(85, 10),  ba=(-35, 70), weapon=90, head=(1, 2)),
}


class Look:
    def __init__(self, leg, boot, torso, arm, hand, head, fist=1.0, sleeve=None, face=True, bulk=1.0, cuff=None, plate=False):
        self.leg, self.boot, self.torso, self.arm, self.hand, self.head = leg, boot, torso, arm, hand, head
        self.fist = fist
        self.face = face    # A bare face with a nose and an ear, not a mask or helmet.
        self.bulk = bulk    # Muscle on the arms and legs.
        self.cuff = cuff    # Boot-top color.
        self.plate = plate  # Armor plates on the knees, shins and forearms.
        self.sleeve = sleeve  # Upper-arm color when it differs from the forearm.


def skeleton(pose, s):
    P = POSES[pose]
    lean = math.radians(P["lean"])
    up = np.array([math.sin(lean), -math.cos(lean)])
    right = np.array([math.cos(lean), math.sin(lean)])
    hip = np.array([0.0, -24 * s])
    J = {"up": up, "right": right, "hip": hip}
    J["shoulder"] = hip + up * 18 * s
    hx, hy = P.get("head", (0, 0))
    J["head"] = J["shoulder"] + up * 9 * s + right * 1 * s + np.array([hx, hy]) * s
    for side, key, off in (("f", "fl", 1), ("b", "bl", -1)):
        a, k = P[key]
        h = hip + np.array([off * 1.0 * s, 0])
        knee = h + 12 * s * ang(a)
        foot = knee + 12 * s * ang(a - k)
        J[side + "hip"], J[side + "knee"], J[side + "foot"], J[side + "shin"] = h, knee, foot, ang(a - k)
    for side, key, off in (("f", "fa", 2), ("b", "ba", -3)):
        a, e = P[key]
        sh = J["shoulder"] + right * off * s - up * 3 * s
        elbow = sh + 9.5 * s * ang(a)
        hand = elbow + 9 * s * ang(a + e)
        J[side + "sh"], J[side + "elbow"], J[side + "hand"], J[side + "fore"] = sh, elbow, hand, ang(a + e)
    # Plant the lowest foot on the floor.
    drop = -max(J["ffoot"][1], J["bfoot"][1])
    for k, v in list(J.items()):
        if k in ("up", "right", "fshin", "bshin", "ffore", "bfore"):
            continue
        J[k] = v + np.array([0, drop])
    # A held weapon sits at a fixed angle to the forearm, like a real grip:
    # about 70 degrees further forward/up, or straight along it for a thrust.
    a, e = P["fa"]
    J["weapon"] = ang(a + e + P.get("grip", 70))
    return J


def shift_mask(m, v):
    return shift(m, int(round(v[0] * S)), int(round(v[1] * S)))


def perp(v):
    return np.array([v[1], -v[0]])  # Rotates a "down" vector to "forward".


def leg(c, J, side, s, look, dim):
    legc = shadow(look.leg, 0.34) if dim else look.leg
    boot = shadow(look.boot, 0.34) if dim else look.boot
    hip, knee, foot = J[side + "hip"], J[side + "knee"], J[side + "foot"]
    b = look.bulk
    c.shade(c.taper(hip, knee, 3.9 * s * b, 3.0 * s * b) | c.taper(knee, foot, 3.0 * s * b, 2.3 * s), legc, k=1.0)
    fwd = perp(J[side + "shin"])
    # Creases behind the knee.
    for k in (0.4, 1.6):
        q = knee + J[side + "shin"] * k * s
        c.tint(c.line(tuple(q - fwd * 2.6 * s), tuple(q + fwd * 0.6 * s - J[side + "shin"] * 0.8 * s), 0.55 * s), (10, 4, 30), 0.4)
    shin = J[side + "shin"]
    if look.plate:
        steel = shadow(look.torso, 0.3) if dim else look.torso
        c.shade(c.taper(knee + shin * 2 * s, foot - shin * 1.5 * s, 3.1 * s, 2.7 * s), steel, hi=(168, 178, 205), k=0.9)
        c.shade(c.circle(*(knee + fwd * 0.8 * s), 2.6 * s), steel, hi=(200, 208, 230), k=0.8)
    # Boot: ankle, a rounded toe, a heel and a dark sole.
    toe = fwd
    shaft = c.taper(foot - shin * 3.2 * s, foot, 2.7 * s, 2.6 * s)
    upper = c.capsule(foot - toe * 0.9 * s, foot + toe * 4.0 * s, 2.3 * s)
    c.shade(shaft | upper, boot, k=0.9)
    sole = upper & ~c.capsule(foot - toe * 1.4 * s - shin * 1.0 * s, foot + toe * 4.6 * s - shin * 1.0 * s, 2.3 * s)
    c.paint(sole, shadow(boot, 0.7))
    if look.cuff:
        q = foot - shin * 4.4 * s
        c.shade(c.capsule(q - toe * 1.9 * s, q + toe * 1.9 * s, 1.2 * s), shadow(look.cuff, 0.3) if dim else look.cuff, k=0.6)


def arm(c, J, side, s, look, dim):
    armc = shadow(look.arm, 0.34) if dim else look.arm
    upper = look.sleeve if look.sleeve else look.arm
    upper = shadow(upper, 0.34) if dim else upper
    sh, el, hand = J[side + "sh"], J[side + "elbow"], J[side + "hand"]
    b = look.bulk
    d = (el - sh) / max(1e-6, float(np.hypot(*(el - sh))))
    c.shade(c.taper(sh, el, 3.1 * s * b, 2.4 * s * b) | c.circle(*(sh + d * 4.5 * s), 2.9 * s * b), upper, k=1.0)
    fore = J[side + "fore"]
    mid = el + (hand - el) * 0.35
    c.shade(c.taper(el, hand, 2.5 * s * b, 1.9 * s) | c.circle(*mid, 2.55 * s * b), armc, k=1.0)
    if look.plate:
        steel = shadow(look.torso, 0.3) if dim else look.torso
        c.shade(c.taper(el + fore * 1.5 * s, hand - fore * 1.6 * s, 2.7 * s, 2.3 * s), steel, hi=(168, 178, 205), k=0.8)


def fist(c, J, side, s, look, dim):
    hand = shadow(look.hand, 0.34) if dim else look.hand
    p, d, r = J[side + "hand"], J[side + "fore"], 2.8 * s * look.fist
    n = perp(d)
    c.shade(c.circle(*p, r) | c.circle(*(p + d * 0.9 * s), r * 0.92), hand, k=0.9)
    for k in (-0.35, 0.3):  # Knuckles.
        q = p + d * r * 0.85 + n * r * k
        c.tint(c.line(tuple(q), tuple(q + d * r * 0.6), 0.45 * s), (30, 6, 20), 0.5)
    c.shade(c.capsule(p + n * r * 0.5, p + n * r * 0.75 + d * r * 0.5, r * 0.34), hand, k=0.4, cast=False)  # Thumb.


def torso_mask(c, J, s):
    up, right, hip, sh = J["up"], J["right"], J["hip"], J["shoulder"]
    # Deep chest, narrow waist.
    pts = [sh - right * 6.6 * s + up * 1.5 * s, sh + right * 6.4 * s + up * 1.5 * s, sh + right * 7.4 * s - up * 6 * s,
           sh + right * 6.2 * s - up * 12 * s, hip + right * 5.8 * s - up * 2 * s, hip - right * 5.8 * s - up * 2 * s,
           sh - right * 5.4 * s - up * 13 * s, sh - right * 7.2 * s - up * 5 * s]
    return c.poly([tuple(p) for p in pts]) | c.capsule(sh - right * 4.6 * s, sh + right * 4.4 * s, 2.6 * s)


def head_mask(c, J, s, face):
    """Skull and jaw in profile, looking right; a bare face gets a nose and brow."""
    x, y = J["head"]
    m = c.ellipse(x - 0.6 * s, y - 1.2 * s, 6.4 * s, 6.0 * s) | c.ellipse(x + 1.6 * s, y + 2.6 * s, 4.7 * s, 4.3 * s)
    if face:
        m |= c.poly([(x + 5.0 * s, y - 2.2 * s), (x + 8.2 * s, y + 1.5 * s), (x + 5.2 * s, y + 2.4 * s)])
        m |= c.ellipse(x + 3.4 * s, y + 4.6 * s, 3.2 * s, 2.4 * s)
    return m


def figure(c, pose, s, look, back=None, mid=None, weapon=None, front=None):
    J = skeleton(pose, s)
    if back:
        back(c, J, s)
    arm(c, J, "b", s, look, True)
    fist(c, J, "b", s, look, True)
    leg(c, J, "b", s, look, True)
    leg(c, J, "f", s, look, False)
    c.shade(c.taper(J["shoulder"] - J["up"] * 1 * s, J["head"] + J["up"] * -2 * s, 3.4 * s, 2.8 * s), shadow(look.head, 0.25), k=0.8)  # Neck.
    t = torso_mask(c, J, s)
    c.shade(t, look.torso, k=1.5, hi=(178, 188, 214) if look.plate else None)
    J["torso"] = t
    J["headmask"] = head_mask(c, J, s, look.face)
    c.shade(J["headmask"], look.head, k=1.4)
    if look.face:
        x, y = J["head"]
        c.shade(c.ellipse(x - 1.6 * s, y + 0.8 * s, 1.3 * s, 1.8 * s), look.head, k=0.4, cast=False)  # Ear.
        c.tint(c.ellipse(x - 1.5 * s, y + 0.9 * s, 0.6 * s, 1.0 * s), (70, 20, 30), 0.55)
        c.tint(c.line((x + 3.6 * s, y + 4.4 * s), (x + 6.4 * s, y + 4.1 * s), 0.6 * s), (60, 10, 20), 0.75)  # Mouth.
        c.tint(c.ellipse(x + 3.6 * s, y - 0.4 * s, 2.0 * s, 1.3 * s), (60, 16, 30), 0.35)  # Eye socket.
    if mid:
        mid(c, J, s)
    arm(c, J, "f", s, look, False)
    if weapon:
        weapon(c, J, s)
    fist(c, J, "f", s, look, False)
    if front:
        front(c, J, s)
    return J


def eye(c, J, s, color=INK, dx=3.7, dy=-0.4, r=1.0):
    """An eye in profile: white, pupil toward the front, heavy brow above."""
    x, y = J["head"][0] + dx * s, J["head"][1] + dy * s
    c.paint(c.ellipse(x, y, 1.6 * s, 1.0 * s), (255, 255, 255))
    c.paint(c.ellipse(x + 0.6 * s, y, 0.85 * s * r, 1.0 * s), color)


def belt(c, J, s, color, buckle=None, width=1.4):
    up, right, hip = J["up"], J["right"], J["hip"]
    c.shade(c.capsule(hip + up * 1.5 * s - right * 5.6 * s, hip + up * 1.5 * s + right * 5.6 * s, width * s), color, k=0.6)
    if buckle:
        q = hip + up * 1.5 * s + right * 1.6 * s
        c.shade(c.rrect(q[0] - 1.9 * s, q[1] - 1.7 * s, 3.8 * s, 3.4 * s, 0.7 * s), buckle, k=0.5)
        c.tint(c.rect(q[0] - 0.7 * s, q[1] - 0.6 * s, 1.4 * s, 1.2 * s), (40, 20, 0), 0.6)


def folds(c, J, s, m, marks, alpha=0.3):
    """Creases in cloth, as (across, down, length, slant) from the shoulders."""
    up, right, sh = J["up"], J["right"], J["shoulder"]
    for x, y, ln, slant in marks:
        a = sh + right * x * s - up * y * s
        b = a - up * ln * s + right * slant * s
        c.tint(m & c.line(tuple(a), tuple(b), 0.8 * s), (12, 4, 40), alpha)


def muscles(c, J, s, m, skin):
    """Chest and stomach on a bare torso."""
    up, right, sh = J["up"], J["right"], J["shoulder"]
    c.shade(m & c.ellipse(*(sh + right * 3.0 * s - up * 4.4 * s), 3.9 * s, 3.2 * s), skin, k=0.9)
    for k in range(3):
        q = sh + right * 3.4 * s - up * (9.4 + k * 2.9) * s
        c.shade(m & c.ellipse(*q, 2.3 * s, 1.4 * s), skin, k=0.6, cast=False)
        c.tint(m & c.line(tuple(q - right * 2.2 * s - up * 1.5 * s), tuple(q + right * 2.2 * s - up * 1.5 * s), 0.5 * s), (70, 16, 30), 0.4)


def blade(c, J, s, length, width, steel=(220, 220, 240), curve=0.0, guard=(219, 182, 0)):
    """A sword gripped in the front fist: pommel behind, guard and blade in front."""
    h, d = J["fhand"], J["weapon"]
    n = perp(d)
    c.shade(c.capsule(h - d * 3.4 * s, h + d * 2.4 * s, 1.1 * s), (90, 50, 20), k=0.5)  # Leather grip.
    c.shade(c.circle(*(h - d * 3.8 * s), 1.4 * s), guard or (150, 150, 160), k=0.5)    # Pommel.
    base = h + d * 2.8 * s
    pts_a, pts_b = [], []
    for i in range(9):
        t = i / 8
        bend = curve * math.sin(t * math.pi * 0.9) * length
        w = width * (1 - 0.75 * t ** 2)
        p = base + d * length * t + n * bend
        pts_a.append(tuple(p + n * w / 2)); pts_b.append(tuple(p - n * w / 2))
    m = c.poly(pts_a + pts_b[::-1])
    c.shade(m, steel, hi=(255, 255, 255), lo=(96, 104, 140), k=0.7)
    edge = m & ~shift_mask(m, n * 0.9 * s)
    c.tint(edge, (70, 80, 120), 0.45)
    c.paint(c.line(tuple(base + d * length * 0.12), tuple(base + d * length * 0.8 + n * curve * length * 0.6), 0.5 * s), lighter(steel, 0.6))
    if guard:
        c.shade(c.capsule(base + n * 3.6 * s, base - n * 3.6 * s, 1.0 * s), guard)


# ---- Heroes ---------------------------------------------------------------
def knight(c, pose, s=1.0):
    steel, gold = (62, 64, 84), (226, 178, 30)
    look = Look((40, 40, 54), (46, 48, 62), steel, (48, 50, 66), (120, 126, 148), steel, face=False, plate=True)

    def back(c, J, s):
        sh, wave = J["shoulder"], 4 if pose.startswith("walk") or pose == "punch" else 1
        cape = c.poly([tuple(sh + J["right"] * 1 * s), tuple(sh - J["right"] * 6 * s), (sh[0] - (10 + wave) * s, -14 * s),
                       (sh[0] - (12 + wave) * s, -7 * s), (sh[0] - (7 + wave * 0.6) * s, -9 * s), (sh[0] - 4 * s, -6 * s), (sh[0] + 1 * s, -12 * s)])
        c.shade(cape, (150, 14, 24), hi=(236, 60, 50), k=1.4)
        for x in (-4.5, -7.5):
            c.tint(cape & c.line((sh[0] - 3 * s, sh[1] + 5 * s), (sh[0] + (x - wave) * s, -8 * s), 0.9 * s), (40, 0, 20), 0.5)

    def mid(c, J, s):
        up, right, hip, sh, t = J["up"], J["right"], J["hip"], J["shoulder"], J["torso"]
        # Breastplate ridge, gold edging and overlapping waist plates.
        c.paint(t & c.polyline([tuple(sh + right * 3.6 * s + up * 2 * s), tuple(sh + right * 4.8 * s - up * 5 * s), tuple(sh + right * 3 * s - up * 11 * s)], 0.7 * s), (196, 206, 230))
        c.paint(t & c.polyline([tuple(sh - right * 6 * s - up * 10.2 * s), tuple(sh + right * 1 * s - up * 12.2 * s), tuple(sh + right * 7 * s - up * 10 * s)], 0.9 * s), gold)
        for k in (13.6, 16):
            c.tint(t & c.line(tuple(sh - right * 7 * s - up * k * s), tuple(sh + right * 7 * s - up * k * s), 0.7 * s), (8, 6, 24), 0.6)
        belt(c, J, s, gold, (255, 226, 110))
        for x in (-3.4, 0.6, 4.4):  # Skirt of plates.
            q = hip + right * x * s - up * 1.6 * s
            c.shade(c.poly([tuple(q - right * 2.1 * s + up * 1 * s), tuple(q + right * 2.1 * s + up * 1 * s), tuple(q + right * 1.5 * s - up * 3.4 * s), tuple(q - right * 1.5 * s - up * 3.4 * s)]), steel, hi=(168, 178, 205), k=0.7)
        # Great helm: a face plate, a glowing visor, breathing holes, a crest and a plume.
        x, y = J["head"]
        wave = 1.8 if pose.startswith("walk") else 0.5
        for dy, col in ((1.4, (112, 4, 14)), (0, (206, 26, 28))):
            plume = [(x + 2 * s, y - 7.6 * s), (x - 4 * s, y - (9.4 - dy) * s), (x - 11 * s, y - (7.4 - dy * 1.4) * s), (x - 15 * s, y - (1 - wave - dy * 2) * s),
                     (x - 12.5 * s, y + (0.4 + wave * 0.6 + dy) * s), (x - 10 * s, y - 3 * s), (x - 5 * s, y - 5 * s)]
            c.shade(c.poly(plume), col, hi=(255, 110, 80), k=0.9)
        c.shade(c.poly([(x + 0.4 * s, y - 3.2 * s), (x + 7.4 * s, y - 2.6 * s), (x + 8.0 * s, y + 1.8 * s), (x + 5.4 * s, y + 6.4 * s), (x + 1.4 * s, y + 5.6 * s)]), (74, 78, 100), hi=(190, 200, 226), k=0.9)
        c.paint(c.poly([(x + 1.6 * s, y - 2.2 * s), (x + 7.6 * s, y - 1.5 * s), (x + 7.4 * s, y + 0.5 * s), (x + 2 * s, y - 0.2 * s)]), (110, 8, 0))
        c.paint(c.line((x + 2.8 * s, y - 1.2 * s), (x + 7 * s, y - 0.6 * s), 1.1 * s), (255, 206, 90))
        for dx, dy in ((3.6, 2.4), (5.4, 2.6), (4.4, 4.0)):
            c.paint(c.circle(x + dx * s, y + dy * s, 0.5 * s), (16, 12, 30))
        c.shade(c.capsule((x - 5 * s, y - 6.0 * s), (x + 3.6 * s, y - 6.6 * s), 0.9 * s), gold, k=0.5)

    def weapon(c, J, s):
        blade(c, J, s, 24 * s, 3.0 * s)
        if pose == "punch":
            for i in range(3):
                pts = [tuple(J["fhand"] + np.array([6 + i * 3, -14 + i * 5]) * s), tuple(J["fhand"] + np.array([20 + i * 3, -8 + i * 5]) * s),
                       tuple(J["fhand"] + np.array([30, -2 + i * 4]) * s)]
                c.paint(c.polyline(pts, 0.7 * s), (180, 200, 255), alpha=0.9)

    def front(c, J, s):
        # Two-part pauldron with a gold rim.
        q = J["fsh"]
        c.shade(c.ellipse(q[0] + 0.4 * s, q[1] + 2.2 * s, 4.0 * s, 3.4 * s), steel, hi=(168, 178, 205), k=0.9)
        c.shade(c.circle(*(q + J["up"] * 1 * s), 4.7 * s), gold, k=0.6)
        c.shade(c.circle(*(q + J["up"] * 1.4 * s), 4.1 * s), (78, 82, 106), hi=(214, 222, 244), k=1.2, cast=False)

    return figure(c, pose, s, look, back=back, mid=mid, weapon=weapon, front=front)


def eclipse(c, pose, s=1.0):
    """A cosmic hero: a star-lined cape, a moon on the chest and glowing trim."""
    suit, deep, glow = (122, 44, 190), (76, 14, 130), (120, 236, 255)
    look = Look(deep, (150, 60, 214), suit, suit, (196, 130, 255), suit, sleeve=suit, face=False, cuff=(255, 219, 60))
    gold = (255, 219, 60)

    def star(p, r, color=(255, 255, 190)):
        x, y = p
        c.paint(c.poly([(x, y - r), (x + r * 0.3, y - r * 0.3), (x + r, y), (x + r * 0.3, y + r * 0.3),
                        (x, y + r), (x - r * 0.3, y + r * 0.3), (x - r, y), (x - r * 0.3, y - r * 0.3)]), color)

    def back(c, J, s):
        sh, right = J["shoulder"], J["right"]
        flow = 3 if pose.startswith("walk") or pose == "kick" else 0
        pts = [tuple(sh + right * 2 * s), tuple(sh - right * 6 * s + J["up"] * 1.5 * s), (sh[0] - 12 * s - flow * s, sh[1] + 13 * s), (sh[0] - 17 * s - flow * s, -9 * s),
               (sh[0] - 19 * s - flow * s, -2 * s), (sh[0] - 12 * s, -5 * s), (sh[0] - 7 * s, -1 * s), (sh[0] + 1 * s, -6 * s)]
        cape = c.poly(pts)
        # Night sky inside the cape, from violet down to teal.
        c.shade(cape, (52, 16, 116), hi=(120, 60, 200), lo=(14, 0, 40), k=1.8)
        low = cape & c.rect(-60 * s, -14 * s, 120 * s, 16 * s)
        c.tint(low, (0, 110, 170), 0.45)
        for x in (-6, -10.5):
            c.tint(cape & c.line((sh[0] - 3 * s, sh[1] + 4 * s), (sh[0] + (x - flow) * s, -5 * s), 0.9 * s), (6, 0, 24), 0.55)
        for i, r in enumerate((1.7, 1.1, 2.1, 1.3, 1.6)):
            star((sh[0] - (5 + i * 2.7 + (i % 2) * 2) * s, sh[1] + (7 + i * 6.4) * s), r * s)
        c.paint(cape & ~shift(cape, int(1.1 * S), -int(0.5 * S)), (176, 110, 240))  # Rim light.

    def mid(c, J, s):
        up, right, sh, t = J["up"], J["right"], J["shoulder"], J["torso"]
        for dx, dy in ((-3.6, 7), (-2.4, 14.5), (5.4, 12)):
            star(sh + right * dx * s - up * dy * s, 1.1 * s)
        c.paint(t & c.polyline([tuple(sh - right * 5 * s + up * 2 * s), tuple(sh + right * 1 * s - up * 2.4 * s), tuple(sh + right * 6 * s + up * 2 * s)], 1.0 * s), gold)
        belt(c, J, s, gold, glow)
        # A crescent moon on the chest, with a halo.
        cc = sh + right * 2.4 * s - up * 7.6 * s
        c.tint(t & c.circle(*cc, 4.6 * s), (210, 150, 255), 0.35)
        c.paint(c.circle(*cc, 3.3 * s) & ~c.circle(*(cc + right * 1.7 * s + up * 0.7 * s), 2.7 * s), gold)
        # Hooded mask with one glowing eye slit.
        x, y = J["head"]
        c.shade(J["headmask"] & c.poly([(x + 1.6 * s, y - 4.2 * s), (x + 9 * s, y - 3 * s), (x + 9 * s, y + 8 * s), (x + 2.6 * s, y + 8 * s), (x + 0.6 * s, y + 1 * s)]), (56, 10, 96), k=0.8)
        c.glow(x + 4.6 * s, y - 0.6 * s, 4.5 * s, glow, 0.55)
        c.paint(c.poly([(x + 2.2 * s, y - 1.9 * s), (x + 7.0 * s, y - 1.0 * s), (x + 6.8 * s, y + 0.5 * s), (x + 3.0 * s, y - 0.1 * s)]), (235, 255, 255))
        star((x - 2.4 * s, y - 3.4 * s), 1.8 * s, gold)

    return figure(c, pose, s, look, back=back, mid=mid)


def spade(c, pose, s=1.0):
    gi, skin, red = (44, 52, 124), (255, 206, 158), (226, 28, 28)
    look = Look(gi, (62, 60, 92), gi, (214, 214, 232), skin, skin, sleeve=gi, cuff=(214, 214, 232))

    def back(c, J, s):
        hd = J["head"]
        swing = 2.5 if pose.startswith("walk") or pose == "kick" else 0
        c.shade(c.taper(hd + np.array([-5, -3.5]) * s, hd + np.array([-10.5 - swing, 3]) * s, 1.8 * s, 2.3 * s)
                | c.taper(hd + np.array([-10.5 - swing, 3]) * s, hd + np.array([-11 - swing, 9]) * s, 2.3 * s, 0.6 * s), (62, 22, 18), hi=(160, 80, 46))  # Ponytail.

    def mid(c, J, s):
        up, right, hip, sh, hd, t = J["up"], J["right"], J["hip"], J["shoulder"], J["head"], J["torso"]
        x, y = hd
        c.shade(J["headmask"] & c.rect(x - 8 * s, y + 1.4 * s, 18 * s, 8 * s), gi, k=1.0)  # Face mask.
        c.tint(J["headmask"] & c.line((x + 1 * s, y + 5.4 * s), (x + 6 * s, y + 3.6 * s), 0.6 * s), (8, 4, 30), 0.5)
        hair = J["headmask"] & c.poly([(x - 9 * s, y - 9 * s), (x + 8 * s, y - 9 * s), (x + 7 * s, y - 4 * s), (x - 1.5 * s, y - 3.4 * s), (x - 3 * s, y + 1.4 * s), (x - 9 * s, y + 1.4 * s)])
        c.shade(hair, (62, 22, 18), hi=(170, 88, 50), k=1.1)
        flap = 2 if pose.startswith("walk") else 0.8
        for dy, spread in ((-2.6, -2), (-1.6, 2)):
            c.shade(c.polyline([(x - 6 * s, y + dy * s), (x - 11 * s, y + (dy + spread * 0.5 - flap * 0.3) * s),
                                (x - 15.5 * s, y + (dy + spread + flap) * s)], 1.5 * s), red, k=0.4)
        c.shade(J["headmask"] & c.rect(x - 8 * s, y - 4.4 * s, 17 * s, 2.5 * s), red, hi=(255, 120, 100), k=0.7)  # Headband.
        eye(c, J, s, dy=-0.3)
        c.paint(c.line((x + 1.8 * s, y - 1.9 * s), (x + 6.2 * s, y - 1.2 * s), 0.7 * s), INK)
        # Crossed jacket with a pale collar, and the spade crest.
        collar = [tuple(sh - right * 1.6 * s + up * 3 * s), tuple(sh + right * 2.6 * s - up * 6 * s), tuple(hip + right * 4.4 * s + up * 3 * s)]
        c.paint(t & c.polyline(collar, 1.7 * s), (214, 214, 232))
        c.tint(t & c.polyline([(px - 1.3 * s, py + 0.4 * s) for px, py in collar], 0.8 * s), (8, 4, 40), 0.5)
        folds(c, J, s, t, ((-4.4, 9, 6, 2.4), (-5, 13, 4, 3)))
        belt(c, J, s, red, None, 1.5)
        sway = -2.5 if pose.startswith("walk") else 0
        c.shade(c.taper(hip + up * 1 * s + right * 2.4 * s, hip - up * 6 * s + right * (4.2 + sway) * s, 0.9 * s, 1.2 * s), red, k=0.4)
        c.shade(c.taper(hip + up * 1 * s + right * 1.8 * s, hip - up * 5 * s + right * (0.6 + sway) * s, 0.8 * s, 1.1 * s), shadow(red, 0.2), k=0.4)
        x, y = sh - right * 2.2 * s - up * 7.4 * s
        crest = (c.poly([(x, y - 5.2 * s), (x - 4.0 * s, y + 0.6 * s), (x + 4.0 * s, y + 0.6 * s)]) | c.circle(x - 2.1 * s, y + 0.9 * s, 2.1 * s)
                 | c.circle(x + 2.1 * s, y + 0.9 * s, 2.1 * s) | c.poly([(x, y + 1.6 * s), (x - 1.8 * s, y + 5.2 * s), (x + 1.8 * s, y + 5.2 * s)]))
        c.paint(crest, (255, 255, 255))

    def front(c, J, s):  # Wrapped forearm.
        a, b = J["felbow"], J["fhand"]
        for k in (0.3, 0.55, 0.8):
            q, n = a + (b - a) * k, perp(J["ffore"])
            c.tint(c.line(tuple(q - n * 2 * s), tuple(q + n * 2 * s), 0.6 * s), (60, 50, 110), 0.55)

    return figure(c, pose, s, look, back=back, mid=mid, front=front)


# ---- Shipwreck crew ---------------------------------------------------------
def pirate(c, pose, s=1.0):
    skin, red = (226, 156, 98), (218, 26, 26)
    look = Look((92, 66, 46), (122, 62, 22), (246, 240, 226), skin, skin, skin, sleeve=(246, 240, 226), cuff=(160, 92, 34))

    def mid(c, J, s):
        up, right, t, hd, sh = J["up"], J["right"], J["torso"], J["head"], J["shoulder"]
        for i in range(6):
            q = sh - up * (1.0 + i * 3.3) * s
            c.paint(t & c.polyline([tuple(q - right * 9 * s), tuple(q + right * 2 * s - up * 0.9 * s), tuple(q + right * 9 * s)], 1.5 * s), red)
        c.tint(t & ~shift(t, -int(2.4 * S * s), 0), (40, 8, 50), 0.35)
        # An open vest hanging at the back, then a sash.
        vest = t & c.poly([tuple(sh - right * 9 * s + up * 4 * s), tuple(sh - right * 1.6 * s + up * 4 * s), tuple(sh - right * 2.6 * s - up * 9 * s), tuple(J["hip"] - right * 3 * s), tuple(J["hip"] - right * 9 * s)])
        c.shade(vest, (118, 62, 26), k=1.0)
        belt(c, J, s, (40, 110, 130), None, 1.8)
        q = J["hip"] + right * 3 * s
        c.shade(c.taper(q + up * 1 * s, q - up * 6 * s - right * 1 * s, 1.0 * s, 1.5 * s), (40, 110, 130), k=0.5)
        x, y = hd
        # Bandana with a knot and tails.
        for dx, dy in ((-11.5, 1.6), (-10.5, 4.6)):
            c.shade(c.taper((x - 5.6 * s, y - 2.6 * s), (x + dx * s, y + dy * s), 0.8 * s, 1.5 * s), shadow(red, 0.15), k=0.5)
        c.shade(J["headmask"] & c.poly([(x - 9 * s, y - 9 * s), (x + 9 * s, y - 9 * s), (x + 7.5 * s, y - 2.6 * s), (x - 6 * s, y - 1.6 * s), (x - 9 * s, y)]), red, hi=(255, 120, 90), k=1.3)
        c.shade(c.circle(x - 6 * s, y - 2.4 * s, 1.3 * s), red, k=0.4)
        for dx, dy in ((-2.5, -5.6), (1.4, -4.6), (4.4, -5.0)):
            c.paint(c.circle(x + dx * s, y + dy * s, 0.6 * s), (255, 236, 200))
        c.paint(c.line((x - 5 * s, y - 1.6 * s), (x + 3 * s, y - 0.6 * s), 0.7 * s), INK)  # Patch strap.
        c.shade(c.circle(x + 4.0 * s, y - 0.2 * s, 1.9 * s), (40, 28, 40), k=0.4)
        c.tint(J["headmask"] & c.ellipse(x + 3 * s, y + 5.6 * s, 4.6 * s, 2.8 * s), (60, 30, 40), 0.4)  # Stubble.
        c.paint(c.line((x + 3.6 * s, y + 4.3 * s), (x + 6.4 * s, y + 3.9 * s), 0.8 * s), (255, 240, 200))  # A grin.
        c.paint(c.circle(x - 1.6 * s, y + 3.4 * s, 1.0 * s), (255, 214, 40))  # Earring.

    def weapon(c, J, s):
        blade(c, J, s, 18 * s, 3.6 * s, curve=-0.13)

    return figure(c, pose, s, look, mid=mid, weapon=weapon)


def brute(c, pose, s=1.25):
    skin = (222, 150, 92)
    look = Look((112, 66, 30), (72, 44, 34), skin, skin, skin, skin, fist=1.25, bulk=1.22, cuff=(150, 96, 44))

    def mid(c, J, s):
        up, right, t, hd, sh, hip = J["up"], J["right"], J["torso"], J["head"], J["shoulder"], J["hip"]
        muscles(c, J, s, t, skin)
        back_panel = t & c.poly([tuple(sh - right * 9 * s + up * 4 * s), tuple(sh - right * 0.6 * s + up * 4 * s), tuple(sh - right * 1.4 * s - up * 9 * s), tuple(hip - right * 2 * s), tuple(hip - right * 9 * s)])
        c.shade(back_panel, (132, 74, 28), k=1.3)
        for k in range(4):  # Stitching.
            q = sh - right * 1.9 * s - up * (2 + k * 3.6) * s
            c.paint(c.circle(*q, 0.55 * s), (236, 200, 130))
        # Rope belt and a scar.
        belt(c, J, s, (206, 170, 100), None, 1.5)
        for k in range(-4, 5, 2):
            q = hip + up * 1.5 * s + right * k * s
            c.tint(c.line(tuple(q - up * 1.3 * s), tuple(q + up * 1.3 * s + right * 1.2 * s), 0.6 * s), (70, 36, 10), 0.7)
        c.paint(c.line(tuple(sh + right * 1.4 * s - up * 2 * s), tuple(sh + right * 4.8 * s - up * 6.4 * s), 0.7 * s), (255, 206, 180))
        x, y = hd
        c.paint(c.ellipse(x - 2 * s, y - 4.8 * s, 1.7 * s, 1.1 * s), (255, 236, 210))  # Shiny head.
        beard = J["headmask"] & c.rect(x - 1.6 * s, y + 2.4 * s, 12 * s, 9 * s) | c.poly([(x - 1.6 * s, y + 3 * s), (x + 7 * s, y + 3.6 * s), (x + 6 * s, y + 9 * s), (x + 3 * s, y + 11 * s), (x, y + 8 * s)])
        c.shade(beard, (74, 44, 26), hi=(150, 94, 50), k=1.1)
        c.paint(c.line((x + 3.4 * s, y + 4.6 * s), (x + 6.4 * s, y + 4.3 * s), 0.8 * s), (255, 236, 210))
        eye(c, J, s, dy=-0.8)
        c.shade(c.taper((x + 1.2 * s, y - 3.4 * s), (x + 6.6 * s, y - 1.7 * s), 1.0 * s, 0.7 * s), (74, 44, 26), k=0.3)
        c.paint(c.circle(x - 1.6 * s, y + 3.2 * s, 0.9 * s), (255, 214, 40))

    return figure(c, pose, s, look, mid=mid)


def hookman(c, pose, s=1.4):
    """Iron Hook, the shipwreck's hard-mode mini boss: a steel hook for a hand."""
    skin, coat, steel = (226, 156, 98), (36, 58, 146), (190, 194, 212)
    look = Look((108, 72, 40), (70, 42, 32), coat, coat, (112, 62, 26), skin, fist=1.1, bulk=1.1, cuff=(140, 86, 36))

    def back(c, J, s):
        hip = J["hip"]
        # Coat tails flapping behind.
        pts = [(hip[0] + 3 * s, hip[1] - 2 * s), (hip[0] - 11 * s, hip[1] + 1 * s), (hip[0] - 14 * s, -3 * s),
               (hip[0] - 8 * s, -7 * s), (hip[0] - 4 * s, -4 * s), (hip[0] + 3 * s, -9 * s)]
        tails = c.poly(pts)
        c.shade(tails, shadow(coat, 0.2), k=1.6)
        c.paint(tails & ~shift(tails, int(0.8 * s * S), -int(0.8 * s * S)), (226, 178, 30))  # Gold hem.

    def mid(c, J, s):
        up, right, sh, hd, t, hip = J["up"], J["right"], J["shoulder"], J["head"], J["torso"], J["hip"]
        # Open coat over a striped shirt.
        shirt = t & c.poly([tuple(sh + right * 0.5 * s + up * 3 * s), tuple(sh + right * 5 * s + up * 3 * s),
                            tuple(hip + right * 4 * s), tuple(hip - right * 0.5 * s)])
        c.paint(shirt, (240, 240, 240))
        for i in range(6):
            c.paint(shirt & c.rect(-30 * s, sh[1] + (2 + i * 3.4) * s, 60 * s, 1.4 * s), (40, 30, 60))
        c.cast(t & ~shirt)
        c.paint(t & c.polyline([tuple(sh + right * 0.2 * s + up * 3 * s), tuple(hip - right * 0.8 * s)], 0.9 * s), (226, 178, 30))
        folds(c, J, s, t & ~shirt, ((-4.5, 8, 7, 2), (-5, 13, 4, 2.6)))
        for i in range(3):
            c.shade(c.circle(*(sh - right * 0.8 * s - up * (5 + i * 5) * s), 0.9 * s), (219, 182, 0))
        belt(c, J, s, (92, 52, 22), (240, 196, 40), 1.6)
        # Bald head with a scar, a braided ginger beard, an eye patch and an earring.
        x, y = hd
        c.paint(c.ellipse(x - 2 * s, y - 4.8 * s, 1.7 * s, 1.1 * s), (255, 236, 210))
        c.tint(c.line((x + 1.4 * s, y - 6 * s), (x + 3.6 * s, y - 3 * s), 0.6 * s), (120, 20, 20), 0.7)
        beard = J["headmask"] & c.rect(x - 1.8 * s, y + 2.2 * s, 12 * s, 9 * s) | c.poly([(x - 1.8 * s, y + 3 * s), (x + 7.4 * s, y + 3.4 * s), (x + 6.6 * s, y + 9 * s), (x + 4 * s, y + 8.4 * s), (x + 3 * s, y + 12.5 * s), (x + 1.4 * s, y + 8.6 * s), (x - 1 * s, y + 9.4 * s)])
        c.shade(beard, (214, 84, 16), hi=(255, 180, 70), lo=(110, 26, 10), k=1.1)
        for dx in (0.6, 3, 5.4):
            c.tint(beard & c.line((x + dx * s, y + 4.4 * s), (x + (dx - 0.4) * s, y + 9 * s), 0.6 * s), (90, 16, 0), 0.6)
        c.paint(c.line((x + 3.8 * s, y + 4.2 * s), (x + 6.4 * s, y + 3.9 * s), 0.7 * s), (255, 236, 200))
        c.paint(c.line((x - 5.6 * s, y - 4.0 * s), (x + 5 * s, y - 0.8 * s), 0.7 * s), INK)
        c.shade(c.circle(x + 4.2 * s, y - 0.6 * s, 2.0 * s), (40, 28, 40), k=0.4)
        c.shade(c.taper((x + 1.6 * s, y - 3.6 * s), (x + 6.8 * s, y - 2.6 * s), 0.9 * s, 0.6 * s), (180, 66, 14), k=0.3)
        c.paint(c.circle(x - 1.6 * s, y + 3.2 * s, 1.0 * s), (255, 214, 40))

    def weapon(c, J, s):
        # The hook: a short steel shank out of the cuff, then a big curve and a sharp point.
        h, d = J["fhand"], J["ffore"]
        n = perp(d)
        b = h + d * 8 * s
        c.shade(c.capsule(h, b, 1.8 * s), steel, hi=(255, 255, 255), lo=(80, 84, 116), k=0.8)
        R = 8.5 * s
        cc = b - n * R
        fs = np.linspace(0, math.pi * 1.1, 16)
        pts = [tuple(cc + R * (math.cos(f) * n + math.sin(f) * d)) for f in fs]
        c.shade(c.polyline(pts, 2.0 * s), steel, hi=(255, 255, 255), lo=(80, 84, 116), k=0.8)
        f = fs[-1]
        end = np.array(pts[-1])
        tangent = -math.sin(f) * n + math.cos(f) * d
        side = perp(tangent)
        tip = [tuple(end + side * 2.4 * s), tuple(end - side * 2.4 * s), tuple(end + tangent * 6 * s)]
        c.shade(c.poly(tip), steel, hi=(255, 255, 255), lo=(80, 84, 116), k=0.8)

    return figure(c, pose, s, look, back=back, mid=mid, weapon=weapon)


def captain(c, pose, s=1.55):
    """Davy Jones, the ghost captain of the shipwreck."""
    skin, coat, gold = (140, 222, 190), (22, 98, 104), (226, 178, 30)
    look = Look((60, 62, 96), (76, 58, 60), coat, coat, skin, skin, fist=1.15, cuff=(112, 88, 84))
    weed = (60, 176, 60)

    def back(c, J, s):
        hip = J["hip"]
        # Long, ragged coat tails.
        pts = [(hip[0] + 3 * s, hip[1] - 2 * s), (hip[0] - 12 * s, hip[1] + 2 * s), (hip[0] - 16 * s, -2 * s), (hip[0] - 12 * s, -6 * s),
               (hip[0] - 10 * s, -1 * s), (hip[0] - 6 * s, -5 * s), (hip[0] - 3 * s, -2 * s), (hip[0] + 3 * s, -8 * s)]
        tails = c.poly(pts)
        c.shade(tails, shadow(coat, 0.2), k=1.8)
        for x in (-4, -9):
            c.tint(tails & c.line((hip[0] - 2 * s, hip[1]), (hip[0] + x * s, -4 * s), 1.0 * s), (0, 14, 40), 0.55)
        c.paint(tails & ~shift(tails, int(0.7 * s * S), -int(0.7 * s * S)), (150, 128, 40))  # Tarnished hem.
        # Anchor chain swinging from the back hand.
        h = J["bhand"]
        for i in range(5):
            p = h + np.array([-0.6 * i, 2.4 * i]) * s
            c.paint(c.ellipse(p[0], p[1], 1.0 * s, 1.5 * s) & ~c.ellipse(p[0], p[1], 0.4 * s, 0.8 * s), (120, 110, 100))
        a = h + np.array([-3 * s, 13 * s])
        anchor = (c.capsule(a, a + np.array([0, 7 * s]), 0.9 * s) | c.capsule(a + np.array([-3 * s, 1.5 * s]), a + np.array([3 * s, 1.5 * s]), 0.8 * s)
                  | (c.circle(a[0], a[1] + 5 * s, 4 * s) & ~c.circle(a[0], a[1] + 4 * s, 3 * s) & c.rect(a[0] - 5 * s, a[1] + 5 * s, 10 * s, 5 * s)))
        c.shade(anchor, (110, 100, 90))

    def mid(c, J, s):
        up, right, sh, hd, t = J["up"], J["right"], J["shoulder"], J["head"], J["torso"]
        # Open coat with gold lapels over a tattered waistcoat.
        hip = J["hip"]
        vest = t & c.poly([tuple(sh + right * 1.4 * s + up * 3 * s), tuple(sh + right * 5.4 * s + up * 3 * s), tuple(hip + right * 5 * s), tuple(hip + right * 0.8 * s)])
        c.paint(vest, (150, 116, 70))
        c.tint(vest & ~shift(vest, -int(1.6 * s * S), 0), (40, 10, 30), 0.4)
        c.paint(t & c.line(tuple(sh + right * 1.0 * s + up * 3 * s), tuple(hip + right * 0.4 * s), 1.1 * s), gold)
        for i in range(4):
            c.shade(c.circle(*(sh + right * 3.3 * s - up * (3 + i * 3.6) * s), 0.9 * s), gold, k=0.4)
        folds(c, J, s, t & ~vest, ((-4, 8, 7, 2), (-5, 13, 5, 3)))
        for p in ((-4.6, 9), (-2.4, 14.4), (-4.4, 16.5)):
            q = sh + right * p[0] * s - up * p[1] * s
            c.shade(c.circle(*q, 1.4 * s), (186, 180, 160), k=0.5)  # Barnacles.
            c.paint(c.circle(*q, 0.5 * s), (60, 50, 70))
        belt(c, J, s, (96, 60, 40), gold, 1.5)
        for dx in (-5.4, -1.6):  # Seaweed draped over the shoulders.
            base = sh + right * dx * s
            c.shade(c.polyline([tuple(base + up * 2.4 * s), tuple(base + np.array([1.5, 3]) * s), tuple(base + np.array([-1, 8]) * s),
                                tuple(base + np.array([0.8, 12.5]) * s)], 1.5 * s), weed, k=0.4)
        # Hollow ghostly face: sunken cheek, one glowing eye and a tentacle beard.
        x, y = hd
        c.tint(J["headmask"] & c.ellipse(x + 1.4 * s, y + 2.8 * s, 2.2 * s, 1.5 * s), (0, 60, 80), 0.5)
        c.paint(c.ellipse(x + 3.8 * s, y - 0.6 * s, 2.3 * s, 2.0 * s), (0, 44, 62))
        c.glow(x + 4.1 * s, y - 0.6 * s, 3.6 * s, (110, 255, 255), 0.8)
        c.paint(c.circle(x + 4.1 * s, y - 0.6 * s, 0.9 * s), (240, 255, 255))
        for i, (dx, ln, sw) in enumerate(((-0.6, 6, -1.4), (1.6, 9, 0.8), (3.8, 7.5, -0.6), (5.8, 8.5, 1.6), (4.6, 5, 2.4))):
            a = np.array([x + dx * s, y + 3.6 * s])
            c.shade(c.taper(a, a + np.array([sw * 0.4, ln * 0.6]) * s, 1.4 * s, 1.0 * s) | c.taper(a + np.array([sw * 0.4, ln * 0.6]) * s, a + np.array([sw, ln]) * s, 1.0 * s, 0.5 * s), (92, 182, 160), hi=(200, 250, 220), k=0.6)
        # Battered tricorn hat with a starfish pinned to it.
        hat = c.poly([(x - 11 * s, y - 5 * s), (x + 11 * s, y - 5 * s), (x + 7 * s, y - 11 * s), (x + 1.4 * s, y - 16 * s), (x - 4 * s, y - 13 * s), (x - 8 * s, y - 10 * s)])
        c.shade(hat, (84, 58, 70), hi=(168, 130, 130), lo=(32, 14, 40), k=1.8)
        brim = c.poly([(x - 14 * s, y - 8.6 * s), (x - 6 * s, y - 6.4 * s), (x + 6 * s, y - 6.2 * s), (x + 14.5 * s, y - 8.2 * s), (x + 12 * s, y - 4 * s), (x + 2 * s, y - 3 * s), (x - 11 * s, y - 4 * s)])
        c.shade(brim, (72, 48, 62), hi=(150, 116, 120), k=1.0)
        c.paint(c.polyline([(x - 14 * s, y - 8.4 * s), (x - 6 * s, y - 6.2 * s), (x + 6 * s, y - 6.0 * s), (x + 14.3 * s, y - 8 * s)], 1.0 * s), gold)
        cx, cy = hd[0] + 1 * s, hd[1] - 10 * s
        pts = []
        for k in range(10):
            r = (3 if k % 2 == 0 else 1.3) * s
            a = -math.pi / 2 + k * math.pi / 5
            pts.append((cx + math.cos(a) * r, cy + math.sin(a) * r))
        c.shade(c.poly(pts), (255, 140, 40))

    def weapon(c, J, s):
        blade(c, J, s, 26 * s, 4.2 * s, steel=(176, 214, 200), curve=-0.1)

    return figure(c, pose, s, look, back=back, mid=mid, weapon=weapon)


# ---- City street gang -------------------------------------------------------
def thug(c, pose, s=1.0):
    skin, hoodie = (226, 158, 112), (62, 130, 74)
    look = Look((44, 84, 168), (236, 236, 240), hoodie, hoodie, skin, skin, cuff=(70, 110, 196))

    def mid(c, J, s):
        up, right, hd, t = J["up"], J["right"], J["head"], J["torso"]
        sh, x, y = J["shoulder"], hd[0], hd[1]
        hem = t & c.capsule(J["hip"] + up * 0.6 * s - right * 7 * s, J["hip"] + up * 0.6 * s + right * 7 * s, 1.2 * s)
        c.shade(hem, shadow(hoodie, 0.25), k=0.5)
        c.shade(c.taper((x - 6.4 * s, y + 5.4 * s), (x + 3 * s, y + 7.4 * s), 3.2 * s, 2.0 * s), hoodie, k=1.0)  # Hood bunched at the neck.
        c.tint(c.taper((x - 3 * s, y + 5.6 * s), (x + 3 * s, y + 6.8 * s), 1.2 * s, 0.8 * s), (4, 20, 20), 0.55)
        q = J["hip"] + right * 1.4 * s + up * 6.6 * s
        pocket = t & c.rrect(q[0] - 4 * s, q[1] - 2 * s, 9 * s, 5 * s, 1.6 * s)
        c.shade(pocket, shadow(hoodie, 0.12), k=0.6)
        folds(c, J, s, t, ((-4.6, 8, 6, 2.4), (-5, 12, 4, 2.6)))
        for dx in (2.4, 4.6):
            c.paint(c.line((x + dx * s, y + 8 * s), (x + (dx + 0.4) * s, y + 13 * s), 0.7 * s), (246, 246, 236))
        # Ribbed beanie.
        cap = J["headmask"] & c.poly([(x - 9 * s, y - 9 * s), (x + 9 * s, y - 9 * s), (x + 8 * s, y - 2.6 * s), (x - 6 * s, y - 1.6 * s), (x - 9 * s, y - 1 * s)])
        c.shade(cap, (206, 74, 30), hi=(255, 160, 80), k=1.2)
        for dx in (-5, -2, 1, 4):
            c.tint(cap & c.line((x + dx * s, y - 8 * s), (x + (dx + 0.6) * s, y - 4 * s), 0.5 * s), (90, 10, 10), 0.45)
        c.shade(J["headmask"] & c.line((x - 8 * s, y - 2.4 * s), (x + 8 * s, y - 3.4 * s), 2.4 * s), (160, 48, 22), k=0.5)
        eye(c, J, s, dy=0.1)
        c.paint(c.line((x + 1.8 * s, y - 1.8 * s), (x + 6.2 * s, y - 0.9 * s), 0.8 * s), INK)
        c.tint(J["headmask"] & c.ellipse(x + 3 * s, y + 5.4 * s, 4.6 * s, 2.8 * s), (60, 30, 40), 0.38)

    def weapon(c, J, s):
        h, d = J["fhand"], J["weapon"]
        n = perp(d)
        end = h + d * 20 * s
        bar = c.capsule(h - d * 4 * s, end, 1.4 * s)
        hook = c.polyline([tuple(end), tuple(end + d * 2.5 * s - n * 2 * s), tuple(end + d * 1.5 * s - n * 4.5 * s), tuple(end - n * 5 * s)], 2.4 * s)
        c.shade(bar | hook, (150, 154, 178), hi=(244, 246, 255), lo=(66, 66, 96), k=0.8)
        c.shade(c.capsule(h - d * 4 * s, h - d * 1 * s, 1.6 * s), (214, 26, 26), k=0.4)  # Taped grip.

    return figure(c, pose, s, look, mid=mid, weapon=weapon)


def big_thug(c, pose, s=1.3):
    skin = (222, 154, 108)
    look = Look((112, 116, 58), (72, 52, 50), (242, 240, 234), skin, skin, skin, fist=1.3, bulk=1.25, cuff=(80, 84, 40))

    def mid(c, J, s):
        up, right, hd, t = J["up"], J["right"], J["head"], J["torso"]
        sh, x, y = J["shoulder"], hd[0], hd[1]
        c.shade(t & c.ellipse(*(sh - right * 6.4 * s + up * 0.6 * s), 3.2 * s, 4 * s), skin, k=0.8)  # Bare shoulder.
        c.shade(t & c.ellipse(*(sh + right * 3.4 * s + up * 2.6 * s), 3.4 * s, 2.4 * s), skin, k=0.6)
        c.tint(t & c.polyline([tuple(sh + right * 0.6 * s - up * 6.6 * s), tuple(sh + right * 3.6 * s - up * 7.8 * s), tuple(sh + right * 7 * s - up * 6 * s)], 0.9 * s), (60, 50, 120), 0.35)
        folds(c, J, s, t, ((-3, 10, 6, 3), (-4, 14, 4, 3.4), (3, 11, 5, -1)), 0.22)
        belt(c, J, s, (66, 44, 46), (200, 204, 220), 1.5)
        links = c.ellipse(x + 1.4 * s, y + 8.6 * s, 4.4 * s, 4.0 * s) & ~c.ellipse(x + 1.4 * s, y + 7.9 * s, 3.5 * s, 3.3 * s) & c.rect(x - 6 * s, y + 7.4 * s, 16 * s, 8 * s)
        c.paint(links, (255, 214, 50))
        c.shade(c.circle(x + 2.2 * s, y + 13 * s, 1.3 * s), (255, 214, 50), k=0.4)
        cut = J["headmask"] & c.poly([(x - 9 * s, y - 9 * s), (x + 8 * s, y - 9 * s), (x + 5.4 * s, y - 4 * s), (x + 1 * s, y - 4.4 * s), (x - 1 * s, y - 1 * s), (x - 4 * s, y + 1 * s), (x - 9 * s, y + 0.6 * s)])
        c.shade(cut, (112, 58, 26), hi=(180, 112, 60), k=1.2)
        for dy in (-3.4, -1.8):  # Shaved lines.
            c.paint(cut & c.line((x - 6 * s, y + dy * s), (x - 1.6 * s, y + (dy - 0.8) * s), 0.6 * s), skin)
        eye(c, J, s, dy=-0.5)
        c.shade(c.taper((x + 1.2 * s, y - 3.0 * s), (x + 6.6 * s, y - 1.6 * s), 1.0 * s, 0.7 * s), (92, 46, 22), k=0.3)
        goatee = c.ellipse(x + 4.2 * s, y + 6.4 * s, 2.8 * s, 1.7 * s)
        c.shade(goatee, (112, 58, 26), k=0.6)

    def front(c, J, s):
        mid_arm = (J["fsh"] + J["felbow"]) / 2
        c.tint(c.circle(*mid_arm, 1.7 * s) & ~c.circle(*mid_arm, 0.8 * s) | c.line(tuple(mid_arm - np.array([2.2, 1]) * s), tuple(mid_arm + np.array([2.2, 1]) * s), 0.8 * s), (30, 60, 170), 0.8)

    return figure(c, pose, s, look, mid=mid, front=front)


def brock(c, pose, s=1.55):
    skin, red = (219, 150, 110), (220, 10, 10)
    look = Look((44, 84, 168), (128, 72, 30), (242, 240, 234), skin, skin, skin, fist=1.3, bulk=1.25, cuff=(164, 102, 46))

    def back(c, J, s):
        hd = J["head"]
        stream = pose == "dash"
        for dy, drop in ((-5, -1), (-4, 3)):
            tip = (hd[0] - 15 * s, hd[1] + (dy - 1) * s) if stream else (hd[0] - 12 * s, hd[1] + (dy + drop + 3) * s)
            c.shade(c.poly([(hd[0] - 5 * s, hd[1] + dy * s - 1 * s), tip, (hd[0] - 5 * s, hd[1] + dy * s + 1.5 * s)]), red)

    def mid(c, J, s):
        up, right, t, hd = J["up"], J["right"], J["torso"], J["head"]
        sh, hip, x, y = J["shoulder"], J["hip"], hd[0], hd[1]
        folds(c, J, s, t, ((1.5, 8, 6, 1.5), (4, 11, 5, -1)), 0.25)
        # Black leather vest over the white tank, with studs and a collar.
        for pts in ([sh - right * 9 * s + up * 4 * s, sh + right * 0.2 * s + up * 4 * s, sh - right * 0.6 * s - up * 10 * s, hip - right * 1.6 * s, hip - right * 9 * s],
                    [sh + right * 5 * s + up * 4 * s, sh + right * 9 * s + up * 4 * s, hip + right * 9 * s, hip + right * 5.2 * s]):
            c.shade(t & c.poly([tuple(p) for p in pts]), (58, 50, 74), hi=(160, 150, 190), lo=(18, 8, 34), k=1.3)
        for i in range(4):
            c.paint(c.circle(*(sh - right * 1.4 * s - up * (2 + i * 3.6) * s), 0.7 * s), (226, 230, 246))
        belt(c, J, s, (112, 62, 26), (244, 200, 50), 1.6)
        beard = J["headmask"] & c.rect(x - 2.4 * s, y + 2.0 * s, 13 * s, 9 * s) | c.ellipse(x + 2.4 * s, y + 6.4 * s, 4.6 * s, 3.4 * s)
        c.shade(beard, (104, 52, 20), hi=(176, 104, 50), lo=(46, 14, 16), k=1.1)
        for dx in (0, 2.6, 5):
            c.tint(beard & c.line((x + dx * s, y + 5 * s), (x + (dx - 0.3) * s, y + 9 * s), 0.6 * s), (40, 8, 0), 0.5)
        c.paint(c.line((x + 3.8 * s, y + 4.4 * s), (x + 6.6 * s, y + 4.0 * s), 0.9 * s), (255, 240, 214))  # Gritted teeth.
        eye(c, J, s, dy=-0.3)
        c.shade(c.taper((x + 1.0 * s, y - 2.9 * s), (x + 6.8 * s, y - 1.3 * s), 1.1 * s, 0.7 * s), (86, 40, 16), k=0.3)
        # Bandana with white polka dots.
        band = J["headmask"] & c.poly([(x - 9 * s, y - 9 * s), (x + 9 * s, y - 9 * s), (x + 7.6 * s, y - 3 * s), (x - 5.6 * s, y - 1.8 * s), (x - 9 * s, y - 0.6 * s)])
        c.shade(band, red, hi=(255, 116, 96), lo=(110, 0, 24), k=1.3)
        c.shade(c.circle(x - 6 * s, y - 2.6 * s, 1.5 * s), red, k=0.5)
        for dx, dy in ((-4, -4.6), (-0.6, -6), (3.4, -5.2), (-1.4, -3.4), (1.8, -3.6), (5.4, -3.8)):
            c.paint(c.circle(x + dx * s, y + dy * s, 0.6 * s), (255, 255, 255))

    def front(c, J, s):
        h = J["fhand"]
        c.paint(c.capsule(h - J["ffore"] * 2.5 * s - np.array([1.8, 0]) * s, h - J["ffore"] * 2.5 * s + np.array([1.8, 0]) * s, 0.8 * s), (240, 240, 240))

    return figure(c, pose, s, look, back=back, mid=mid, front=front)


ROSTER = [
    # (name, draw function, scale, poses)
    ("Knight", knight, 1.0, ["idle", "walk1", "walk2", "punch", "kick"]),
    ("Eclipse", eclipse, 1.0, ["idle", "walk1", "walk2", "punch", "kick"]),
    ("Spade", spade, 1.0, ["idle", "walk1", "walk2", "punch", "kick"]),
    ("Pirate", pirate, 1.0, ["idle", "walk1", "walk2", "windup", "hurt"]),
    ("Brute", brute, 1.25, ["idle", "walk1", "walk2", "windup", "hurt"]),
    ("Captain", captain, 1.55, ["idle", "walk1", "walk2", "windup", "raise", "hurt"]),
    ("Thug", thug, 1.0, ["idle", "walk1", "walk2", "windup", "hurt"]),
    ("BigThug", big_thug, 1.3, ["idle", "walk1", "walk2", "windup", "hurt"]),
    ("Brock", brock, 1.55, ["idle", "walk1", "walk2", "windup", "dash", "hurt"]),
    ("Hook", hookman, 1.4, ["idle", "walk1", "walk2", "raise", "hurt"]),
]


def generate():
    for name, fn, s, poses in ROSTER:
        for pose in poses:
            w, h = int(120 * s), int(110 * s)
            c = Canvas(w, h, ax=int(w * 0.42), ay=int(h * 0.94))
            fn(c, pose, s)
            save(c, GROUP, f"{name[0].lower()}{name[1:]}{pose.capitalize()}", f"blackknight/{name.lower()}_{pose}.png", outline=INK)
