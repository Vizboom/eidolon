"""Makes the three dogs from nothing: shape, skeleton, skin weights and pictures, and the .inl that tells the game where their joints are.
Usage: python hound.py <repository folder> [Hound Terrier Mastiff]     (needs the bpy module and Pillow)
Writes Art/<Name>/ and Source/Eidolon/Core/<Name>.inl. How they move is in Core/EidolonHound.cpp.
Coordinates are the game's: metres, x to the dog's left, y up, z ahead. The mouth is modelled ajar, and the game closes it."""
import sys, os, math
import bpy
import numpy as np
from mathutils import Matrix, Vector
from PIL import Image

ROOT = os.path.abspath(sys.argv[1])
SIZE = 1024
# In the order of Eidolon::EHoundBone.
MIDDLE = ('Hips', 'Loin', 'Ribs', 'Neck', 'Head', 'Jaw', 'LeftEar', 'RightEar', 'Tail1', 'Tail2', 'Tail3', 'Tail4')
LEG = ('Blade', 'Arm', 'Forearm', 'Pastern', 'ForePaw', 'Thigh', 'Shin', 'Hock', 'HindPaw')
BONES = MIDDLE + tuple('Left' + b for b in LEG) + tuple('Right' + b for b in LEG)
PARENT = {'Loin': 'Hips', 'Ribs': 'Loin', 'Neck': 'Ribs', 'Head': 'Neck', 'Jaw': 'Head', 'LeftEar': 'Head', 'RightEar': 'Head',
          'Tail1': 'Hips', 'Tail2': 'Tail1', 'Tail3': 'Tail2', 'Tail4': 'Tail3'}
for side in ('Left', 'Right'):
    for child, parent in zip(LEG, ('Ribs', 'Blade', 'Arm', 'Forearm', 'Pastern', 'Hips', 'Thigh', 'Shin', 'Hock')):
        PARENT[side + child] = parent if parent in ('Ribs', 'Hips') else side + parent

# size: of everything; leg: how long the legs are for that; girth: of the trunk; limb: how thick the legs are; head: its size; muzzle, broad: its length and breadth;
# ear: hanging, folded; tail: its length; coat, saddle, pale, mask: linear colours; patch: how much of the coat is saddle
KINDS = {
    'Hound': dict(size=1., leg=1., girth=1., limb=1., head=1., muzzle=1., broad=1., ear='hang', tail=1., jowl=.5,
                  coat=(.36, .17, .065), saddle=(.055, .035, .025), pale=(.62, .47, .31), mask=(.10, .055, .035), patch=.5, collar=(.27, .02, .025)),
    'Terrier': dict(size=.62, leg=.86, girth=1.0, limb=1.12, head=1.22, muzzle=.92, broad=.95, ear='fold', tail=.62, jowl=.2,
                    coat=(.66, .58, .45), saddle=(.19, .085, .035), pale=(.74, .68, .58), mask=(.24, .11, .045), patch=.42, collar=(.27, .02, .025)),
    'Mastiff': dict(size=1.16, leg=.96, girth=1.27, limb=1.4, head=1.2, muzzle=.72, broad=1.42, ear='hang', flap=.72, tail=.9, jowl=1.3,
                    coat=(.25, .165, .095), saddle=(.11, .075, .05), pale=(.36, .26, .17), mask=(.022, .017, .015), patch=.3, collar=(.05, .035, .025)),
}


def v(*p): return np.array(p, dtype=float)


def layout(k):
    """Where every joint is."""
    leg = k['leg']; drop = (1 - leg) * .50  # shorter legs bring the trunk down
    def up(x, y, z): return v(x, y - drop, z)
    def low(x, y, z): return v(x, y * (1 - drop / .58), z)
    at = {'Hips': up(0, .600, -.300), 'Loin': up(0, .612, -.130), 'Ribs': up(0, .598, .060), 'Neck': up(0, .655, .245)}
    h = k['head']; at['Head'] = up(0, .842, .405)
    def skull(x, y, z): return at['Head'] + v(x, y, z) * h
    at['Jaw'] = skull(0, -.052, .052)
    at['LeftEar'] = skull(.050, .052, .035)
    root, tip = up(0, .628, -.405), v(0, -.20, -.36) * k['tail']
    for i in range(4): at['Tail%d' % (i + 1)] = root + tip * (i / 4) + v(0, -.035 * math.sin(i / 4 * math.pi), 0)
    at['TailTip'] = root + tip
    wide = .5 + .5 * k['girth']
    for name, p in (('Blade', up(.050, .655, .165)), ('Arm', up(.082, .470, .262)), ('Forearm', low(.088, .352, .142)), ('Pastern', low(.086, .118, .168)), ('ForePaw', v(.086, .030, .200)),
                    ('Thigh', up(.072, .565, -.305)), ('Shin', low(.100, .352, -.205)), ('Hock', low(.090, .168, -.412)), ('HindPaw', v(.090, .030, -.352))):
        at['Left' + name] = p * v(wide, 1, 1)
    for n in LEG + ('Ear',): at['Right' + n] = at['Left' + n] * v(-1, 1, 1)
    at['Nose'] = skull(0, -.022, .09 + .185 * k['muzzle']); at['Chin'] = skull(0, -.112, .055 + .155 * k['muzzle'])
    return {n: p * k['size'] for n, p in at.items()}, skull, up


