"""Makes what each hero can wear and hold, and writes it as C++ data. Armour, cloaks and hats are shaped round each hero's own body;
weapons are shaped round the hand that holds them.
Usage: python gear.py <repository folder>    (needs the bpy module)
Writes Source/Eidolon/Core/GearMeshes.inl. Every piece is measured off the hero's model, so it has to be run again if a model changes.
Coordinates are the game's: metres, x to the hero's left, y up, z ahead, each vertex relative to the joint its piece rides on.
A weapon is relative to the hand: its point along z, its edge along y."""
import sys, os, math
import bpy, bmesh
from mathutils import Vector

ROOT = os.path.abspath(sys.argv[1])
# In the order of Eidolon::Loot::EHeroClass, with what each wears.
HEROES = (('Warrior', 'plate'), ('Paladin', 'plate'), ('Priest', 'cloth'), ('Mage', 'cloth'), ('Ranger', 'leather'), ('Druid', 'leather'))
# In the order of Eidolon::Loot::ESlot.
HELM, NECK, WRIST, HANDS, BELT, PANTS, TRINKET, WEAPON, CLOAK, HAT = range(10)
# In the order of Eidolon::EBone.
BONES = ('Hips', 'Spine02', 'Spine01', 'Spine', 'neck', 'Head', 'LeftShoulder', 'LeftArm', 'LeftForeArm', 'LeftHand', 'RightShoulder', 'RightArm', 'RightForeArm', 'RightHand',
         'LeftUpLeg', 'LeftLeg', 'LeftFoot', 'LeftToeBase', 'RightUpLeg', 'RightLeg', 'RightFoot', 'RightToeBase')
MAIN, TRIM, GEM, GRIP = 0, 1, 2, 3
UP, AHEAD, LEFT = Vector((0, 1, 0)), Vector((0, 0, 1)), Vector((1, 0, 0))


class Body:
    def __init__(self, name):
        bpy.ops.wm.read_factory_settings(use_empty=True)
        bpy.ops.import_scene.fbx(filepath=os.path.join(ROOT, 'Art', name, name + '.fbx'))
        arm = next(o for o in bpy.data.objects if o.type == 'ARMATURE')
        mesh = next(o for o in bpy.data.objects if o.type == 'MESH')
        game = lambda v: Vector((v.x, v.z, -v.y))
        self.joint = {b.name: game(arm.matrix_world @ b.head_local) for b in arm.data.bones}
        names = [g.name for g in mesh.vertex_groups]
        self.verts = [(game(mesh.matrix_world @ v.co), {names[g.group]: g.weight for g in v.groups}) for v in mesh.data.vertices]

    def of(self, *groups, least=0.35):
        return [p for p, w in self.verts if sum(w.get(g, 0) for g in groups) > least]


class Piece:
    """Triangles by zone, wound anticlockwise seen from outside."""
    def __init__(self):
        self.zones = {}

    def add(self, zone, verts, tris):
        v, t = self.zones.setdefault(zone, ([], []))
        n = len(v)
        v.extend(verts)
        t.extend(tuple(i + n for i in tri) for tri in tris)


class Axis:
    """A line to measure round: from start towards end, with angle 0 ahead and positive towards the hero's left."""
    def __init__(self, start, end, ahead=AHEAD):
        self.o = start.copy()
        self.len = (end - start).length
        self.d = (end - start).normalized()
        f = ahead - self.d * ahead.dot(self.d)
        self.f = f.normalized()
        s = self.d.cross(self.f).normalized()
        self.s = s if s.dot(LEFT) >= 0 else -s

    def at(self, along, angle, radius):
        return self.o + self.d * along + (self.f * math.cos(angle) + self.s * math.sin(angle)) * radius

    def where(self, p):
        q = p - self.o
        along = q.dot(self.d)
        q = q - self.d * along
        return along, math.atan2(q.dot(self.s), q.dot(self.f)), q.length


def profile(axis, points, along, angles, window, limit, floor):
    """How far the body reaches from the axis at each angle, near this far along it."""
    bins = 36
    far = [0.0] * bins
    for p in points:
        a, th, r = axis.where(p)
        if abs(a - along) > window or r > limit:
            continue
        i = int(round(th / (2 * math.pi) * bins)) % bins
        far[i] = max(far[i], r)
    seen = [i for i in range(bins) if far[i] > 0]
    if not seen:
        return [floor] * len(angles)
    for i in range(bins):
        if far[i] == 0:
            near = sorted(seen, key=lambda k: min((k - i) % bins, (i - k) % bins))[:2]
            far[i] = sum(far[k] for k in near) / len(near)
    for _ in range(2):
        far = [max(far[i], (far[i - 1] + far[i] * 2 + far[(i + 1) % bins]) / 4) for i in range(bins)]
    out = []
    for th in angles:
        x = th / (2 * math.pi) * bins
        i = math.floor(x)
        k = x - i
        out.append(max(floor, far[i % bins] * (1 - k) + far[(i + 1) % bins] * k))
    return out


def sheet(piece, zone, rows, closed, flip=False):
    """Join rows of points into a surface. Rows run along the axis; points run round it."""
    n, m = len(rows), len(rows[0])
    verts = [p for row in rows for p in row]
    tris = []
    for i in range(n - 1):
        for j in range(m if closed else m - 1):
            a, b, c, d = i * m + j, i * m + (j + 1) % m, (i + 1) * m + (j + 1) % m, (i + 1) * m + j
            tris += [(a, b, c), (a, c, d)]
    # Turn them to face away from the middle of the whole surface.
    middle = sum(verts, Vector()) / len(verts)
    score = sum((verts[b] - verts[a]).cross(verts[c] - verts[a]).dot((verts[a] + verts[b] + verts[c]) / 3 - middle) for a, b, c in tris)
    if (score < 0) != flip:
        tris = [(a, c, b) for a, b, c in tris]
    piece.add(zone, verts, tris)


