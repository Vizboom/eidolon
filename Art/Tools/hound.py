"""Makes a dog ready for the game from the model that was generated out of its painting (Art/Designs/dogs.jpg): gives it bones and skin weights, cuts its mouth open and
puts a palate, a tongue and teeth inside, and writes the .inl that tells the game where its joints are.
Usage: python hound.py <repository folder> <folder with Hound.glb, Terrier.glb and Mastiff.glb> [Hound Terrier Mastiff]     (needs the bpy module and Pillow)
Writes Art/<Name>/ and Source/Eidolon/Core/<Name>.inl. How they move is in Core/EidolonHound.cpp.
Coordinates are the game's: x to the dog's left, y up, z ahead. The tables below are in heights of the dog, measured off the model; everything after that is in metres."""
import sys, os, math
import bpy, bmesh
import numpy as np
from mathutils import Matrix, Vector
from mathutils.bvhtree import BVHTree
from PIL import Image

ROOT, FROM = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2])
SIZE, STRIP = 2048, 64  # the pictures, and the strip along the bottom of them that colours the inside of the mouth
# In the order of Eidolon::EHoundBone.
MIDDLE = ('Hips', 'Loin', 'Ribs', 'Neck', 'Head', 'Jaw', 'LeftEar', 'RightEar', 'Tail1', 'Tail2', 'Tail3', 'Tail4')
LEG = ('Blade', 'Arm', 'Forearm', 'Pastern', 'ForePaw', 'Thigh', 'Shin', 'Hock', 'HindPaw')
BONES = MIDDLE + tuple('Left' + b for b in LEG) + tuple('Right' + b for b in LEG)
PARENT = {'Loin': 'Hips', 'Ribs': 'Loin', 'Neck': 'Ribs', 'Head': 'Neck', 'Jaw': 'Head', 'LeftEar': 'Head', 'RightEar': 'Head',
          'Tail1': 'Hips', 'Tail2': 'Tail1', 'Tail3': 'Tail2', 'Tail4': 'Tail3'}
for side in ('Left', 'Right'):
    for child, parent in zip(LEG, ('Ribs', 'Blade', 'Arm', 'Forearm', 'Pastern', 'Hips', 'Thigh', 'Shin', 'Hock')):
        PARENT[side + child] = parent if parent in ('Ribs', 'Hips') else side + parent

