"""Closes a hero's hands round a handle, makes what they carry, and writes the files Unreal imports.
Usage: python hero.py Name model.glb OutputFolder   (needs the bpy module; the names are the keys of KIT below)
       python hero.py --rolls old.fbx new.fbx       (only adds the forearm roll bones to a model made before there were any)"""
import sys, os, math
import bpy, bmesh
import numpy as np
from mathutils import Vector, Matrix

NAME, SRC, OUT = sys.argv[1], os.path.abspath(sys.argv[2]), os.path.abspath(sys.argv[3])
KNUCKLE, HANDLE_H, WRAP, SKIN = .102, .043, .031, .012  # metres from the wrist, and out from the palm


def add_rolls(mesh, arm):
    """A second bone down each forearm, from the elbow. The game turns it with the upper arm and the forearm's own bone with the hand,
    and the skin between is shared out, so that turning a hand over winds gradually along the arm instead of pinching the elbow."""
    bpy.context.view_layer.objects.active = arm; bpy.ops.object.mode_set(mode='EDIT')
    for side in ('Left', 'Right'):
        fore, hand = arm.data.edit_bones[side + 'ForeArm'], arm.data.edit_bones[side + 'Hand']
        roll = arm.data.edit_bones.new(side + 'ForeArmRoll'); roll.parent = fore; roll.head = fore.head; roll.tail = fore.head.lerp(hand.head, .5); roll.roll = fore.roll
    bpy.ops.object.mode_set(mode='OBJECT')
    for side in ('Left', 'Right'):
        forearm = mesh.vertex_groups[side + 'ForeArm']; roll = mesh.vertex_groups.new(name=side + 'ForeArmRoll')
        elbow, wrist = arm.data.bones[side + 'ForeArm'].head_local, arm.data.bones[side + 'Hand'].head_local; along = wrist - elbow
        for v in mesh.data.vertices:
            weight = next((g.weight for g in v.groups if g.group == forearm.index), 0.)
            if weight <= 0: continue
            k = min(1., max(0., 1 - (v.co - elbow).dot(along) / along.length_squared / .75)); k = k * k * (3 - 2 * k)  # all of it at the elbow, none near the wrist
            if k > 0: roll.add([v.index], weight * k, 'REPLACE'); forearm.add([v.index], weight * (1 - k), 'REPLACE')


def export(objs, path):
    bpy.ops.object.select_all(action='DESELECT')
    for o in objs: o.select_set(True)
    bpy.context.view_layer.objects.active = objs[-1]
    bpy.ops.export_scene.fbx(filepath=path, use_selection=True, object_types={'ARMATURE', 'MESH'}, add_leaf_bones=False, bake_anim=False, mesh_smooth_type='FACE', path_mode='STRIP', use_tspace=False)


if NAME == '--rolls':
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.fbx(filepath=SRC)
    mesh, arm = [next(o for o in bpy.data.objects if o.type == kind) for kind in ('MESH', 'ARMATURE')]
    if 'LeftForeArmRoll' not in arm.data.bones:
        # It was written in centimetres, which the importer reads back as a hundredth the size. Put that right before writing it again.
        arm.name = 'Root'; arm.scale = (1, 1, 1); add_rolls(mesh, arm); bpy.context.scene.unit_settings.scale_length = .01
        export([mesh, arm], OUT)
    sys.exit()


def fist(mesh, arm, side):
    """Bend the fingers round a rod across the palm. Returns the rod's middle, its direction and the way the hand points."""
    s = 1 if side == 'Right' else -1
    group = {mesh.vertex_groups[side + 'Hand'].index}
    wrist = np.array(arm.data.bones[side + 'Hand'].head_local)
    verts = [v for v in mesh.data.vertices if sum(g.weight for g in v.groups if g.group in group) > .02]
    ids = np.array([v.index for v in verts]); P = np.array([v.co for v in verts])
    f = P[P[:, 2] < np.quantile(P[:, 2], .12)].mean(0) - wrist
    flat = P[((P - wrist) @ (f / np.linalg.norm(f)) > .05) & (P[:, 1] > -.12)]
    n = np.linalg.svd(flat - flat.mean(0), full_matrices=False)[2][2]; n *= np.sign(n[0] * s)
    f -= n * (f @ n); f /= np.linalg.norm(f)
    a = np.cross(f, n); a *= np.sign(-a[1])
    basis = np.stack([f, n, a])

    def curl(c):
        c = c.copy(); x, h, t = c[:, 0].copy(), c[:, 1].copy(), c[:, 2].copy()
        thumb = ((h > .043) & (x > .02)) | (t > .0705)
        go = np.clip((x - .03) / .06, 0, 1) * thumb; ang = -go * .42
        dx, dt = x - .03, t - .062
        c[:, 0] = np.where(thumb, .03 + dx * np.cos(ang) - dt * np.sin(ang), c[:, 0])
        c[:, 2] = np.where(thumb, .062 + dx * np.sin(ang) + dt * np.cos(ang), c[:, 2])
        c[:, 1] = np.where(thumb, h + go * .006, c[:, 1])
        turn = np.clip((x - KNUCKLE) / WRAP, 0, 3.75); on = (x > KNUCKLE) & ~thumb
        r = HANDLE_H - h
        c[:, 0] = np.where(on, KNUCKLE + r * np.sin(turn), c[:, 0])
        c[:, 1] = np.where(on, HANDLE_H - r * np.cos(turn), c[:, 1])
        return c

    local = (P - wrist) @ basis.T
    done = curl(local) @ basis + wrist
    # Carry the normals through the same bend.
    normal = np.array([mesh.data.vertices[i].normal for i in ids]) @ basis.T; e = 1e-4
    J = np.stack([(curl(local + np.eye(3)[k] * e) - curl(local)) / e for k in range(3)], 2)
    N = np.linalg.solve(np.transpose(J, (0, 2, 1)) + np.eye(3) * 1e-6, normal[..., None])[..., 0]
    N /= np.maximum(1e-9, np.linalg.norm(N, axis=1, keepdims=True))
    return ids, done, N @ basis, basis.T @ np.array([KNUCKLE - .002, HANDLE_H, 0.]), a, f


