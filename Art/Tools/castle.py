"""Makes the castle's textures and Unreal meshes from what castle.mjs wrote, and the table of lights and plants the game reads.
Usage: python castle.py <folder castle.mjs wrote to> Art/Castle Source/Eidolon/EidolonCastleData.inl   (needs the bpy module)"""
import sys, os, json
import numpy as np
from concurrent.futures import ProcessPoolExecutor

SRC, OUT, TABLE = [os.path.abspath(a) for a in sys.argv[1:4]]
KINDS = ['Stuff', 'Gold', 'Iron', 'Timber', 'Leaf', 'Rock', 'Marble', 'Cloth']
SAME = {'plug': 'slab', 'plugrug': 'carpet', 'gap': 'hedge'}
BELOW = np.array([200., -60., 0.])  # the undercroft is a place of its own, reached by travelling


# ------------------------------------------------------------ textures
def cloud(n, beta, seed, low=1):
    """Tiling noise, 0 to 1 or so."""
    r = np.random.default_rng(seed); f = np.fft.fftfreq(n) * n; k = np.hypot(*np.meshgrid(f, f)); k[0, 0] = 1
    a = np.fft.ifft2(np.fft.fft2(r.standard_normal((n, n))) * np.where(k < low, 0, k ** -beta)).real
    a -= a.mean(); return np.clip(.5 + a / a.std() * .18, 0, 1)


def soft(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)


def warp(n, seed, amount): return (cloud(n, 1.6, seed) - .5) * amount, (cloud(n, 1.6, seed + 1) - .5) * amount


def courses(n, rows, cols, seed, gap, ragged, uneven=.25, round_=.02):
    """Laid stones: how far inside a stone each point is (0 at the joint, 1 on its face), and three random numbers for each stone."""
    r = np.random.default_rng(seed); y, x = np.mgrid[0:n, 0:n] / n; dx, dy = warp(n, seed, ragged); x = (x + dx) % 1; y = (y + dy) % 1
    row = np.minimum((y * rows).astype(int), rows - 1); fy = y * rows - row
    edge = np.sort((np.arange(cols) + .5 + (r.random((rows, cols)) - .5) * uneven * 2) / cols, 1) + (np.arange(rows)[:, None] % 2) * .5 / cols
    inside = np.zeros((n, n)); who = np.zeros((n, n), int)
    for j in range(rows):
        m = row == j; e = np.sort(edge[j] % 1); xs = x[m]; i = np.searchsorted(e, xs); a = np.where(i == 0, e[-1] - 1, e[i - 1]); b = np.where(i == cols, e[0] + 1, e[i % cols])
        inside[m] = np.minimum(np.minimum(xs - a, b - xs), np.minimum(fy[m], 1 - fy[m]) / rows); who[m] = j * cols + i % cols
    t = r.random((rows * cols, 3))
    return soft(gap, gap + round_, inside), t[who]


def surface(name, colour, height, rough, metal=None, depth=6.):
    """Colour is linear. Writes the colour, a normal map with Unreal's green, and occlusion, roughness and metal in one."""
    from PIL import Image
    n = height.shape[0]; h = height * depth * n / 1024
    gx = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) / 2; gy = (np.roll(h, -1, 0) - np.roll(h, 1, 0)) / 2
    l = np.sqrt(gx * gx + gy * gy + 1); normal = np.stack([-gx / l, -gy / l, 1 / l], 2) * .5 + .5
    def blur(a, k): f = np.fft.fftfreq(n) * n; g = np.exp(-(f[None] ** 2 + f[:, None] ** 2) / (2 * k * k)); return np.fft.ifft2(np.fft.fft2(a) * g).real
    ao = np.clip(1 - (blur(height, 14) - height) * 1.6, .35, 1)
    c = np.clip(colour * ao[..., None] ** .7, 0, 1); c = np.where(c < .0031308, c * 12.92, 1.055 * np.maximum(c, 1e-6) ** (1 / 2.4) - .055)
    def save(a, end, q): Image.fromarray((np.clip(a, 0, 1) * 255 + .5).astype('uint8')).save(os.path.join(OUT, name + end + '.jpg'), quality=q, subsampling=0 if end == 'Normal' else 2)
    save(c, 'Colour', 84); save(normal, 'Normal', 82); save(np.stack([ao, rough, np.zeros_like(rough) if metal is None else metal], 2), 'Surface', 74)


