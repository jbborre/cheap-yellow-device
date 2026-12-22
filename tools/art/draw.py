"""A tiny supersampled vector toolkit for making sprite art.

Shapes are drawn at 4x the final size into boolean masks, then painted flat or
shaded as rounded solids lit from the top left, each one casting a small shadow
on whatever is already behind it. The result is averaged down so edges are
smooth, snapped to the display's 256 colors, outlined in a dark tint of the
colors it borders, trimmed and saved as a PNG plus a manifest entry for
png2header.py.
"""
import json
import math
import os

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

import rgb332

S = 4  # Supersampling factor.
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
ART = os.path.join(ROOT, "art")
SPRITE_DITHER = 0.2  # A hint of grain between a sprite's shades.
manifest = {}

# Gray levels used to paint recolorable areas (car bodies, neon tubes).
BODY_GRAYS = [(70, 70, 70), (140, 140, 140), (200, 200, 200), (245, 245, 245)]
BODY_MARKERS = [0x61, 0xA2, 0xE3, 0xEB]
LIGHT_DIM, LIGHT_BRIGHT = (150, 20, 20), (255, 150, 150)
LIGHT_MARKERS = [0x10, 0x1C]


def mix(a, b, t):
    return tuple(int(round(a[i] + (b[i] - a[i]) * t)) for i in range(3))


def lighter(c, t=0.35):
    return mix(c, (255, 255, 255), t)


def darker(c, t=0.4):
    return mix(c, (0, 0, 0), t)


def highlight(c, t=0.42):
    """Lit side: brighter and a touch warmer."""
    return mix(c, (255, 246, 214), t)


def shadow(c, t=0.5):
    """Shaded side: darker and a touch cooler, which looks richer than plain black."""
    return mix(c, (22, 6, 30), t)


def leafy(c, t):
    """A foliage color from shadow (t=0) through c (0.5) to sunlit (1). The display
    has few greens, so shadows stay green instead of turning cool and muddy."""
    deep, sun = mix(c, (0, 40, 8), 0.72), mix(c, (214, 236, 72), 0.55)
    return mix(deep, c, t * 2) if t < 0.5 else mix(c, sun, t * 2 - 1)


def foliage(c, crown, base, rng, box, size, count, k=0.8):
    """Fills a crown shape with overlapping leaf clumps lit from the top left.
    box is (x0, y0, x1, y1) in final-size pixels."""
    x0, y0, x1, y1 = box
    c.shade(crown, leafy(base, 0.16), hi=leafy(base, 0.4), lo=leafy(base, 0.0), k=2.2)
    clumps = [(rng.uniform(x0, x1), rng.uniform(y0, y1), rng.uniform(0.75, 1.25) * size) for _ in range(count)]
    for x, y, r in sorted(clumps, key=lambda q: -q[1]):
        u, v = (x - x0) / (x1 - x0), (y - y0) / (y1 - y0)
        t = float(np.clip(1.06 - 0.5 * u - 0.72 * v + rng.uniform(-0.1, 0.1), 0.08, 1))
        m = crown & (c.circle(x, y, r) | c.circle(x + r * 0.8, y + r * 0.35, r * 0.7) | c.circle(x - r * 0.8, y + r * 0.35, r * 0.7))
        c.tint(crown & c.ellipse(x, y + r * 0.7, r * 1.4, r * 0.7), leafy(base, 0.0), 0.4)
        c.shade(m, leafy(base, t), hi=leafy(base, min(1, t + 0.28)), lo=leafy(base, max(0, t - 0.3)), k=k, cast=False)


