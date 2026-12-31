"""Turns painted pictures of the castle's surfaces into the textures Unreal reads: makes each repeat without a seam, and works out its relief and shine.
Usage: python painted.py <folder with Wall.png, Slab.png ...> Art/Castle     castle.py leaves every surface named in PAINTED alone."""
import sys, os
import numpy as np
from PIL import Image
from concurrent.futures import ProcessPoolExecutor

# name: picture it comes from, size, depth of relief, roughness, metal, how it repeats (xy both ways, y down only, - not at all), and what else to do
PAINTED = {
    'Wall': ('Wall', 2048, 5., .86, 0, 'xy', {'gain': .84}), 'Dark': ('Grime', 2048, 5., .8, 0, 'xy', {'gain': .8, 'grey': .6, 'flip': True}), 'Slab': ('Slab', 2048, 5., .56, 0, 'xy', {'gain': .95}),
    'Cobble': ('Cobble', 2048, 9., .8, 0, 'xy', {'gain': .8, 'grey': .3}), 'Gravel': ('Gravel', 2048, 5., .88, 0, 'xy', {'gain': .8}), 'Grime': ('Grime', 2048, 6., .55, 0, 'xy', {'gain': 1.15}),
    'Filth': ('Filth', 2048, 5., .48, 0, 'xy', {'gain': 1.3}), 'Roof': ('Roof', 2048, 8., .7, 0, 'xy', {'gain': .42, 'grey': .35}), 'Wood': ('Wood', 2048, 3., .6, 0, 'xy', {'gain': 1.7}),
    'Timber': ('Timber', 1024, 5., .72, 0, 'xy', {'neutral': .44}), 'Rock': ('Rock', 1024, 3., .86, 0, 'xy', {'neutral': .48}), 'Iron': ('Iron', 1024, 4., .5, .85, 'xy', {'neutral': .48}),
    'Paper': ('Paper', 2048, 1.6, .74, 0, 'xy', {'neutral': .36, 'contrast': 1.6}), 'Carpet': ('Carpet', 2048, 1.6, .94, 0, 'y', {'gain': .95}), 'Rugred': ('Rugred', 2048, 1.6, .94, 0, '-', {'gain': .95}),
    'Rugblue': ('Rugred', 2048, 1.6, .94, 0, '-', {'dye': (.13, .3, .62)}), 'Ruggreen': ('Rugred', 2048, 1.6, .94, 0, '-', {'dye': (.18, .42, .26)}),
    'Hedge': ('Hedge', 2048, 7., .74, 0, 'xy', {'gain': 1.5}), 'Leaf': ('Hedge', 1024, 7., .74, 0, 'xy', {'neutral': .48}), 'Lawn': ('Lawn', 2048, 3., .88, 0, 'xy', {'gain': .8}),
    'Ground': ('Lawn', 1024, 3.5, .88, 0, 'xy', {'neutral': .34}), 'Muck': ('Muck', 1024, 1.5, .14, 0, 'xy', {}),
}
LUM = np.array([.2126, .7152, .0722])


def linear(c): return np.where(c < .04045, c / 12.92, ((c + .055) / 1.055) ** 2.4)
def screen(c): c = np.clip(c, 0, 1); return np.where(c < .0031308, c * 12.92, 1.055 * np.maximum(c, 1e-6) ** (1 / 2.4) - .055)


def blur(a, k):
    f, g = np.fft.fftfreq(a.shape[0]) * a.shape[0], np.fft.rfftfreq(a.shape[1]) * a.shape[1]; s = np.array(a.shape) / (2 * np.pi * k)
    return np.fft.irfft2(np.fft.rfft2(a) * np.exp(-((f[:, None] / s[0]) ** 2 + (g[None] / s[1]) ** 2) / 2), a.shape)