def rgb(*c): c = np.array(c) / 255; return np.where(c < .04045, c / 12.92, ((c + .055) / 1.055) ** 2.4)


def masonry(name, base, rows, cols, seed, n=2048, gap=.004, ragged=.012, spread=.32, damp=0., depth=9., uneven=.25, round_=.02, joint=.35, polish=0.):
    inside, t = courses(n, rows, cols, seed, gap, ragged, uneven, round_); big, mid, small = cloud(n, 1.5, seed + 5), cloud(n, 1.1, seed + 6), cloud(n, .55, seed + 7)
    pits = soft(.70, .82, cloud(n, .9, seed + 8, 20))
    h = inside * (.62 + .26 * t[..., 0]) + (mid - .5) * .28 * inside + (small - .5) * .1 - pits * .16 * inside
    v = (1 - spread / 2 + spread * t[..., 1]) * (.72 + .56 * mid) * (.88 + .24 * small) * (1 - .3 * pits)
    c = rgb(*base) * v[..., None]; hue = (t[..., 2] - .5)[..., None] * np.array([.2, .02, -.2]); c = c * (1 + hue)
    lichen = soft(.6, .78, big) * soft(.4, .7, mid); c = c * (1 - .35 * lichen[..., None]) + rgb(104, 104, 74) * (.22 * lichen)[..., None]
    c = c * (joint + (1 - joint) * inside)[..., None]; rough = np.clip(.86 - .1 * t[..., 0] + .12 * (small - .5) - polish * inside, .2, 1)
    if damp:
        y = np.mgrid[0:n, 0:n][0] / n; f = np.fft.fft2(np.random.default_rng(seed + 9).standard_normal((n, n))); fx = np.abs(np.fft.fftfreq(n) * n)
        runs = np.fft.ifft2(f * np.exp(-(fx[None] / 60) ** 2) * np.exp(-(fx[:, None] / 3) ** 2)).real; runs = soft(.2, 1.6, runs / runs.std()); wet = np.clip(runs * .8 + soft(.52, .72, big), 0, 1) * damp
        c = c * (1 - .62 * wet[..., None]) + rgb(58, 62, 30) * (.2 * wet)[..., None]; rust = soft(.68, .8, cloud(n, 1.4, seed + 11)) * damp; c = c * (1 - .4 * rust[..., None]) + rgb(96, 50, 26) * (.3 * rust)[..., None]; rough = rough * (1 - .55 * wet)
    surface(name, c, h, rough, depth=depth)


def boards(name, base, count, seed, n=1024, neutral=False):
    r = np.random.default_rng(seed); y, x = np.mgrid[0:n, 0:n] / n; k = (x * count).astype(int) % count; f = x * count - k; t = r.random((count, 3))[k]
    grain = np.fft.ifft2(np.fft.fft2(r.standard_normal((n, n))) * np.exp(-(np.fft.fftfreq(n)[:, None] * n / 5) ** 2) * (1 + np.abs(np.fft.fftfreq(n)[None] * n)) ** -.45).real; grain = np.clip(.5 + grain / grain.std() * .2, 0, 1)
    seam = soft(.0, .05, np.minimum(f, 1 - f)) if count > 1 else np.ones((n, n)); mid = cloud(n, 1.3, seed + 3)
    v = (.75 + .5 * t[..., 1]) * (.6 + .8 * grain) * (.8 + .4 * mid) * (.25 + .75 * seam); c = (np.ones(3) * .5 if neutral else rgb(*base)) * v[..., None]
    surface(name, c, seam * .7 + grain * .28 + t[..., 0] * .1, np.clip(.72 - .2 * grain + .2 * (1 - seam), 0, 1), depth=7)