# ------------------------------------------------------------ shape
class Lump:
    """A rounded cone from a to b, or an egg about c. Belongs to one bone."""
    def __init__(self, bone, a, b=None, ra=0, rb=None, egg=None, turn=0., k=None): self.k = k; self.bone, self.a, self.b, self.ra, self.rb, self.egg, self.turn = bone, v(*a), None if b is None else v(*b), ra, ra if rb is None else rb, None if egg is None else v(*egg), turn

    def far(self, p):
        q = p - self.a
        if self.egg is not None:
            c, s = math.cos(self.turn), math.sin(self.turn)  # nose up by turn
            q = np.stack([q[..., 0], q[..., 1] * c - q[..., 2] * s, q[..., 1] * s + q[..., 2] * c], -1)
            e = self.egg; n = np.linalg.norm(q / e, axis=-1); m = np.linalg.norm(q / (e * e), axis=-1); return n * (n - 1) / np.maximum(m, 1e-6)
        d = self.b - self.a; t = np.clip(q @ d / (d @ d), 0, 1); return np.linalg.norm(q - t[..., None] * d, axis=-1) - (self.ra + (self.rb - self.ra) * t)


def blend(parts, p, k):
    """How far p is from some lumps melted together, k deep unless a lump says otherwise."""
    out = parts[0].far(p)
    for one in parts[1:]:
        d = one.far(p); K = one.k or k; h = np.maximum(K - np.abs(out - d), 0) / K; out = np.minimum(out, d) - h * h * K / 4
    return out