def close_fist(mesh, arm, side):
    """The same for any size of hand: the fingertips show which way the palm faces, and the mesh itself where the thumb begins."""
    s = 1 if side == 'Right' else -1; g = mesh.vertex_groups[side + 'Hand'].index; wrist = np.array(arm.data.bones[side + 'Hand'].head_local)
    V = np.array([v.co for v in mesh.data.vertices]); held = np.array([any(x.group == g and x.weight > .02 for x in v.groups) for v in mesh.data.vertices])
    if NAME in CLOAKED:
        # Cloaks and hanging sleeves are tied to the hand's bone too. A hand lies along the line of the forearm.
        line = wrist - np.array(arm.data.bones[side + 'ForeArm'].head_local); line /= np.linalg.norm(line)
        along = (V - wrist) @ line; out = np.linalg.norm(V - wrist - np.outer(along, line), axis=1)
        held &= (along > -.05) & (along < CLOAKED[NAME]) & (out < CLOAKED[NAME] * .5)
    P = V[held]
    f = P[P[:, 2] < np.quantile(P[:, 2], .12)].mean(0) - wrist; f /= np.linalg.norm(f)
    x = (P - wrist) @ f; long = np.quantile(x, .995); tips = P[x > .62 * long]; c = tips - tips.mean(0); c -= np.outer(c @ f, f)
    a = np.linalg.svd(c, full_matrices=False)[2][0]; a *= np.sign(-a[1])
    if NAME in CLOAKED and -a[1] < .6: a = np.array((0., -1., 0.)) + f * f[1]; a /= np.linalg.norm(a)  # fingers pressed together: the thumb side is forward
    n = np.cross(a, f); flip = np.sign(n[0] * s); n *= flip
    basis = np.stack([f, n, a]); k = long / .214; L = (V - wrist) @ basis.T
    near_hand = (L[:, 0] > .02) & (np.linalg.norm(V - wrist, axis=1) < .27 * k)
    if NAME in CLOAKED: near_hand &= (np.abs(L[:, 1]) < .09 * k) & (np.abs(L[:, 2]) < .11 * k)
    ids = np.where(held | near_hand)[0]; L = L[ids]; x, h, t = L.T; at = {v: i for i, v in enumerate(ids)}
    # Cut the hand across, further and further back, for as long as the thumb stays apart from the fingers.
    near = [[] for _ in ids]; seam = {}
    for e in mesh.data.edges:
        i, j = at.get(e.vertices[0]), at.get(e.vertices[1])
        if i is not None and j is not None: near[i].append(j); near[j].append(i)
    for i, q in enumerate(np.round(V[ids], 5)): seam.setdefault(tuple(q), []).append(i)
    for same in seam.values():
        for i in same[1:]: near[same[0]].append(i); near[i].append(same[0])
    band = (x > .38 * long) & (x < .74 * long); tip = np.where(band, t + .6 * h, -9).argmax(); far = set(np.where(x > .8 * long)[0]); thumb, last = {tip}, x[tip]
    for cut in np.linspace(x[tip] - .004, .25 * long, 40):
        seen, todo = {tip}, [tip]
        while todo:
            for j in near[todo.pop()]:
                if j not in seen and x[j] > cut: seen.add(j); todo.append(j)
        if seen & far or len(seen) > .4 * len(ids): break
        thumb, last = seen, cut
    is_thumb = np.zeros(len(ids), bool); is_thumb[list(thumb)] = True
    seen, todo = set(far), list(far)
    while todo:
        for j in near[todo.pop()]:
            if j not in seen and x[j] > last: seen.add(j); todo.append(j)
    gap = lambda A: np.sqrt(((L[:, None] - L[None, sorted(A)]) ** 2).sum(2)).min(1)
    loose = (x > last) & ~is_thumb; loose[list(seen)] = False; is_thumb |= loose & (gap(thumb) < gap(seen)); T = L[is_thumb]; root = T[T[:, 0] <= np.quantile(T[:, 0], .25)].mean(0)
    away = np.sqrt(((L[:, None] - T[None]) ** 2).sum(2)).min(1); follow = np.clip(1 - away / (.026 * k), 0, 1) * (x < .60 * long); follow[is_thumb] = 1
    if len(T) < 4: follow[:] = 0  # lying against the fingers, and not to be told from them: leave it there
    knuckle = .485 * long; finger = ~is_thumb & (x > knuckle - .012 * k)
    # The line down the middle of each finger, so that all four close to the same tightness however they were bent.
    core = h.copy()
    for i in np.where(finger)[0]:
        by = finger & (abs(x - x[i]) < .017 * k) & (abs(t - t[i]) < .0085 * k); core[i] = (h[by].min() + h[by].max()) / 2
    base = np.median(core[finger & (x < knuckle + .02 * k)]); rod, wrap = base + .0255 * GIRTH, .0268 * GIRTH
    print(NAME, side, 'long %.3f thumb %d middle %.3f rod %.3f wrap %.3f' % (long, is_thumb.sum(), base, rod, wrap))

    def curl(c):
        c = c.copy(); x, h, t = c.T.copy(); on = (x > knuckle) & ~is_thumb
        turn = np.clip((x - knuckle) / wrap, 0, 4.1); r = rod - h; close = np.clip(turn / .9, 0, 1); r = r + ((.0250 + .0012 * turn) * GIRTH - (h - core) - r) * close * close * (3 - 2 * close)
        c[:, 0] = np.where(on, knuckle + r * np.sin(turn), x); c[:, 1] = np.where(on, rod - r * np.cos(turn), h)
        # The thumb lies down along the front of the closed fingers.
        way = T[T[:, 0] >= np.quantile(T[:, 0], .85)].mean(0) - root; way /= max(1e-9, np.linalg.norm(way)); goal = np.array([.62, .36, -.42]); goal /= np.linalg.norm(goal)
        axis = np.cross(way, goal); full = np.arctan2(np.linalg.norm(axis), way @ goal); axis /= max(1e-9, np.linalg.norm(axis)); ang = (full * THUMB * follow)[:, None]; q = np.stack([x, h, t], 1) - root
        bent = q * np.cos(ang) + np.cross(axis, q) * np.sin(ang) + axis * (q @ axis)[:, None] * (1 - np.cos(ang)) + root
        return np.where((follow > 0)[:, None] & ~on[:, None], bent, c)
    done = curl(L) @ basis + wrist
    normal = np.array([mesh.data.vertices[i].normal for i in ids]) @ basis.T; e = 1e-4
    J = np.stack([(curl(L + np.eye(3)[j] * e) - curl(L)) / e for j in range(3)], 2); N = np.linalg.solve(np.transpose(J, (0, 2, 1)) + np.eye(3) * 1e-6, normal[..., None])[..., 0]; N /= np.maximum(1e-9, np.linalg.norm(N, axis=1, keepdims=True))
    mid = np.median(t[~is_thumb & (x > knuckle)])
    assert np.isfinite(done).all() and np.isfinite(N).all(), 'a vertex of the hand is lost'
    return ids, done, N @ basis, basis.T @ np.array([knuckle - .002, rod, mid]), a, f


def loose_hand(mesh, arm, side):
    """Long thin fingers under a hanging sleeve are left as they were modelled, resting round the staff. Returns what close_fist does.
    The bone called the wrist is well inside the sleeve, so the palm is further from it than in a bare arm."""
    s = 1 if side == 'Right' else -1; wrist = np.array(arm.data.bones[side + 'Hand'].head_local)
    f = np.array(arm.data.bones[side + 'Hand_End'].head_local) - wrist; f /= np.linalg.norm(f)
    if NAME == 'Vael' and side == 'Right':
        # That hand is lost in its sleeve and its bone points anywhere. The other one mirrored is right.
        f = np.array(arm.data.bones['LeftHand_End'].head_local) - np.array(arm.data.bones['LeftHand'].head_local); f /= np.linalg.norm(f); f[0] = -f[0]
    a = np.array((0., -1., 0.)); a -= f * (a @ f); a /= np.linalg.norm(a); n = np.cross(a, f); n *= np.sign(n[0] * s)
    return np.array([], int), np.zeros((0, 3)), np.zeros((0, 3)), f * .165 + n * .035, a, f


# The bosses, and how far from the wrist their hands really reach, in metres.
CLOAKED = {'Rusk': .23, 'Gristle': .27, 'Brannoc': .23, 'Malreth': .23, 'Mudgett': .23, 'Grole': .30, 'Harrow': .28,
           'Hookwarden': .34, 'Bloatwarden': .37}
LOOSE = {'Ysolde', 'Vael', 'Magister'}
ROBED = {'Ysolde', 'Vael', 'Magister', 'Chaplain', 'Housemaid'}
THUMB, GIRTH = .8, {'Warden': 1.9, 'Grole': 1.6, 'Gristle': 1.35, 'Hookwarden': 1.5, 'Bloatwarden': 1.7}.get(NAME, 1.)  # how far the thumb folds, and how thick a handle and fingers the fist has to close round


def material(name, colour, metal, rough):
    m = bpy.data.materials.new(name); m.use_nodes = True; b = m.node_tree.nodes['Principled BSDF']
    b.inputs['Base Color'].default_value = (*colour, 1); b.inputs['Metallic'].default_value = metal; b.inputs['Roughness'].default_value = rough
    return m


def ring(bm, y, pts): return [bm.verts.new((x, -y, z)) for x, z in pts]
def disc(r, n=14): return [(r * math.cos(i * math.tau / n), r * math.sin(i * math.tau / n)) for i in range(n)]
def box(w, h, c): return [(w - c, h), (w, h - c), (w, c - h), (w - c, -h), (c - w, -h), (-w, c - h), (-w, h - c), (c - w, h)]