def drawn(name, paint, seed, thread, n=1024, rough=.92):
    """A pattern painted on cloth or paper, then woven."""
    from PIL import Image, ImageDraw
    im = Image.new('RGB', (n * 2, n * 2)); paint(ImageDraw.Draw(im), n * 2); a = rgb(*np.moveaxis(np.asarray(im.resize((n, n), Image.LANCZOS)).astype(float), 2, 0)); a = np.moveaxis(a, 0, 2) if a.shape[0] == 3 else a
    y, x = np.mgrid[0:n, 0:n]; weave = (np.sin(x * np.pi * thread / n * 2) * np.sin(y * np.pi * thread / n * 2)) * .5 + .5; wear, small = cloud(n, 1.5, seed), cloud(n, .6, seed + 1); raised = a.mean(2)
    surface(name, a * ((.72 + .56 * wear) * (.82 + .3 * weave) * (.85 + .3 * small))[..., None], weave * .3 + small * .15 + raised / (raised.max() + 1e-6) * .35, np.clip(rough - .1 * small, 0, 1), depth=3.2)


def flower(d, x, y, r, line, fill, w):
    for k in range(8):
        a = k * np.pi / 4; p = [(x + np.cos(a + s) * r * q, y + np.sin(a + s) * r * q) for s, q in ((0, .25), (-.28, .7), (0, 1), (.28, .7))]; d.polygon(p, fill=fill, outline=line)
    d.ellipse([x - r * .25, y - r * .25, x + r * .25, y + r * .25], fill=line)


def carpet(d, s):
    a, b, dark = (112, 24, 32), (176, 134, 62), (66, 12, 20); d.rectangle([0, 0, s, s], fill=a)
    for x0, w, c in ((.0, .035, b), (.045, .012, dark), (.07, .055, dark), (.137, .012, b)):
        for u in (x0, 1 - x0 - w): d.rectangle([u * s, 0, (u + w) * s, s], fill=c)
    for k in range(12):
        for u in (.0975, .9025): flower(d, u * s, (k + .5) * s / 12, s * .022, b, a, 2)
    for oy in (0, .5, 1):
        for q, c in ((.2, b), (.185, dark), (.12, b), (.108, a)): d.polygon([(s * .5, (oy - q) * s), (s * (.5 + q * 1.15), oy * s), (s * .5, (oy + q) * s), (s * (.5 - q * 1.15), oy * s)], fill=c)
        flower(d, s * .5, oy * s, s * .075, b, dark, 3)
    for oy in (.25, .75):
        for u in (.26, .74): flower(d, u * s, oy * s, s * .05, b, dark, 3)


def rug(a, b, c):
    def paint(d, s):
        d.rectangle([0, 0, s, s], fill=b)
        for q, k in ((.02, a), (.06, b), (.07, c), (.15, b), (.16, a)): d.rectangle([q * s, q * s, (1 - q) * s, (1 - q) * s], fill=k)
        for k in range(14):
            u = .11 + .78 * k / 13
            for p in ((u, .11), (u, .89), (.11, u), (.89, u)): flower(d, p[0] * s, p[1] * s, s * .024, b, a, 2)
        for i in range(5):
            for j in range(5):
                if abs(i - 2) + abs(j - 2) > 2: flower(d, (.24 + .13 * i) * s, (.24 + .13 * j) * s, s * .035, b, c, 2)
        for q, k in ((.25, b), (.238, c), (.17, b), (.16, a)): d.polygon([(s * (.5 + np.cos(t) * q * (1 + .16 * np.cos(8 * t))), s * (.5 + np.sin(t) * q * (1 + .16 * np.cos(8 * t)))) for t in np.linspace(0, 6.283, 160)], fill=k)
        flower(d, s * .5, s * .5, s * .12, b, c, 4)
    return paint