def cumulus(c, rng, x, y, s, lit=(255, 255, 255), mid=(226, 236, 250), dark=(160, 184, 226), wrap=None, flat=0.3):
    """A heap of cloud puffs with a flat base at y, about 4 * s wide."""
    puffs = []
    for i in range(9):
        u = (i - 4) / 4
        r = s * (1.0 - 0.62 * abs(u) ** 1.4) * rng.uniform(0.75, 1.1)
        puffs.append((x + u * s * 1.9, y - r * rng.uniform(0.5, 1.0), r))
    puffs += [(x + rng.uniform(-0.6, 0.7) * s, y - s * rng.uniform(1.0, 1.5), s * rng.uniform(0.5, 0.75)) for _ in range(3)]
    puffs.sort(key=lambda p: p[1])
    for dx in ([0] if wrap is None else [-wrap, 0, wrap]):
        if wrap is not None and not (-3 * s < x + dx < wrap + 3 * s):
            continue
        above = c.rect(x + dx - 4 * s, y - 4 * s, 8 * s, 4 * s + s * 0.12)
        whole = np.zeros_like(c.light, bool)
        for px, py, r in puffs:
            m = c.circle(px + dx, py, r) & above
            whole |= m
            c.shade(m, mid, hi=lit, lo=mix(mid, dark, 0.75), k=1.6, cast=False)
        gy = c.grid()[1]
        c.tint(whole, dark, np.clip((gy - (y - s * 0.75)) / (s * 0.75), 0, 1) * 0.7)
        c.tint(c.ellipse(x + dx, y + s * 0.1, s * 2.2, s * flat * 0.3) & ~whole, dark, 0.35)


def blur(a, r):
    """Gaussian blur of a float array holding 0..1."""
    img = Image.fromarray((np.clip(a, 0, 1) * 255).astype(np.uint8))
    # Two passes hide the 8-bit steps.
    return np.asarray(img.filter(ImageFilter.GaussianBlur(r)), np.float32) / 255


LIGHT = np.array([-0.52, -0.66, 0.54])


def fbm(rng, h, w, cell, octaves=4, wrap=False, stretch=1.0):
    """Cloudy noise around 0 (about -1..1). wrap makes the left and right edges meet."""
    out, amp, total = np.zeros((h, w), np.float32), 1.0, 0.0
    for _ in range(octaves):
        gw, gh = max(2, int(round(w / (cell * stretch)))), max(2, int(round(h / cell)))
        g = rng.random((gh + 2, gw + 1)).astype(np.float32) * 2 - 1
        if wrap:
            g[:, -1] = g[:, 0]
        x, y = np.linspace(0, gw, w, endpoint=False), np.linspace(0, gh, h, endpoint=False)
        xi, yi = x.astype(int), y.astype(int)
        fx, fy = x - xi, y - yi
        fx, fy = (fx * fx * (3 - 2 * fx))[None], (fy * fy * (3 - 2 * fy))[:, None]
        g0, g1 = g[yi], g[yi + 1]
        out += amp * ((g0[:, xi] * (1 - fx) + g0[:, xi + 1] * fx) * (1 - fy) + (g1[:, xi] * (1 - fx) + g1[:, xi + 1] * fx) * fy)
        total += amp
        amp *= 0.55
        cell = max(1.0, cell / 2)
    return out / total * 1.7


def ang(a):
    """Unit vector at angle a degrees from straight down, positive toward +x."""
    r = math.radians(a)
    return np.array([math.sin(r), math.cos(r)])


def font(size):
    try:
        return ImageFont.load_default(size=size)
    except TypeError:
        return ImageFont.load_default()