def lumps(k, at, skull, up):
    """What each part is made of, in metres."""
    s, g, t, h, b = k['size'], k['girth'], k['limb'], k['head'] * k['size'], k['broad']; U = lambda *p: up(*p) * s; K = lambda *p: skull(*p) * s
    body = [
        Lump('Ribs', U(0, .540, .115), egg=v(.106 * g, .163 * (.4 + .6 * g), .190) * s, turn=.10), Lump('Ribs', U(0, .500, .235), egg=v(.080 * g, .095 * g, .085) * s),
        Lump('Ribs', U(0, .625, .120), egg=v(.068 * g, .060, .170) * s), Lump('Loin', U(0, .565, -.095), egg=v(.088 * g, .098 * g, .170) * s, turn=-.10),
        Lump('Hips', U(0, .575, -.290), egg=v(.090 * g, .088 * g, .130) * s), Lump('Hips', U(0, .582, -.372), egg=v(.050 * g, .046, .055) * s),
        Lump('Loin', U(0, .622, .03), U(0, .612, -.25), .046 * s * g, .046 * s * g),
        Lump('Neck', U(0, .615, .225), at['Head'] * .65 + U(0, .655, .245) * .35, .086 * g * s, .066 * s * (.4 + .6 * g) * k['head']), Lump('Neck', U(0, .655, .285), at['Head'] + K(0, -.02, .0) - K(0, 0, 0), .070 * g * s, .058 * h),
        # skull, brow, cheeks and muzzle
        Lump('Head', K(0, .018, .045), egg=v(.061 * (.6 + .4 * b), .057, .080) * h), Lump('Head', K(0, .024, .098), egg=v(.046 * (.5 + .5 * b), .034, .036) * h),
        Lump('Head', K(0, .002, .105), at['Nose'] + v(0, .002, -.028) * h, .043 * h * (.6 + .4 * b), .0265 * h * (.35 + .65 * b)),
        Lump('Head', at['Nose'] + v(0, .004, -.006) * h, egg=v(.018 * (.5 + .5 * b), .015, .013) * h)]
    for x in (-1, 1):
        S = 'Left' if x > 0 else 'Right'; J = lambda n: at[S + n]; m = lambda p: np.asarray(p) * v(x, 1, 1)
        body += [Lump('Head', m(K(.036 * (.5 + .5 * b), -.012, .060)), egg=v(.028, .034, .044) * h),
                 Lump('Head', m(K(.030 * (.5 + .5 * b), .036, .088)), egg=v(.018, .011, .022) * h, k=.014 * h),
                 Lump('Head', m(K(.018 * b, -.020, .10 + .10 * k['muzzle'])), egg=v(.016, .018 + .016 * k['jowl'], .050 * k['muzzle']) * h),  # lips
                 Lump(S + 'Blade', J('Blade') * .55 + J('Arm') * .45 + v(x * .012 * s, 0, -.02 * s), egg=v(.036 * t, .118, .062 * t) * s, turn=-.45),
                 Lump(S + 'Arm', J('Arm') + v(0, .01, -.01) * s, J('Forearm') + v(0, .015, .0) * s, .052 * t * s, .034 * t * s),
                 Lump(S + 'Forearm', J('Forearm') + v(0, .012, -.008) * s, J('Forearm') * .45 + J('Pastern') * .55, .034 * t * s, .0235 * t * s), Lump(S + 'Forearm', J('Forearm') * .5 + J('Pastern') * .5, J('Pastern'), .0235 * t * s, .0215 * t * s),
                 Lump(S + 'Pastern', J('Pastern'), J('ForePaw') + v(0, .008, -.008) * s, .0225 * t * s, .019 * t * s),
                 Lump(S + 'Thigh', J('Thigh') + v(x * .006, -.03, .01) * s, J('Shin') + v(0, .03, .0) * s, .080 * (.4 + .6 * t) * s, .047 * t * s), Lump(S + 'Thigh', J('Thigh') + v(-x * .012, -.010, -.060) * s, J('Shin') * .72 + J('Hock') * .28 + v(0, .012, -.012) * s, .050 * (.4 + .6 * t) * s, .026 * t * s),
                 Lump(S + 'Shin', J('Shin') + v(0, .004, -.008) * s, J('Shin') * .5 + J('Hock') * .5, .043 * t * s, .026 * t * s), Lump(S + 'Shin', J('Shin') * .5 + J('Hock') * .5, J('Hock') + v(0, 0, -.004) * s, .026 * t * s, .0185 * t * s),
                 Lump(S + 'Hock', J('Hock'), J('HindPaw') + v(0, .010, -.008) * s, .0195 * t * s, .018 * t * s)]
        for paw in ('ForePaw', 'HindPaw'):
            c = J(paw); body.append(Lump(S + paw, c + v(0, -.004, .004) * s, egg=v(.026 * t, .021, .030) * s, k=.016 * s))
            for q, z in ((-.021, .018), (-.0075, .030), (.0075, .030), (.021, .018)): body.append(Lump(S + paw, c + v(q * t, -.009, z) * s, egg=v(.0108 * t, .0165, .020) * s, k=.005 * s))
    for i in range(4):
        a, e = at['Tail%d' % (i + 1)], at['Tail%d' % (i + 2)] if i < 3 else at['TailTip']; r = [.027, .022, .018, .014, .008]
        body.append(Lump('Tail%d' % (i + 1), a, e, r[i] * s * (.5 + .5 * t), r[i + 1] * s * (.5 + .5 * t)))
    jaw = [Lump('Jaw', at['Jaw'] + v(0, -.006, .0) * h, at['Chin'] + v(0, .004, -.01) * h, .027 * h * (.5 + .5 * b), .0165 * h * (.35 + .65 * b)),
           Lump('Jaw', at['Jaw'] * .45 + at['Chin'] * .55 + v(0, -.003, 0) * h, egg=v(.0235 * b, .013, .055 * k['muzzle']) * h, turn=-.35)]
    along = at['Chin'] - at['Jaw']
    tongue = [Lump('Jaw', at['Jaw'] + along * .25 + v(0, .018, 0) * h, at['Jaw'] + along * .93 + v(0, .0155, 0) * h, .0125 * h * (.4 + .6 * b), .0105 * h * (.4 + .6 * b))]
    ears = []
    for x in (-1, 1):
        S = 'Left' if x > 0 else 'Right'; c = at[S + 'Ear']; f = k.get('flap', 1.)
        if k['ear'] == 'hang': ears.append([Lump(S + 'Ear', c + v(x * .006, -.004, 0) * h, egg=v(.020, .018, .026) * h), Lump(S + 'Ear', c + v(x * .021, -.046 * f, .006) * h, egg=v(.0085, .058 * f, .032 * f) * h), Lump(S + 'Ear', c + v(x * .024, -.082 * f, .010) * h, egg=v(.0075, .034 * f, .022 * f) * h)])
        else: ears.append([Lump(S + 'Ear', c + v(x * .002, .012, 0) * h, egg=v(.018, .032, .010) * h), Lump(S + 'Ear', c + v(x * .006, .024, .018) * h, egg=v(.016, .010, .026) * h, turn=-.7)])
    return body, jaw, tongue, ears