def paper(d, s):
    a, b, e = (221, 214, 200), (196, 184, 160), (207, 197, 178); d.rectangle([0, 0, s, s], fill=a)
    for x, y in ((.25, .25), (.75, .75), (.25, 1.25), (.75, -.25)):
        for q, c in ((1, b), (.88, a), (.76, e)): d.polygon([(s * (x + .17 * q * np.sin(t) * (1 - .35 * np.cos(t))), s * (y - .23 * q * np.cos(t))) for t in np.linspace(0, 6.283, 80)], fill=c)
        flower(d, x * s, (y + .02) * s, s * .085, b, a, 2)
        for k in (-1, 1): d.arc([(x + k * .13 - .12) * s, (y + .12) * s, (x + k * .13 + .12) * s, (y + .36) * s], 200 if k > 0 else 270, 270 if k > 0 else 340, fill=b, width=s // 90)


def green(name, base, seed, leafy, n=1024, neutral=False):
    r = np.random.default_rng(seed); h = np.zeros((n, n)); v = np.ones((n, n)) * .35; yy, xx = np.mgrid[-24:25, -24:25]
    for i in range(5200 if leafy else 9000):
        cx, cy, a, z = r.integers(n), r.integers(n), r.random() * 6.283, i / (5200 if leafy else 9000); u, w = xx * np.cos(a) + yy * np.sin(a), yy * np.cos(a) - xx * np.sin(a)
        m = (u / (15 if leafy else 13)) ** 2 + (w / (7.5 if leafy else 1.7)) ** 2; on = m < 1; X, Y = (cx + xx) % n, (cy + yy) % n; X, Y = X[on], Y[on]
        h[Y, X] = z * .8 + (1 - m[on]) * .25 - np.abs(w[on]) * .008 * (np.abs(w[on]) < 1.2); v[Y, X] = (.4 + .6 * z) * (.75 + .5 * r.random()) * (1 - .15 * (np.abs(w[on]) < .9))
    big = cloud(n, 1.6, seed + 1); v = v * (.8 + .4 * big); c = (np.ones(3) * .62 if neutral else rgb(*base)) * v[..., None] * 1.25; surface(name, c * (1 + (big - .5)[..., None] * np.array([.35, .05, -.3])), h, np.clip(.8 - .15 * v, 0, 1), depth=9 if leafy else 5)


def plain(name, seed, bump, rough, metal=0., mottling=.5, n=512, beta=1.2):
    a, b = cloud(n, beta, seed), cloud(n, .7, seed + 1); surface(name, np.ones((n, n, 3)) * (.5 * (1 - mottling / 2 + mottling * a) * (.85 + .3 * b))[..., None], a * .7 + b * .3, np.clip(rough + (b - .5) * .35 + (a - .5) * .25, .08, 1), np.ones((n, n)) * metal, depth=bump)


def muck(n=1024):
    a, b, c = cloud(n, 1.7, 90, 2), cloud(n, 1.2, 91), cloud(n, 1.9, 92, 2); foam = soft(.62, .7, c) * soft(.4, .62, b)
    col = rgb(40, 44, 14) * (.5 + a)[..., None] * (1 - foam[..., None]) + rgb(128, 134, 62) * foam[..., None]; surface('Muck', col, a * .5 + foam * .25 + b * .08, .12 + foam * .5, depth=5)


def weather(name, n=1024):
    """What years do to all of it, laid over the stones at a far larger scale so that they never look repeated: patches, runs of damp, and specks."""
    from PIL import Image
    r = np.random.default_rng(95); f = np.fft.fftfreq(n) * n; x, y = np.meshgrid(f, f)
    runs = np.fft.ifft2(np.fft.fft2(r.standard_normal((n, n))) * np.exp(-(y / 5) ** 2) * np.maximum(1, np.abs(x)) ** -.55 * (np.abs(x) > 3)).real; runs = soft(.9, 2.6, runs / runs.std())
    patches = cloud(n, 1.7, 96, 2) * .75 + cloud(n, 1.1, 97, 8) * .25
    Image.fromarray((np.clip(np.stack([(patches - .5) * 1.35 + .5, runs, cloud(n, .7, 98, 30)], 2), 0, 1) * 255 + .5).astype('uint8')).save(os.path.join(OUT, name + '.jpg'), quality=88, subsampling=0)


TEXTURES = [
    (weather, ('Weather',), {}),
    (masonry, ('Wall', (150, 141, 126), 10, 4, 1), {}), (masonry, ('Slab', (158, 148, 132), 5, 5, 2), dict(gap=.0016, ragged=.003, spread=.2, depth=5., uneven=.06, round_=.006, polish=.32)),
    (masonry, ('Cobble', (136, 126, 110), 14, 12, 3), dict(ragged=.02, gap=.003, round_=.026, depth=11., uneven=.35)), (masonry, ('Dark', (92, 88, 82), 10, 4, 4), dict(damp=.45)),
    (masonry, ('Grime', (112, 107, 92), 9, 4, 5), dict(damp=.95, depth=10.)), (masonry, ('Filth', (98, 90, 74), 9, 8, 6), dict(damp=.9, depth=9., ragged=.018, uneven=.3)),
    (masonry, ('Roof', (74, 78, 96), 14, 9, 7), dict(gap=.0012, ragged=.004, spread=.6, depth=7., uneven=.1, round_=.008, joint=.2)),
    (boards, ('Wood', (112, 74, 44), 7, 8), {}), (boards, ('Timber', None, 1, 9), dict(neutral=True)),
    (drawn, ('Carpet', carpet, 10, 170), {}), (drawn, ('Paper', paper, 11, 90), dict(rough=.8)), (drawn, ('Rugred', rug((112, 26, 34), (196, 154, 76), (60, 20, 32)), 12, 200), {}),
    (drawn, ('Rugblue', rug((36, 64, 106), (216, 204, 170), (122, 36, 48)), 13, 200), {}), (drawn, ('Ruggreen', rug((44, 74, 56), (200, 168, 96), (106, 42, 36)), 14, 200), {}),
    (green, ('Hedge', (62, 98, 44), 15, True), {}), (green, ('Leaf', None, 16, True), dict(neutral=True)), (green, ('Lawn', (100, 140, 62), 17, False), {}), (green, ('Ground', None, 18, False), dict(neutral=True)),
    (masonry, ('Gravel', (190, 174, 144), 40, 40, 19), dict(n=1024, ragged=.02, gap=.001, round_=.009, depth=7., uneven=.45, spread=.6)), (muck, (), {}),
    (plain, ('Stuff', 30, 2., .8), {}), (plain, ('Gold', 32, 2., .34, 1.), dict(mottling=.35)), (plain, ('Iron', 34, 4., .55, .85), dict(mottling=.6)), (plain, ('Rock', 36, 12., .88), dict(mottling=.7, beta=1.0)), (plain, ('Marble', 38, 1.5, .4), dict(mottling=.3, beta=1.7)), (plain, ('Cloth', 40, 3., .95), dict(mottling=.35, beta=.8)),
]


def make(i): f, a, k = TEXTURES[i]; f(*a, **k)


def painted(i):
    """Whether painted.py makes this one from a painting instead."""
    from painted import PAINTED
    f, a, _ = TEXTURES[i]; return (a[0] if a else 'Muck') in PAINTED


# ------------------------------------------------------------ geometry
def to_unreal(p): return np.stack([-p[..., 2], p[..., 0], p[..., 1]], -1) * 100


def load(name):
    d = json.load(open(os.path.join(SRC, name + '.json'))); tris, plants = {}, {}
    raw = np.memmap(os.path.join(SRC, name + '.bin'), 'f4', 'r')
    for q in d['parts']:
        of = lambda key, *shape: np.array(raw[q[key][0]:q[key][0] + q[key][1]]).reshape(shape) if q.get(key) else None
        P, N, U, C = of('pos', -1, 3, 3), of('nor', -1, 3, 3), of('uv', -1, 3, 2), of('col', -1, 3, 3)
        wrong = (np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0]) * N.mean(1)).sum(1) < 0  # wound the wrong way, so Unreal would show only its back
        for a in (P, N, U, C): a[wrong] = a[wrong][:, ::-1]
        k = of('kind', -1, 3)
        def split():
            for i, one in enumerate(KINDS):
                m = k[:, 0].astype(int) == i
                if m.any(): yield one, (P[m], N[m], U[m], C[m])
        if q['name'] == 'plant':
            key = (len(P), round(float(np.abs(P).sum()), 1), round(float(C.sum()), 1)); plants.setdefault(key, [dict(split()), []])[1].append(of('inst', -1, 4, 4)); continue
        if q['name'] == 'props':
            for one, a in split(): tris.setdefault(('Props', one), []).append(a)
            continue
        # The models say for themselves whether they stand with the walls (w_) or with the props (p_).
        part, _, own = q['name'].partition('_') if q['name'][1:2] == '_' else ('', '', q['name'])
        slot = SAME.get(own, own).capitalize()
        if slot == 'Ground': U = P[..., [0, 2]] / 3.
        tris.setdefault(({'p': 'Props', 'w': 'Walls'}.get(part, 'Props' if slot == 'Glow' else 'Walls'), slot), []).append((P, N, U, C))
    return {k: [np.concatenate([a[i] for a in v]) for i in range(4)] for k, v in tris.items()}, plants, d