def wrap(piece, zone, axis, points, stations, offset, arc=None, segments=18, window=0.03, limit=0.3, floor=0.03):
    """A shell round the body. arc is (from, to) in radians, or None for all the way round."""
    if arc is None:
        angles = [i / segments * 2 * math.pi for i in range(segments)]
    else:
        angles = [arc[0] + (arc[1] - arc[0]) * i / segments for i in range(segments + 1)]
    rows = []
    for k, s in enumerate(stations):
        r = profile(axis, points, s, angles, window, limit, floor)
        extra = offset(k) if callable(offset) else offset
        rows.append([axis.at(s, th, rr + extra) for th, rr in zip(angles, r)])
    sheet(piece, zone, rows, arc is None)
    return rows, angles


def band(piece, zone, axis, points, along, height, offset, arc=None, segments=18, **kw):
    """A raised strip: a ring with a rounded face."""
    wrap(piece, zone, axis, points, [along - height / 2, along - height / 4, along + height / 4, along + height / 2],
         lambda k: offset + (0.004 if k in (1, 2) else -0.004), arc, segments, **kw)


def lathe(piece, zone, centre, rings, segments=16, axis=UP, ahead=AHEAD):
    """Turned about a line: rings are (height, radius)."""
    a = Axis(centre, centre + axis, ahead)
    sheet(piece, zone, [[a.at(h, i / segments * 2 * math.pi, r) for i in range(segments)] for h, r in rings], True)


def gem(piece, zone, c, w, h, d):
    v = [c + Vector((w, 0, 0)), c - Vector((w, 0, 0)), c + Vector((0, h, 0)), c - Vector((0, h, 0)), c + Vector((0, 0, d)), c - Vector((0, 0, d))]
    t = [(0, 2, 4), (2, 1, 4), (1, 3, 4), (3, 0, 4), (2, 0, 5), (1, 2, 5), (3, 1, 5), (0, 3, 5)]
    piece.add(zone, v, t)


def box(piece, zone, c, w, h, d, turn=0.0):
    x = Vector((math.cos(turn), 0, -math.sin(turn))) * (w / 2)
    y = UP * (h / 2)
    z = Vector((math.sin(turn), 0, math.cos(turn))) * (d / 2)
    v = [c + i * x + j * y + k * z for k in (-1, 1) for j in (-1, 1) for i in (-1, 1)]
    t = [(0, 2, 1), (1, 2, 3), (4, 5, 6), (5, 7, 6), (0, 1, 4), (1, 5, 4), (2, 6, 3), (3, 6, 7), (0, 4, 2), (2, 4, 6), (1, 3, 5), (3, 7, 5)]
    piece.add(zone, v, t)


def spike(piece, zone, base, tip, radius, segments=7):
    a = Axis(base, tip, AHEAD if abs((tip - base).normalized().z) < 0.9 else UP)
    rows = [[a.at(0, i / segments * 2 * math.pi, radius) for i in range(segments)], [a.at(a.len * 0.55, i / segments * 2 * math.pi, radius * 0.55) for i in range(segments)],
            [a.at(a.len, i / segments * 2 * math.pi, 0.002) for i in range(segments)]]
    sheet(piece, zone, rows, True)


# ------------------------------------------------------------------------------------------------------------------------- the pieces