def surface(parts, k, step):
    """The skin of some lumps melted together, as corners and quads."""
    lo = np.min([np.minimum(p.a, p.a if p.b is None else p.b) - (p.egg.max() if p.egg is not None else max(p.ra, p.rb)) for p in parts], 0) - 3 * step
    hi = np.max([np.maximum(p.a, p.a if p.b is None else p.b) + (p.egg.max() if p.egg is not None else max(p.ra, p.rb)) for p in parts], 0) + 3 * step
    n = np.ceil((hi - lo) / step).astype(int) + 1; axes = [lo[i] + np.arange(n[i]) * step for i in range(3)]
    f = np.stack([blend(parts, np.stack(np.meshgrid([x], axes[1], axes[2], indexing='ij'), -1)[0], k) for x in axes[0]])
    inside = f < 0; total = np.zeros(tuple(n - 1) + (3,)); count = np.zeros(tuple(n - 1)); base = np.stack(np.meshgrid(*[np.arange(q - 1) for q in n], indexing='ij'), -1).astype(float)
    corner = lambda a, o: a[tuple(slice(o[i], n[i] - 1 + o[i]) for i in range(3))]
    for ax in range(3):
        for p in (0, 1):
            for q in (0, 1):
                o = [0, 0, 0]; o[(ax + 1) % 3], o[(ax + 2) % 3] = p, q; e = list(o); e[ax] = 1
                a, b = corner(f, o), corner(f, e); cross = corner(inside, o) != corner(inside, e); t = np.where(cross, a / np.where(cross, a - b, 1), 0)
                add = np.broadcast_to(np.array(o, float), total.shape).copy(); add[..., ax] = t; total += add * cross[..., None]; count += cross
    used = count > 0; index = np.full(used.shape, -1); index[used] = np.arange(used.sum()); points = lo + (base[used] + total[used] / count[used][:, None]) * step; quads = []
    for ax in range(3):
        a = np.take(inside, range(n[ax] - 1), ax); b = np.take(inside, range(1, n[ax]), ax); at = np.argwhere(a != b); one, two = (ax + 1) % 3, (ax + 2) % 3
        at = at[(at[:, one] > 0) & (at[:, two] > 0) & (at[:, one] < n[one] - 1) & (at[:, two] < n[two] - 1)]; out = a[tuple(at.T)]
        def cell(d1, d2): c = at.copy(); c[:, one] -= d1; c[:, two] -= d2; return index[tuple(c.T)]
        q = np.stack([cell(1, 1), cell(0, 1), cell(0, 0), cell(1, 0)], 1); q[~out] = q[~out][:, ::-1]; quads.append(q)
    return points, np.concatenate(quads)


def ball(c, r, n=12, m=8):
    P = [c + v(r * math.sin(math.pi * j / m) * math.cos(math.tau * i / n), r * math.cos(math.pi * j / m), r * math.sin(math.pi * j / m) * math.sin(math.tau * i / n)) for j in range(m + 1) for i in range(n)]
    return np.array(P), [(j * n + i, j * n + (i + 1) % n, (j + 1) * n + (i + 1) % n, (j + 1) * n + i) for j in range(m) for i in range(n)]


def fang(root, tip, r, n=6):
    d = tip - root; d /= np.linalg.norm(d); a = np.cross(d, v(0, 0, 1)); a /= np.linalg.norm(a); b = np.cross(d, a)
    return np.array([root + (a * math.cos(q) + b * math.sin(q)) * r for q in np.arange(n) * math.tau / n] + [tip]), [(i, (i + 1) % n, n) for i in range(n)]


def hoop(c, along, rx, ry, thick, wide, n=28):
    """A collar: a flat band round along."""
    d = along / np.linalg.norm(along); x = v(1, 0, 0); y = np.cross(d, x); P, F = [], []
    for i in range(n):
        q = math.tau * i / n; out = x * math.cos(q) * rx + y * math.sin(q) * ry; way = out / np.linalg.norm(out)
        P += [c + out + way * u + d * w for u, w in ((0, -wide), (thick, -wide), (thick, wide), (0, wide))]
    for i in range(n):
        j = (i + 1) % n
        for e in range(4): F.append((i * 4 + e, i * 4 + (e + 1) % 4, j * 4 + (e + 1) % 4, j * 4 + e))
    return np.array(P), F


# ------------------------------------------------------------ putting it together
SOFT = {'Hips': .030, 'Loin': .034, 'Ribs': .030, 'Neck': .030, 'Head': .018, 'Blade': .022, 'Thigh': .020}


def weigh(points, parts, size):
    """Each corner goes with the bones whose lumps are nearest."""
    table = np.zeros((len(points), len(BONES))); near = {}
    for p in parts: near.setdefault(p.bone, []).append(p.far(points))
    low = np.min([np.min(d, 0) for d in near.values()], 0)
    for bone, ds in near.items():
        soft = SOFT.get(bone.replace('Left', '').replace('Right', ''), .011) * size
        table[:, BONES.index(bone)] = np.exp(-np.clip((np.min(ds, 0) - low) / soft, 0, 30))
    table[table < .04] = 0; cut = np.sort(table, 1)[:, -4][:, None]; table[table < cut] = 0
    return table / table.sum(1, keepdims=True)