def things(P):
    """Which thing each triangle belongs to: what is joined corner to corner goes together."""
    flat = np.unique(np.round(P.reshape(-1, 3), 3), axis=0, return_inverse=True)[1].reshape(-1, 3)
    who = np.arange(flat.max() + 1)
    while True:  # every corner takes the lowest number it can reach
        least = who[flat].min(1); new = who.copy()
        for c in range(3): np.minimum.at(new, who[flat[:, c]], least)
        while (new[new] != new).any(): new = new[new]
        if (new == who).all(): return who[flat[:, 0]]
        who = new


def pieces(slots, most, wide):
    """Cut a part of the castle into compact pieces, so that Unreal need only draw the ones in sight and in reach of a light. Nothing is cut in two unless it is itself wider than a piece."""
    P = np.concatenate([slots[s][0] for s in slots]); centre = P.mean(1)
    thing = np.concatenate([things(slots[s][0]) + i * 10 ** 7 for i, s in enumerate(slots)]); _, thing = np.unique(thing, return_inverse=True)
    low = np.full((thing.max() + 1, 3), 1e9); high = -low; np.minimum.at(low, thing, P.min(1)); np.maximum.at(high, thing, P.max(1))
    small = (high - low).max(1) < wide * .6; centre = np.where(small[thing][:, None], ((low + high) / 2)[thing], centre)
    def cut(who):
        size = np.ptp(centre[who], 0); size[1] *= .7  # sooner across than up
        if (len(who) <= most and size.max() <= wide) or len(who) < 1500 or size.max() < wide / 5: return [who]
        axis = int(size.argmax()); at = centre[who, axis]; middle = np.median(at) if len(who) > most else (at.min() + at.max()) / 2
        left = at < middle
        if min(left.sum(), (~left).sum()) < (1200 if size.max() < wide * 2 else 1): return [who]  # crumbs are not worth a piece of their own
        return cut(who[left]) + cut(who[~left])
    ends = np.cumsum([0] + [len(slots[s][0]) for s in slots])
    shares = cut(np.arange(len(P))); assert sum(map(len, shares)) == len(P)
    for who in shares:
        yield {s: [a[who[(who >= ends[i]) & (who < ends[i + 1])] - ends[i]] for a in slots[s]] for i, s in enumerate(slots) if ((who >= ends[i]) & (who < ends[i + 1])).any()}