def skin(bm, rings, mat, cap=True):
    for a, b in zip(rings, rings[1:]):
        k = len(a)
        for i in range(k): bm.faces.new((a[i], a[(i + 1) % k], b[(i + 1) % k], b[i])).material_index = mat
    if cap:
        bm.faces.new(rings[0][::-1]).material_index = mat; bm.faces.new(rings[-1]).material_index = mat


def finish(bm, name, mats, unwrap=True):
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    me = bpy.data.meshes.new(name); bm.to_mesh(me); bm.free()
    for m in mats: me.materials.append(m)
    o = bpy.data.objects.new(name, me); bpy.context.collection.objects.link(o)
    bpy.context.view_layer.objects.active = o; o.select_set(True); bpy.ops.object.shade_smooth_by_angle(angle=math.radians(32)); o.select_set(False)
    if not unwrap: return o
    # Simple unwrap, so that Unreal has something to light with.
    bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.uv.smart_project(); bpy.ops.object.mode_set(mode='OBJECT')
    return o


def iron(): return material('Iron', (.23, .235, .245), 1, .48)
def leather(): return material('Leather', (.055, .033, .021), 0, .8)
def wood(): return material('Wood', (.16, .085, .042), 0, .7)
def bone(): return material('Bone', (.52, .46, .33), 0, .6)


def haft(bm, low, high, r, wrap=(-.10, .10)):
    """A wooden pole along the line of the hands, bound in leather where it is held. Material 0 is leather, 1 wood."""
    rod(bm, [(y, 0, 0, r * (1.0 + .04 * math.sin(y * 23))) for y in np.linspace(low, high, 40)], 1, 10)
    rod(bm, [(y, 0, 0, r + .0018 + .0009 * (i % 2)) for i, y in enumerate(np.linspace(wrap[0], wrap[1], 23))], 0, 10)


def ball(bm, y, x, z, r, mat, n=8):
    rod(bm, [(y - r * math.cos(a), x, z, max(.0006, r * math.sin(a))) for a in np.linspace(0, math.pi, n)], mat, 10)


def slab(bm, outline, half, mat, y0=0.):
    """A flat shape in the plane of forward and up, ground thinner towards its rim: points are (forward, up)."""
    mid = np.mean(outline, 0)
    rows = [[bm.verts.new((s * half * k, -(y0 + mid[0] + (y - mid[0]) * q), mid[1] + (z - mid[1]) * q)) for y, z in outline] for s, q, k in ((0, 1, 1), (1, .8, 1), (1, .05, 1.1))]
    back = [[bm.verts.new((s * half * k, -(y0 + mid[0] + (y - mid[0]) * q), mid[1] + (z - mid[1]) * q)) for y, z in outline] for s, q, k in ((0, 1, 1), (-1, .8, 1), (-1, .05, 1.1))]
    n = len(outline)
    for loops in (rows, back):
        for a, b in zip(loops, loops[1:]):
            for i in range(n): bm.faces.new((a[i], a[(i + 1) % n], b[(i + 1) % n], b[i])).material_index = mat
        bm.faces.new(loops[-1]).material_index = mat
    bmesh.ops.remove_doubles(bm, verts=[v for loops in (rows, back) for v in loops[0]], dist=1e-6)


def great_axe():
    """A gatekeeper's axe with a crescent blade either side."""
    bm = bmesh.new(); haft(bm, -.46, .80, .019, (-.34, .09))
    for s in (1, -1):
        slab(bm, [(.55, s * .02), (.50, s * .09), (.40, s * .17), (.47, s * .235), (.62, s * .262), (.77, s * .235), (.84, s * .16), (.73, s * .09), (.69, s * .02)], .0085, 2)
    rod(bm, [(y, 0, 0, r) for y, r in ((.52, .027), (.55, .033), (.69, .033), (.72, .026))], 2)
    slab(bm, [(.78, .026), (.84, .016), (.95, 0), (.84, -.016), (.78, -.026)], .009, 2)
    ball(bm, -.47, 0, 0, .030, 2)
    return finish(bm, 'GreatAxe', [leather(), wood(), iron()])


def mallet():
    """A cooper's mallet: a small cask's worth of wood on the end of a stick, hooped with iron."""
    bm = bmesh.new(); haft(bm, -.14, .50, .018)
    for z0, z1, r, mat in ((-.125, -.108, .086, 2), (-.108, -.065, .092, 1), (-.065, -.045, .098, 2), (-.045, .045, .100, 1), (.045, .065, .098, 2), (.065, .108, .092, 1), (.108, .125, .086, 2)):
        a = [bm.verts.new((r * math.cos(q), -(.50 + r * math.sin(q)), z0)) for q in np.arange(18) * math.tau / 18]
        b = [bm.verts.new((r * math.cos(q), -(.50 + r * math.sin(q)), z1)) for q in np.arange(18) * math.tau / 18]
        skin(bm, [a, b], mat)
    ball(bm, -.15, 0, 0, .026, 2)
    return finish(bm, 'CaskMallet', [leather(), wood(), iron()])


def spear():
    """A boar spear: a broad leaf of iron with a bar under it, so that nothing runs up the shaft."""
    bm = bmesh.new(); haft(bm, -.72, .98, .016, (-.16, .12))
    slab(bm, [(1.00, .022), (1.08, .062), (1.17, .052), (1.34, 0), (1.17, -.052), (1.08, -.062), (1.00, -.022)], .009, 2)
    rod(bm, [(y, 0, 0, r) for y, r in ((.93, .019), (.97, .024), (1.02, .016))], 2)
    rod(bm, [(.945, 0, z, r) for z, r in ((-.085, .006), (-.06, .009), (0, .011), (.06, .009), (.085, .006))], 2, 8)
    rod(bm, [(y, 0, 0, r) for y, r in ((-.78, .006), (-.75, .020), (-.71, .019))], 2)
    return finish(bm, 'BoarSpear', [leather(), wood(), iron()])


def pitchfork():
    bm = bmesh.new(); haft(bm, -.70, .82, .017, (-.14, .10))
    rod(bm, [(y, 0, 0, r) for y, r in ((.76, .020), (.83, .023), (.86, .014))], 2)
    rod(bm, [(.87, 0, z, .0105) for z in np.linspace(-.12, .12, 9)], 2, 8)
    for z, reach in ((-.115, .30), (0, .34), (.115, .30)):
        rod(bm, [(.87 + reach * k / 8, .035 * math.sin(k / 8 * math.pi * .8), z * (1 - .12 * k / 8), .0105 - .0085 * (k / 8) ** 2) for k in range(9)], 2, 8)
    return finish(bm, 'Pitchfork', [leather(), wood(), iron()])


def greatsword():
    """The king's sword: longer and broader than a knight's, with a crowned crossguard."""
    bm = bmesh.new()
    def blade(w, t): return [(0, w), (t, w * .55), (t * .55, w * .2), (t * .55, -w * .2), (t, -w * .55), (0, -w), (-t, -w * .55), (-t * .55, -w * .2), (-t * .55, w * .2), (-t, w * .55)]
    rows = [ring(bm, y, blade(w, t)) for y, w, t in ((.14, .046, .009), (.20, .062, .009), (.26, .050, .009), (.55, .048, .0085), (1.00, .044, .0075), (1.34, .046, .007), (1.48, .030, .0055), (1.60, .002, .001))]
    skin(bm, rows, 2)
    skin(bm, [ring(bm, -.33 + .46 * k / 44, disc(.0158 + .0016 * (k % 2))) for k in range(45)], 0)
    ball(bm, -.375, 0, 0, .043, 2)
    rod(bm, [(.135 + .09 * abs(z / .21) ** 2.2, 0, z, .019 - .009 * abs(z / .21)) for z in np.linspace(-.21, .21, 21)], 2, 10)
    for z in (-.21, .21): ball(bm, .225, 0, z, .022, 2)
    for z, h in ((-.05, .07), (0, .11), (.05, .07)): slab(bm, [(.13, z - .018), (.13 + h, z), (.13, z + .018)], .013, 2)
    return finish(bm, 'KingSword', [leather(), wood(), iron()])