# high: metres to the top of the head; lean: how far to its right the model stands. spine and tail: (height, ahead) of each joint. fore and hind: (out to the side, height, ahead) for blade,
# arm, forearm, pastern and paw, and for thigh, shin, hock and paw; right: the same for the right leg where the model stands unevenly.
# ear: its root and its tip. collar: its top, its bottom and half its width; tag: what hangs from it is below and ahead of this.
# lip: the outline of the lower jaw from below, as (ahead, half as wide); mouth: the height that it lies under; fangs: their size; cheek: how far out the skin under the ears goes; eye: (out to the side, height); grade: what the colours are multiplied by, then their gamma
DOGS = {
    'Hound': dict(high=.90, lean=0., spine=dict(Hips=(.66, -.33), Loin=(.675, -.14), Ribs=(.655, .08), Neck=(.71, .27), Head=(.875, .47), Jaw=(.835, .57)), tail=((.645, -.465), (.50, -.525), (.385, -.575), (.315, -.655), (.28, -.745)),
                  fore=((.065, .72, .24), (.095, .54, .385), (.098, .42, .255), (.093, .125, .297), (.110, .035, .335)), hind=((.085, .625, -.33), (.105, .395, -.285), (.112, .225, -.522), (.150, .035, -.470)),
                  ear=((.080, .955, .52), (.150, .79, .52)), collar=((.85, .36), (.695, .535), .030), tag=(.695, .505), nose=(.865, .745), chin=(.775, .70),
                  lip=((.713, 0), (.708, .018), (.695, .027), (.66, .030), (.64, .040), (.615, .056)), mouth=.803, fangs=1., cheek=.104, eye=(.066, .922), grade=(.98, .93, .89, 1.22)),
    'Terrier': dict(high=.54, lean=.004, spine=dict(Hips=(.60, -.47), Loin=(.61, -.24), Ribs=(.58, .02), Neck=(.67, .21), Head=(.82, .45), Jaw=(.765, .54)), tail=((.70, -.595), (.735, -.63), (.76, -.665), (.78, -.70), (.805, -.745)),
                    fore=((.070, .67, .17), (.105, .46, .295), (.110, .35, .175), (.100, .115, .207), (.108, .035, .265)), hind=((.085, .59, -.46), (.105, .365, -.415), (.096, .215, -.665), (.130, .035, -.580)),
                    ear=((.090, .965, .49), (.155, .85, .52)), collar=((.83, .275), (.63, .43), .025), tag=(.625, .413), nose=(.785, .745), chin=(.69, .70),
                    lip=((.716, 0), (.711, .018), (.70, .034), (.68, .046), (.66, .052), (.63, .058)), mouth=.722, fangs=.95, cheek=.118, eye=(.072, .862), grade=(.98, .945, .88, 1.12)),
    'Mastiff': dict(high=1.06, lean=-.012, spine=dict(Hips=(.64, -.34), Loin=(.65, -.13), Ribs=(.61, .09), Neck=(.70, .28), Head=(.86, .48), Jaw=(.80, .58)), tail=((.64, -.485), (.50, -.535), (.36, -.575), (.27, -.655), (.205, -.75)),
                    fore=((.075, .70, .23), (.110, .50, .375), (.112, .385, .240), (.112, .125, .272), (.137, .035, .335)), hind=((.090, .58, -.345), (.115, .395, -.29), (.120, .22, -.500), (.160, .035, -.463)),
                    right=((.090, .58, -.345), (.115, .395, -.275), (.108, .22, -.470), (.150, .035, -.392)),
                    ear=((.095, .955, .555), (.150, .84, .555)), collar=((.855, .32), (.64, .535), .045), tag=(.635, .493), nose=(.875, .755), chin=(.735, .70),
                    lip=((.738, 0), (.733, .016), (.72, .026), (.70, .041), (.68, .051), (.655, .060)), mouth=.807, fangs=1.1, cheek=.116, eye=(.070, .915), grade=(1., .96, .92, 1.1)),
}
# Where each colour of the inside of the mouth is along the strip.
FLESH, TONGUE, TOOTH, EYE = range(4)
SWATCH = {FLESH: ((.16, .035, .035), .42), TONGUE: ((.40, .11, .115), .36), TOOTH: ((.66, .60, .45), .35), EYE: ((.035, .014, .006), .10)}


def v(*p): return np.array(p, dtype=float)
def unit(a): return a / np.linalg.norm(a)
def soft(a, b, x): q = np.clip((x - a) / (b - a), 0, 1); return q * q * (3 - 2 * q)
def there(p): return Vector((p[0], -p[2], p[1]))  # Blender's axes
def here(co): return v(co[0], co[2], -co[1])


def joints(d):
    """Where every joint is, and some other places worth knowing."""
    at = {n: v(0, *p) for n, p in d['spine'].items()}
    for i, p in enumerate(d['tail']): at['Tail%d' % (i + 1) if i < 4 else 'TailTip'] = v(0, *p)
    for x, side in ((1, 'Left'), (-1, 'Right')):
        for n, p in zip(LEG, d['fore'] + (d['hind'] if x > 0 else d.get('right', d['hind']))): at[side + n] = v(p[0] * x, p[1], p[2])
        for n, p in zip(('Ear', 'EarTip'), d['ear']): at[side + n] = v(p[0] * x, p[1], p[2])
    at['Nose'], at['Chin'] = v(0, *d['nose']), v(0, *d['chin'])
    return {n: p * d['high'] for n, p in at.items()}