def quads(*pts):
    P = np.array([[a[0], a[1], a[2]] for a in pts] + [[a[0], a[2], a[3]] for a in pts], 'f4'); n = np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0]); n /= np.linalg.norm(n, axis=1)[:, None]
    return [P, np.repeat(n[:, None], 3, 1).astype('f4'), P[..., [0, 1]] / 5, np.ones_like(P)]


def build():
    import bpy
    bpy.ops.wm.read_factory_settings(use_empty=True); meshes, bounds = {}, []

    def mesh(name, slots):
        P, N, U, C, which = [], [], [], [], []
        for i, s in enumerate(slots):
            a = slots[s]; P.append(a[0]); N.append(a[1]); U.append(a[2]); C.append(a[3]); which.append(np.full(len(a[0]), i))
        P, N, U, C, which = [np.concatenate(a) for a in (P, N, U, C, which)]
        real = np.linalg.norm(np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0]), axis=1) > 1e-7; P, N, U, C, which = P[real], N[real], U[real], C[real], which[real]
        flat = P.reshape(-1, 3); near, inv = np.unique(np.round(flat, 4), axis=0, return_inverse=True); inv = inv.ravel()
        F = inv.reshape(-1, 3); ok = (F[:, 0] != F[:, 1]) & (F[:, 1] != F[:, 2]) & (F[:, 0] != F[:, 2]); F, N, U, C, which = F[ok], N[ok], U[ok], C[ok], which[ok]
        V = np.stack([near[:, 0], -near[:, 2], near[:, 1]], 1); n = len(F)  # Blender's axes: z up, y away
        # Rounded off to about what Unreal keeps anyway, which also lets the files pack far smaller.
        V = np.round(V * 500) / 500; N = np.round(N * 127) / 127; U = np.round(U * 1024) / 1024; C = np.round(C * 512) / 512
        me = bpy.data.meshes.new(name); me.vertices.add(len(V)); me.vertices.foreach_set('co', V.astype('f4').ravel()); me.loops.add(n * 3); me.loops.foreach_set('vertex_index', F.ravel().astype('i4')); me.polygons.add(n); me.polygons.foreach_set('loop_start', np.arange(0, n * 3, 3, dtype='i4')); me.polygons.foreach_set('loop_total', np.full(n, 3, 'i4'))
        for s in slots: me.materials.append(bpy.data.materials.get(s) or bpy.data.materials.new(s))
        me.polygons.foreach_set('material_index', which.astype('i4')); me.update(calc_edges=True)
        me.uv_layers.new(name='UV').data.foreach_set('uv', U.reshape(-1).astype('f4'))
        # The root of the colour is stored, which keeps the dark ones smooth in eight bits; the material squares it.
        col = me.color_attributes.new('Colour', 'FLOAT_COLOR', 'CORNER'); col.data.foreach_set('color', np.concatenate([np.sqrt(np.clip(C, 0, 1)), np.ones((n, 3, 1))], 2).astype('f4').ravel())
        me.polygons.foreach_set('use_smooth', np.ones(n, bool)); nn = np.stack([N[..., 0], -N[..., 2], N[..., 1]], -1).reshape(-1, 3); me.normals_split_custom_set(nn / np.maximum(1e-9, np.linalg.norm(nn, axis=1))[:, None])
        if me.validate(): print('mended', name)
        ob = bpy.data.objects.new(name, me); bpy.context.collection.objects.link(ob); bpy.ops.object.select_all(action='DESELECT'); ob.select_set(True); bpy.context.view_layer.objects.active = ob
        bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, name + '.fbx'), use_selection=True, object_types={'MESH'}, bake_anim=False, mesh_smooth_type='OFF', path_mode='STRIP', use_tspace=False, colors_type='LINEAR')
        used = near[np.unique(F)]; b = to_unreal(used); bounds.append((name, b.min(0), b.max(0))); print(name, n, list(slots), round(os.path.getsize(os.path.join(OUT, name + '.fbx')) / 1e6, 1), 'MB')

    def parts(name, slots):
        for i, one in enumerate(pieces(slots, 45000, 30 if name.endswith('Props') else 45)): mesh('%s%d' % (name, i), one)

    keep, plants, d = load('hollowmoor'); under, _, e = load('undercroft')
    # canal water
    canal = quads([(-38, 1.15, 49), (78, 1.15, 49), (78, 1.15, 25), (-38, 1.15, 25)]); canal[3] = canal[3] * np.array((.012, .045, .05), 'f4'); keep[('Walls', 'Water')] = canal
    regions = [('Garden', lambda z: z > 47), ('Court', lambda z: (z <= 47) & (z > -31)), ('House', lambda z: (z <= -31) & (z > -90)), ('Throne', lambda z: z <= -90)]
    for part in ('Walls', 'Props'):
        for name, where in regions:
            slots = {}
            for (kind, s), a in keep.items():
                if kind != part: continue
                m = where(a[0][:, :, 2].mean(1))
                if m.any(): slots[s] = [x[m] for x in a]
            if slots: parts(name + part, slots)
        slots = {}
        for (kind, s), a in under.items():
            if kind != part or s == 'Ground': continue
            c = a[0].mean(1); m = (c[:, 2] < 37.6) & (np.abs(c[:, 0]) < 62) & (c[:, 1] < 4.6)
            if m.any(): slots[s] = [x[m] for x in a]; slots[s][0] = slots[s][0] + BELOW.astype('f4')
        if part == 'Walls':  # nothing beyond the drains down here
            x = BELOW; cap = [[(a + x[0], y0 + x[1], 36.9), (b + x[0], y0 + x[1], 36.9), (b + x[0], y1 + x[1], 36.9), (a + x[0], y1 + x[1], 36.9)][::-1] for a, b, y0, y1 in ((-4.5, 4.5, -7, 0.5), (-50.5, -43.5, -10, -2.5))]; q = quads(*cap); slots['Grime'] = [np.concatenate([a, b]) for a, b in zip(slots['Grime'], q)]
        parts('Under' + part, slots)
    grown = []
    for i, (key, (slots, inst)) in enumerate(sorted(plants.items())):
        mesh('Plant%d' % i, slots); grown.append((key[0], np.concatenate(inst)))
    table(d, e, bounds, grown)


