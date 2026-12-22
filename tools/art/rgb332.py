"""The display's 256 colors (RGB332, as TFT_eSPI shows them) and quantizing to them.

Colors are matched in OKLab, a space where distance is close to how different
two colors look. That matters with so few colors: plain RGB distance turns dark
grays olive and mid grays purple.
"""
import functools

import numpy as np

BLUE5 = [0, 11, 21, 31]


def palette():
    """256x3 array of the exact RGB each RGB332 index looks like on screen."""
    out = np.zeros((256, 3), dtype=np.float32)
    for c in range(256):
        r3, g3, b2 = c >> 5, (c >> 2) & 7, c & 3
        r5 = (r3 << 2) | (r3 >> 1)
        g6 = (g3 << 3) | g3
        out[c] = (r5 * 255 / 31, g6 * 255 / 63, BLUE5[b2] * 255 / 31)
    return out


def linear(rgb):
    c = np.asarray(rgb, np.float32) / 255
    return np.where(c <= 0.04045, c / 12.92, ((np.maximum(c, 0) + 0.055) / 1.055) ** 2.4)


def oklab(lin):
    """Linear RGB (0..1) to OKLab, with color counted a little more than lightness."""
    m1 = np.array([[0.4122, 0.5363, 0.0515], [0.2119, 0.6807, 0.1074], [0.0883, 0.2817, 0.6300]], np.float32)
    m2 = np.array([[0.2105, 0.7936, -0.0041], [1.9780, -2.4286, 0.4506], [0.0259, 0.7828, -0.8087]], np.float32)
    lab = np.cbrt(np.maximum(lin @ m1.T, 0)) @ m2.T
    return lab * np.array([1.0, 1.25, 1.25], np.float32)


PALETTE = palette()
PAL_LIN = linear(PALETTE)
PAL_LAB = oklab(PAL_LIN)


def allowed(avoid):
    ok = np.ones(256, bool)
    ok[list(avoid)] = False
    return ok


def unique_colors(rgb, step):
    """Distinct colors of an image (rounded to step) and each pixel's index into them."""
    q = np.clip(np.round(rgb.reshape(-1, 3).astype(np.float32) / step) * step, 0, 255).astype(np.int64)
    key = (q[:, 0] << 16) | (q[:, 1] << 8) | q[:, 2]
    keys, inverse = np.unique(key, return_inverse=True)
    return np.stack([keys >> 16, (keys >> 8) & 255, keys & 255], 1).astype(np.float32), inverse


def nearest(rgb, avoid=()):
    """Index of the nearest display color for each pixel of an (..., 3) array."""
    colors, inverse = unique_colors(rgb, 1)
    lab = oklab(linear(colors))
    ids = np.nonzero(allowed(avoid))[0]
    best = np.zeros(len(colors), np.uint8)
    for a in range(0, len(colors), 4096):
        d = ((lab[a:a + 4096, None] - PAL_LAB[None, ids]) ** 2).sum(2)
        best[a:a + 4096] = ids[d.argmin(1)]
    return best[inverse].reshape(rgb.shape[:-1])


@functools.lru_cache(1)
def blue_noise(n=32, sigma=1.6):
    """An n x n tile of thresholds with no visible pattern (void and cluster).

    A regular checkerboard shimmers when a 480-pixel panel stretches the
    320-pixel picture; this doesn't.
    """
    f = np.minimum(np.arange(n), n - np.arange(n)).astype(float)
    kernel = np.exp(-(f[:, None] ** 2 + f[None, :] ** 2) / (2 * sigma ** 2))

    def bump(y, x):
        return np.roll(np.roll(kernel, y, 0), x, 1)

    rng = np.random.default_rng(1)
    on = np.zeros((n, n), bool)
    energy = np.zeros((n, n))
    for i in rng.permutation(n * n)[:n * n // 10]:
        on.flat[i] = True
        energy += bump(i // n, i % n)
    while True:  # Spread the first points out evenly.
        a = np.where(on, energy, -np.inf).argmax()
        on.flat[a] = False
        energy -= bump(a // n, a % n)
        b = np.where(on, np.inf, energy).argmin()
        on.flat[b] = True
        energy += bump(b // n, b % n)
        if a == b:
            break
    rank = np.zeros((n, n))
    count = int(on.sum())
    o, e = on.copy(), energy.copy()
    for r in range(count - 1, -1, -1):
        a = np.where(o, e, -np.inf).argmax()
        o.flat[a] = False
        e -= bump(a // n, a % n)
        rank.flat[a] = r
    for r in range(count, n * n):
        b = np.where(on, np.inf, energy).argmin()
        on.flat[b] = True
        energy += bump(b // n, b % n)
        rank.flat[b] = r
    return (rank + 0.5) / (n * n)


def dithered(rgb, strength=1.0, avoid=()):
    """Mixes the two display colors that best make each color, preferring pairs
    that look alike so the grain stays fine. Lower strength means flatter color."""
    h, w = rgb.shape[:2]
    colors, inverse = unique_colors(rgb, 3)
    lin = linear(colors)
    lab = oklab(lin)
    ids = np.nonzero(allowed(avoid))[0]
    K = 16
    ii, jj = np.triu_indices(K, 1)
    dark = np.zeros(len(colors), np.uint8)
    light = np.zeros(len(colors), np.uint8)
    ratio = np.zeros(len(colors), np.float32)
    grain = 0.045 / max(strength, 1e-3) ** 2
    for a in range(0, len(colors), 1024):
        L, T = lab[a:a + 1024], lin[a:a + 1024]
        d = ((L[:, None] - PAL_LAB[None, ids]) ** 2).sum(2)
        near = ids[np.argsort(d, 1)[:, :K]]
        i, j = near[:, ii], near[:, jj]
        ci, cj = PAL_LIN[i], PAL_LIN[j]
        span = cj - ci
        t = ((T[:, None] - ci) * span).sum(2) / np.maximum((span ** 2).sum(2), 1e-9)
        t = np.clip(np.round(t * 16) / 16, 0, 1)
        err = ((oklab(ci + span * t[..., None]) - L[:, None]) ** 2).sum(2)
        gap = ((PAL_LAB[i] - PAL_LAB[j]) ** 2).sum(2)
        pick = (err + grain * gap * 4 * t * (1 - t)).argmin(1)
        r = np.arange(len(pick))
        dark[a:a + 1024], light[a:a + 1024], ratio[a:a + 1024] = i[r, pick], j[r, pick], t[r, pick]
    # Always put the lighter color on the same side of the threshold.
    swap = PAL_LAB[dark, 0] > PAL_LAB[light, 0]
    dark[swap], light[swap], ratio[swap] = light[swap], dark[swap], 1 - ratio[swap]
    noise = blue_noise()
    tile = np.tile(noise, (h // 32 + 1, w // 32 + 1))[:h, :w]
    inverse = inverse.reshape(h, w)
    return np.where(tile < ratio[inverse], light[inverse], dark[inverse]).astype(np.uint8)


def to_rgb(index):
    return PALETTE[index].round().astype(np.uint8)