def helm(body, armour, variant):
    p = Piece()
    head = body.joint['Head']
    pts = body.of('Head', 'headfront', least=0.6)
    top = max(q.y for q in pts)
    brow = head.y + (top - head.y) * 0.60
    skull = [q for q in pts if q.y > head.y + 0.04]
    mid = Vector((head.x, 0, sum(q.z for q in skull if q.y > brow) / max(1, sum(1 for q in skull if q.y > brow))))
    axis = Axis(Vector((mid.x, head.y, mid.z)), Vector((mid.x, top, mid.z)))
    rise = top - head.y
    at = lambda y: y - head.y
    if armour == 'cloth' and variant < 2:
        band(p, TRIM, axis, skull, at(brow + 0.012), 0.022, 0.006, segments=22, window=0.025, limit=0.17, floor=0.07)
        r = profile(axis, skull, at(brow + 0.012), [0], 0.025, 0.17, 0.07)[0]
        gem(p, GEM, axis.at(at(brow + 0.012), 0, r + 0.014), 0.017, 0.024, 0.01)
        if variant == 1:
            angles = [i * math.pi / 5 for i in range(10)]
            for th, rr in zip(angles, profile(axis, skull, at(brow + 0.02), angles, 0.025, 0.17, 0.07)):
                spike(p, TRIM, axis.at(at(brow + 0.018), th, rr + 0.006), axis.at(at(brow + 0.07 + (0.03 if th == 0 else 0)), th, rr + 0.012), 0.012, 5)
        return p, BONES.index('Head')

    crown = [brow, brow + (top - brow) * 0.45, brow + (top - brow) * 0.8]
    rows, angles = wrap(p, MAIN, axis, skull, [at(y) for y in crown], 0.014, segments=22, window=0.03, limit=0.17, floor=0.06)
    centre = axis.at(at(top + 0.022), 0, 0)
    sheet(p, MAIN, [rows[-1], [q.lerp(centre, 0.45) + UP * 0.012 for q in rows[-1]], [q.lerp(centre, 0.97) for q in rows[-1]]], True)
    band(p, TRIM, axis, skull, at(brow + 0.008), 0.026, 0.02, segments=22, window=0.03, limit=0.17, floor=0.06)
    if armour == 'cloth':  # a tall hat with a brim
        base = axis.at(at(brow + 0.02), 0, 0)
        r = max(profile(axis, skull, at(brow + 0.02), [i * math.pi / 8 for i in range(16)], 0.03, 0.17, 0.08))
        lathe(p, MAIN, base, [(0.0, r + 0.115), (0.012, r + 0.11), (0.014, r + 0.022), (rise * 0.45, r * 0.9), (rise * 0.95, r * 0.5), (rise * 1.35, r * 0.18)], 20)
        spike(p, MAIN, base + UP * rise * 1.33, base + Vector((0.03, rise * 1.62, -0.07)), r * 0.19)
        gem(p, GEM, base + Vector((0, 0.035, r + 0.022)), 0.018, 0.024, 0.01)
        return p, BONES.index('Head')
    # Round the back and sides, leaving the face open.
    low = head.y + rise * (0.10 if armour == 'plate' else 0.02 if variant == 2 else 0.42)
    open_to = math.radians(62 if armour == 'plate' else 70)
    drop = [low, (low + brow) / 2, brow]
    wrap(p, MAIN, axis, skull, [at(y) for y in drop], lambda k: 0.014 + (0.012 if k == 0 else 0), (open_to, 2 * math.pi - open_to), 18, 0.035, 0.17, 0.06)
    if armour == 'plate' or variant == 2:
        for th in (open_to, -open_to):
            edge = [axis.at(at(y), th, profile(axis, skull, at(y), [th], 0.035, 0.17, 0.06)[0] + 0.02) for y in drop]
            for a, b in zip(edge, edge[1:]):
                spike(p, TRIM, a, b + (b - a) * 0.25, 0.009, 5)
    front = lambda y: axis.at(at(y), 0, profile(axis, skull, at(y), [0], 0.03, 0.17, 0.06)[0] + 0.02)
    if armour == 'plate':
        if variant == 1:  # a crest from brow to nape
            arc = [(math.radians(a), top - brow) for a in range(-80, 101, 20)]
            r = profile(axis, skull, at(brow + 0.03), [0, math.pi], 0.04, 0.17, 0.08)
            low_row = [Vector((mid.x, brow + math.cos(a) * (top - brow + 0.012), mid.z - math.sin(a) * ((r[0] if a < 0 else r[1]) + 0.012))) for a, _ in arc]
            high_row = [Vector((mid.x, brow + math.cos(a) * (top - brow + 0.072), mid.z - math.sin(a) * ((r[0] if a < 0 else r[1]) + 0.07))) for a, _ in arc]
            sheet(p, TRIM, [low_row, high_row], False)
        elif variant == 2:  # horns and a nose guard
            r = profile(axis, skull, at(brow + 0.02), [math.pi / 2], 0.03, 0.17, 0.08)[0]
            for side in (1, -1):
                root = axis.at(at(brow + 0.035), side * math.pi / 2, r + 0.006)
                spike(p, TRIM, root, root + Vector((side * 0.085, 0.095, 0.0)), 0.027)
            box(p, TRIM, front(brow - 0.035), 0.022, 0.09, 0.008)
        gem(p, GEM, front(brow + 0.012) + Vector((0, 0, 0.006)), 0.014, 0.02, 0.008)
    else:
        if variant == 1:  # a feather
            r = profile(axis, skull, at(brow + 0.02), [math.radians(70)], 0.03, 0.17, 0.08)[0]
            root = axis.at(at(brow + 0.02), math.radians(70), r + 0.01)
            tip = root + Vector((0.05, 0.17, -0.11))
            side = Vector((0, 0.02, 0.03))
            mid_point = root.lerp(tip, 0.5)
            sheet(p, TRIM, [[root, root], [mid_point + side, mid_point - side], [tip, tip]], False)
        gem(p, GEM, front(brow + 0.008) + Vector((0, 0, 0.004)), 0.012, 0.012, 0.008)
    return p, BONES.index('Head')


def neck(body, armour, variant):
    p = Piece()
    j = body.joint['neck']
    collar = body.of('neck', 'Spine', least=0.5)
    y = j.y + 0.012
    axis = Axis(Vector((j.x, y - 0.1, j.z + 0.002)), Vector((j.x, y + 0.1, j.z + 0.002)))
    angles = [i / 24 * 2 * math.pi for i in range(24)]
    r = profile(axis, body.of('neck', least=0.4), 0.1, angles, 0.02, 0.09, 0.052)
    ring = [axis.at(0.1 - 0.035 * max(0, math.cos(th)) ** 2, th, rr + 0.012) for th, rr in zip(angles, r)]
    thick = 0.011 if variant else 0.0055
    rows = [[q + (Vector((q.x - j.x, 0, q.z - j.z)).normalized() * math.cos(a) + UP * math.sin(a)) * thick for q in ring] for a in [i / 6 * 2 * math.pi for i in range(6)]]
    sheet(p, TRIM, rows + [rows[0]], True)
    # The pendant lies on the chest, ahead of whatever is worn there.
    hang = y - 0.15
    ahead = max((q.z for q in collar if abs(q.x - j.x) < 0.035 and abs(q.y - hang) < 0.035), default=j.z + 0.1) + 0.012
    stone = Vector((j.x, hang, ahead))
    start = ring[0]
    for side in (1, -1):
        a = ring[2 if side > 0 else 22]
        spike(p, TRIM, a, stone + Vector((side * 0.006, 0.03, 0)), 0.0045, 5)
    if variant:
        lathe(p, TRIM, stone - Vector((0, 0, 0.006)), [(0.0, 0.034), (0.008, 0.034), (0.011, 0.022), (0.012, 0.004)], 14, AHEAD, UP)
        gem(p, GEM, stone + Vector((0, 0, 0.008)), 0.018, 0.018, 0.01)
    else:
        gem(p, GEM, stone, 0.022, 0.032, 0.012)
    return p, BONES.index('Spine')


def wrist(body, armour, variant, side):
    p = Piece()
    elbow, hand = body.joint[side + 'ForeArm'], body.joint[side + 'Hand']
    axis = Axis(elbow, hand)
    pts = body.of(side + 'ForeArm', side + 'ForeArmRoll', side + 'Hand', least=0.5)
    L = axis.len
    start = 0.62 if armour == 'cloth' and not variant else 0.46
    stations = [L * (start + (0.93 - start) * i / 4) for i in range(5)]
    wrap(p, MAIN, axis, pts, stations, 0.008, window=0.022, limit=0.1, segments=16)
    for s in (stations[0], stations[-1]):
        band(p, TRIM, axis, pts, s, 0.02, 0.013, window=0.022, limit=0.1, segments=16)
    out = 1.0 if side == 'Left' else -1.0
    if variant:
        for k, s in enumerate(stations[1:-1]):
            r = profile(axis, pts, s, [out * math.pi / 2], 0.022, 0.1, 0.03)[0]
            if armour == 'plate':
                spike(p, TRIM, axis.at(s, out * math.pi / 2, r + 0.006), axis.at(s - 0.02, out * math.pi / 2, r + 0.045), 0.012, 5)
            else:
                band(p, TRIM, axis, pts, s, 0.008, 0.012, window=0.022, limit=0.1, segments=16)
    mid = L * (start + 0.93) / 2
    r = profile(axis, pts, mid, [out * math.pi / 2], 0.022, 0.1, 0.03)[0]
    gem(p, GEM, axis.at(mid, out * math.pi / 2, r + 0.013), 0.009, 0.014, 0.014)
    return p, BONES.index(side + 'ForeArm')