def load(name, d):
    """The model, standing on the floor at its own size, as one skin."""
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.gltf(filepath=os.path.join(FROM, name + '.glb'))
    o = next(o for o in bpy.data.objects if o.type == 'MESH'); me = o.data; me.transform(o.matrix_world); o.parent = None; o.matrix_world = Matrix()
    for other in [q for q in bpy.data.objects if q is not o]: bpy.data.objects.remove(other)
    P = np.array([q.co for q in me.vertices]); lo, hi = P.min(0), P.max(0); k = d['high'] / (hi[2] - lo[2])
    me.transform(Matrix.Translation((-d['lean'] * d['high'], 0, 0)) @ Matrix.Scale(k, 4) @ Matrix.Translation((-(lo[0] + hi[0]) / 2, -(lo[1] + hi[1]) / 2, -lo[2])))
    b = bmesh.new(); b.from_mesh(me); bmesh.ops.remove_doubles(b, verts=b.verts, dist=1e-5); b.to_mesh(me); b.free()
    me.normals_split_custom_set([(0, 0, 0)] * len(me.loops)) if me.has_custom_normals else None
    for f in me.polygons: f.use_smooth = True
    images = {}
    for node in me.materials[0].node_tree.nodes:
        if node.type == 'TEX_IMAGE':
            i = node.image; a = np.array(i.pixels[:], dtype=np.float32).reshape(i.size[1], i.size[0], -1)[::-1, :, :3]; images[i.name.split('.')[0]] = a
    me.materials.clear(); o.name = me.name = name; me.uv_layers[0].name = 'UVMap'
    for l in me.uv_layers[0].data: l.uv[1] = (l.uv[1] * (SIZE - STRIP) + STRIP) / SIZE  # make room for the strip
    return o, images


def weigh(o, at, d):
    """Skin weights. Blender spreads warmth from each bone through the body; then the head, collar and ears are put right by hand."""
    h = d['high']; ends = {'Hips': ('Loin', 'Tail1', .55), 'Loin': ('Ribs', 'Hips', .6), 'Ribs': ('Loin', 'Neck', .35)}
    arm = bpy.data.objects.new('heat', bpy.data.armatures.new('heat')); bpy.context.collection.objects.link(arm); bpy.context.view_layer.objects.active = arm; bpy.ops.object.mode_set(mode='EDIT')
    for n in BONES:
        if n == 'Jaw': continue
        e = arm.data.edit_bones.new(n); a = at[n]
        if n in ends: p, q, k = ends[n]; a, b = at[p] * (1 - k) + at[n] * k, at[n] * (.3 if n != 'Hips' else .1) + at[q] * (.7 if n != 'Hips' else .9)
        elif n == 'Head': b = at['Nose'] * .9 + at['Chin'] * .1
        elif n.endswith('Ear'): b = at[n + 'Tip']
        elif n.startswith('Tail'): b = at['TailTip' if n == 'Tail4' else 'Tail%d' % (int(n[4]) + 1)]
        elif n.endswith('Paw'): b = a + v(0, -.005, .05) * h
        elif n == 'Neck': b = at['Head']
        else: s = 'Left' if n[0] == 'L' else 'Right'; b = at[s + LEG[LEG.index(n[len(s):]) + 1]]
        e.head, e.tail = there(a), there(b)
    bpy.ops.object.mode_set(mode='OBJECT'); bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); arm.select_set(True); bpy.context.view_layer.objects.active = arm
    bpy.ops.object.parent_set(type='ARMATURE_AUTO')
    P = np.array([here(q.co) for q in o.data.vertices]); W = np.zeros((len(P), len(BONES))); names = [BONES.index(g.name) for g in o.vertex_groups]
    for i, q in enumerate(o.data.vertices):
        for g in q.groups: W[i, names[g.group]] = g.weight
    print(o.name, 'left cold', int((W.sum(1) < .01).sum())); cold = W.sum(1) < .01
    for i in np.nonzero(cold)[0]: W[i] = W[np.argmin(np.where(cold, 9, np.linalg.norm(P - P[i], axis=1)))]
    o.parent = None; o.modifiers.clear(); o.vertex_groups.clear(); bpy.data.objects.remove(arm); W /= W.sum(1, keepdims=True); col = BONES.index
    def give(bone, how): W[:] = W * (1 - how)[:, None]; W[:, col(bone)] += how
    # No leg moves the head or the neck, and no ear moves the cheek.
    (ty, tz), (by, bz), half = d['collar']; top, low = v(0, ty, tz) * h, v(0, by, bz) * h; across = unit(low - top); ahead = np.cross(v(1, 0, 0), across); ahead *= np.sign(ahead[2]); f = (P - top) @ ahead / h
    front = soft(-half - .03, -half, f) * (P[:, 1] > .5 * h); legs = [col(b) for b in BONES if b not in ('Neck', 'Head', 'LeftEar', 'RightEar')]; lost = W[:, legs].sum(1) * front; W[:, legs] *= (1 - front)[:, None]; W[:, col('Neck')] += lost
    for s, x in (('Left', 1), ('Right', -1)):
        root, tip = at[s + 'Ear'], at[s + 'EarTip']; down = unit(tip - root); W[:, col('Head')] += W[:, col(s + 'Ear')]; W[:, col(s + 'Ear')] = 0
        loose = ear(P, root, tip, x, d['cheek'], h) * (f > half + .008); give(s + 'Ear', loose)
    skull = soft(half + .015, half + .09, f) * (P[:, 1] > .5 * h); ears = W[:, [col('LeftEar'), col('RightEar')]].sum(1); give('Head', np.where(ears > 0, 0, skull) * .9)
    # The collar is stiff, and what hangs from it goes with it.
    give('Neck', (1 - soft(half, half + .02, np.abs(f))) * (P[:, 1] > .55 * h) * (ears < .01)); ty, tz = d['tag']; give('Neck', ((P[:, 1] < ty * h) & (P[:, 1] > (ty - .18) * h) & (P[:, 2] > tz * h) & (np.abs(P[:, 0]) < .045 * h)).astype(float))
    return W