def add(name, points, faces, weights, kind, most=None):
    """An object in Blender's axes. kind is what it is painted as."""
    me = bpy.data.meshes.new(name); me.from_pydata([(p[0], -p[2], p[1]) for p in points], [], [tuple(int(i) for i in f) for f in faces]); me.update()
    o = bpy.data.objects.new(name, me); bpy.context.collection.objects.link(o); bpy.context.view_layer.objects.active = o
    mark = me.attributes.new('kind', 'INT', 'FACE'); mark.data.foreach_set('value', np.full(len(me.polygons), kind, dtype=np.int32))
    for b in BONES: o.vertex_groups.new(name=b)
    if most:
        m = o.modifiers.new('smooth', 'SMOOTH'); m.factor = .5; m.iterations = 3; bpy.ops.object.modifier_apply(modifier='smooth')
        m = o.modifiers.new('fewer', 'DECIMATE'); m.ratio = min(1., most / (2 * len(faces))); m.use_collapse_triangulate = True; bpy.ops.object.modifier_apply(modifier='fewer')
    P = np.array([(q.co.x, q.co.z, -q.co.y) for q in o.data.vertices]); W = weights(P)
    for i, row in enumerate(W):
        for j in np.nonzero(row)[0]: o.vertex_groups[int(j)].add([i], float(row[j]), 'REPLACE')
    for f in o.data.polygons: f.use_smooth = True
    return o


SKIN, JAW, TONGUE, EAR, EYE, TOOTH, COLLAR, TAG = range(8)


def noise(p, size, seed):
    """Soft lumps in space, about -1 to 1."""
    r = np.random.default_rng(seed); out = 0
    for _ in range(9): d = r.normal(size=3); d *= math.tau / size / np.linalg.norm(d) * r.uniform(.6, 1.5); out = out + np.sin(p @ d + r.uniform(0, math.tau) + .9 * np.sin(p @ r.normal(size=3) * 2.5 / size))
    return out / 3.6