def meat_hook():
    bm = bmesh.new(); haft(bm, -.16, .36, .021, (-.12, .11))
    rod(bm, [(y, 0, 0, r) for y, r in ((.33, .026), (.40, .030), (.43, .022))], 2)
    bend = [(.42 + .12 * k / 6, 0, 0, .022) for k in range(6)]
    bend += [(.54 + .17 * math.sin(a), 0, -.17 * (1 - math.cos(a)), .022 - .019 * (a / 4.4) ** 2) for a in np.linspace(0, 4.4, 36)]
    rod(bm, bend, 2, 10)
    for i in range(5):  # a few links swinging from the butt
        c = (-.19 - .045 * i, 0, 0)
        rod(bm, [(c[0] + .032 * math.cos(q), .018 * math.sin(q) * (i % 2), .018 * math.sin(q) * (1 - i % 2), .0055) for q in np.linspace(0, math.tau, 17)], 2, 6)
    return finish(bm, 'MeatHook', [leather(), wood(), iron()])


def maul():
    """An iron block studded with blunt spikes, on a haft wrapped in chain."""
    bm = bmesh.new(); haft(bm, -.18, .56, .022, (-.13, .12))
    head = [[bm.verts.new((x, -(.62 + y), z)) for x, y in box(w, l, .016)] for z, w, l in ((-.15, .060, .066), (-.138, .074, .080), (-.09, .074, .080), (-.075, .064, .070), (.075, .064, .070), (.09, .074, .080), (.138, .074, .080), (.15, .060, .066))]
    skin(bm, head, 2)
    for z in (-.15, .15):
        for y, x in ((.62, 0), (.655, .035), (.585, .035), (.655, -.035), (.585, -.035)):
            rod(bm, [(y, x, z, .016), (y, x, z * 1.3, .002)], 2, 6)
    rod(bm, [(y, .026 * math.cos(y * 62), .026 * math.sin(y * 62), .0065) for y in np.linspace(.17, .52, 130)], 2, 6)
    ball(bm, -.19, 0, 0, .034, 2)
    return finish(bm, 'SpikedMaul', [leather(), wood(), iron()])


def cantor_staff():
    """Silver-pale rod ending in a tuning fork."""
    bm = bmesh.new(); rod(bm, [(y, 0, 0, .0115 + .0012 * math.sin(y * 30)) for y in np.linspace(-.98, .66, 60)], 2, 10)
    rod(bm, [(y, 0, 0, .0140 + .0009 * (i % 2)) for i, y in enumerate(np.linspace(-.085, .085, 21))], 0)
    ball(bm, .68, 0, 0, .030, 2)
    for s in (-1, 1): rod(bm, [(.70 + .03 * min(1, k / 3) + .24 * max(0, k - 3) / 7, 0, s * .048 * math.sin(min(1, k / 3) * math.pi / 2), .0085) for k in range(11)], 2, 8)
    for y in (-.6, .3, .55): rod(bm, [(y - .012, 0, 0, .017), (y + .012, 0, 0, .017)], 2, 10)
    return finish(bm, 'CantorStaff', [leather(), wood(), iron()])


def grave_staff():
    """A sexton's black stick with a skull lashed to its head."""
    bend = lambda y: (.014 * math.sin(y * 4.1), .012 * math.sin(y * 5.3 + 1)); bm = bmesh.new()
    path = []
    for k in range(61):
        y = -.98 + 1.66 * k / 60; off = max(0., min(1., (abs(y) - .10) / .22)); x, z = bend(y); path.append((y, x * off, z * off, .0145 + .002 * max(0, y)))
    rod(bm, path, 1); rod(bm, [(y, 0, 0, .0175 + .0009 * (i % 2)) for i, y in enumerate(np.linspace(-.085, .085, 21))], 0)
    x, z = bend(.68)
    ball(bm, .755, x, z, .068, 2, 12)
    rod(bm, [(.70, x + .02, z, .036), (.665, x + .03, z, .026), (.66, x + .03, z, .004)], 2, 8)
    for s in (-1, 1): ball(bm, .755, x + .058, z + s * .025, .019, 0)
    for k in range(3): rod(bm, [(.66 + .012 * k + .006 * math.cos(q), x + .02 * math.cos(q), z + .02 * math.sin(q), .0045) for q in np.linspace(0, math.tau, 15)], 0, 6)
    for s in (-1, 1): rod(bm, [(.66 + .20 * k / 8, x - .03 * k / 8, z + s * (.02 + .10 * math.sin(k / 8 * 2.2)), .011 - .009 * k / 8) for k in range(9)], 1, 8)
    return finish(bm, 'GraveStaff', [leather(), wood(), bone()])


def cutlass():
    """A watchman's short sword: a slightly curved blade and a plain bow over the knuckles."""
    bm = bmesh.new()
    def blade(y, w, t, lift): return [bm.verts.new((x, -y, z + lift)) for x, z in ((0, w), (t, w * .3), (t * .7, -w * .5), (0, -w), (-t * .7, -w * .5), (-t, w * .3))]
    rows = [blade(y, w, t, .09 * max(0., (y - .2) / .7) ** 2) for y, w, t in ((.10, .022, .006), (.24, .025, .006), (.45, .028, .0058), (.64, .033, .0052), (.76, .030, .0045), (.84, .018, .003), (.885, .002, .001))]
    skin(bm, rows, 2)
    skin(bm, [ring(bm, -.115 + .21 * k / 20, disc(.0150 + .0016 * (k % 2))) for k in range(21)], 0)
    ball(bm, -.135, 0, 0, .026, 2)
    rod(bm, [(.10, 0, z, .011) for z in (-.055, -.03, .03, .055)], 2, 8)
    rod(bm, [(.105 - .23 * k / 14, 0, -.03 - .05 * math.sin(math.pi * k / 14), .006) for k in range(15)], 2, 8)
    return finish(bm, 'Cutlass', [leather(), wood(), iron()])


def broom():
    """A yard broom: a besom of birch twigs on a long handle."""
    bm = bmesh.new(); haft(bm, -.66, .62, .016, (-.13, .10)); rng = np.random.default_rng(7)
    for i in range(46):
        a, spread = rng.uniform(0, math.tau), math.sqrt(rng.random())
        rod(bm, [(.60 + k * (.36 + .10 * rng.random()) / 4, math.cos(a) * spread * (.022 + .085 * k / 4), math.sin(a) * spread * (.022 + .085 * k / 4), .0052 - .0034 * k / 4) for k in range(5)], 1, 5)
    for y in (.63, .69): rod(bm, [(y - .012, 0, 0, .038), (y + .012, 0, 0, .038)], 2, 12)
    return finish(bm, 'Broom', [leather(), wood(), iron()])


def candle_staff():
    """A magister's staff with three candles in an iron crown."""
    bm = bmesh.new(); haft(bm, -.95, .66, .014, (-.085, .085))
    rod(bm, [(y, 0, 0, r) for y, r in ((.63, .018), (.67, .032), (.69, .014))], 2)
    for z in (-1, 0, 1):
        top = .80 if z == 0 else .755
        if z: rod(bm, [(.665 + .04 * math.sin(k / 8 * math.pi / 2), 0, z * .10 * math.sin(k / 8 * math.pi / 2), .0065) for k in range(9)], 2, 8)
        rod(bm, [(y, 0, z * .10, r) for y, r in ((top - .100, .006), (top - .092, .024), (top - .084, .012))], 2, 10)
        rod(bm, [(y, 0, z * .10, r) for y, r in ((top - .085, .012), (top - .02, .0115), (top - .012, .006))], 1, 10)
        rod(bm, [(top - .014 + .012 * k / 3, 0, z * .10, .0018) for k in range(4)], 0, 5)
    ball(bm, -.97, 0, 0, .024, 2)
    return finish(bm, 'CandleStaff', [leather(), bone(), iron()])