def ear(P, root, tip, x, cheek, h):
    """How loosely each corner hangs: 0 on the skull, 1 on the flap. The flap is what stands out from the side of the head."""
    down = tip - root; long = np.linalg.norm(down); t = (P - root) @ down / long ** 2; away = np.linalg.norm(P - root - np.clip(t, 0, 1)[:, None] * down, axis=1)
    near = (away < .085 * h) & (P[:, 0] * x > root[0] * x - .01 * h + (cheek * h - root[0] * x + .01 * h) * soft(0, .3, t)) & (P[:, 1] > tip[1] - .04 * h)
    return near * soft(-.02, .45, t)


def half_width(d, z):
    lip = np.array(d['lip'])[::-1]; return np.where(z > lip[-1, 0], -(z - lip[-1, 0]) * 2, np.interp(z, lip[:, 0], lip[:, 1]))


def cut(o, W, at, d):
    """Cut round the lower jaw. Gives back the rims: the same corners for the upper lip and the lower."""
    h = d['high']; corner = d['lip'][-1][0]; me = o.data; b = bmesh.new(); b.from_mesh(me); kind = b.faces.layers.int.new('jaw'); deform = b.verts.layers.deform.verify()
    for q, w in zip(b.verts, W):
        for j in np.nonzero(w > .001)[0]: q[deform][int(j)] = float(w[j])
    def inside(co): p = here(co) / h; return min(float(half_width(d, p[2])) - abs(p[0]), (d['mouth'] - p[1]) * .8)
    b.normal_update(); value = {}; hinge = corner - .004
    def near(q): p = here(q.co) / h; return p[2] > corner - .05 and p[1] < d['mouth'] + .06 and p[1] > d['chin'][0] - .1
    for q in b.verts:
        if near(q): value[q] = inside(q.co)
    for q, k in list(value.items()):
        if abs(k) < .0012: value[q] = 0.  # close enough to be on it
    for e in [e for e in b.edges if e.verts[0] in value and e.verts[1] in value]:
        p, q = e.verts; a, c = value[p], value[q]
        if a * c < 0: _, new = bmesh.utils.edge_split(e, p, a / (a - c)); value[new] = 0.
    for f in [f for f in b.faces if len(f.verts) > 3 and any(value.get(q) == 0. for q in f.verts)]:
        zero = [q for q in f.verts if value.get(q) == 0.]
        if len(zero) == 2 and not any(set(zero) == set(e.verts) for e in f.edges): bmesh.utils.face_split(f, zero[0], zero[1])
    bmesh.ops.triangulate(b, faces=[f for f in b.faces if len(f.verts) > 3])
    jaw = {f for f in b.faces if all(q in value for q in f.verts) and sum(value[q] for q in f.verts) > 1e-7 and min(value[q] for q in f.verts) > -1e-7 and here(f.calc_center_median())[2] / h > hinge}
    # Only the piece that the chin belongs to.
    chin = at['Chin']; first = min(jaw, key=lambda f: np.linalg.norm(here(f.calc_center_median()) - chin)); piece, todo = {first}, [first]
    while todo:
        for e in todo.pop().edges:
            for f in e.link_faces:
                if f in jaw and f not in piece: piece.add(f); todo.append(f)
    jaw = piece; rim = [e for e in b.edges if sum(f in jaw for f in e.link_faces) == 1 and len(e.link_faces) == 2 and all(abs(value.get(q, 1)) < 1e-7 for q in e.verts)]
    links = {}
    for e in rim: [links.setdefault(q, []).append(e) for q in e.verts]
    def walk(q):
        line, used = [q], set()
        while True:
            e = next((e for e in links[line[-1]] if e not in used), None)
            if e is None: return line
            used.add(e); line.append(e.other_vert(line[-1]))
    line = max((walk(q) for q, es in links.items() if len(es) == 1), key=len); line = np.array([here(q.co) for q in line])
    if line[0][0] < 0: line = line[::-1]  # from the left corner round to the right
    for f in jaw: f[kind] = 1
    bmesh.ops.split_edges(b, edges=rim); b.to_mesh(me); b.free()
    print(o.name, 'jaw of', len(jaw), 'triangles, rim of', len(line), 'from', (line[0] / h).round(3), 'to', (line[-1] / h).round(3))
    return line