class Canvas:
    def __init__(self, w, h, ax=0, ay=0):
        self.w, self.h, self.ax, self.ay = w, h, ax, ay
        self.rgba = np.zeros((h * S, w * S, 4), np.float32)
        self.body = np.zeros((h * S, w * S), np.float32)
        self.light = np.zeros((h * S, w * S), np.float32)
        self.locked = np.zeros((h * S, w * S), np.int16)  # Display color + 1 that must be exact.

    # Coordinates are final-size pixels relative to the anchor.
    def p(self, x, y):
        return ((self.ax + x) * S, (self.ay + y) * S)

    def _mask(self, fn):
        img = Image.new("L", (self.w * S, self.h * S), 0)
        fn(ImageDraw.Draw(img))
        return np.asarray(img) > 127

    def ellipse(self, cx, cy, rx, ry):
        x0, y0 = self.p(cx - rx, cy - ry)
        x1, y1 = self.p(cx + rx, cy + ry)
        return self._mask(lambda d: d.ellipse([x0, y0, x1, y1], fill=255))

    def circle(self, cx, cy, r):
        return self.ellipse(cx, cy, r, r)

    def poly(self, pts):
        q = [self.p(x, y) for x, y in pts]
        return self._mask(lambda d: d.polygon(q, fill=255))

    def rect(self, x, y, w, h):
        return self.poly([(x, y), (x + w, y), (x + w, y + h), (x, y + h)])

    def rrect(self, x, y, w, h, r):
        x0, y0 = self.p(x, y)
        x1, y1 = self.p(x + w, y + h)
        return self._mask(lambda d: d.rounded_rectangle([x0, y0, x1, y1], radius=r * S, fill=255))

    def capsule(self, a, b, r):
        a, b = np.asarray(a, float), np.asarray(b, float)
        pa, pb = self.p(*a), self.p(*b)
        def fn(d):
            d.line([pa, pb], fill=255, width=max(1, int(2 * r * S)))
            for q in (pa, pb):
                d.ellipse([q[0] - r * S, q[1] - r * S, q[0] + r * S, q[1] + r * S], fill=255)
        return self._mask(fn)

    def taper(self, a, b, ra, rb):
        """A limb: a capsule that goes from radius ra to rb."""
        a, b = np.asarray(a, float), np.asarray(b, float)
        d = b - a
        n = np.array([-d[1], d[0]]) / max(1e-6, float(np.hypot(*d)))
        return (self.poly([tuple(a + n * ra), tuple(b + n * rb), tuple(b - n * rb), tuple(a - n * ra)])
                | self.circle(*a, ra) | self.circle(*b, rb))

    def line(self, a, b, width):
        pa, pb = self.p(*a), self.p(*b)
        return self._mask(lambda d: d.line([pa, pb], fill=255, width=max(1, int(width * S))))

    def polyline(self, pts, width):
        q = [self.p(x, y) for x, y in pts]
        return self._mask(lambda d: d.line(q, fill=255, width=max(1, int(width * S)), joint="curve"))

    def text(self, s, x, y, size, anchor="mm"):
        f = font(int(size * S))
        q = self.p(x, y)
        return self._mask(lambda d: d.text(q, s, font=f, fill=255, anchor=anchor))

    def everything(self):
        return np.ones((self.h * S, self.w * S), bool)

    # ---- Painting ----
    def paint(self, m, color, alpha=1.0, body=False, light=False):
        if m is None or not m.any():
            return
        c = np.array(color[:3], np.float32) / 255
        old = self.rgba[m]
        a = alpha
        out_a = a + old[:, 3] * (1 - a)
        safe = np.maximum(out_a, 1e-6)[:, None]
        rgb = (c[None, :] * a + old[:, :3] * old[:, 3:4] * (1 - a)) / safe
        self.rgba[m] = np.concatenate([rgb, out_a[:, None]], axis=1)
        if alpha >= 0.5:
            self.locked[m] = 0
            self.body[m] = 1.0 if body else 0.0
            self.light[m] = 1.0 if light else 0.0

    def _lit(self, m, k):
        """How far each pixel of m, seen as a rounded solid, leans toward and
        away from the light."""
        ys, xs = np.nonzero(m)
        pad = 4 * S
        y0, y1, x0, x1 = ys.min(), ys.max() + 1, xs.min(), xs.max() + 1
        sub = np.pad(m[y0:y1, x0:x1], pad).astype(np.float32)
        inner = sub[1:-1, 1:-1] * sub[:-2, 1:-1] * sub[2:, 1:-1] * sub[1:-1, :-2] * sub[1:-1, 2:]
        edge = max(1.0, sub.sum() - inner.sum())
        # 2 * area / perimeter is the radius of a disc and half a bar's width.
        radius = float(np.clip(2 * sub.sum() / edge, 2.0, max(3.0, 5.5 * k * S)))
        height = blur(blur(sub, radius * 0.42), radius * 0.42)
        gy, gx = np.gradient(height)
        nx, ny = -gx * radius * 2.5, -gy * radius * 2.5
        n = 1 / np.sqrt(nx * nx + ny * ny + 1)
        lit = (nx * LIGHT[0] + ny * LIGHT[1] + LIGHT[2]) * n / np.linalg.norm(LIGHT)
        lit = lit[pad:-pad, pad:-pad][m[y0:y1, x0:x1]]
        flat = LIGHT[2] / np.linalg.norm(LIGHT)
        up = np.clip((lit - flat) / (1 - flat) * 1.15 - 0.08, 0, 1)[:, None]
        down = np.clip((flat - lit) / (flat + 0.35) * 1.25 - 0.06, 0, 1)[:, None]
        return up, down, lit

    def relief(self, m, k=1.2, amount=0.6, hi=(255, 250, 224), lo=(22, 6, 30), cast=True):
        """Rounds off whatever is already painted in m, keeping its pattern."""
        if m is None or not m.any():
            return
        if cast:
            self.cast(m)
        up, down, _ = self._lit(m, k)
        rgb = self.rgba[m][:, :3]
        rgb = rgb + (np.array(hi, np.float32) / 255 - rgb) * up * amount * 0.7
        self.rgba[m, :3] = rgb + (np.array(lo, np.float32) / 255 - rgb) * down * amount

    def grid(self):
        """Final-size x and y of every supersampled pixel, relative to the anchor."""
        H, W = self.body.shape
        yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
        return xx / S - self.ax, yy / S - self.ay

    def ramp(self, m, v, stops, alpha=1.0):
        """Colors m by the array v through [(value, color), ...]."""
        if not m.any():
            return
        at, q = [p[0] for p in stops], v[m]
        rgb = np.stack([np.interp(q, at, [p[1][i] for p in stops]) for i in range(3)], -1).astype(np.float32) / 255
        if alpha is not None and not (np.isscalar(alpha) and alpha == 1.0):
            t = alpha if np.isscalar(alpha) else np.asarray(alpha, np.float32)[m][:, None]
            rgb = self.rgba[m][:, :3] * (1 - t) + rgb * t
        self.rgba[m] = np.concatenate([rgb, np.ones((len(rgb), 1), np.float32)], axis=1)
        self.body[m] = 0
        self.light[m] = 0
        self.locked[m] = 0

    def shade(self, m, base, hi=None, lo=None, k=1.2, body=False, gloss=0.0, cast=True):
        """Paints m as a rounded solid lit from the top left.

        k sets how far in from the edge the rounding reaches; gloss adds a
        bright spot; cast darkens what's just below and right of it.
        """
        if m is None or not m.any():
            return
        hi = highlight(base) if hi is None else hi
        lo = shadow(base) if lo is None else lo
        if cast:
            self.cast(m)
        up, down, lit = self._lit(m, k)
        b, h, l = (np.array(c[:3], np.float32) / 255 for c in (base, hi, lo))
        rgb = b + (h - b) * up + (l - b) * down
        if gloss:
            spot = np.clip((lit - 0.93) / 0.07, 0, 1)[:, None] * gloss
            rgb = rgb + (1 - rgb) * spot
        self.rgba[m] = np.concatenate([rgb, np.ones((len(rgb), 1), np.float32)], axis=1)
        self.body[m] = 1.0 if body else 0.0
        self.light[m] = 0.0
        self.locked[m] = 0

    def lock(self, m, color):
        """Paints a color the game looks for and swaps, such as skin, kept exact."""
        self.paint(m, color)
        self.locked[m] = int(rgb332.nearest(np.array([[color]], np.float32))[0, 0]) + 1

    def cast(self, m, dx=0.7, dy=1.1, alpha=0.38):
        """A soft contact shadow of m on what's already painted."""
        near = shift(m, int(dx * S), int(dy * S)) | shift(m, int(dx * S / 2), int(dy * S / 2))
        near &= ~m & (self.rgba[..., 3] > 0.5) & (self.light < 0.5) & (self.locked == 0)
        self.tint(near, (14, 4, 36), alpha)

    def tint(self, m, color, alpha):
        """Blends a color over m, keeping recolorable areas recolorable."""
        if m.any():
            c = np.array(color[:3], np.float32) / 255
            a = alpha if np.isscalar(alpha) else np.asarray(alpha, np.float32)[m][:, None]
            solid = self.rgba[m][:, 3:4]
            old = self.rgba[m][:, :3]
            self.rgba[m] = np.concatenate([old + (c - old) * a, solid], axis=1)

    def grain(self, m, rng, amount=0.08, size=1.0, stretch=1.0):
        """Uneven brightness for wood, stone, cloth and dirt. rng is numpy's."""
        H, W = m.shape
        step = max(1, int(size * S))
        g = rng.random((H // step + 3, int(W / (step * stretch)) + 3)).astype(np.float32)
        big = Image.fromarray((g * 255).astype(np.uint8)).resize((W + 2 * int(step * stretch), H + 2 * step), Image.BICUBIC)
        v = np.asarray(big, np.float32)[step:step + H, int(step * stretch):int(step * stretch) + W] / 127.5 - 1
        self.rgba[m, :3] = np.clip(self.rgba[m, :3] * (1 + v[m][:, None] * amount), 0, 1)

    def sphere(self, m, cx, cy, r, dark=(10, 6, 34), strength=0.92, ambient=0.1):
        """Lights whatever is painted in m as a ball: planets and moons."""
        H, W = m.shape
        x0, y0 = self.p(cx, cy)
        yy, xx = np.mgrid[0:H, 0:W]
        nx, ny = (xx - x0) / (r * S), (yy - y0) / (r * S)
        nz = np.sqrt(np.clip(1 - nx * nx - ny * ny, 0, 1))
        lit = np.clip((nx * -0.6 + ny * -0.6 + nz * 0.53) * 1.15 + ambient, 0, 1)
        self.tint(m, dark, (1 - lit) * strength)
        self.tint(m, (255, 255, 240), np.clip(lit - 0.86, 0, 1) * 0.9)

    def gradient(self, m, top, bottom, y0, y1, alpha=1.0):
        """Vertical gradient between final-size rows y0 and y1 (relative to the anchor)."""
        if not m.any():
            return
        ys = np.nonzero(m)[0] / S - self.ay
        t = np.clip((ys - y0) / max(1e-6, y1 - y0), 0, 1)[:, None]
        a, b = np.array(top, np.float32) / 255, np.array(bottom, np.float32) / 255
        rgb = a + (b - a) * t
        old = self.rgba[m]
        out_a = alpha + old[:, 3] * (1 - alpha)
        mixed = (rgb * alpha + old[:, :3] * old[:, 3:4] * (1 - alpha)) / np.maximum(out_a, 1e-6)[:, None]
        self.rgba[m] = np.concatenate([mixed, out_a[:, None]], axis=1)
        self.body[m] = 0
        self.light[m] = 0
        self.locked[m] = 0

    def glow(self, cx, cy, r, color, strength=0.7):
        """Soft radial glow blended over what's there."""
        H, W = self.rgba.shape[:2]
        x0, y0 = self.p(cx, cy)
        yy, xx = np.mgrid[0:H, 0:W]
        d = np.sqrt((xx - x0) ** 2 + (yy - y0) ** 2) / (r * S)
        a = np.clip(1 - d, 0, 1) ** 2 * strength
        m = a > 0.004
        c = np.array(color, np.float32) / 255
        old = self.rgba[m]
        aa = a[m][:, None]
        out_a = aa[:, 0] + old[:, 3] * (1 - aa[:, 0])
        rgb = (c[None, :] * aa + old[:, :3] * old[:, 3:4] * (1 - aa)) / np.maximum(out_a, 1e-6)[:, None]
        self.rgba[m] = np.concatenate([rgb, out_a[:, None]], axis=1)

    # ---- Output ----
    def finish(self, dither=False, outline=None, opaque=False):
        h, w = self.h, self.w
        blocks = self.rgba.reshape(h, S, w, S, 4)
        a = blocks[..., 3].mean(axis=(1, 3))
        rgb = (blocks[..., :3] * blocks[..., 3:4]).sum(axis=(1, 3)) / np.maximum(blocks[..., 3].sum(axis=(1, 3)), 1e-6)[..., None]
        rgb = np.clip(rgb * 255, 0, 255)
        body = self.body.reshape(h, S, w, S).mean(axis=(1, 3))
        light = self.light.reshape(h, S, w, S).mean(axis=(1, 3))
        solid = np.ones((h, w), bool) if opaque else a >= 0.5
        avoid = tuple(BODY_MARKERS + LIGHT_MARKERS) if body.any() or light.any() else ()
        keep = [int(v) for v in np.unique(self.locked) if v]
        avoid += tuple(v - 1 for v in keep)
        strength = 1.0 if dither is True else float(dither) if dither else SPRITE_DITHER
        index = rgb332.dithered(rgb, strength, avoid)
        lum = rgb.mean(axis=2)
        b = solid & (body >= 0.5)
        if b.any():
            # Dither gently between the four shades of recolorable paint.
            noise = np.tile(rgb332.blue_noise(), (h // 32 + 1, w // 32 + 1))[:h, :w]
            level = np.digitize(lum + (noise - 0.5) * 22, [105, 170, 222])
            index[b] = np.array(BODY_MARKERS, np.uint8)[level[b]]
        l = solid & (light >= 0.5)
        if l.any():
            index[l] = np.where(lum[l] > 120, LIGHT_MARKERS[1], LIGHT_MARKERS[0]).astype(np.uint8)
        if keep:
            share = np.stack([(self.locked == v).reshape(h, S, w, S).mean(axis=(1, 3)) for v in keep])
            hit = solid & (share.sum(0) >= 0.5)
            index[hit] = np.array(keep, np.int16)[share.argmax(0)][hit] - 1
        if outline is not None:
            grow = solid.copy()
            grow[1:] |= solid[:-1]; grow[:-1] |= solid[1:]
            grow[:, 1:] |= solid[:, :-1]; grow[:, :-1] |= solid[:, 1:]
            ring = grow & ~solid
            # Each outline pixel is a very dark version of the colors it touches.
            total, count = np.zeros((h, w, 3)), np.zeros((h, w, 1))
            for dy, dx in ((0, 1), (0, -1), (1, 0), (-1, 0)):
                near = shift(solid & (body < 0.5) & (light < 0.5), dx, dy)
                total[near] += np.roll(rgb, (dy, dx), (0, 1))[near]
                count[near] += 1
            tint = np.where(count > 0, total / np.maximum(count, 1), np.array(outline))
            ink = tint * 0.3 * 0.65 + np.array(outline) * 0.35
            index[ring] = rgb332.nearest(ink[None, ring], avoid)[0]
            solid = grow
        return index, solid


def shift(m, dx, dy):
    out = np.zeros_like(m)
    H, W = m.shape
    xs, xd = (slice(0, W - dx), slice(dx, W)) if dx >= 0 else (slice(-dx, W), slice(0, W + dx))
    ys, yd = (slice(0, H - dy), slice(dy, H)) if dy >= 0 else (slice(-dy, H), slice(0, H + dy))
    out[yd, xd] = m[ys, xs]
    return out


def save(canvas, group, name, path, dither=False, outline=None, trim=True, opaque=False, anchor=None):
    index, solid = canvas.finish(dither=dither, outline=outline, opaque=opaque)
    ax, ay = (canvas.ax, canvas.ay) if anchor is None else anchor
    if trim and solid.any():
        ys, xs = np.nonzero(solid)
        y0, y1, x0, x1 = ys.min(), ys.max() + 1, xs.min(), xs.max() + 1
        index, solid = index[y0:y1, x0:x1], solid[y0:y1, x0:x1]
        ax, ay = ax - x0, ay - y0
    rgb = rgb332.to_rgb(index)
    rgba = np.dstack([rgb, np.where(solid, 255, 0).astype(np.uint8)])
    full = os.path.join(ART, path)
    os.makedirs(os.path.dirname(full), exist_ok=True)
    Image.fromarray(rgba, "RGBA").save(full)
    manifest.setdefault(group, []).append({"file": path, "name": name, "anchor": [int(ax), int(ay)]})


def write_manifest():
    with open(os.path.join(ART, "manifest.json"), "w") as f:
        json.dump(manifest, f, indent=1)