def book():
    """A heavy bound book, held by its spine, with iron corners."""
    bm = bmesh.new()
    def block(y0, y1, x, z0, z1, mat):
        v = [bm.verts.new((sx, -y, z)) for y in (y0, y1) for sx, z in ((-x, z0), (x, z0), (x, z1), (-x, z1))]
        for f in ((0, 1, 2, 3), (7, 6, 5, 4), (0, 4, 5, 1), (1, 5, 6, 2), (2, 6, 7, 3), (3, 7, 4, 0)): bm.faces.new([v[i] for i in f]).material_index = mat
    block(-.07, .19, .030, -.026, -.014, 0)  # the spine
    for s in (-1, 1):
        v0 = len(bm.verts)
        block(-.075, .195, .0045, -.026, .170, 0)
        for v in list(bm.verts)[v0:]: v.co.x += s * .032
        for y in (-.065, .175):
            for z in (-.014, .158):
                v0 = len(bm.verts)
                block(y - .012, y + .012, .0025, z - .012, z + .012, 2)
                for v in list(bm.verts)[v0:]: v.co.x += s * .0385
    block(-.066, .186, .027, -.014, .162, 1)  # the pages
    return finish(bm, 'Book', [leather(), bone(), iron()])


def sword():
    """Plain worn iron, two-handed. Points along -Y (forward), edge up; the origin is the middle of the right hand."""
    bm = bmesh.new()
    def blade(w, t): return [(0, w), (t, w * .55), (t * .55, w * .16), (t * .55, -w * .16), (t, -w * .55), (0, -w), (-t, -w * .55), (-t * .55, -w * .16), (-t * .55, w * .16), (-t, w * .55)]
    rng = np.random.default_rng(4)
    rows = [ring(bm, .13, blade(.040, .0075))]
    for k in range(1, 17):  # a few nicks along the edge
        y = .13 + 1.08 * k / 16; rows.append(ring(bm, y, blade(.040 - .009 * k / 16 - rng.random() * .0016, .0075 - .002 * k / 16)))
    rows.append(ring(bm, 1.30, blade(.018, .0045))); rows.append(ring(bm, 1.375, blade(.002, .001))); skin(bm, rows, 0)
    grip = []
    for k in range(45): grip.append(ring(bm, -.31 + .415 * k / 44, disc(.0150 + .0016 * (k % 2) + .0015 * math.sin(math.pi * k / 44))))
    skin(bm, grip, 1)
    skin(bm, [ring(bm, y, disc(r)) for y, r in ((-.375, .012), (-.368, .024), (-.35, .031), (-.33, .029), (-.315, .018))], 0)
    # The crossguard runs along the edge direction and droops towards the blade.
    prev = []
    for k in range(13):
        z = -.135 + .27 * k / 12; q = abs(z) / .135; y0 = .117 + .018 * q * q; hw, hl = .0135 - .003 * q, .013 + .004 * (q > .9)
        prev.append([bm.verts.new((x, -(y0 + y), z)) for x, y in ((-hw, -hl), (hw, -hl), (hw, hl), (-hw, hl))])
    skin(bm, prev, 0)
    return finish(bm, 'IronSword', [iron(), leather()])


def hammer():
    """Plain iron block on a wooden haft, one-handed. Points along -Y with a striking face up; the origin is the middle of the right hand."""
    bm = bmesh.new()
    skin(bm, [ring(bm, y, disc(r)) for y, r in ((-.150, .013), (-.146, .0195), (-.128, .0205), (-.105, .0165), (0, .0165), (.12, .0155), (.30, .0150), (.44, .0155), (.522, .0155))], 1)
    # The socket that grips the haft, then the head crosswise on the end.
    skin(bm, [ring(bm, y, box(w, w, .006)) for y, w in ((.355, .0185), (.360, .0215), (.385, .0225), (.40, .026))], 0)
    head = []
    for z, w, l in ((-.098, .031, .041), (-.092, .037, .047), (-.060, .037, .047), (-.050, .033, .042), (.050, .033, .042), (.060, .037, .047), (.092, .037, .047), (.098, .031, .041)):
        head.append([bm.verts.new((x, -(.445 + y), z)) for x, y in box(w, l, .009)])
    skin(bm, head, 0)
    return finish(bm, 'IronHammer', [iron(), wood()])


def shield():
    """Small wooden heater shield. Faces along -Y with its point down (-Z); the origin is the middle of the left hand's grip."""
    bm = bmesh.new(); H, W, FRONT, CURVE = .60, .235, .092, .4
    def half(z):  # half-width at a height measured down from the top
        k = max(0., (z - .34 * H) / (.66 * H)); return W * (math.sqrt(max(0., 1 - k ** 2.2)) if k else 1)
    def outline(inset):
        n = 18; side = [(half(H * math.sin(math.pi / 2 * k / n) ) , H * math.sin(math.pi / 2 * k / n)) for k in range(n + 1)]
        pts = side + [(-x, z) for x, z in side[-2::-1]] + [(W * k / 6, 0) for k in range(-5, 6)]  # round the point, then back along the top
        mid = .40 * H
        return [(x * (1 - inset / W), mid + (z - mid) * (1 - inset / (.5 * H))) for x, z in pts]
    def sheet(pts, y): return [bm.verts.new((x, -(FRONT + y - CURVE * x * x), .5 * H - z)) for x, z in pts]
    # Planks: a grid across the board, each plank a little proud or shy of the next.
    planks = 5
    for p in range(planks):
        a, b = -1 + 2 * p / planks, -1 + 2 * (p + 1) / planks; lift = (.0012, -.0008, .0004, -.0012, .0008)[p]
        for face, thick in ((1, .007 + lift), (0, -.007)):
            grid = []
            for k in range(25):
                z = .008 + (H - .026) * k / 24; w = max(.004, half(z) - .010)
                grid.append([bm.verts.new((x, -(FRONT + thick - CURVE * x * x - face * .0022 * (abs(t - .5) > .45)), .5 * H - z)) for t in (0, .06, .35, .65, .94, 1) for x in [min(w, max(-w, W * (a + (b - a) * t)))]])
            for r0, r1 in zip(grid, grid[1:]):
                for i in range(5):
                    q = (r0[i], r0[i + 1], r1[i + 1], r1[i])
                    if (q[0].co - q[1].co).length + (q[2].co - q[3].co).length > 1e-6: bm.faces.new(q).material_index = 2
    # Iron rim all the way round.
    loops = [sheet(outline(i), y) for i, y in ((.020, .0085), (0, .0085), (-.003, 0), (0, -.0095), (.016, -.0095))]
    for a, b in zip(loops, loops[1:]):
        for i in range(len(a)): bm.faces.new((a[i], a[(i + 1) % len(a)], b[(i + 1) % len(b)], b[i])).material_index = 0
    # A bar to hold, and a strap for the forearm.
    def bar(x, half_z, r, stand, mat):
        path = [(FRONT - .008, -half_z), (stand, -half_z + .012), (stand, half_z - .012), (FRONT - .008, half_z)]
        rows = []
        for y, z in path: rows.append([bm.verts.new((x + r * math.cos(i * math.tau / 8), -(y + r * math.sin(i * math.tau / 8) * (.4 if abs(z) == half_z else 1)), z + (r * math.sin(i * math.tau / 8) * (1 if z < 0 else -1) if abs(z) == half_z else 0))) for i in range(8)])
        skin(bm, rows, mat)
    bar(0, .075, .0135, 0, 1)
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-6)
    return finish(bm, 'WoodShield', [iron(), leather(), wood()])