def swing(P, lower, at, d):
    """How much each corner goes with the jaw: all of it ahead of the corner of the mouth, and less and less back to the hinge."""
    h = d['high']; z, y, x = P[:, 2] / h, P[:, 1] / h, np.abs(P[:, 0]) / h; corner, wide = d['lip'][-1]; back = d['spine']['Jaw'][1] - .03
    ramp = soft(back, corner + .03, z); behind = ramp * soft(wide + .035, wide - .01, x) * soft(d['mouth'] + .01, d['mouth'] - .03, y)
    return np.where(lower, ramp, np.where(z < corner, behind, behind * soft(corner + .035, corner, z)))


def strip(kind, a=.5, b=.5):
    """A place on the strip, for one colour."""
    return ((kind + .1 + .8 * a) / len(SWATCH), (STRIP * (.15 + .7 * b)) / SIZE)


def add(name, points, faces, uvs, W):
    points = np.array(points); me = bpy.data.meshes.new(name); me.from_pydata([there(p) for p in points], [], [tuple(int(i) for i in f) for f in faces]); layer = me.uv_layers.new(name='UVMap'); o = bpy.data.objects.new(name, me); bpy.context.collection.objects.link(o)
    for l in me.loops: layer.data[l.index].uv = uvs[l.vertex_index]
    for f in me.polygons: f.use_smooth = True
    return o, W


def go_with(n, bone, jaw=None):
    W = np.zeros((n, len(BONES))); W[:, BONES.index(bone)] = 1
    if jaw is not None: W[:, BONES.index('Jaw')] = jaw; W[:, BONES.index('Head')] = 1 - jaw
    return W


def even(line, n):
    at = np.r_[0, np.cumsum(np.linalg.norm(np.diff(line, axis=0), axis=1))]; return np.stack([np.interp(np.linspace(0, at[-1], n), at, line[:, i]) for i in range(3)], 1)


def sheet(left, right, lift, across=9):
    """A surface from one lip to the other. lift says how high it arches, by how far across and how far ahead."""
    n = len(left); T = np.linspace(0, 1, across); P = np.array([left[i] * (1 - t) + right[i] * t + v(0, lift(t, i / (n - 1)), 0) for i in range(n) for t in T])
    return P, [(i * across + j, i * across + j + 1, (i + 1) * across + j + 1, (i + 1) * across + j) for i in range(n - 1) for j in range(across - 1)], [(t, i / (n - 1)) for i in range(n) for t in T]