def hands(body, armour, variant, side):
    p = Piece()
    j = body.joint[side + 'Hand']
    pts = body.of(side + 'Hand', least=0.5)
    bm = bmesh.new()
    for q in pts:
        bm.verts.new(q)
    hull = bmesh.ops.convex_hull(bm, input=bm.verts)
    bmesh.ops.delete(bm, geom=list({g for g in hull['geom_interior'] + hull['geom_unused'] if isinstance(g, bmesh.types.BMVert)}), context='VERTS')
    bmesh.ops.triangulate(bm, faces=bm.faces)
    # Far fewer corners than a scanned fist has, then a skin's thickness further out.
    bm.normal_update()
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=0.012)
    bmesh.ops.triangulate(bm, faces=bm.faces)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.normal_update()
    bm.verts.ensure_lookup_table()
    bm.verts.index_update()
    out = 0.004 if armour == 'plate' else 0.002
    centre = sum(pts, Vector()) / len(pts)
    verts = [v.co + v.normal * out for v in bm.verts]
    tris = [tuple(v.index for v in f.verts) for f in bm.faces]
    p.add(MAIN, verts, tris)
    bm.free()
    elbow = body.joint[side + 'ForeArm']
    axis = Axis(elbow, j)
    arm = body.of(side + 'ForeArm', side + 'ForeArmRoll', side + 'Hand', least=0.5)
    L = axis.len
    flare = (0.03 if armour == 'plate' else 0.016) if armour != 'cloth' else 0.012
    stations = [L * s for s in (0.84, 0.92, 1.0, 1.04)]
    wrap(p, MAIN if not variant else TRIM, axis, arm, stations, lambda k: 0.012 + flare * (1 - k / 3) ** 2, window=0.02, limit=0.09, segments=16)
    band(p, TRIM, axis, arm, stations[0], 0.012, 0.012 + flare, window=0.02, limit=0.09, segments=16)
    # Studs along the knuckles.
    outward = Vector((1 if side == 'Left' else -1, 0, 0))
    best = max(pts, key=lambda q: (q - centre).dot(outward))
    for k in (-1.5, -0.5, 0.5, 1.5):
        q = centre + outward * ((best - centre).dot(outward) + out) + Vector((0, -0.005, k * 0.022))
        if variant and armour == 'plate':
            spike(p, TRIM, q, q + outward * 0.03, 0.01, 5)
        elif variant or k == -0.5:
            gem(p, GEM if k == -0.5 else TRIM, q, 0.007, 0.01, 0.01)
    return p, BONES.index(side + 'Hand')


def waist(body):
    hips = body.joint['Hips']
    axis = Axis(Vector((hips.x, hips.y - 0.4, hips.z)), Vector((hips.x, hips.y + 0.4, hips.z)))
    pts = body.of('Hips', 'Spine02', 'Spine01', 'LeftUpLeg', 'RightUpLeg', least=0.6)
    return hips, axis, pts, 0.4 + 0.045


def belt(body, armour, variant):
    p = Piece()
    hips, axis, pts, at = waist(body)
    height = 0.085 if variant else 0.062
    wrap(p, MAIN, axis, pts, [at - height / 2, at - height / 4, at + height / 4, at + height / 2], 0.009, segments=28, window=0.025, limit=0.26, floor=0.08)
    for s in (at - height / 2, at + height / 2):
        band(p, TRIM, axis, pts, s, 0.012, 0.012, segments=28, window=0.025, limit=0.26, floor=0.08)
    r = profile(axis, pts, at, [0], 0.025, 0.26, 0.08)[0]
    buckle = axis.at(at, 0, r + 0.022)
    box(p, TRIM, buckle, 0.085, height + 0.016, 0.014)
    gem(p, GEM, buckle + Vector((0, 0, 0.012)), 0.022, 0.022, 0.009)
    if variant:
        for th in (math.radians(100), math.radians(-135)):
            r = profile(axis, pts, at - 0.03, [th], 0.03, 0.26, 0.08)[0]
            box(p, MAIN, axis.at(at - 0.055, th, r + 0.045), 0.085, 0.1, 0.05, th)
            box(p, TRIM, axis.at(at - 0.01, th, r + 0.05), 0.092, 0.028, 0.056, th)
    return p, BONES.index('Hips')