def wrap(a):
    """Make a picture repeat down its first axis: lay its end over its start where they agree best, and cut between them along the path that shows least."""
    n = len(a); small = np.asarray(Image.fromarray((a * 255).astype('uint8')).resize((512, 512), Image.LANCZOS)).astype(float) / 255; m = 512
    step = np.abs(np.diff(small, axis=0)).mean(); edge = np.abs(small[0] - small[-1]).mean()
    if edge < step * 1.1: return a, 'as painted'

    def path(d):  # the cheapest way across, moving at most one row at a time
        c = d.copy(); w = len(d)
        for i in range(1, c.shape[1]):
            p = c[:, i - 1]; c[:, i] += np.minimum(p, np.minimum(np.r_[np.inf, p[:-1]], np.r_[p[1:], np.inf]))
        j = int(c[:, -1].argmin()); cost = c[j, -1]; way = [j]
        for i in range(c.shape[1] - 2, -1, -1):
            lo = max(0, j - 1); j = lo + int(c[lo:min(w, j + 2), i].argmin()); way.append(j)
        return cost, np.array(way[::-1])
    best = min(((path(((small[:m - t] - small[t:]) ** 2).sum(2) + 1e-4)[0], t) for t in range(int(m * .72), int(m * .95), 2)))
    t = best[1]; T = round(t * n / m); o = n - T; fit = min(range(T - 6, T + 7), key=lambda q: ((a[:o - 6] - a[q:q + o - 6]) ** 2).mean() if q + o - 6 <= n else 9.); T = fit; o = min(o - 6, n - T)
    d = ((a[:o] - a[T:T + o]) ** 2).sum(2); d = (d + np.roll(d, 1, 1) + np.roll(d, -1, 1)) / 3 + 1e-4; way = path(d)[1]
    k = np.clip((np.arange(o)[:, None] - way[None]) / 6 + .5, 0, 1)[..., None]; out = a[:T].copy(); out[:o] = a[T:T + o] * (1 - k) + a[:o] * k
    return out, 'cut to %d%%' % (100 * T / n)


def make(name):
    src, size, depth, rough, metal, ways, do = PAINTED[name]; im = Image.open(os.path.join(SRC, src + '.png')).convert('RGB'); said = []
    if do.get('flip'): im = im.transpose(Image.FLIP_LEFT_RIGHT)
    if ways == '-':  # a whole rug: trim the empty rim
        q = round(im.width * .012); im = im.crop((q, q, im.width - q, im.height - q))
    a = np.asarray(im).astype(float) / 255
    if 'y' in ways: a, s = wrap(a); said.append(s)
    if 'x' in ways: b, s = wrap(a.transpose(1, 0, 2)); a = b.transpose(1, 0, 2); said.append(s)
    a = np.asarray(Image.fromarray((a * 255 + .5).astype('uint8')).resize((size, size), Image.LANCZOS)).astype(float) / 255; c = linear(a); n = size
    if name == 'Carpet': c = np.roll(c, n // 2, 1)  # the runners are laid from half way across
    if ways == 'xy':  # even out large patches, which would show as a pattern when it repeats
        L = c @ LUM; big = blur(L, n / 9); c = c * ((big.mean() / big) ** (.35 if name == 'Muck' else .7))[..., None]
    L = c @ LUM
    if 'dye' in do:
        red = np.clip((c[..., 0] - 2.2 * c[..., 1]) / (c[..., 0] + 1e-4) / .55, 0, 1)[..., None]; c = c * (1 - red) + red * (c[..., :1] * np.array(do['dye']))
    if 'grey' in do: c = c + (L[..., None] - c) * do['grey']
    if 'neutral' in do:
        v = L / L.mean(); v = np.clip(v, 0, 3) ** do.get('contrast', 1); c = np.repeat((v / v.mean() * do['neutral'])[..., None], 3, 2)
    c = c * do.get('gain', 1.)
    # Relief: painted light and dark at three sizes stands in for high and low.
    g = np.sqrt(np.clip(L, 0, 1)); fine, mid, wide = blur(g, n / 1400), blur(g, n / 260), blur(g, n / 40)
    h = (fine - mid) * .5 + (mid - wide) * 1.; h = np.clip(h / (3 * h.std()), -1, 1) * .16; hh = h * depth * 9 * n / 2048
    gx = (np.roll(hh, -1, 1) - np.roll(hh, 1, 1)) / 2; gy = (np.roll(hh, -1, 0) - np.roll(hh, 1, 0)) / 2; l = np.sqrt(gx * gx + gy * gy + 1); normal = np.stack([-gx / l, -gy / l, 1 / l], 2) * .5 + .5
    ao = np.clip(1 + h * 3., .5, 1); r = np.clip(rough - h * 1.0, .08, 1)
    if name == 'Muck': r = np.clip(.12 + 2.2 * np.clip(L - .05, 0, 1), 0, .8)

    def save(p, end, q): Image.fromarray((np.clip(p, 0, 1) * 255 + .5).astype('uint8')).save(os.path.join(OUT, name + end + '.jpg'), quality=q, subsampling=0 if end == 'Normal' else 2)
    save(screen(c), 'Colour', 86); save(normal, 'Normal', 84); save(np.stack([ao, r, np.full_like(r, metal)], 2), 'Surface', 76)
    return name, said, 'brightness %.3f' % (np.clip(c, 0, 1) @ LUM).mean(), 'tilt %.2f' % l.mean()


if __name__ == '__main__':
    SRC, OUT = [os.path.abspath(a) for a in sys.argv[1:3]]
    with ProcessPoolExecutor(4) as pool:
        for r in pool.map(make, sys.argv[3:] or PAINTED): print(*r)