def fang(root, tip, r, lean, n=7):
    """A tooth, curved back a little."""
    d = unit(tip - root); a = unit(np.cross(d, v(0, 0, 1))); b = np.cross(d, a); mid = (root + tip) / 2 + lean * r * .8; P = []
    for c, k in ((root, 1.), (mid, .68)): P += [c + (a * math.cos(q) + b * math.sin(q)) * r * k for q in np.arange(n) * math.tau / n]
    return np.array(P + [tip]), [(i, (i + 1) % n, n + (i + 1) % n, n + i) for i in range(n)] + [(n + i, n + (i + 1) % n, 2 * n) for i in range(n)]


def mouth(line, at, d):
    """Everything inside it."""
    h, made = d['high'], []; front = int(np.argmax(line[:, 2] - .3 * np.abs(line[:, 0]))); left, right = even(line[:front + 1], 14), even(line[front:][::-1], 14); inward = (right - left) * .03
    def part(name, P, F, uv, W, up):
        P = np.array(P); F = [tuple(f) for f in F]; n = sum((np.cross(P[f[1]] - P[f[0]], P[f[2]] - P[f[0]]) for f in F), v(0, 0, 0))
        if up is not None and n[1] * up < 0: F = [f[::-1] for f in F]
        made.append(add(name, P, F, uv, W))
    bow = lambda t: 1 - (2 * abs(t - .5)) ** 2.5
    P, F, U = sheet(left + inward + v(0, .002, 0) * h, right - inward + v(0, .002, 0) * h, lambda t, k: h * .034 * bow(t) * min(1, .35 + 2 * k) * min(1, (1 - k) * 5)); part('palate', P, F, [strip(FLESH, t, k) for t, k in U], go_with(len(P), 'Head', swing(P, np.zeros(len(P), bool), at, d)), -1)
    P, F, U = sheet(left + inward - v(0, .001, 0) * h, right - inward - v(0, .001, 0) * h, lambda t, k: -h * .004 * bow(t) * min(1, (1 - k) * 5)); part('floor', P, F, [strip(FLESH, t, k) for t, k in U], go_with(len(P), 'Jaw', swing(P, np.ones(len(P), bool), at, d)), 1)
    # The tongue lies along the floor and stops short of the front teeth.
    rows, n = 12, 9; P, F, U = [], [], []
    for i in range(rows):
        k = i / (rows - 1); q = .02 + .84 * k; j = q * 13; a, b = [s[int(j)] * (1 - j % 1) + s[min(13, int(j) + 1)] * (j % 1) for s in (left, right)]; c = (a + b) / 2; w = np.linalg.norm(b - a) * .33 * (1 if k < .7 else math.sqrt(max(.02, 1 - ((k - .7) / .32) ** 2)))
        for m in range(n): t = m / (n - 1) * 2 - 1; P.append(c + v(-t * w, h * (-.004 + .013 * math.sqrt(max(0, 1 - t * t)) - .004 * math.exp(-(t / .18) ** 2)), 0)); U.append(strip(TONGUE, (t + 1) / 2, k))
        if i: F += [((i - 1) * n + m, (i - 1) * n + m + 1, i * n + m + 1, i * n + m) for m in range(n - 1)]
    part('tongue', P, F, U, go_with(len(P), 'Jaw', swing(np.array(P), np.ones(len(P), bool), at, d)), 1)
    for side, other in ((left, right), (right, left)):
        for upper, teeth in ((True, ((.84, .0050, .019), (.95, .0026, .007), (.66, .0040, .008), (.48, .0044, .008), (.30, .0044, .007))), (False, ((.90, .0046, .021), (.96, .0024, .007), (.74, .0036, .008), (.57, .0040, .009), (.40, .0042, .008)))):
            for k, r, long in teeth:
                j = k * 13; a, b = [s[int(j)] * (1 - j % 1) + s[min(13, int(j) + 1)] * (j % 1) for s in (side, other)]; r, long = r * h * d['fangs'], long * h * d['fangs']; root = a + (b - a) * (.17 if k < .9 else .26) + v(0, .006 if upper else -.004, 0) * h; way = -1 if upper else 1
                P, F = fang(root, root + v(0, way * (long + .006 * h), -.06 * long), r, v(0, 0, 1)); part('tooth', P, F, [strip(TOOTH, .5, .1 if i < 7 else .6) for i in range(len(P))], go_with(len(P), 'Head' if upper else 'Jaw'), None)
    return made