def legs(body, armour, variant):
    """Returns several pieces, each on its own bone."""
    out = []
    if armour == 'cloth':  # panels hanging from the waist before and behind
        p = Piece()
        hips, axis, _, at = waist(body)
        pts = body.of('Hips', 'Spine02', 'LeftUpLeg', 'RightUpLeg', 'LeftLeg', 'RightLeg', least=0.5)
        knee = body.joint['LeftLeg'].y
        bottom = 0.4 - (hips.y - knee) - (0.16 if variant else 0.02)
        stations = [bottom + (at - bottom) * i / 7 for i in range(8)]
        for middle in (0.0, math.pi):
            half = math.radians(34)
            angles = [middle - half + 2 * half * i / 8 for i in range(9)]
            raw = [profile(axis, pts, s, angles, 0.05, 0.34, 0.09) for s in stations]
            for i in range(len(stations) - 2, -1, -1):  # cloth hangs straight down from whatever it last lay on
                raw[i] = [max(a, b) for a, b in zip(raw[i], raw[i + 1])]
            flat = [max(r[4] * math.cos(angles[4] - middle), 0.09) for r in raw]
            rows = [[axis.at(s, th, max(r, f / max(0.6, math.cos(th - middle))) + 0.02) for th, r in zip(angles, rr)] for s, rr, f in zip(stations, raw, flat)]
            sheet(p, MAIN, rows, False)
            for j in (0, 8):
                sheet(p, TRIM, [[row[j] * 1.0, row[j].lerp(row[4], 0.14)] for row in [[q + (q - axis.at(axis.where(q)[0], 0, 0)).normalized() * 0.005 for q in r] for r in rows]], False)
            sheet(p, TRIM, [[q + (q - axis.at(axis.where(q)[0], 0, 0)).normalized() * 0.005 for q in r] for r in rows[:2]], False)
            gem(p, GEM, rows[3][4] + (rows[3][4] - axis.at(stations[3], 0, 0)).normalized() * 0.008, 0.025, 0.04, 0.012)
        out.append((p, BONES.index('Hips')))
        return out
    for side in ('Left', 'Right'):
        sign = 1 if side == 'Left' else -1
        hip, knee, ankle = body.joint[side + 'UpLeg'], body.joint[side + 'Leg'], body.joint[side + 'Foot']
        thigh, shin = Axis(hip, knee), Axis(knee, ankle)
        upper = body.of(side + 'UpLeg', least=0.55)
        lower = body.of(side + 'Leg', side + 'UpLeg', side + 'Foot', least=0.55)
        arc = (-math.radians(125), math.radians(125)) if armour == 'plate' else None
        p = Piece()
        stations = [thigh.len * s for s in (0.2, 0.36, 0.52, 0.68, 0.84)]
        wrap(p, MAIN, thigh, upper, stations, 0.008, arc, 18, 0.06, 0.125, 0.06)
        for s in (stations[0], stations[-1]) + ((stations[2],) if variant else ()):
            band(p, TRIM, thigh, upper, s, 0.018, 0.013, arc, 18, window=0.06, limit=0.125, floor=0.06)
        out.append((p, BONES.index(side + 'UpLeg')))
        p = Piece()
        stations = [shin.len * s for s in (0.07, 0.19, 0.31, 0.43, 0.54)]
        arc = (-math.radians(100), math.radians(100)) if armour == 'plate' else None
        wrap(p, MAIN, shin, lower, stations, 0.011, arc, 16, 0.03, 0.13, 0.045)
        for s in (stations[0], stations[-1]):
            band(p, TRIM, shin, lower, s, 0.016, 0.016, arc, 16, window=0.03, limit=0.13, floor=0.045)
        r = profile(shin, lower, 0.01, [0], 0.04, 0.13, 0.05)[0]
        cop = shin.at(0.005, 0, r + 0.008)
        lathe(p, TRIM if armour == 'plate' else MAIN, cop - Vector((0, 0, 0.012)), [(0.0, 0.056), (0.014, 0.048), (0.026, 0.028), (0.031, 0.002)], 14, AHEAD, UP)
        if armour == 'plate' and variant:
            spike(p, TRIM, cop + Vector((0, 0, 0.012)), cop + Vector((sign * 0.01, 0.01, 0.07)), 0.014, 5)
        gem(p, GEM, cop + Vector((0, 0, 0.022)), 0.011, 0.014, 0.008)
        out.append((p, BONES.index(side + 'Leg')))
    return out


def trinket(body, armour, variant, side):
    """side 0 hangs on his left hip, 1 on his right."""
    p = Piece()
    hips, axis, pts, at = waist(body)
    th = math.radians(48) * (1 if side == 0 else -1)
    r = max(profile(axis, pts, at - d, [th], 0.04, 0.28, 0.08)[0] for d in (0.0, 0.07, 0.13))
    top, hang = axis.at(at - 0.02, th, r + 0.02), axis.at(at - 0.13, th, r + 0.038)
    spike(p, TRIM, top, hang + UP * 0.03, 0.006, 5)
    lathe(p, TRIM, top, [(-0.008, 0.012), (0.0, 0.016), (0.008, 0.012)], 8)
    if variant == 0:  # a stone in a cage
        gem(p, GEM, hang, 0.026, 0.04, 0.026)
        lathe(p, TRIM, hang, [(0.022, 0.026), (0.034, 0.016), (0.046, 0.004)], 10)
    elif variant == 1:  # a lantern
        lathe(p, TRIM, hang, [(-0.048, 0.004), (-0.04, 0.032), (-0.03, 0.032)], 8)
        lathe(p, TRIM, hang, [(0.024, 0.032), (0.034, 0.03), (0.05, 0.006)], 8)
        gem(p, GEM, hang - UP * 0.003, 0.022, 0.03, 0.022)
        for i in range(4):
            a = i * math.pi / 2 + math.pi / 4
            box(p, MAIN, hang + Vector((math.sin(a) * 0.026, -0.003, math.cos(a) * 0.026)), 0.006, 0.056, 0.006)
    else:  # a little skull
        lathe(p, MAIN, hang, [(-0.012, 0.012), (0.0, 0.03), (0.02, 0.031), (0.033, 0.018), (0.038, 0.002)], 10)
        box(p, MAIN, hang - UP * 0.022, 0.03, 0.022, 0.028)
        for x in (-0.011, 0.011):
            gem(p, GEM, hang + Vector((x, 0.006, 0.029)), 0.007, 0.008, 0.006)
    return p, BONES.index('Hips')


# ------------------------------------------------------------------------------------------------------------------------- cloaks and hats