def rod(bm, path, mat, sides=12):
    """A rounded stick through points of (forward, across, up, radius), square to its own path all the way."""
    P = np.array([p[:3] for p in path], float); T = np.gradient(P, axis=0); T /= np.linalg.norm(T, axis=1)[:, None]; side = np.cross(T[0], (0, 0, 1.)); side = side if np.linalg.norm(side) > .1 else np.cross(T[0], (0, 1., 0)); rows = []
    for c, t, (*_, r) in zip(P, T, path):
        side = side - t * (side @ t); side /= np.linalg.norm(side); up = np.cross(t, side)
        ring_ = [c + r * (math.cos(i * math.tau / sides) * side + math.sin(i * math.tau / sides) * up) for i in range(sides)]; rows.append([bm.verts.new((x, -y, z)) for y, x, z in ring_])
    skin(bm, rows, mat)


def staff(name, low, high, bend, thick, knots, extra=()):
    """A walking staff. Points along -Y with its foot behind the hand; the origin is the middle of the right hand."""
    bm = bmesh.new(); path = []
    for k in range(73):
        y = low + (high - low) * k / 72; off = max(0., min(1., (abs(y) - .10) / .22)); off = off * off * (3 - 2 * off)  # straight and even where the hand is
        x, z = bend(y); swell = sum(h * math.exp(-((y - at) / .018) ** 2) for at, h in knots); path.append((y, x * off, z * off, thick + off * (swell + .0025 * (y - low) / (high - low) + .0009 * math.sin(y * 61))))
    rod(bm, path, 1); rod(bm, [(y, 0, 0, thick + .0022 + .0009 * (i % 2)) for i, y in enumerate(np.linspace(-.085, .085, 21))], 0)
    for line in extra: rod(bm, line, 1, 9)
    return finish(bm, name, [leather(), wood()])


def twist(y0, turns, length, reach, r0, r1, phase=0., n=40, base=(0, 0)):
    """A branch that winds outwards as it climbs."""
    return [(y0 + length * k / n, base[0] + reach * math.sin(math.pi * k / n * .62) * math.cos(phase + turns * math.tau * k / n), base[1] + reach * math.sin(math.pi * k / n * .62) * math.sin(phase + turns * math.tau * k / n), r0 + (r1 - r0) * k / n) for k in range(n + 1)]


def priest_staff():  # plain and straight, with a rounded top
    bend = lambda y: (.004 * math.sin(y * 3), .004 * math.sin(y * 2.3 + 1)); x, z = bend(.735)
    knob = [(.735 - .031 * math.cos(a), x, z, max(.0004, .026 * math.sin(a))) for a in np.linspace(0, math.pi, 19)]
    return staff('PlainStaff', -.98, .725, bend, .0135, [(.70, .003), (-.55, .003), (.42, .003)], [knob])


def mage_staff():  # crooked, ending in a bare hook
    bend = lambda y: (.020 * math.sin(y * 5.1) + .010 * math.sin(y * 11), .016 * math.sin(y * 4.3 + .6)); x, z = bend(.72)
    hook = [(.71 + .125 * math.sin(a), x + .085 - .085 * math.cos(a) * (1 - .1 * a), z, .0155 - .0115 * a / 4.3) for a in np.linspace(0, 4.3, 34)]
    twig = [(.50 + .13 * k / 9, bend(.5)[0] + .055 * (k / 9) ** .8, bend(.5)[1] - .05 * k / 9, .0075 - .006 * k / 9) for k in range(10)]
    return staff('CrookedStaff', -.98, .72, bend, .0125, [(.50, .006), (.27, .005), (-.38, .005), (-.7, .004)], [hook, twig])


def druid_staff():  # a gnarled branch whose top divides into roots
    bend = lambda y: (.017 * math.sin(y * 4.4 + .8), .020 * math.sin(y * 3.6)); base = bend(.66)
    roots = [twist(.64, .45, .27, .062, .0125, .003, k * math.tau / 4, base=base) for k in range(4)]
    vine = [(y, bend(y)[0] + .019 * math.cos(y * 26), bend(y)[1] + .019 * math.sin(y * 26), .0036) for y in np.linspace(.34, .68, 90)]
    return staff('GnarledStaff', -.98, .68, bend, .0150, [(.62, .010), (.38, .007), (-.33, .007), (-.62, .008), (.24, .004)], roots + [vine])


def arrow():
    """Points along -Y; the origin is its nock, where the string goes."""
    bm = bmesh.new(); rod(bm, [(y, 0, 0, .0042) for y in np.linspace(-.008, .74, 12)], 2, 8)
    skin(bm, [ring(bm, y, [(w, 0), (0, h), (-w, 0), (0, -h)]) for y, w, h in ((.73, .0045, .0045), (.742, .014, .0032), (.81, .0006, .0006))], 0)
    for k in range(3):  # feathers
        a = k * math.tau / 3; c, s = math.cos(a), math.sin(a)
        prof = [(.045, .004), (.038, .020), (.068, .021), (.13, .004)]; faces = [[bm.verts.new((r_ * c - e * s, -y, r_ * s + e * c)) for y, r_ in prof] for e in (-.0007, .0007)]
        bm.faces.new(faces[0]).material_index = 1; bm.faces.new(faces[1][::-1]).material_index = 1
        for i in range(4): bm.faces.new((faces[0][i], faces[1][i], faces[1][(i + 1) % 4], faces[0][(i + 1) % 4])).material_index = 1
    return finish(bm, 'WoodArrow', [iron(), leather(), wood()])


def bow():
    """A plain longbow. Its back faces -Y and its top limb points up; the origin is the middle of the left hand's grip."""
    bm = bmesh.new(); half = .80; curve = lambda z: -.17 * (abs(z) / half) ** 1.9 + .028 * max(0., abs(z) / half - .86) / .14
    rod(bm, [(curve(z), 0, z, .0145 - .0085 * (abs(z) / half) ** 1.3) for z in np.linspace(-half, half, 65)], 1, 10)
    rod(bm, [(curve(z), 0, z, .0163 + .0009 * (i % 2)) for i, z in enumerate(np.linspace(-.075, .075, 19))], 0)
    for s in (-1, 1): rod(bm, [(curve(z), 0, z, .0085) for z in np.linspace(s * .755, s * .775, 5)], 0, 8)
    return finish(bm, 'Longbow', [leather(), wood()])


def string():
    """Half of a bow's string, one metre long up Z from the hand. The game stretches one to each end of the bow."""
    bm = bmesh.new(); rod(bm, [(0, 0, z, .0013) for z in np.linspace(0, 1, 3)], 0, 6); return finish(bm, 'BowString', [leather()])