def paint(o, k, at, folder, name):
    """Looks up where on the dog each pixel lies, and colours it by that."""
    me = o.data; me.calc_loop_triangles(); uv = np.zeros(len(me.loops) * 2); me.uv_layers[0].data.foreach_get('uv', uv); uv = uv.reshape(-1, 2) * SIZE
    P = np.array([(q.co.x, q.co.z, -q.co.y) for q in me.vertices]); N = np.array([(q.normal.x, q.normal.z, -q.normal.y) for q in me.vertices]); kinds = np.zeros(len(me.polygons), np.int32); me.attributes['kind'].data.foreach_get('value', kinds)
    where = np.zeros((SIZE, SIZE, 3)); way = np.zeros((SIZE, SIZE, 3)); what = np.full((SIZE, SIZE), -1)
    for t in me.loop_triangles:
        a, b, c = uv[list(t.loops)]; x0, y0 = np.floor(np.minimum(np.minimum(a, b), c) - 1).astype(int); x1, y1 = np.ceil(np.maximum(np.maximum(a, b), c) + 1).astype(int)
        x0, y0, x1, y1 = max(x0, 0), max(y0, 0), min(x1, SIZE), min(y1, SIZE); area = (b[0] - a[0]) * (c[1] - a[1]) - (c[0] - a[0]) * (b[1] - a[1])
        if abs(area) < 1e-9 or x1 <= x0 or y1 <= y0: continue
        X, Y = np.meshgrid(np.arange(x0, x1) + .5, np.arange(y0, y1) + .5); w1 = ((X - a[0]) * (c[1] - a[1]) - (c[0] - a[0]) * (Y - a[1])) / area; w2 = ((b[0] - a[0]) * (Y - a[1]) - (X - a[0]) * (b[1] - a[1])) / area; w0 = 1 - w1 - w2
        on = np.minimum(np.minimum(w0, w1), w2) > -.02; i = t.vertices; W = np.stack([w0, w1, w2], -1)[on]; r, q = (Y[on] - .5).astype(int), (X[on] - .5).astype(int)
        where[r, q] = W @ P[list(i)]; way[r, q] = W @ N[list(i)]; what[r, q] = kinds[t.polygon_index]
    for _ in range(6):  # bleed past the seams
        for ax, d in ((0, 1), (0, -1), (1, 1), (1, -1)):
            gap = (what < 0) & (np.roll(what, d, ax) >= 0)
            for a in (where, way, what): a[gap] = np.roll(a, d, ax)[gap]
    on = what >= 0; p, n, w = where[on], way[on] / np.maximum(1e-6, np.linalg.norm(way[on], axis=1, keepdims=True)), what[on]; s, h = k['size'], k['size'] * k['head']
    soft = lambda a, b, x: (lambda q: q * q * (3 - 2 * q))(np.clip((x - a) / (b - a), 0, 1)); mix = lambda a, b, q: a + (np.asarray(b) - a) * q[:, None]
    coat = np.broadcast_to(np.array(k['coat']), p.shape).copy(); big = noise(p, .22 * s, 3); mid = noise(p, .05 * s, 5)
    back = soft(at['Ribs'][1] - (.04 + .06 * k['patch']) * s, at['Ribs'][1] + .05 * s, p[:, 1] + .03 * s * big) * soft(at['Neck'][2] + .12 * s, at['Neck'][2] - .06 * s, p[:, 2])
    if name == 'Terrier': back = np.maximum(soft(.05, .3, big - .25) * soft(.25 * s, .33 * s, p[:, 1]), soft(at['Head'][2] - .03 * h, at['Head'][2] + .02 * h, p[:, 2]) * soft(.012 * h, .024 * h, np.abs(p[:, 0]) + .004 * h * mid))  # patches, and a blaze between the eyes
    coat = mix(coat, k['saddle'], back * (.92 if name != 'Mastiff' else .7))
    if name == 'Mastiff': coat = mix(coat, k['saddle'], soft(.1, .6, np.sin(p[:, 2] / (.016 * s) + 2.6 * big + 1.4 * mid)) * .55 * soft(.1 * s, .3 * s, p[:, 1]))  # brindle
    under = soft(-.1, -.8, n[:, 1]) * soft(.30 * s, .38 * s, p[:, 1]); socks = soft(.15 * s, .05 * s, p[:, 1] + .02 * s * big); coat = mix(coat, k['pale'], np.clip(under * .8 + socks * (.75 if name != 'Mastiff' else .15), 0, 1))
    muzzle = soft(at['Head'][2] + .09 * h, at['Head'][2] + .15 * h, p[:, 2] + .01 * h * mid); coat = mix(coat, k['mask'] if name != 'Terrier' else k['pale'], muzzle * .85)
    coat = mix(coat, k['mask'], (w == EAR) * .8)
    for x in (-1, 1): coat = mix(coat, k['mask'], .9 * soft(.024 * h, .011 * h, np.linalg.norm(p - o['eye'] * v(x, 1, 1), axis=1)))  # dark round the eyes
    # Hair lies back along the dog and down its legs: long thin streaks, made from noise squeezed across the lie.
    down = soft(.40 * s, .30 * s, p[:, 1])[:, None]; r = np.random.default_rng(21)
    def strands(lie, wide, long):
        lie = lie / np.linalg.norm(lie); a = np.cross(lie, v(1, 0, 0)); out = 0
        for _ in range(26): q = r.uniform(0, math.tau); d = (v(1, 0, 0) * math.cos(q) + a * math.sin(q)) * math.tau / wide * r.uniform(.6, 1.5) + lie * math.tau / long * r.normal(); out = out + np.sin(p @ d + r.uniform(0, math.tau))
        return out / 3.6
    hair = np.clip(strands(v(0, -.35, -1), .0075 * s ** .5, .05 * s) * (1 - down[:, 0]) + strands(v(0, -1, -.12), .0075 * s ** .5, .05 * s) * down[:, 0], -2, 2)
    coat *= (1 + .11 * hair + .07 * mid + .08 * big)[:, None]; rough = np.full(len(p), .78) - .05 * hair; metal = np.zeros(len(p)); high = hair * .5
    flesh = v(.30, .065, .065)
    gums = soft(-.35, -.7, n[:, 1]) * soft(.030 * h * (.35 + .65 * k['broad']), .018 * h * (.35 + .65 * k['broad']), np.abs(p[:, 0])) * (p[:, 2] > at['Jaw'][2] + .02 * h) * (p[:, 1] > at['Jaw'][1] - .03 * h) * (w == SKIN)
    gums = np.maximum(gums, soft(.25, .7, n[:, 1]) * (w == JAW)); coat = mix(coat, flesh * .45, gums); rough = np.where(gums > .5, .35, rough); high = high * (1 - gums)
    leather = soft(.022 * h, .017 * h, np.linalg.norm((p - at['Nose'] - v(0, .004, -.004) * h) / v(1 + .3 * (k['broad'] - 1), 1, 1), axis=1)) * (w == SKIN); coat = mix(coat, (.012, .010, .010), leather); rough = np.where(leather > .5, .32, rough); high = high * (1 - leather)
    pads = soft(.012 * s, .006 * s, p[:, 1]); coat = mix(coat, (.03, .025, .023), pads)
    for part, colour, r, m in ((TONGUE, (.42, .10, .11), .38, 0), (EYE, (.05, .022, .008), .08, 0), (TOOTH, (.72, .66, .50), .35, 0), (COLLAR, k['collar'], .55, 0), (TAG, (.62, .42, .13), .32, 1)):
        q = w == part; coat[q] = np.array(colour) * (1 + .06 * mid[q])[:, None]; rough[q] = r; metal[q] = m; high[q] = 0
    pupil = (w == EYE) & (np.einsum('ij,ij->i', n, np.stack([np.sign(p[:, 0]) * .72, np.full(len(p), .08), np.full(len(p), .69)], 1)) > .74); coat[pupil] = .004
    ao = np.clip(.72 + .28 * soft(-1., .2, n[:, 1]) - .25 * gums, 0, 1)
    def page(x, fill): a = np.zeros((SIZE, SIZE) + np.shape(fill)); a[:] = fill; a[on] = x; return a[::-1]
    H = page(high, 0.); gx, gy = (np.roll(H, -1, 1) - np.roll(H, 1, 1)) * .22, (np.roll(H, 1, 0) - np.roll(H, -1, 0)) * .22; m = page(np.ones(len(p)), 0.); gx, gy = gx * m, gy * m
    l = np.sqrt(gx * gx + gy * gy + 1); normal = np.stack([-gx / l, -gy / l, 1 / l], 2) * .5 + .5
    c = np.clip(page(coat, k['coat']), 0, 1); c = np.where(c < .0031308, c * 12.92, 1.055 * np.maximum(c, 1e-6) ** (1 / 2.4) - .055); save = lambda a: Image.fromarray((np.clip(a, 0, 1) * 255 + .5).astype('uint8'))
    save(c).save(os.path.join(folder, name + 'Colour.jpg'), quality=90); save(normal).save(os.path.join(folder, name + 'Normal.png'), optimize=True)
    save(np.stack([page(ao, 1.), page(rough, .8), page(metal, 0.)], 2)).save(os.path.join(folder, name + 'Surface.png'), optimize=True)