def cloak(body, variant):
    """0 a cape to the knees, 1 a long cloak to the ankles, 2 a mantle about the shoulders."""
    p = Piece()
    j = body.joint
    shoulder = (j['LeftArm'].y + j['RightArm'].y) / 2
    half = abs(j['LeftArm'].x - j['RightArm'].x) / 2
    mid = j['Spine'].x
    pts = body.of('Hips', 'Spine02', 'Spine01', 'Spine', 'neck', 'LeftShoulder', 'RightShoulder', 'LeftUpLeg', 'RightUpLeg', 'LeftLeg', 'RightLeg', least=0.5)
    bottom = (j['LeftLeg'].y - 0.08, j['LeftFoot'].y + 0.04, shoulder - 0.3)[variant]
    top = shoulder + 0.07
    columns, rows_count = 13, 5 if variant == 2 else 11
    wide_top = half * (1.12 if variant == 2 else 0.98)
    wide_low = half * (1.35, 1.75, 1.4)[variant]

    def behind(x, y):
        near = [q.z for q in pts if abs(q.x - x) < 0.05 and abs(q.y - y) < 0.05]
        return min(near) if near else None

    rows, hang = [], [j['Spine'].z - 0.06] * columns
    for i in range(rows_count):
        k = i / (rows_count - 1)
        y = top + (bottom - top) * k
        width = wide_top + (wide_low - wide_top) * k
        row = []
        for c in range(columns):
            u = c / (columns - 1) * 2 - 1
            x = mid + u * width
            z = behind(x, y)
            if z is not None:
                hang[c] = min(hang[c], z - 0.022)  # cloth hangs straight down from whatever it last lay on
            fold = math.cos(u * math.pi * 3.5) * 0.018 * k
            round_ = (u * u) * (0.07 if i else 0.04) * (1 - k * 0.5)  # the sides come forward round the arms
            row.append(Vector((x, y - (0.02 * u * u if i == 0 else 0), hang[c] + fold + round_ - 0.03 * k)))
        rows.append(row)
    # No column stands much proud of its neighbours, or the cloth would show ridges.
    for row in rows:
        for _ in range(3):
            z = [row[max(0, c - 1)].z * 0.25 + row[c].z * 0.5 + row[min(columns - 1, c + 1)].z * 0.25 for c in range(columns)]
            for c in range(columns):
                row[c].z = min(row[c].z, z[c])
    sheet(p, MAIN, rows, False)
    out = Vector((0, 0, -0.006))
    sheet(p, TRIM, [[q + out for q in rows[-1]], [q + out + UP * 0.035 for q in rows[-1]]], False)
    for c, inward in ((0, 1), (columns - 1, columns - 2)):
        sheet(p, TRIM, [[row[c] + out, row[c].lerp(row[inward], 0.35) + out] for row in rows], False)
    # Over the shoulders, and clasped in front.
    chest = [q for q in pts if abs(q.y - (shoulder - 0.02)) < 0.05 and abs(q.x - mid) < half * 0.7]
    front = max((q.z for q in chest), default=j['Spine'].z + 0.1) + 0.014
    for c in (0, columns - 1):
        start = rows[0][c]
        side = 1 if start.x > mid else -1
        over = Vector((mid + side * half * 0.75, shoulder + 0.085, j['neck'].z + 0.01))
        clasp = Vector((mid + side * half * 0.38, shoulder - 0.015, front))
        sheet(p, MAIN, [[start, rows[0][c + (1 if c == 0 else -1)] ], [over, over + Vector((-side * 0.06, 0.01, 0))], [clasp, clasp + Vector((-side * 0.035, 0.012, 0))]], False)
        gem(p, GEM, clasp + Vector((-side * 0.015, 0, 0.012)), 0.022, 0.022, 0.01)
    if variant == 1:  # a hood, lying back
        hood = [[rows[0][c] + Vector((0, 0.005, -0.012)) for c in range(3, columns - 3)],
                [Vector((rows[0][c].x * 0.8 + mid * 0.2, shoulder - 0.08, rows[0][c].z - 0.09)) for c in range(3, columns - 3)],
                [Vector((rows[0][c].x * 0.25 + mid * 0.75, shoulder - 0.22, rows[2][c].z - 0.03)) for c in range(3, columns - 3)]]
        sheet(p, MAIN, hood, False)
        sheet(p, TRIM, [[q + out for q in hood[1]], [q.lerp(hood[0][i], 0.2) + out * 2 for i, q in enumerate(hood[1])]], False)
    return p, BONES.index('Spine')


def hat(body, variant):
    """0 a wide hat, 1 a feathered one, 2 a pointed one."""
    p = Piece()
    head = body.joint['Head']
    pts = body.of('Head', 'headfront', least=0.6)
    top = max(q.y for q in pts)
    brow = head.y + (top - head.y) * 0.66
    skull = [q for q in pts if q.y > head.y + 0.04]
    crown = [q for q in skull if q.y > brow]
    mid = Vector((head.x, 0, sum(q.z for q in crown) / max(1, len(crown))))
    axis = Axis(Vector((mid.x, head.y, mid.z)), Vector((mid.x, top, mid.z)))
    r = max(profile(axis, skull, brow - head.y, [i * math.pi / 8 for i in range(16)], 0.035, 0.19, 0.085)) + 0.012
    rise = max(0.08, top - brow)
    base = Vector((mid.x, brow, mid.z))
    brim = (0.12, 0.075, 0.105)[variant]
    lathe(p, MAIN, base, [(-0.012, r + brim), (0.0, r + brim * 0.96), (0.012, r + 0.004)], 22)
    if variant == 0:
        lathe(p, MAIN, base, [(0.012, r + 0.004), (rise * 0.8, r * 0.96), (rise + 0.035, r * 0.72), (rise + 0.045, 0.002)], 22)
    elif variant == 1:
        lathe(p, MAIN, base, [(0.012, r + 0.004), (rise, r * 0.9), (rise + 0.07, r * 0.66), (rise + 0.085, 0.002)], 22)
        root = base + Vector((r * 0.85, 0.045, r * 0.3))
        tip = root + Vector((0.04, 0.2, -0.19))
        side = Vector((0.004, 0.035, 0.03))
        bend = root.lerp(tip, 0.5) + UP * 0.06
        sheet(p, GEM, [[root, root], [bend + side, bend - side], [tip, tip]], False)
    else:
        lathe(p, MAIN, base, [(0.012, r + 0.004), (rise * 0.75, r * 0.82), (rise + 0.09, r * 0.48), (rise + 0.19, r * 0.22)], 22)
        spike(p, MAIN, base + UP * (rise + 0.185), base + Vector((0.035, rise + 0.3, -0.1)), r * 0.23)
    lathe(p, TRIM, base, [(0.012, r + 0.01), (0.02, r + 0.014), (0.045, r + 0.006), (0.05, r * 0.98)], 22)
    gem(p, GEM, base + Vector((0, 0.032, r + 0.018)), 0.018, 0.022, 0.01)
    return p, BONES.index('Head')


