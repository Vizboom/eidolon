"""Closes a hero's hands round a handle, makes what they carry, and writes the files Unreal imports.
Usage: python hero.py Warrior|Paladin model.glb OutputFolder   (needs the bpy module)"""
import sys, os, math
import bpy, bmesh
import numpy as np
from mathutils import Vector, Matrix

NAME, SRC, OUT = sys.argv[1], os.path.abspath(sys.argv[2]), os.path.abspath(sys.argv[3])
KNUCKLE, HANDLE_H, WRAP, SKIN = .102, .043, .031, .012  # metres from the wrist, and out from the palm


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


def finish(bm, name, mats):
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    me = bpy.data.meshes.new(name); bm.to_mesh(me); bm.free()
    for m in mats: me.materials.append(m)
    o = bpy.data.objects.new(name, me); bpy.context.collection.objects.link(o)
    bpy.context.view_layer.objects.active = o; o.select_set(True); bpy.ops.object.shade_smooth_by_angle(angle=math.radians(32)); o.select_set(False)
    # Simple unwrap, so that Unreal has something to light with.
    bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.uv.smart_project(); bpy.ops.object.mode_set(mode='OBJECT')
    return o


def iron(): return material('Iron', (.23, .235, .245), 1, .48)
def leather(): return material('Leather', (.055, .033, .021), 0, .8)
def wood(): return material('Wood', (.16, .085, .042), 0, .7)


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


KIT = {'Warrior': [sword], 'Paladin': [hammer, shield]}[NAME]

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=SRC)
mesh, arm = bpy.data.objects['Mesh_0'], bpy.data.objects['Armature']
for o in list(bpy.data.objects):
    if o not in (mesh, arm): bpy.data.objects.remove(o)
corner = np.zeros(len(mesh.data.loops) * 3); mesh.data.corner_normals.foreach_get('vector', corner); corner = corner.reshape(-1, 3)
of = np.zeros(len(mesh.data.loops), int); mesh.data.loops.foreach_get('vertex_index', of)
info = {}
for side in ('Left', 'Right'):
    ids, done, N, *info[side] = fist(mesh, arm, side)
    for i, p in zip(ids, done): mesh.data.vertices[i].co = p
    table = np.zeros((len(mesh.data.vertices), 3)); table[ids] = N; hit = np.isin(of, ids); corner[hit] = table[of[hit]]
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
def export(objs, name):
    bpy.ops.object.select_all(action='DESELECT')
    for o in objs: o.select_set(True)
    bpy.context.view_layer.objects.active = objs[-1]
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, name), use_selection=True, object_types={'ARMATURE', 'MESH'}, add_leaf_bones=False, bake_anim=False, mesh_smooth_type='FACE', path_mode='STRIP', use_tspace=False)
export([mesh, arm], NAME + '.fbx')
for o in kit: export([o], o.name + '.fbx')
for i in bpy.data.images:
    n = {'Image_0': 'Colour.jpg', 'Image_1': 'Surface.png', 'normal': 'Normal.png'}.get(i.name)
    if n: open(os.path.join(OUT, NAME + n), 'wb').write(i.packed_file.data)