def eyes(o, d):
    """An eyeball in each socket, only just showing."""
    h, made = d['high'], []; r = .0155 * h; o.data.update(); tree = BVHTree.FromPolygons([q.co for q in o.data.vertices], [tuple(f.vertices) for f in o.data.polygons])
    for x in (-1, 1):
        look = unit(v(.45 * x, .02, .9)); at = v(d['eye'][0] * x, d['eye'][1], .9) * h; hit = tree.ray_cast(there(at + look * 0), there(v(0, 0, -1)))[0]; hit = here(hit); c = hit - look * r * .83
        P, U = [], []; rings, n = 8, 16; side = unit(np.cross(v(0, 1, 0), look)); up = np.cross(look, side)
        for i in range(rings + 1):
            q = i / rings * 1.45
            for k in range(n): w = k / n * math.tau; P.append(c + r * (look * math.cos(q) + (side * math.cos(w) + up * math.sin(w)) * math.sin(q))); U.append(strip(EYE, .5, i / rings))
        made.append(add('eye', P, [(i * n + k, i * n + (k + 1) % n, (i + 1) * n + (k + 1) % n, (i + 1) * n + k) for i in range(rings) for k in range(n)], U, go_with(len(P), 'Head'))); print(o.name, 'eye at', (hit / h).round(3))
    return made


def pictures(images, d, folder, name):
    """Colour graded towards the painting, with the strip for the mouth along the bottom."""
    r, g, b, gamma = d['grade']; colour = np.clip(images['diffuse'], 0, 1) ** gamma * (r, g, b); made = []
    for a, fill in ((colour, lambda c, rough: np.where(np.array(c) < .0031308, np.array(c) * 12.92, 1.055 * np.maximum(c, 1e-6) ** (1 / 2.4) - .055)), (images['normal'], lambda c, rough: (.5, .5, 1.)), (images['orm'], lambda c, rough: (1., rough, 0.))):
        page = np.zeros((SIZE, SIZE, 3), np.float32); page[:SIZE - STRIP] = np.asarray(Image.fromarray((np.clip(a, 0, 1) * 255 + .5).astype('uint8')).resize((SIZE, SIZE - STRIP), Image.LANCZOS), np.float32) / 255
        for k, (c, rough) in SWATCH.items():
            x0, x1 = k * SIZE // len(SWATCH), (k + 1) * SIZE // len(SWATCH); page[SIZE - STRIP:, x0:x1] = fill(c, rough)
            if a is not colour: continue
            up = np.linspace(1, 0, STRIP)[:, None, None]  # of the strip
            if k == EYE: u = (up - .15) / .7; page[SIZE - STRIP:, x0:x1] = np.where(u < .24, .02, np.where(u < .50, np.array((.34, .16, .055)) * (.7 + u), .05))  # pupil, iris, and dark round it
            else: page[SIZE - STRIP:, x0:x1] *= (.35 if k == FLESH else .75) + (.80 if k == FLESH else .40) * up  # darker towards the throat
        made.append(Image.fromarray((np.clip(page, 0, 1) * 255 + .5).astype('uint8')))
    made[0].save(os.path.join(folder, name + 'Colour.jpg'), quality=92); made[1].save(os.path.join(folder, name + 'Normal.png'), optimize=True); made[2].save(os.path.join(folder, name + 'Surface.png'), optimize=True)