# ------------------------------------------------------------------------------------------------------------------------- weapons

def rod(piece, zone, z0, z1, r0, r1=None, segments=10):
    """Along the weapon, from z0 to z1, closed at both ends."""
    r1 = r0 if r1 is None else r1
    lathe(piece, zone, Vector((0, 0, z0)), [(0.0, 0.001), (0.0, r0), (z1 - z0, r1), (z1 - z0, 0.001)], segments, AHEAD, UP)


def tube(piece, zone, path, radii, segments=8):
    """Round a line that bends only up and down and fore and aft."""
    rows = []
    for i, q in enumerate(path):
        along = (path[min(i + 1, len(path) - 1)] - path[max(i - 1, 0)]).normalized()
        other = LEFT.cross(along).normalized()
        rows.append([q + (LEFT * math.cos(a) + other * math.sin(a)) * radii[i] for a in [k / segments * 2 * math.pi for k in range(segments)]])
    sheet(piece, zone, rows, True)


def slab(piece, zone, outline, thick):
    """A flat shape in the y z plane, thickest in the middle."""
    middle = sum(outline, Vector()) / len(outline)
    n = len(outline)
    for side in (1, -1):
        verts = [middle + LEFT * side * thick] + list(outline)
        piece.add(zone, verts, [(0, 1 + i, 1 + (i + 1) % n) if side > 0 else (0, 1 + (i + 1) % n, 1 + i) for i in range(n)])


def blade_weapon(variant):
    p = Piece()
    P = lambda y, z: Vector((0, y, z))
    if variant == 0:  # a longsword
        rows = []
        for z, w, t in ((0.12, 0.036, 0.011), (0.2, 0.034, 0.012), (0.72, 0.029, 0.009), (0.86, 0.022, 0.007), (0.97, 0.001, 0.001)):
            rows.append([Vector((t, 0, z)), Vector((0, w, z)), Vector((-t, 0, z)), Vector((0, -w, z))])
        sheet(p, MAIN, rows, True)
        box(p, TRIM, Vector((0, 0, 0.11)), 0.03, 0.22, 0.028)
        for s in (1, -1):
            spike(p, TRIM, P(s * 0.1, 0.11), P(s * 0.15, 0.135), 0.017, 6)
            gem(p, GEM, Vector((s * 0.017, 0, 0.112)), 0.01, 0.018, 0.018)
        rod(p, GRIP, -0.09, 0.1, 0.017)
        lathe(p, TRIM, Vector((0, 0, -0.105)), [(-0.028, 0.002), (-0.018, 0.027), (0.006, 0.027), (0.016, 0.012)], 10, AHEAD, UP)
    elif variant == 1:  # a war axe
        rod(p, GRIP, -0.14, 0.74, 0.019)
        slab(p, MAIN, [P(0.015, 0.54), P(0.09, 0.51), P(0.19, 0.45), P(0.22, 0.55), P(0.225, 0.64), P(0.2, 0.74), P(0.11, 0.69), P(0.015, 0.68)], 0.02)
        spike(p, MAIN, P(-0.02, 0.61), P(-0.15, 0.62), 0.028, 6)
        rod(p, TRIM, 0.52, 0.7, 0.028)
        rod(p, TRIM, -0.16, -0.12, 0.027)
        spike(p, TRIM, Vector((0, 0, 0.73)), Vector((0, 0, 0.83)), 0.018, 6)
        for s in (1, -1):
            gem(p, GEM, Vector((s * 0.03, 0, 0.61)), 0.012, 0.02, 0.02)
    else:  # a mace
        rod(p, GRIP, -0.12, 0.3, 0.019)
        rod(p, TRIM, 0.3, 0.6, 0.017)
        lathe(p, MAIN, Vector((0, 0, 0.66)), [(-0.07, 0.018), (-0.045, 0.048), (0.035, 0.048), (0.065, 0.02)], 12, AHEAD, UP)
        for i in range(6):
            a = i * math.pi / 3
            out = Vector((math.sin(a), math.cos(a), 0))
            at = lambda r, z: out * r + Vector((0, 0, z))
            flange = [at(0.04, 0.6), at(0.095, 0.63), at(0.098, 0.69), at(0.04, 0.73)]
            side = Vector((math.cos(a), -math.sin(a), 0)) * 0.009
            mid_ = sum(flange, Vector()) / 4
            for s in (1, -1):
                p.add(MAIN, [mid_ + side * s] + flange, [(0, 1, 2), (0, 2, 3), (0, 3, 4), (0, 4, 1)] if s > 0 else [(0, 2, 1), (0, 3, 2), (0, 4, 3), (0, 1, 4)])
        spike(p, TRIM, Vector((0, 0, 0.72)), Vector((0, 0, 0.82)), 0.022, 6)
        rod(p, TRIM, -0.15, -0.11, 0.028)
        gem(p, GEM, Vector((0, 0, -0.16)), 0.018, 0.018, 0.018)
    return p