def painted(bm, at, folder, name, frame):
    """Wrap a weapon in the painting it was designed in. at says which pixel each corner came from, and frame which part of the painting was kept: left, top, width, height."""
    uv = bm.loops.layers.uv.new('UVMap'); left, top, wide, high = frame
    for f in bm.faces:
        for l in f.loops: px, py = at[l.vert]; l[uv].uv = ((px - left) / wide, 1 - (py - top) / high)
    m = material(name, (.3, .3, .3), 0, .6); image = m.node_tree.nodes.new('ShaderNodeTexImage')
    image.image = bpy.data.images.load(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', folder, name + 'Colour.jpg')); m.node_tree.links.new(image.outputs[0], m.node_tree.nodes['Principled BSDF'].inputs['Base Color'])
    return finish(bm, name, [m], False)


def guard_sword():
    """A worn arming sword. Points along -Y, edge up; the origin is the middle of the right hand."""
    bm = bmesh.new(); at = {}; K = .00063
    def vert(x, px, z, py): v = bm.verts.new((x, -(1410 - px) * K, z)); at[v] = (px, py); return v
    def tube(rows, cap=True):
        for a, b in zip(rows, rows[1:]):
            n = len(a)
            for i in range(n): bm.faces.new((a[i], a[(i + 1) % n], b[(i + 1) % n], b[i]))
        if cap: bm.faces.new(rows[0]); bm.faces.new(rows[-1])
    rows = []  # the blade: ground to an edge on both sides, with a groove down the middle that stops short of the point
    for px in (1275, 1200, 1000, 800, 600, 520, 480, 400, 305, 250, 192, 160, 131):
        w = np.interp(px, (131, 160, 192, 305, 1275), (1.5, 15, 26, 41, 49)); mid = np.interp(px, (131, 305, 1275), (781, 778, 785)); t = .0052 * min(1, w / 36); dip = t * (.62 if px > 500 else 1.15)
        rows.append([vert(x, px, k * w * K, mid - k * w) for x, k in ((0, 1), (t, .5), (dip, .14), (dip, -.14), (t, -.5), (0, -1), (-t, -.5), (-dip, -.14), (-dip, .14), (-t, .5))])
    tube(rows)
    rows = []  # the crossguard
    for k in np.linspace(-1, 1, 15):
        q = abs(k); mid = 1271 - 16 * q ** 3; w = 13 + 3 * (q > .9) + 4 * (q < .2); h = .0095 + .002 * (q > .9) + .003 * (q < .2); py = 776 - 168 * k
        rows.append([vert(x, mid + s * w, k * 168 * K, py) for x, s in ((-h, -.6), (-h, .6), (-h * .5, 1), (h * .5, 1), (h, .6), (h, -.6), (h * .5, -1), (-h * .5, -1))])
    tube(rows)
    rows = []  # the bound grip
    for i, px in enumerate(np.linspace(1284, 1552, 27)):
        r = .0163 + .0011 * (i % 2) + .0012 * math.sin(math.pi * i / 26); rows.append([vert(r * .85 * math.cos(q), px, r * math.sin(q), 771 - 34 * math.sin(q)) for q in np.arange(14) * math.tau / 14])
    tube(rows)
    rows = []  # the pommel is a thick coin on its edge
    for x, r in ((-.015, 24), (-.015, 33), (-.011, 37), (-.009, 48), (0, 53), (.009, 48), (.011, 37), (.015, 33), (.015, 24)): rows.append([vert(x, 1594 + r * math.cos(q), r * K * math.sin(q), 771 - r * math.sin(q)) for q in np.arange(20) * math.tau / 20])
    tube(rows)
    return painted(bm, at, 'Guard', 'GuardSword', (110, 590, 1550, 375))


def guard_shield():
    """A round steel shield. Faces along -Y; the origin is the middle of the left hand's grip."""
    bm = bmesh.new(); at = {}; K = .31 / 429; n = 48
    def vert(x, y, z, px, py): v = bm.verts.new((x, -y, z)); at[v] = (px, py); return v
    # From the middle of the boss out over the rim and back in behind: pixels from the centre, and how far in front of the hand.
    line = [(12, .1545), (40, .150), (70, .139), (92, .124), (100, .1125), (114, .1105), (118, .1075), (170, .1055), (240, .1005), (310, .0935), (372, .0855), (383, .0875), (392, .0905), (418, .0885), (428, .083), (428, .078), (416, .0765), (384, .0775), (240, .0925), (118, .1), (100, .104), (70, .131), (12, .147)]
    rows = [[vert(r * K * math.cos(q), y, r * K * math.sin(q), 2147 + r * math.cos(q), 769 - r * math.sin(q)) for q in np.arange(n) * math.tau / n] for r, y in line]
    for a, b in zip(rows, rows[1:]):
        for i in range(n): bm.faces.new((a[i], a[(i + 1) % n], b[(i + 1) % n], b[i]))
    bm.faces.new(rows[0]); bm.faces.new(rows[-1])
    # A bar across the hollow of the boss to hold it by.
    path = [(.096, -.105, .010), (.055, -.092, .011), (.012, -.072, .0125), (0, -.045, .0135), (0, 0, .0135), (0, .045, .0135), (.012, .072, .0125), (.055, .092, .011), (.096, .105, .010)]
    P = [(np.array((y, z)), r) for y, z, r in path]; rows = []
    for i, (p, r) in enumerate(P):
        d = P[min(i + 1, 8)][0] - P[max(i - 1, 0)][0]; d /= np.linalg.norm(d); rows.append([vert(r * math.cos(q), p[0] + r * math.sin(q) * d[1], p[1] - r * math.sin(q) * d[0], 2300 + 60 * math.cos(q), 900 + p[1] * 400) for q in np.arange(10) * math.tau / 10])
    for a, b in zip(rows, rows[1:]):
        for i in range(10): bm.faces.new((a[i], a[(i + 1) % 10], b[(i + 1) % 10], b[i]))
    bm.faces.new(rows[0]); bm.faces.new(rows[-1])
    return painted(bm, at, 'Guard', 'GuardShield', (1710, 332, 874, 874))


# The cleaver's outline and hole, traced from the painting it was designed in, which is also its texture. Pixels, x then down.
CLEAVER = [(75, 1059), (160, 1079), (296, 1098), (434, 1111), (606, 1118), (614, 1112), (641, 1064), (651, 1057), (676, 1063), (692, 1078), (711, 1112), (729, 1117), (1117, 1083), (1650, 1056), (1650, 531),
           (1010, 527), (920, 531), (919, 544), (907, 544), (906, 531), (889, 531), (888, 542), (844, 545), (843, 532), (802, 534), (800, 546), (779, 544), (779, 532), (682, 526), (538, 502), (511, 505), (476, 496), (450, 501), (444, 490), (245, 438), (207, 438), (206, 448), (197, 451), (116, 907)]
HOLE = [(338, 581), (361, 585), (376, 607), (371, 634), (353, 649), (326, 644), (311, 622), (316, 596)]


def cleaver():
    """A butcher's cleaver as long as a man's leg. Points along -Y with its edge down (-Z); the origin is the middle of the hand."""
    from mathutils.geometry import delaunay_2d_cdt
    bm = bmesh.new(); at = {}; rng = np.random.default_rng(3); outline = np.array(CLEAVER, float); hole = np.array(HOLE, float)
    def vert(x, y, z, px, py): v = bm.verts.new((x, -y, z)); at[v] = (px, py); return v
    def edge_at(px): return np.interp(px, outline[:14, 0], (1059, 1079, 1098, 1111, 1116, 1116, 1115, 1115, 1114, 1113, 1112, 1111, 1083, 1056))
    # The blade: flat, ground down to an edge along the bottom, and a little beaten about.
    inner = [(x, y) for x in np.arange(110, 1640, 62) for y in (*np.arange(470, 940, 62), 975) if within((x, y), outline, 26) and np.hypot(x - 343, y - 615) > 70]
    inner += [(x, edge_at(x) - 26) for x in np.arange(110, 1640, 40) if not 590 < x < 750]
    pts = [Vector(p) for p in [*CLEAVER, *HOLE, *inner]]; a, b = len(CLEAVER), len(HOLE)
    seams = [(i, (i + 1) % a) for i in range(a)] + [(a + i, a + (i + 1) % b) for i in range(b)]
    P, _, F, *_ = delaunay_2d_cdt(pts, seams, [], 0, 1e-3)
    P = np.array(P); thick = np.array([max(.0014, .0125 * min(1, max(0, edge_at(x) - y) / 150)) for x, y in P]); inside = np.array([i >= a + b for i in range(len(P))])
    thick += np.where(inside & (thick > .012), rng.normal(0, .0007, len(P)), 0)
    sides = [[vert(s * h, .20 + (1650 - x) * .00065, (605 - y) * .00074, x, y) for (x, y), h in zip(P, thick)] for s in (1, -1)]
    for f in F:
        c = P[list(f)].mean(0)
        if not within(c, outline, 0) or within(c, hole, 0): continue
        for side in sides: bm.faces.new([side[i] for i in f])
    for i, j in seams: bm.faces.new((sides[0][i], sides[0][j], sides[1][j], sides[1][i]))
    # The collar, the bound handle and the pommel, turned about the line of the hand.
    turned = [(1580, 118), (1588, 134), (1600, 142), (1690, 142), (1704, 136), (1712, 100), (1722, 104)] + [(x, 113 + 5 * (k % 3 == 1)) for k, x in enumerate(np.linspace(1740, 2460, 31))] + [(2472, 108), (2484, 122), (2500, 130), (2590, 146), (2614, 142), (2634, 118), (2655, 60), (2661, 8)]
    rows = []
    for px, r in turned:
        mid = np.interp(px, (1700, 2450), (634, 598))
        rows.append([vert(r * .00029 * .86 * math.cos(q), (2090 - px) * (.00045 if px < 2090 else .00072), r * .00029 * math.sin(q), px, mid - .93 * r * math.sin(q)) for q in np.arange(20) * math.tau / 20])
    for one, two in zip(rows, rows[1:]):
        for i in range(20): bm.faces.new((one[i], one[(i + 1) % 20], two[(i + 1) % 20], two[i]))
    bm.faces.new(rows[0]); bm.faces.new(rows[-1])
    return painted(bm, at, 'Warden', 'Cleaver', (30, 410, 2670, 740))


def within(p, shape, room):
    """Whether a point is inside an outline, and at least room away from it."""
    x, y = p; A, B = shape, np.roll(shape, -1, 0); hit = (A[:, 1] > y) != (B[:, 1] > y)
    if hit.any() and (x < (B[hit, 0] - A[hit, 0]) * (y - A[hit, 1]) / (B[hit, 1] - A[hit, 1]) + A[hit, 0]).sum() % 2 == 0 or not hit.any(): return False
    d = B - A; k = np.clip(((p - A) * d).sum(1) / (d * d).sum(1), 0, 1); return np.linalg.norm(A + d * k[:, None] - p, axis=1).min() >= room


def pictures():
    for i in bpy.data.images:
        n = {'Image_0': 'Colour.jpg', 'Image_1': 'Surface.png', 'normal': 'Normal.png'}.get(i.name)
        if n: open(os.path.join(OUT, NAME + n), 'wb').write(i.packed_file.data)


if NAME == 'Curdle':  # no bones: it is one heap, which the game squashes and stretches as a whole
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=SRC)
    blob = bpy.data.objects['Mesh_0']; blob.name = blob.data.name = NAME
    for o in list(bpy.data.objects):
        if o != blob: bpy.data.objects.remove(o)
    low = min((blob.matrix_world @ v.co).z for v in blob.data.vertices)
    bpy.context.scene.unit_settings.scale_length = .01
    blob.data.transform(Matrix.Scale(100, 4) @ Matrix.Translation((0, 0, -low)) @ blob.matrix_world); blob.matrix_world = Matrix()
    blob.select_set(True); bpy.context.view_layer.objects.active = blob
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, NAME + '.fbx'), use_selection=True, object_types={'MESH'}, mesh_smooth_type='FACE', path_mode='STRIP', use_tspace=False)
    pictures(); sys.exit(0)