def make(name):
    d = DOGS[name]; at = joints(d); h = d['high']; folder = os.path.join(ROOT, 'Art', name); os.makedirs(folder, exist_ok=True)
    o, images = load(name, d); W = weigh(o, at, d)
    for b in BONES: o.vertex_groups.new(name=b)
    line = cut(o, W, at, d); me = o.data; P = np.array([here(q.co) for q in me.vertices]); lower = np.zeros(len(P), bool)
    for f, a in zip(me.polygons, me.attributes['jaw'].data):
        if a.value: lower[list(f.vertices)] = True
    me.attributes.remove(me.attributes['jaw']); W = np.zeros((len(P), len(BONES)))
    for i, q in enumerate(me.vertices):
        for g in q.groups: W[i, g.group] = g.weight
    k = swing(P, lower, at, d); W *= (1 - k)[:, None]; W[:, BONES.index('Jaw')] += k; parts = [(o, W)] + mouth(line, at, d) + eyes(o, d)
    for one, w in parts:
        w = w.copy(); w[w < .02] = 0; w[w < np.sort(w, 1)[:, -4][:, None]] = 0; w /= w.sum(1, keepdims=True); one.vertex_groups.clear()
        for b in BONES: one.vertex_groups.new(name=b)
        for i, row in enumerate(w):
            for j in np.nonzero(row)[0]: one.vertex_groups[int(j)].add([i], float(row[j]), 'REPLACE')
    bpy.ops.object.select_all(action='DESELECT')
    for one, _ in parts: one.select_set(True)
    bpy.context.view_layer.objects.active = o; bpy.ops.object.join(); me = o.data; me.materials.append(bpy.data.materials.new(name)); pictures(images, d, folder, name)

    arm = bpy.data.objects.new('Root', bpy.data.armatures.new('Root')); bpy.context.collection.objects.link(arm); bpy.context.view_layer.objects.active = arm; bpy.ops.object.mode_set(mode='EDIT')
    for n in BONES:
        e = arm.data.edit_bones.new(n); e.head = there(at[n]); e.tail = e.head + Vector((0, 0, .05 * h))
        if n in PARENT: e.parent = arm.data.edit_bones[PARENT[n]]
    bpy.ops.object.mode_set(mode='OBJECT'); o.parent = arm; m = o.modifiers.new('Armature', 'ARMATURE'); m.object = arm
    if os.environ.get('HOUND_PREVIEW'): bpy.ops.wm.save_as_mainfile(filepath=os.path.join(os.environ['HOUND_PREVIEW'], name + '.blend'))
    trunk = P[(np.abs(P[:, 2] - at['Ribs'][2]) < .05 * h) & (np.abs(P[:, 1] - at['Ribs'][1]) < .1 * h)]
    with open(os.path.join(ROOT, 'Source', 'Eidolon', 'Core', name + '.inl'), 'w') as fh:
        row = lambda p: '{%.4ff, %.4ff, %.4ff}' % tuple(0. if abs(q) < 5e-5 else q for q in p)
        fh.write('// Written by Art/Tools/hound.py. Do not edit by hand.\nstatic const DogBind %sBind = {{\n' % name)
        for n in BONES: fh.write('\t%s, // %s\n' % (row(at[n]), n))
        fh.write('},\n%s, // nose\n%s, // chin\n%.4ff, // from the middle of the chest to its side\n};\n' % (row(at['Nose']), row(at['Chin']), np.abs(trunk[:, 0]).max()))
    # Unreal works in centimetres. Baking that in keeps every bone's scale at 1.
    bpy.context.scene.unit_settings.scale_length = .01
    for one in (o, arm): one.data.transform(Matrix.Scale(100, 4))
    bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); arm.select_set(True); bpy.context.view_layer.objects.active = arm
    bpy.ops.export_scene.fbx(filepath=os.path.join(folder, name + '.fbx'), use_selection=True, object_types={'ARMATURE', 'MESH'}, add_leaf_bones=False, bake_anim=False, mesh_smooth_type='FACE', path_mode='STRIP', use_tspace=False)
    print(name, len(me.vertices), 'corners', sum(len(f.vertices) - 2 for f in me.polygons), 'triangles')


if __name__ == '__main__':
    for one in sys.argv[3:] or DOGS: make(one)