def staff_weapon(variant):
    p = Piece()
    P = lambda y, z: Vector((0, y, z))
    rod(p, MAIN, -0.92, 0.64, 0.019, 0.023)
    rod(p, TRIM, -0.95, -0.88, 0.024)
    rod(p, GRIP, -0.1, 0.1, 0.026)
    rod(p, TRIM, 0.6, 0.66, 0.031)
    if variant == 0:  # a stone held in prongs
        for i in range(4):
            a = i * math.pi / 2
            out = Vector((math.sin(a), math.cos(a), 0))
            foot, knee, tip = Vector((0, 0, 0.65)) + out * 0.022, Vector((0, 0, 0.73)) + out * 0.062, Vector((0, 0, 0.83)) + out * 0.02
            spike(p, TRIM, foot, knee, 0.013, 5)
            spike(p, TRIM, knee, tip, 0.011, 5)
        gem(p, GEM, Vector((0, 0, 0.75)), 0.042, 0.042, 0.062)
    elif variant == 1:  # a crook
        path = [P(0, 0.64), P(0.01, 0.76), P(0.05, 0.86), P(0.12, 0.9), P(0.19, 0.86), P(0.21, 0.79), P(0.17, 0.73), P(0.12, 0.74), P(0.11, 0.78)]
        tube(p, MAIN, path, [0.022, 0.021, 0.02, 0.019, 0.018, 0.017, 0.016, 0.013, 0.008])
        gem(p, GEM, P(0.14, 0.81), 0.022, 0.028, 0.028)
    else:  # an orb in a ring
        gem(p, GEM, Vector((0, 0, 0.79)), 0.06, 0.06, 0.06)
        lathe(p, GEM, Vector((0, 0, 0.79)), [(-0.05, 0.002), (-0.032, 0.039), (0.0, 0.05), (0.032, 0.039), (0.05, 0.002)], 12, AHEAD, UP)
        ring = [P(math.sin(a) * 0.105, 0.79 - math.cos(a) * 0.105) for a in [math.radians(d) for d in range(0, 361, 30)]]
        tube(p, TRIM, ring, [0.012] * len(ring), 6)
        spike(p, TRIM, Vector((0, 0, 0.89)), Vector((0, 0, 0.98)), 0.017, 6)
    return p


def bow_weapon(variant):
    """Its ends are where the string is drawn to: 76.8 cm above and below the grip and 14.3 cm behind it."""
    p = Piece()
    thick = (0.018, 0.02, 0.027)[variant]
    for s in (1, -1):
        path, radii = [], []
        for i in range(13):
            k = i / 12
            z = -0.143 * k * k
            if variant == 0:  # it bellies back and curls forward again at the ends
                z += -0.085 * math.sin(math.pi * k) + 0.05 * math.sin(math.pi * 2 * k) * k
            path.append(Vector((0, s * 0.768 * k, z)))
            radii.append(thick * (1 - 0.6 * k))
        tube(p, MAIN, path, radii)
        tube(p, TRIM, path[-2:], [radii[-2] * 1.35, radii[-1] * 1.6], 8)
        if variant == 2:
            for i in (4, 8):
                spike(p, TRIM, path[i], path[i] + Vector((0, s * 0.02, 0.085)), radii[i] * 0.8, 5)
                tube(p, TRIM, path[i - 1:i + 1], [radii[i - 1] * 1.25, radii[i] * 1.25])
    tube(p, GRIP, [Vector((0, -0.085, -0.002)), Vector((0, 0, 0)), Vector((0, 0.085, -0.002))], [thick * 1.3] * 3)
    for x in (1, -1):
        gem(p, GEM, Vector((x * thick * 1.35, 0.06, 0)), 0.008, 0.016, 0.012)
    return p


WEAPONS = (blade_weapon, staff_weapon, bow_weapon)


# ------------------------------------------------------------------------------------------------------------------------- writing it out

VARIANTS = {HELM: 3, NECK: 2, WRIST: 2, HANDS: 2, BELT: 2, PANTS: 2, TRINKET: 3, CLOAK: 3, HAT: 3}


def build(body, armour, slot, variant, side):
    if slot == HELM:
        return [helm(body, armour, variant)]
    if slot == NECK:
        return [neck(body, armour, variant)]
    if slot == WRIST:
        return [wrist(body, armour, variant, s) for s in ('Left', 'Right')]
    if slot == HANDS:
        return [hands(body, armour, variant, s) for s in ('Left', 'Right')]
    if slot == BELT:
        return [belt(body, armour, variant)]
    if slot == PANTS:
        return legs(body, armour, variant)
    if slot == CLOAK:
        return [cloak(body, variant)]
    if slot == HAT:
        return [hat(body, variant)]
    return [trinket(body, armour, variant, side)]


def main():
    verts, tris, sections = [], [], []

    def write(h, slot, variant, side, piece, bone, origin):
        for zone, (v, t) in sorted(piece.zones.items()):
            sections.append((h, slot, variant, side, zone, bone, len(verts) // 3, len(v), len(tris) // 3, len(t)))
            for p in v:
                q = p - origin
                verts.extend(int(round(c * 10000)) for c in (q.x, q.y, q.z))
            for tri in t:
                tris.extend(tri)

    # Weapons fit any hand: hero -1, with the sort of weapon where the side would be, and no bone.
    for sort, make in enumerate(WEAPONS):
        for variant in range(3):
            write(-1, WEAPON, variant, sort, make(variant), -1, Vector())
    for h, (name, armour) in enumerate(HEROES):
        body = Body(name)
        for slot, count in VARIANTS.items():
            for variant in range(count):
                for side in range(2 if slot == TRINKET else 1):
                    for piece, bone in build(body, armour, slot, variant, side):
                        write(h, slot, variant, side, piece, bone, body.joint[BONES[bone]])
        print(name, 'done')
    path = os.path.join(ROOT, 'Source', 'Eidolon', 'Core', 'GearMeshes.inl')
    rows = lambda data, n: ''.join(','.join(map(str, data[i:i + n])) + ',\n' for i in range(0, len(data), n))
    with open(path, 'w') as fh:
        fh.write('// Written by Art/Tools/gear.py from the hero models. Do not edit by hand.\n')
        fh.write('/** Tenths of a millimetre from the joint, x y z. */\nstatic const short GWearVerts[] = {\n%s};\n' % rows(verts, 30))
        fh.write('static const unsigned short GWearTris[] = {\n%s};\n' % rows(tris, 36))
        fh.write('/** Hero, slot, variant, side, zone, bone, first vertex, vertices, first triangle, triangles. */\n')
        fh.write('static const WearSection GWearSections[] = {\n%s};\n' % ''.join('{%s},\n' % ','.join(map(str, s)) for s in sections))
    print(len(sections), 'sections', len(verts) // 3, 'vertices', len(tris) // 3, 'triangles', os.path.getsize(path), 'bytes')


main()