KIT = {'Warden': [cleaver], 'Guard': [guard_sword, guard_shield], 'Warrior': [sword], 'Paladin': [hammer, shield], 'Priest': [priest_staff], 'Mage': [mage_staff], 'Druid': [druid_staff], 'Ranger': [arrow, bow, string],
       'Rusk': [great_axe], 'Gristle': [mallet], 'Brannoc': [spear], 'Ysolde': [cantor_staff], 'Malreth': [greatsword],
       'Mudgett': [pitchfork], 'Grole': [meat_hook], 'Harrow': [maul], 'Vael': [grave_staff],
       # The ordinary enemies. Some carry two, since another of them wears the same body.
       'Watchman': [cutlass, priest_staff], 'Gardener': [pitchfork, priest_staff], 'Groundskeeper': [arrow, bow, string], 'Potboy': [hammer, mallet],
       'Housemaid': [broom, priest_staff], 'Footman': [spear], 'Sergeant': [sword], 'Magister': [candle_staff, book], 'Chaplain': [book],
       'Hookwarden': [meat_hook], 'Bloatwarden': [maul]}[NAME]

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=SRC)
mesh, arm = bpy.data.objects['Mesh_0'], bpy.data.objects['Armature']
for o in list(bpy.data.objects):
    if o not in (mesh, arm): bpy.data.objects.remove(o)
corner = np.zeros(len(mesh.data.loops) * 3); mesh.data.corner_normals.foreach_get('vector', corner); corner = corner.reshape(-1, 3)
of = np.zeros(len(mesh.data.loops), int); mesh.data.loops.foreach_get('vertex_index', of)
if NAME in ROBED:
    # A gown to the floor hangs from the hips. Tied to the legs, as it comes, it is torn apart by every step.
    index = {g.name: g.index for g in mesh.vertex_groups}
    legs = {index[s + n] for s in ('Left', 'Right') for n in ('UpLeg', 'Leg', 'Foot', 'ToeBase', 'Toe_End') if s + n in index}
    hips = mesh.vertex_groups[index['Hips']]; top = arm.data.bones['Hips'].head_local.z
    for v in mesh.data.vertices:
        k = min(1., max(0., (top + .05 - v.co.z) / .2)) * .85
        taken = 0.
        for g in v.groups:
            if g.group in legs: taken += g.weight * k; g.weight *= 1 - k
        if taken: hips.add([v.index], taken, 'ADD')

info = {}
for side in ('Left', 'Right'):
    ids, done, N, *info[side] = (fist if NAME in ('Warrior', 'Paladin') else loose_hand if NAME in LOOSE else close_fist)(mesh, arm, side)
    for i, p in zip(ids, done): mesh.data.vertices[i].co = p
    if len(ids): table = np.zeros((len(mesh.data.vertices), 3)); table[ids] = N; hit = np.isin(of, ids); corner[hit] = table[of[hit]]
mesh.data.normals_split_custom_set(corner.tolist())
mesh.name = mesh.data.name = NAME; kit = [make() for make in KIT]
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT, 'preview.blend'))

# The rig's numbers in the game's axes: x left, y up, z forward.
game = lambda v: '{%.4ff, %.4ff, %.4ff}' % (v[0], v[2], -v[1])
names = "Hips Spine02 Spine01 Spine neck Head LeftShoulder LeftArm LeftForeArm LeftHand RightShoulder RightArm RightForeArm RightHand LeftUpLeg LeftLeg LeftFoot LeftToeBase RightUpLeg RightLeg RightFoot RightToeBase".split()
with open(os.path.join(OUT, NAME + '.inl'), 'w') as fh:
    fh.write('// Written by Art/Tools/hero.py from the model. Do not edit by hand.\nstatic const RigBind %sBind = {{\n' % NAME)
    for n in names: fh.write('\t%s, // %s\n' % (game(arm.data.bones[n].head_local), n))
    fh.write('},\n')
    for k in range(3): fh.write('{%s, %s},\n' % (game(info['Left'][k]), game(info['Right'][k])))
    fh.write('};\n')

# Unreal works in centimetres. Baking that in keeps every bone's scale at 1.
bpy.context.scene.unit_settings.scale_length = .01
for o in [mesh, arm] + kit: o.data.transform(Matrix.Scale(100, 4))
arm.name = 'Root'
add_rolls(mesh, arm)
export([mesh, arm], os.path.join(OUT, NAME + '.fbx'))
for o in kit: export([o], os.path.join(OUT, o.name + '.fbx'))
pictures()