def table(d, e, bounds, grown):
    f = lambda a: ', '.join(('%.3f' % v).rstrip('0').rstrip('.') + ('f' if '.' in ('%.3f' % v).rstrip('0').rstrip('.') else '.f') for v in a); L = []
    light = lambda p, radius, power, colour: L.append('\t{%s},' % f([*to_unreal(np.array(p, float)), radius, power, *colour]))
    warm, day, blue, sick = (1, .6, .28), (1, .86, .66), (.45, .8, 1), (.75, .9, .35)
    for x, y, z, bare in d['torches']: light((x, y + .35, z), 1050, 3.6, warm)
    for x, y, z, bare in e['torches']:
        if z < 37 and abs(x) < 60: light(np.array((x, y + .35, z)) + BELOW, 1250, 6, warm)
    for o, src in ((np.zeros(3), d), (BELOW, e)):
        for kind, x, y, z, h in src['props']:
            if o[0] and (z > 37 or abs(x) > 60): continue
            if kind == 'chandelier': light((x, y + h + .3, z) + o, 2300, 3.4, (1, .76, .46))
            if kind == 'shrine': light((x, y + 2.9, z) + o, 700, 2.4, blue)
            if kind == 'vat': light((x, y + 3.4, z) + o, 1000, 3.2, sick)
    for p in ((-11, 22, -45), (-11, 22, -61), (11, 22, -45), (11, 22, -61), (47, 23, -53), (47, 23, -44), (47, 23, -62), (-15, 26, -105), (-15, 26, -120), (15, 26, -105), (15, 26, -120)): light(p, 1600, 2.4, day)
    light((40, 11, -110), 2100, 3, day); light(np.array((0, -4, -101.5)) + BELOW, 3200, 6, day)
    text = ['// Written by Art/Tools/castle.py. Centimetres, in Unreal\'s axes.', 'const FCastleMesh CastleMeshes[] = {'] + ['\t{TEXT("%s"), {%s}, {%s}},' % (n, f(a), f(b)) for n, a, b in bounds]
    text += ['};', '', '/** Where it is, how far it reaches, how bright it is, and its colour. */', 'const float CastleLights[][8] = {'] + L + ['};', '', '/** Which plant, where it is, its turn, and its size. */', 'const float CastlePlants[][11] = {']
    B = np.array([[0, 0, -1.], [1, 0, 0], [0, 1, 0]])
    for i, (_, inst) in enumerate(grown):
        for m in inst:
            m = m.T; s = np.linalg.norm(m[:3, :3], axis=0); r = B @ (m[:3, :3] / s) @ B.T; w = np.sqrt(max(0, 1 + np.trace(r))) / 2; q = [(r[2, 1] - r[1, 2]) / (4 * w), (r[0, 2] - r[2, 0]) / (4 * w), (r[1, 0] - r[0, 1]) / (4 * w), w] if w > .02 else [0, 0, 1, 0]
            text.append('\t{%d, %s},' % (i, f([*np.round(to_unreal(m[:3, 3]), 1), *q, *np.round(s[[2, 0, 1]], 2)])))
    open(TABLE, 'w').write('\n'.join(text + ['};', ''])); print(len(L), 'lights', sum(len(g[1]) for g in grown), 'plants', [g[0] for g in grown])


if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True)
    with ProcessPoolExecutor(3) as pool:
        jobs = [] if '--meshes' in sys.argv else [pool.submit(make, i) for i in range(len(TEXTURES)) if not painted(i)]
        if '--textures' not in sys.argv: build()
        for j in jobs: j.result()