def make(name):
    k = KINDS[name]; at, skull, up = layout(k); s, h = k['size'], k['size'] * k['head']; folder = os.path.join(ROOT, 'Art', name); os.makedirs(folder, exist_ok=True)
    bpy.ops.wm.read_factory_settings(use_empty=True); body, jaw, tongue, ears = lumps(k, at, skull, up); made = []
    made.append(add('body', *surface(body, .034 * s, .0062 * s), lambda P: weigh(P, body, s), SKIN, 13000))
    one = lambda bone: lambda P: np.eye(len(BONES))[np.full(len(P), BONES.index(bone))]
    made.append(add('jaw', *surface(jaw, .012 * h, .0035 * h), one('Jaw'), JAW, 1100)); made.append(add('tongue', *surface(tongue, .006 * h, .003 * h), one('Jaw'), TONGUE, 300))
    for S, e in zip(('Right', 'Left'), ears):
        def hang(P, S=S): w = np.clip((np.linalg.norm(P - at[S + 'Ear'], axis=1) / h - .012) / .022, 0, 1); t = np.zeros((len(P), len(BONES))); t[:, BONES.index(S + 'Ear')] = w; t[:, BONES.index('Head')] = 1 - w; return t
        made.append(add('ear', *surface(e, .012 * h, .003 * h), hang, EAR, 900))
    b = k['broad']; way = v(.80, .10, .59); way /= np.linalg.norm(way); mid = skull(.012, .019, .088) * s; r = np.linspace(.01, .09, 600) * h; eye = mid + way * (r[np.argmax(blend([p for p in body if p.bone == 'Head'], mid + np.outer(r, way), .034 * s) > 0)] - .0062 * h)
    for x in (-1, 1):
        made.append(add('eye', *ball(eye * v(x, 1, 1), .0115 * h), one('Head'), EYE)); wide = .35 + .65 * b; nose, chin, hinge = at['Nose'], at['Chin'], at['Jaw']
        lip = lambda q: nose * q + (skull(0, .002, .105) * s) * (1 - q)
        for q, out, r, long in ((.84, .0165, .0045, .021), (.93, .009, .0024, .009), (.62, .0215, .0035, .010), (.48, .0235, .004, .011)): a = lip(q) + v(x * out * wide, -.021 - .010 * (1 - q), 0) * h; made.append(add('tooth', *fang(a + v(0, .006, 0) * h, a + v(0, -long, .001) * h, r * h), one('Head'), TOOTH))
        for q, out, r, long in ((.94, .0125, .004, .018), (.99, .006, .0022, .008), (.70, .0175, .0033, .009), (.55, .020, .0036, .009)): a = hinge * (1 - q) + chin * q + v(x * out * wide, .010, 0) * h; made.append(add('tooth', *fang(a, a + v(x * .001, long, .002) * h, r * h), one('Jaw'), TOOTH))
    low, high = up(0, .655, .285) * s, at['Head']; c = low * .48 + high * .52 + v(0, -.006, 0) * s; along = high - low; probe = [p for p in body if p.bone == 'Neck']; d = along / np.linalg.norm(along); y = np.cross(d, v(1, 0, 0))
    def reach(way):  # how far out the neck goes
        r = np.linspace(.02, .2, 400) * s; f = blend(probe, c + np.outer(r, way), .034 * s); return r[np.argmax(f > 0)]
    top, bottom = reach(y), reach(-y); c = c + y * (top - bottom) / 2
    made.append(add('collar', *hoop(c, along, reach(v(1, 0, 0)) + .003 * s, (top + bottom) / 2 + .003 * s, .006 * s, .014 * s), one('Neck'), COLLAR))
    throat = -y if y[1] > 0 else y; made.append(add('tag', *ball(c + throat * ((top + bottom) / 2 + .022 * s), .013 * s), one('Neck'), TAG))
    bpy.ops.object.select_all(action='DESELECT')
    for o in made: o.select_set(True)
    bpy.context.view_layer.objects.active = made[0]; bpy.ops.object.join(); mesh = made[0]; mesh.name = mesh.data.name = name; mesh['eye'] = list(eye)
    bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.mesh.normals_make_consistent(inside=False); bpy.ops.uv.smart_project(angle_limit=math.radians(70), island_margin=.004); bpy.ops.object.mode_set(mode='OBJECT')
    mesh['eye'] = list(eye); paint(mesh_proxy(mesh, eye), k, at, folder, name)
    for a in [a for a in mesh.data.attributes if a.name == 'kind']: mesh.data.attributes.remove(a)

    arm = bpy.data.objects.new('Root', bpy.data.armatures.new('Root')); bpy.context.collection.objects.link(arm); bpy.context.view_layer.objects.active = arm; bpy.ops.object.mode_set(mode='EDIT'); there = lambda p: Vector((p[0], -p[2], p[1]))
    for n in BONES:
        e = arm.data.edit_bones.new(n); e.head = there(at[n]); e.tail = e.head + Vector((0, 0, .05 * s))
        if n in PARENT: e.parent = arm.data.edit_bones[PARENT[n]]
    bpy.ops.object.mode_set(mode='OBJECT'); mesh.data.materials.append(bpy.data.materials.new(name)); mesh.parent = arm; m = mesh.modifiers.new('Armature', 'ARMATURE'); m.object = arm
    if os.environ.get('HOUND_PREVIEW'): bpy.ops.wm.save_as_mainfile(filepath=os.path.join(os.environ['HOUND_PREVIEW'], name + '.blend'))
    with open(os.path.join(ROOT, 'Source', 'Eidolon', 'Core', name + '.inl'), 'w') as fh:
        row = lambda p: '{%.4ff, %.4ff, %.4ff}' % tuple(0. if abs(q) < 5e-5 else q for q in p)
        fh.write('// Written by Art/Tools/hound.py. Do not edit by hand.\nstatic const DogBind %sBind = {{\n' % name)
        for n in BONES: fh.write('\t%s, // %s\n' % (row(at[n]), n))
        fh.write('},\n%s, // nose\n%s, // chin\n%.4ff, // from the middle of the chest to its side\n};\n' % (row(at['Nose']), row(at['Chin']), .108 * k['girth'] * s))
    # Unreal works in centimetres. Baking that in keeps every bone's scale at 1.
    bpy.context.scene.unit_settings.scale_length = .01
    for o in (mesh, arm): o.data.transform(Matrix.Scale(100, 4))
    bpy.ops.object.select_all(action='DESELECT'); mesh.select_set(True); arm.select_set(True); bpy.context.view_layer.objects.active = arm
    bpy.ops.export_scene.fbx(filepath=os.path.join(folder, name + '.fbx'), use_selection=True, object_types={'ARMATURE', 'MESH'}, add_leaf_bones=False, bake_anim=False, mesh_smooth_type='FACE', path_mode='STRIP', use_tspace=False)
    print(name, len(mesh.data.vertices), 'corners', sum(len(f.vertices) - 2 for f in mesh.data.polygons), 'triangles')


class mesh_proxy:
    """The mesh with where its eyes are as an array."""
    def __init__(self, o, eye): self.data, self.eye = o.data, np.array(eye)
    def __getitem__(self, key): return self.eye


if __name__ == '__main__':
    for one in sys.argv[2:] or KINDS: make(one)
