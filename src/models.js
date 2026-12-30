// Procedural low-poly characters. Each limb is one merged, vertex-coloured mesh.
import * as THREE from 'three';
const { Matrix4, Euler, Quaternion, Vector3, Color } = THREE;
const box = new THREE.BoxGeometry(1, 1, 1), cyl = new THREE.CylinderGeometry(0.5, 0.5, 1, 9), cone = new THREE.ConeGeometry(0.5, 1, 8), ball = new THREE.IcosahedronGeometry(0.5, 1), orb = new THREE.IcosahedronGeometry(0.5, 2);
const taper = new THREE.CylinderGeometry(0.36, 0.5, 1, 8), flare = new THREE.CylinderGeometry(0.5, 0.34, 1, 8), torus = new THREE.TorusGeometry(0.5, 0.08, 5, 14), gem = new THREE.OctahedronGeometry(0.5);
export const SHAPES = { box, cyl, cone, ball, orb, taper, flare, torus, gem };

/** Merge [shape, colour, position, scale, rotation?] rows into one flat-shaded geometry. */
export function bake(rows) {
  const pos = [], nor = [], col = [], m = new Matrix4(), v = new Vector3(), a = new Vector3(), b = new Vector3(), c = new Color();
  for (const [shape, color, p, s, r] of rows) {
    const g = shape.index ? shape.toNonIndexed() : shape, P = g.attributes.position; const sc = typeof s === 'number' ? [s, s, s] : s;
    m.compose(new Vector3(...p), new Quaternion().setFromEuler(new Euler(...(r || [0, 0, 0]))), new Vector3(...sc)); c.set(color);
    for (let i = 0; i < P.count; i += 3) {
      const tri = [0, 1, 2].map(k => v.fromBufferAttribute(P, i + k).applyMatrix4(m).clone()); a.subVectors(tri[1], tri[0]); b.subVectors(tri[2], tri[0]); a.cross(b).normalize();
      const j = 0.94 + ((i * 7919) % 13) / 100; for (const t of tri) { pos.push(t.x, t.y, t.z); nor.push(a.x, a.y, a.z); col.push(c.r * j, c.g * j, c.b * j); }
    }
  }
  const out = new THREE.BufferGeometry(); out.setAttribute('position', new THREE.Float32BufferAttribute(pos, 3)); out.setAttribute('normal', new THREE.Float32BufferAttribute(nor, 3)); out.setAttribute('color', new THREE.Float32BufferAttribute(col, 3)); return out;
}
export const bodyMat = new THREE.MeshLambertMaterial({ vertexColors: true });
const glowMat = new THREE.MeshBasicMaterial({ vertexColors: true });
const mix = (a, b, t) => new Color(a).lerp(new Color(b), t).getHex();

function weapon(kind, metal, accent) {
  const wood = 0x5a3c22, steel = 0xc8d0d8;
  switch (kind) {
    case 'sword': return [[box, steel, [0, -0.02, 0.62], [0.09, 0.03, 0.95]], [cone, steel, [0, -0.02, 1.16], [0.09, 0.16, 0.03], [Math.PI / 2, 0, 0]], [box, accent, [0, -0.02, 0.13], [0.32, 0.07, 0.08]], [cyl, wood, [0, -0.02, 0], [0.06, 0.24, 0.06], [Math.PI / 2, 0, 0]], [ball, accent, [0, -0.02, -0.14], 0.1]];
    case 'great': return [[box, metal, [0, 0, 0.95], [0.17, 0.05, 1.5]], [box, steel, [0, 0, 0.95], [0.22, 0.02, 1.46]], [cone, steel, [0, 0, 1.8], [0.22, 0.26, 0.04], [Math.PI / 2, 0, 0]], [box, accent, [0, 0, 0.18], [0.52, 0.1, 0.1]], [cyl, wood, [0, 0, -0.06], [0.07, 0.46, 0.07], [Math.PI / 2, 0, 0]], [gem, accent, [0, 0, -0.32], 0.15]];
    case 'axe': return [[cyl, wood, [0, 0, 0.4], [0.07, 1.5, 0.07], [Math.PI / 2, 0, 0]], [taper, steel, [0, 0.24, 0.95], [0.62, 0.4, 0.07], [0, 0, 0]], [taper, metal, [0, -0.2, 0.95], [0.5, 0.32, 0.07], [Math.PI, 0, 0]], [cone, steel, [0, 0, 1.25], [0.09, 0.24, 0.09], [Math.PI / 2, 0, 0]]];
    case 'mace': return [[cyl, wood, [0, 0, 0.3], [0.07, 0.95, 0.07], [Math.PI / 2, 0, 0]], [box, accent, [0, 0, 0.82], [0.42, 0.28, 0.26]], [box, steel, [0, 0, 0.82], [0.5, 0.2, 0.18]]];
    case 'staff': return [[cyl, wood, [0, 0, 0.25], [0.06, 2, 0.06], [Math.PI / 2, 0, 0]], [torus, accent, [0, 0, 1.32], 0.3, [0, Math.PI / 2, 0]], [cyl, accent, [0, 0, 1.12], [0.1, 0.1, 0.1], [Math.PI / 2, 0, 0]]];
    case 'spear': return [[cyl, wood, [0, 0, 0.35], [0.06, 2.3, 0.06], [Math.PI / 2, 0, 0]], [gem, steel, [0, 0, 1.62], [0.17, 0.05, 0.6]], [cyl, accent, [0, 0, 1.35], [0.12, 0.1, 0.12], [Math.PI / 2, 0, 0]]];
    case 'fork': return [[cyl, wood, [0, 0, 0.3], [0.06, 1.9, 0.06], [Math.PI / 2, 0, 0]], [box, 0x6a6a6a, [0, 0, 1.26], [0.34, 0.05, 0.05]], ...[-0.15, 0, 0.15].map(x => [cone, 0x8a8a88, [x, 0, 1.45], [0.05, 0.4, 0.05], [Math.PI / 2, 0, 0]])];
    case 'broom': return [[cyl, wood, [0, 0, 0.3], [0.05, 1.9, 0.05], [Math.PI / 2, 0, 0]], [taper, 0xc0a050, [0, 0, 1.38], [0.36, 0.5, 0.16], [-Math.PI / 2, 0, 0]]];
    case 'hammer': return [[cyl, wood, [0, 0, 0.25], [0.06, 0.9, 0.06], [Math.PI / 2, 0, 0]], [cyl, 0x8a6a42, [0, 0, 0.7], [0.26, 0.4, 0.26]], [torus, 0x5a5854, [0, 0.14, 0.7], 0.28, [Math.PI / 2, 0, 0]], [torus, 0x5a5854, [0, -0.14, 0.7], 0.28, [Math.PI / 2, 0, 0]]];
    case 'cane': return [[cyl, 0x3a2618, [0, 0, 0.25], [0.05, 1.3, 0.05], [Math.PI / 2, 0, 0]], [ball, accent, [0, 0, 0.92], 0.12]];
    case 'book': return [[box, 0x6a2a24, [0, 0.03, 0.16], [0.5, 0.06, 0.4]], [box, 0xf0e8d0, [0.12, 0.08, 0.16], [0.22, 0.05, 0.36], [0, 0, 0.12]], [box, 0xf0e8d0, [-0.12, 0.08, 0.16], [0.22, 0.05, 0.36], [0, 0, -0.12]]];
    default: return [];
  }
}
const bow = accent => [[box, 0x6a4526, [0, 0.36, 0.1], [0.06, 0.6, 0.07], [0.45, 0, 0]], [box, 0x6a4526, [0, -0.36, 0.1], [0.06, 0.6, 0.07], [-0.45, 0, 0]], [box, accent, [0, 0, 0.22], [0.08, 0.2, 0.08]], [box, 0xe0d8c0, [0, 0, -0.04], [0.012, 1.24, 0.012]]];

export function humanoid(o) {
  const L = { skin: 0xc99a78, cloth: 0x555555, metal: 0x888888, trim: 0xb08d4a, hair: 0x3a2a1e, legs: 0x3a3230, ...o };
  if (L.dead) L.skin = 0x8b9a94; if (L.skel) L.skin = 0xd8cfb4;
  const coat = L.armor === 'clothes', half = L.armor === 'half', mail = 0x82878e, shirt = L.shirt || 0xe4dccb;
  const plate = L.armor === 'plate' || (!L.armor && L.metal && !L.robe && !L.skel), dk = mix(L.cloth, 0, 0.35), dm = mix(L.metal, 0, 0.3);
  const root = new THREE.Group(), rig = new THREE.Group(), parts = {}; root.add(rig);
  const part = (name, rows, x = 0, y = 0, z = 0, parent = rig, mat = bodyMat) => { const g = new THREE.Group(); g.position.set(x, y, z); if (rows.length) { const m = new THREE.Mesh(bake(rows), mat); m.castShadow = mat === bodyMat; g.add(m); } parent.add(g); return (parts[name] = g); };
  const body = L.skel && !L.robe ? [[cyl, L.skin, [0, 0.22, -0.03], [0.09, 0.56, 0.09]], ...[0.26, 0.36, 0.46].map(y => [torus, L.skin, [0, y, 0.02], [0.42, 0.3, 0.6], [Math.PI / 2, 0, 0]]), [box, L.skin, [0, 0.02, 0], [0.3, 0.1, 0.18]], [box, L.metal, [0.2, 0.52, 0], [0.26, 0.1, 0.3], [0, 0, -0.3]]]
    : [[flare, plate ? L.metal : half ? mail : L.cloth, [0, 0.32, 0], [0.62, 0.52, 0.4]], [taper, dk, [0, 0.02, 0], [0.5, 0.22, 0.36]], [box, L.trim, [0, 0.09, 0.01], [0.47, 0.07, 0.35]], [box, L.trim, [0, 0.09, 0.19], [0.12, 0.1, 0.03]], [cyl, L.skin, [0, 0.62, 0], [0.17, 0.12, 0.17]]];
  if (plate) body.push([box, L.cloth, [0, 0.3, 0.185], [0.2, 0.5, 0.04]], [box, L.trim, [0, 0.5, 0.18], [0.4, 0.05, 0.06]], [box, L.cloth, [0, -0.14, 0.17], [0.22, 0.32, 0.03]]);
  if (coat) { body.push([box, L.vest || dk, [0, 0.3, 0.17], [0.24, 0.46, 0.07]], [box, shirt, [0, 0.54, 0.13], [0.16, 0.1, 0.1]], [taper, L.cloth, [0, -0.13, 0], [0.62, 0.34, 0.46]]); if (L.skirt) body.push([taper, L.skirt, [0, -0.45, 0], [0.92, 0.86, 0.82]]); if (L.apron) body.push([box, L.apron, [0, 0.22, 0.215], [0.28, 0.32, 0.03]], [box, L.apron, [0, L.skirt ? -0.36 : -0.2, L.skirt ? 0.34 : 0.25], [0.42, L.skirt ? 0.72 : 0.44, 0.03], [L.skirt ? -0.17 : -0.08, 0, 0]]); }
  if (half) { body.push([taper, mail, [0, -0.14, 0], [0.62, 0.36, 0.48]], [taper, dm, [0, -0.32, 0], [0.64, 0.05, 0.5]], [box, L.cloth, [0, 0.12, 0.2], [0.32, 0.86, 0.04]], [box, L.cloth, [0, 0.12, -0.2], [0.32, 0.86, 0.04]], [box, L.trim, [0, 0.34, 0.225], [0.14, 0.18, 0.02], [0, 0, 0.785]]); if (L.bare) body.push([box, 0x4a2e1a, [0, 0.3, 0.2], [0.09, 0.62, 0.05], [0, 0, 0.6]], [flare, L.cloth, [0, 0.36, 0], [0.64, 0.46, 0.42]]); }
  if (L.formal) body.push([cyl, 0xf2ecdc, [0, 0.6, 0], [0.42, 0.08, 0.42]], [taper, L.trim, [0, 0.5, 0], [0.74, 0.14, 0.5]], [box, dk, [0, 0.06, 0], [0.5, 0.12, 0.42]], [gem, 0xffe090, [0, 0.36, 0.23], 0.13]);
  if (L.armor === 'leather') body.push([box, 0x3b2817, [0.05, 0.34, 0.19], [0.08, 0.6, 0.03], [0, 0, 0.6]], [box, dk, [-0.24, -0.02, 0.05], [0.12, 0.16, 0.18]]);
  if (L.robe) body.push([taper, L.cloth, [0, -0.42, 0], [0.86, 0.84, 0.74]], [box, L.trim, [0, -0.4, 0.27], [0.16, 0.8, 0.04], [-0.12, 0, 0]], [taper, dk, [0, -0.8, 0], [0.92, 0.1, 0.8]]);
  if (L.quiver) body.push([cyl, 0x4a3018, [0.1, 0.4, -0.25], [0.18, 0.6, 0.18], [0, 0, 0.4]], ...[0, 1, 2].map(i => [cone, 0xe8e0c8, [-0.05 - i * 0.04, 0.74, -0.25], [0.05, 0.14, 0.05], [0, 0, 0.4]]));
  part('body', body, 0, 0.92, 0);
  const h = L.skel ? [[ball, L.skin, [0, 0.17, 0], [0.32, 0.34, 0.36]], [box, L.skin, [0, 0.03, 0.06], [0.18, 0.1, 0.2]]] : [[ball, L.skin, [0, 0.17, 0.01], [0.34, 0.38, 0.36]], [box, L.skin, [0, 0.14, 0.18], [0.05, 0.08, 0.06]]];
  const hair = () => h.push([ball, L.hair, [0, 0.23, -0.05], [0.4, 0.36, 0.38]], [box, L.hair, [0, 0.1, -0.14], [0.32, 0.26, 0.12]]);
  switch (L.helm) {
    case 'full': h.push([cyl, L.metal, [0, 0.2, 0], [0.42, 0.4, 0.44]], [ball, L.metal, [0, 0.38, 0], [0.42, 0.24, 0.44]], [box, L.trim, [0, 0.3, 0.02], [0.05, 0.42, 0.46]], [box, 0x0c0a0a, [0, 0.2, 0.2], [0.3, 0.05, 0.06]]); break;
    case 'horned': case 'wolf': h.push([cyl, L.metal, [0, 0.22, -0.01], [0.42, 0.36, 0.43]], [ball, L.metal, [0, 0.38, 0], [0.42, 0.24, 0.44]], [box, 0x0c0a0a, [0, 0.19, 0.2], [0.3, 0.05, 0.06]]); if (L.helm === 'horned') h.push([cone, 0xd8ccb0, [0.28, 0.44, 0], [0.12, 0.4, 0.12], [0, 0, -0.7]], [cone, 0xd8ccb0, [-0.28, 0.44, 0], [0.12, 0.4, 0.12], [0, 0, 0.7]]); else h.push([box, 0x4a3a30, [0, 0.42, 0.14], [0.26, 0.18, 0.4]], [cone, 0x4a3a30, [0.14, 0.6, -0.02], [0.12, 0.2, 0.1]], [cone, 0x4a3a30, [-0.14, 0.6, -0.02], [0.12, 0.2, 0.1]], [taper, 0x4a3a30, [0, 0.14, -0.16], [0.6, 0.5, 0.2]]); break;
    case 'crown': h.push([cyl, L.metal, [0, 0.2, -0.02], [0.4, 0.38, 0.42]], [cyl, L.trim, [0, 0.4, 0], [0.44, 0.08, 0.46]], [box, 0x0c0a0a, [0, 0.2, 0.19], [0.3, 0.06, 0.06]], ...[0, 1, 2, 3, 4, 5, 6].map(i => [cone, L.trim, [Math.sin(i * 0.9) * 0.2, 0.55 + (i % 2) * 0.05, Math.cos(i * 0.9) * 0.2], [0.09, 0.3 + (i % 2) * 0.1, 0.09]])); break;
    case 'king': hair(); h.push([taper, L.hair, [0, -0.02, 0.12], [0.24, 0.26, 0.16], [Math.PI, 0, 0]], [cyl, L.trim, [0, 0.38, -0.01], [0.42, 0.1, 0.43]], ...[0, 1, 2, 3, 4, 5, 6].map(i => [cone, L.trim, [Math.sin(i * 0.9) * 0.19, 0.5, Math.cos(i * 0.9) * 0.19], [0.09, 0.22, 0.09]]), [gem, 0xff4040, [0, 0.38, 0.22], 0.1]); break;
    case 'cap': hair(); h.push([ball, dk, [0, 0.36, -0.03], [0.46, 0.18, 0.46]], [box, dk, [0, 0.33, 0.2], [0.28, 0.04, 0.16]]); break;
    case 'straw': hair(); h.push([cyl, 0xd8b868, [0, 0.35, 0], [0.84, 0.03, 0.84]], [taper, 0xd0ae5c, [0, 0.43, 0], [0.42, 0.18, 0.42]], [cyl, L.vest || dk, [0, 0.38, 0], [0.43, 0.05, 0.43]]); break;
    case 'tricorn': hair(); h.push([ball, 0x26242a, [0, 0.38, -0.01], [0.42, 0.24, 0.42]], ...[0, 1, 2].map(i => [box, 0x26242a, [Math.sin(i * 2.094 + 1.047) * 0.2, 0.41, Math.cos(i * 2.094 + 1.047) * 0.2], [0.5, 0.14, 0.05], [0.3, i * 2.094 + 1.047, 0]]), [box, L.trim, [0.12, 0.42, 0.18], [0.1, 0.1, 0.03]]); break;
    case 'coif': h.push([ball, mail, [0, 0.21, -0.05], [0.46, 0.5, 0.42]], [taper, mail, [0, -0.03, -0.01], [0.6, 0.18, 0.5]], [cyl, L.metal, [0, 0.36, -0.02], [0.44, 0.05, 0.44]]); break;
    case 'kettle': hair(); h.push([cyl, L.metal, [0, 0.33, 0], [0.7, 0.04, 0.7]], [ball, L.metal, [0, 0.38, 0], [0.46, 0.34, 0.46]], [taper, mail, [0, -0.01, -0.04], [0.5, 0.2, 0.44]]); break;
    case 'bun': hair(); h.push([ball, L.hair, [0, 0.42, -0.16], 0.22], [cyl, L.trim, [0, 0.36, -0.12], [0.2, 0.04, 0.2], [-0.6, 0, 0]]); break;
    case 'hood': case 'cowl': h.push([ball, L.hood || dk, [0, 0.22, -0.06], [0.48, 0.48, 0.46]], [cone, L.hood || dk, [0, 0.4, -0.16], [0.3, 0.32, 0.3], [-0.8, 0, 0]], [taper, L.hood || dk, [0, -0.02, -0.02], [0.56, 0.16, 0.48]]); if (L.helm === 'cowl') h.push([box, 0x0a080c, [0, 0.17, 0.15], [0.24, 0.24, 0.06]]); break;
    case 'wizard': hair(); h.push([cyl, L.cloth, [0, 0.36, -0.01], [0.86, 0.04, 0.86], [-0.08, 0, 0]], [cone, L.cloth, [0, 0.66, -0.05], [0.42, 0.62, 0.42], [-0.18, 0, 0]], [cone, L.cloth, [0, 0.95, -0.16], [0.16, 0.3, 0.16], [-0.8, 0, 0]], [cyl, L.trim, [0, 0.42, -0.02], [0.43, 0.07, 0.43], [-0.1, 0, 0]]); break;
    case 'circlet': hair(); h.push([cyl, L.trim, [0, 0.29, -0.01], [0.41, 0.05, 0.42]], [gem, 0xfff0a0, [0, 0.31, 0.21], 0.09]); break;
    case 'antlers': hair(); h.push([ball, 0x5a4a38, [0, 0.3, -0.03], [0.42, 0.28, 0.42]]); for (const s of [1, -1]) h.push([cyl, 0xcbb890, [s * 0.2, 0.52, 0], [0.05, 0.4, 0.05], [0, 0, -s * 0.6]], [cyl, 0xcbb890, [s * 0.38, 0.72, 0.03], [0.04, 0.3, 0.04], [0.3, 0, s * 0.1]], [cyl, 0xcbb890, [s * 0.42, 0.62, 0], [0.035, 0.26, 0.035], [0, 0, -s * 1.2]]); break;
    default: if (!L.skel) hair();
  }
  part('head', h, 0, 1.56, 0);
  const eye = L.eyes || (L.dead ? 0x70d8ff : L.skel ? 0x80ff90 : 0); if (eye) part('eyes', [[box, eye, [0.075, 0.2, 0.205], [0.07, 0.035, 0.05]], [box, eye, [-0.075, 0.2, 0.205], [0.07, 0.035, 0.05]]], 0, 0, 0, parts.head, glowMat);
  const arm = s => { if (coat || half) { const g = half && (!L.bare || s < 0), r = [[taper, half && !L.bare ? mail : L.bare ? shirt : L.cloth, [0, -0.2, 0], [0.22, 0.42, 0.22], [Math.PI, 0, 0]], [flare, g ? L.metal : L.bare || coat ? shirt : 0x3e2a1a, [0, -0.46, 0.02], g ? [0.27, 0.32, 0.27] : [0.19, 0.28, 0.19], [Math.PI, 0, 0]], [ball, g ? dm : L.skin, [0, -0.65, 0.03], g ? 0.2 : 0.16], [ball, half && !L.bare ? mail : L.cloth, [s * 0.02, 0.02, 0], [0.28, 0.22, 0.32]]]; if (g) r.push([torus, L.trim, [0, -0.33, 0.02], [0.27, 0.27, 0.4], [Math.PI / 2, 0, 0]]); if (L.pauldron && s < 0) r.push([ball, L.metal, [s * 0.06, 0.05, 0], [0.44, 0.32, 0.44]], [torus, L.trim, [s * 0.06, -0.03, 0], [0.44, 0.44, 0.5], [Math.PI / 2, 0, 0]]); return r; } const thin = L.skel && !L.robe, r = [[thin ? cyl : taper, L.robe ? L.cloth : thin ? L.skin : L.skin, [0, -0.2, 0], thin ? [0.08, 0.36, 0.08] : [0.19, 0.4, 0.19], [Math.PI, 0, 0]], [thin ? cyl : flare, L.robe ? L.cloth : thin ? L.skin : plate ? dm : 0x3e2a1a, [0, -0.46, 0.02], thin ? [0.07, 0.3, 0.07] : [L.robe ? 0.3 : 0.2, 0.28, L.robe ? 0.3 : 0.2], [Math.PI, 0, 0]], [ball, plate ? dm : L.skin, [0, -0.64, 0.03], thin ? 0.11 : 0.17]];
    if (plate) r.push([ball, L.metal, [s * 0.05, 0.03, 0], [0.42, 0.3, 0.42]], [torus, L.trim, [s * 0.05, -0.04, 0], [0.42, 0.42, 0.5], [Math.PI / 2, 0, 0]]); else if (L.armor === 'leather') r.push([ball, dk, [s * 0.03, 0.02, 0], [0.32, 0.22, 0.34]]); else if (L.robe) r.push([ball, L.trim, [s * 0.02, 0.03, 0], [0.32, 0.18, 0.32]]); return r; };
  const big = L.scaleArms || 1; part('armR', arm(-1), -0.37 * big, 1.48, 0); part('armL', arm(1), 0.37 * big, 1.48, 0);
  const W = weapon(L.weapon, L.metal, L.trim); part('hand', W, 0, -0.64, 0.05, parts.armR);
  if (L.weapon === 'staff' || L.glow) part('gem', [[gem, L.glow || eye || 0xffe9a0, L.weapon === 'cane' ? [0, 0, 0.95] : L.weapon === 'book' ? [0, 0.3, 0.16] : [0, 0, 1.32], L.weapon === 'staff' ? [0.2, 0.2, 0.26] : 0.16]], 0, 0, 0, parts.hand, glowMat);
  if (L.weapon === 'bow') part('bow', bow(L.trim), 0, -0.64, 0.08, parts.armL);
  if (L.shield) part('shield', [[cyl, L.metal, [0.09, 0, 0], [0.74, 0.06, 0.94], [0, 0, Math.PI / 2]], [cyl, L.cloth, [0.125, 0, 0], [0.58, 0.04, 0.76], [0, 0, Math.PI / 2]], [box, L.trim, [0.155, 0, 0], [0.03, 0.1, 0.72]], [box, L.trim, [0.155, 0, 0], [0.03, 0.56, 0.1]], [ball, L.trim, [0.17, 0, 0], [0.12, 0.2, 0.2]]], 0.06, -0.5, 0.05, parts.armL);
  const leg = () => L.skel && !L.robe ? [[cyl, L.skin, [0, -0.22, 0], [0.09, 0.42, 0.09]], [cyl, L.skin, [0, -0.62, 0], [0.07, 0.42, 0.07]], [box, L.skin, [0, -0.88, 0.06], [0.12, 0.07, 0.26]]] : [[taper, L.legs, [0, -0.22, 0], [0.26, 0.48, 0.28], [Math.PI, 0, 0]], [flare, plate || L.greaves ? L.metal : L.hose || 0x35241a, [0, -0.62, 0], [0.25, 0.46, 0.27]], [box, plate ? dm : 0x2a1c14, [0, -0.85, 0.06], [0.2, 0.14, 0.36]], ...(plate ? [[ball, L.trim, [0, -0.42, 0.1], [0.16, 0.16, 0.14]]] : [])];
  part('legR', leg(), -0.15, 0.94, 0); part('legL', leg(), 0.15, 0.94, 0);
  if (L.cape) part('cape', [[box, L.cape, [0, -0.52, -0.02], [0.66, 1.06, 0.03]], [box, mix(L.cape, 0, 0.3), [0, -1.06, -0.02], [0.72, 0.08, 0.04]], [box, L.trim, [0, 0, 0], [0.6, 0.07, 0.08]]], 0, 1.5, -0.22);
  return { root, rig, parts, kind: 'man', height: 1.95, book: L.weapon === 'book' };
}
export function quadruped(o) {
  const [c1, c2] = o.col, cat = o.cat, dog = o.dog, root = new THREE.Group(), rig = new THREE.Group(), parts = {}; root.add(rig);
  const part = (n, rows, x, y, z, par = rig, mat = bodyMat) => { const g = new THREE.Group(); g.position.set(x, y, z); const m = new THREE.Mesh(bake(rows), mat); m.castShadow = mat === bodyMat; g.add(m); par.add(g); parts[n] = g; };
  part('body', [[orb, c1, [0, 0, 0.3], [0.52, 0.6, 0.72]], [orb, c1, [0, 0, -0.25], [0.44, 0.5, 0.8]], ...(cat ? [] : dog ? [[ball, c2, [0, 0.14, -0.2], [0.36, 0.32, 0.6]]] : [[ball, c2, [0, 0.16, 0.35], [0.46, 0.5, 0.6]], [ball, c2, [0, 0.2, 0], [0.3, 0.3, 0.8]]])], 0, 0.78, 0);
  part('head', [[ball, c1, [0, 0, 0.08], [0.36, 0.34, 0.4]], [box, c1, [0, -0.06, 0.34], [0.17, 0.16, cat ? 0.16 : 0.32]], [box, 0x16100e, [0, -0.02, cat ? 0.43 : 0.51], [0.08, 0.06, 0.04]], ...[1, -1].map(s => dog ? [ball, c2, [s * 0.19, 0.03, -0.01], [0.09, 0.32, 0.17], [0, 0, s * 0.2]] : [cone, c2, [s * 0.12, 0.22, 0], [0.13, cat ? 0.16 : 0.24, 0.09]]), ...(dog ? [[cyl, 0x9a2430, [0, -0.13, -0.16], [0.35, 0.07, 0.35], [0.9, 0, 0]], [ball, 0xe0b848, [0, -0.29, -0.02], 0.08]] : []), [cyl, c1, [0, -0.1, -0.12], [0.3, 0.4, 0.3], [0.9, 0, 0]]], 0, 1.04, 0.68);
  part('eyes', [[box, o.eyes || 0xffc040, [0.08, 0.05, 0.26], [0.05, 0.04, 0.05]], [box, o.eyes || 0xffc040, [-0.08, 0.05, 0.26], [0.05, 0.04, 0.05]]], 0, 0, 0, parts.head, glowMat);
  const leg = f => [[taper, c1, [0, -0.16, 0], [0.2, 0.42, 0.26], [Math.PI, 0, 0]], [cyl, c1, [0, -0.46, f ? 0 : -0.05], [0.1, 0.36, 0.1]], [box, c2, [0, -0.66, 0.05], [0.15, 0.1, 0.22]]];
  part('l0', leg(1), -0.17, 0.72, 0.42); part('l1', leg(1), 0.17, 0.72, 0.42); part('l2', leg(0), -0.16, 0.72, -0.48); part('l3', leg(0), 0.16, 0.72, -0.48);
  part('tail', [[cat ? cyl : taper, c2, [0, 0, -0.34], [cat ? 0.08 : 0.2, cat ? 0.9 : 0.66, cat ? 0.08 : 0.2], [cat ? 1.2 : 1.9, 0, 0]]], 0, 0.88, -0.6);
  return { root, rig, parts, kind: 'quad', height: 1.4 };
}
/** A warden: one body made out of several, badly. `many` adds the rest of the household. */
export function abomination(o) {
  const L = { skin: 0x8a9676, skin2: 0xa08478, skin3: 0x74808a, cloth: 0x3a2e24, iron: 0x4c4844, rust: 0x7a4a2c, bone: 0xcfc4a4, thread: 0x1c1512, ...o };
  const root = new THREE.Group(), rig = new THREE.Group(), parts = {}; root.add(rig);
  const part = (n, rows, x, y, z, par = rig, mat = bodyMat) => { const g = new THREE.Group(); g.position.set(x, y, z); const m = new THREE.Mesh(bake(rows), mat); m.castShadow = mat === bodyMat; g.add(m); par.add(g); return (parts[n] = g); };
  /** A seam: a dark line with cross stitches. */
  const seam = (x, y, z, len, rz, ry = 0) => { const out = [[box, L.thread, [x, y, z], [len, 0.025, 0.04], [0, ry, rz]]]; for (let i = -2; i <= 2; i++) { const k = i * len / 5; out.push([box, L.thread, [x + Math.cos(rz) * k, y + Math.sin(rz) * k, z], [0.025, 0.13, 0.05], [0, ry, rz]]); } return out; };
  const b = L.bloat ? 1.22 : 1, body = [[orb, L.skin, [0, 0.12, 0.12], [1.3 * b, 1.15 * b, 1.15 * b]], [orb, L.skin2, [0, 0.72, 0], [1.5, 0.95, 0.95]], [ball, L.skin3, [0.12, 1.05, -0.24], [1, 0.62, 0.72]], [orb, L.skin3, [-0.36, 0.3, 0.4 * b], [0.6, 0.62, 0.42]], [ball, L.skin2, [0.44, 0.02, 0.36 * b], [0.44, 0.5, 0.4]],
    [taper, L.cloth, [0, -0.42, 0.08], [1.16, 0.5, 1]], [box, L.cloth, [0.06, -0.62, 0.52], [0.52, 0.62, 0.05], [-0.1, 0, 0.05]], [torus, L.iron, [0, -0.2, 0.08], [1.3 * b, 1.18 * b, 1.4], [Math.PI / 2, 0, 0]], [box, L.rust, [0, -0.2, 0.66 * b], [0.34, 0.26, 0.08]],
    ...seam(-0.02, 0.44, 0.62 * b, 0.9, 0.12), ...seam(0.22, 0.1, 0.7 * b, 0.62, -0.9), ...seam(-0.2, 0.86, 0.46, 0.6, 0.5), ...[0, 1, 2].map(i => [torus, L.bone, [0.34, 0.6 - i * 0.12, 0.34], [0.5, 0.2, 0.7], [Math.PI / 2, 0.5, 0]]),
    ...[[-0.3, 1.3, -0.4], [0.16, 1.36, -0.44], [0.5, 1.14, -0.36]].map(([x, y, z], i) => [cone, L.bone, [x, y, z], [0.12, 0.42 + i * 0.06, 0.12], [-0.7, 0, -x * 0.5]])];
  if (L.bloat) for (let i = 0; i < 9; i++) body.push([ball, 0xc8d060, [Math.sin(i * 2.4) * 0.55, 0.1 + Math.cos(i * 1.7) * 0.4, 0.5 + Math.cos(i * 2.4) * 0.16], 0.13 + (i % 3) * 0.05]);
  if (L.many) { // faces, arms and scraps of livery
    for (const [x, y, z, k, c] of [[-0.5, 0.5, 0.56, 0.36, L.skin3], [0.46, 0.42, 0.6, 0.34, 0xc0a890], [0.02, -0.02, 0.76, 0.38, L.skin2], [-0.62, 0, 0.34, 0.32, 0xb09a80], [0.66, 0.9, 0.24, 0.34, L.skin]]) body.push([ball, c, [x, y, z], [k, k * 1.15, k]], [box, 0x0c0808, [x - k * 0.2, y + k * 0.1, z + k * 0.46], [k * 0.22, k * 0.16, 0.05]], [box, 0x0c0808, [x + k * 0.2, y + k * 0.1, z + k * 0.46], [k * 0.22, k * 0.16, 0.05]], [ball, 0x0c0808, [x, y - k * 0.26, z + k * 0.42], [k * 0.3, k * 0.36, 0.08]]);
    for (const [x, y, z, rx, rz, c] of [[-0.7, 0.4, 0.2, -1.1, 0.9, 0xb09a80], [0.72, 0.3, 0.3, -1.3, -0.8, L.skin3], [-0.3, 0.95, 0.44, -1.5, 0.3, 0xc0a890], [0.36, -0.14, 0.62, -1.2, -0.4, L.skin], [0.5, 1.2, -0.3, 0.7, -0.6, L.skin2], [-0.5, 1.2, -0.3, 0.7, 0.6, 0xb09a80]]) { const q = new THREE.Vector3(0, 1, 0).applyEuler(new THREE.Euler(-rx, 0, rz)); body.push([cyl, c, [x + q.x * 0.26, y + q.y * 0.26, z + q.z * 0.26], [0.13, 0.62, 0.13], [-rx, 0, rz]], [ball, c, [x + q.x * 0.6, y + q.y * 0.6, z + q.z * 0.6], 0.18]); }
    for (const [x, y, z, c] of [[-0.2, 0.66, 0.5, 0x2f4468], [0.2, 0.24, 0.72, 0x7a2430], [-0.44, -0.06, 0.6, 0xe0d4bc]]) body.push([box, c, [x, y, z], [0.36, 0.3, 0.06], [0.1, 0, x]]);
  }
  part('body', body, 0, 1.15, 0);
  const h = [[ball, L.skin3, [0, 0.12, 0], [0.46, 0.48, 0.46]], [box, L.skin3, [0, -0.06, 0.12], [0.36, 0.18, 0.3]], [box, 0x140c0a, [0, -0.02, 0.27], [0.24, 0.07, 0.04]], ...[-1, 0, 1].map(i => [box, L.bone, [i * 0.08, -0.03, 0.29], [0.05, 0.07, 0.03]]), ...seam(0.06, 0.28, 0.2, 0.3, 0.7), [ball, 0x140c0a, [0.1, 0.15, 0.2], [0.12, 0.11, 0.08]], [ball, 0x140c0a, [-0.1, 0.13, 0.2], [0.14, 0.13, 0.08]]];
  if (L.helm) h.push([cyl, L.iron, [0, 0.26, 0], [0.54, 0.24, 0.54]], [ball, L.iron, [0, 0.38, 0], [0.54, 0.26, 0.54]], [cyl, L.rust, [0, 0.16, 0], [0.62, 0.05, 0.62]]);
  part('head', h, 0.08, 2.02, 0.42); part('eyes', [[ball, L.eyes || 0xf0e060, [-0.1, 0.13, 0.24], 0.07], [ball, L.eyes || 0xf0e060, [0.1, 0.15, 0.24], 0.05]], 0, 0, 0, parts.head, glowMat);
  part('armR', [[ball, L.skin2, [-0.04, 0.02, 0], [0.66, 0.6, 0.62]], [taper, L.skin, [-0.05, -0.36, 0], [0.46, 0.7, 0.46], [Math.PI, 0, 0]], [flare, L.skin3, [-0.05, -0.86, 0.04], [0.44, 0.56, 0.44], [Math.PI, 0, 0]], [torus, L.iron, [-0.05, -0.74, 0.04], [0.5, 0.5, 0.8], [Math.PI / 2, 0, 0]], [ball, L.skin, [-0.05, -1.2, 0.06], [0.4, 0.38, 0.4]], ...seam(-0.05, -0.56, 0.24, 0.36, 0)], -0.8, 1.92, 0.05);
  const chain = (n, y) => Array.from({ length: n }, (_, i) => [torus, L.iron, [0, y - i * 0.13, 0.06], [0.12, 0.17, 0.5], [0, i % 2 ? Math.PI / 2 : 0, 0]]);
  part('armL', [[ball, L.skin3, [0.04, 0.02, 0], [0.52, 0.5, 0.52]], [taper, L.skin2, [0.05, -0.34, 0], [0.36, 0.66, 0.36], [Math.PI, 0, 0]], [flare, L.skin, [0.05, -0.8, 0.04], [0.32, 0.5, 0.32], [Math.PI, 0, 0]], [ball, L.skin2, [0.05, -1.08, 0.06], [0.3, 0.3, 0.3]], ...(L.many ? [] : chain(4, -1.2))], 0.78, 1.86, 0.05);
  const W = { cleaver: [[cyl, 0x4a3018, [0, 0, 0.1], [0.1, 0.6, 0.1], [Math.PI / 2, 0, 0]], [box, 0x7e7a74, [0, 0.16, 0.86], [0.06, 0.66, 1.05]], [box, 0xb8b0a4, [0, 0.49, 0.86], [0.03, 0.06, 1.05]], [box, 0x5a1a14, [0, 0.3, 1.1], [0.07, 0.3, 0.4]], [cyl, 0x14100e, [0, 0.26, 1.22], [0.14, 0.09, 0.14], [0, 0, Math.PI / 2]]],
    hook: [[cyl, 0x4a3018, [0, 0, 0.4], [0.09, 1.3, 0.09], [Math.PI / 2, 0, 0]], [cyl, L.iron, [0, 0, 1.16], [0.1, 0.34, 0.1], [Math.PI / 2, 0, 0]], ...[0, 1, 2, 3, 4, 5].map(i => [cyl, 0x8a8278, [0, 0.3 - Math.cos(i * 0.62) * 0.3, 1.34 + Math.sin(i * 0.62) * 0.3], [0.09 - i * 0.008, 0.24, 0.09 - i * 0.008], [Math.PI / 2 - i * 0.62, 0, 0]])],
    maul: [[cyl, 0x4a3018, [0, 0, 0.45], [0.1, 1.5, 0.1], [Math.PI / 2, 0, 0]], [cyl, 0x5a5650, [0, 0, 1.2], [0.5, 0.86, 0.5]], ...[-0.36, 0.36].map(y => [torus, L.rust, [0, y, 1.2], [0.56, 0.56, 0.9], [Math.PI / 2, 0, 0]])], none: [[ball, L.skin, [0, 0, 0], 0.1]] }[L.weapon || 'none'];
  part('hand', W, -0.05, -1.2, 0.08, parts.armR);
  const leg = (c, k) => [[taper, c, [0, -0.2, 0], [0.5 * k, 0.5, 0.52 * k], [Math.PI, 0, 0]], [flare, L.skin3, [0, -0.56, 0], [0.4 * k, 0.4, 0.42 * k]], [ball, L.skin, [0, -0.76, 0.1], [0.42 * k, 0.2, 0.58 * k]], [torus, L.iron, [0, -0.62, 0], [0.44 * k, 0.44 * k, 0.7], [Math.PI / 2, 0, 0]]];
  part('legR', leg(L.skin2, 1.1), -0.34, 0.84, 0); part('legL', leg(L.skin, 0.95), 0.34, 0.84, 0);
  return { root, rig, parts, kind: 'brute', height: 2.55 };
}
export function spider(o) {
  const [c1, c2] = o.col, root = new THREE.Group(), rig = new THREE.Group(), parts = {}; root.add(rig); const add = (n, rows, x, y, z, mat = bodyMat) => { const g = new THREE.Group(); g.position.set(x, y, z); const m = new THREE.Mesh(bake(rows), mat); m.castShadow = true; g.add(m); rig.add(g); parts[n] = g; };
  add('body', [[orb, c1, [0, 0.1, -0.55], [0.95, 0.8, 1.05]], [gem, c2, [0, 0.47, -0.6], [0.34, 0.14, 0.6]], [orb, c1, [0, 0, 0.15], [0.55, 0.42, 0.6]], [cone, 0xd8ccb0, [0.09, -0.15, 0.45], [0.07, 0.24, 0.07], [2.8, 0, 0]], [cone, 0xd8ccb0, [-0.09, -0.15, 0.45], [0.07, 0.24, 0.07], [2.8, 0, 0]]], 0, 0.6, 0);
  add('eyes', [[ball, 0xff4040, [0.09, 0.1, 0.4], 0.09], [ball, 0xff4040, [-0.09, 0.1, 0.4], 0.09], [ball, 0xff4040, [0.17, 0.05, 0.34], 0.06], [ball, 0xff4040, [-0.17, 0.05, 0.34], 0.06]], 0, 0.6, 0, glowMat);
  for (let i = 0; i < 8; i++) { const s = i % 2 ? 1 : -1, k = i >> 1; add('l' + i, [[cyl, c1, [s * 0.32, 0.2, 0], [0.08, 0.72, 0.08], [0, 0, -s * 0.95]], [cyl, c2, [s * 0.82, -0.05, 0], [0.055, 0.95, 0.055], [0, 0, s * 0.42]]], s * 0.2, 0.55, 0.35 - k * 0.22); parts['l' + i].rotation.y = -s * (0.6 - k * 0.42); parts['l' + i].userData.y = parts['l' + i].rotation.y; }
  return { root, rig, parts, kind: 'spider', height: 1.3 };
}
export function ooze(o) {
  const root = new THREE.Group(), rig = new THREE.Group(); root.add(rig); const mat = new THREE.MeshLambertMaterial({ color: o.col[0], transparent: true, opacity: 0.82, emissive: o.col[0], emissiveIntensity: 0.25 });
  const m = new THREE.Mesh(new THREE.SphereGeometry(0.85, o.small ? 12 : 18, o.small ? 8 : 12, 0, Math.PI * 2, 0, Math.PI * 0.62), mat); m.position.y = 0.28; m.castShadow = true; rig.add(m);
  if (!o.small) rig.add(new THREE.Mesh(bake([[ball, 0xd8ccb0, [0.2, 0.5, 0.1], [0.28, 0.28, 0.3]], [cyl, 0xd8ccb0, [-0.25, 0.4, 0.15], [0.07, 0.5, 0.07], [0.5, 0, 1]], [cyl, 0xd8ccb0, [0, 0.3, -0.3], [0.06, 0.6, 0.06], [1.2, 0.3, 0]], [box, 0x111111, [0.14, 0.52, 0.24], [0.06, 0.07, 0.03]], [box, 0x111111, [0.26, 0.52, 0.22], [0.06, 0.07, 0.03]]]), bodyMat));
  const eyes = new THREE.Mesh(bake([[ball, o.col[1], [0.25, 0.82, 0.55], 0.17], [ball, o.col[1], [-0.18, 0.9, 0.55], 0.22], [ball, o.col[1], [0.02, 0.7, 0.72], 0.12]]), glowMat); rig.add(eyes);
  return { root, rig, parts: {}, kind: 'ooze', height: 1.4 };
}
export function ghost(o) {
  const [c1, c2] = o.col, root = new THREE.Group(), rig = new THREE.Group(), parts = {}; root.add(rig); const mat = new THREE.MeshLambertMaterial({ vertexColors: true, transparent: true, opacity: 0.72, emissive: c2, emissiveIntensity: 0.55 });
  const add = (n, rows, x, y, z, m = mat) => { const g = new THREE.Group(); g.position.set(x, y, z); g.add(new THREE.Mesh(bake(rows), m)); rig.add(g); parts[n] = g; };
  add('body', [[flare, c1, [0, 0.3, 0], [0.5, 0.5, 0.34]], [taper, c1, [0, -0.3, -0.05], [0.8, 0.9, 0.62], [0.12, 0, 0]], [cone, c2, [0, -0.8, -0.3], [0.62, 0.8, 0.5], [Math.PI - 0.5, 0, 0]]], 0, 1.15, 0);
  add('head', [[ball, c1, [0, 0.17, 0], [0.32, 0.4, 0.34]], [ball, c2, [0, 0.22, -0.06], [0.44, 0.46, 0.4]], [taper, c2, [0, -0.15, -0.14], [0.56, 0.66, 0.22]], ...(o.crown ? [0, 1, 2, 3, 4].map(i => [cone, 0xffffff, [Math.sin(i * 0.7 - 1.4) * 0.2, 0.5, Math.cos(i * 0.7 - 1.4) * 0.14], [0.06, 0.28, 0.06]]) : [])], 0, 1.74, 0);
  add('eyes', [[box, 0x081018, [0.075, 0.2, 0.17], [0.08, 0.1, 0.04]], [box, 0x081018, [-0.075, 0.2, 0.17], [0.08, 0.1, 0.04]], [box, 0x081018, [0, 0.04, 0.165], [0.08, 0.12, 0.04]]], 0, 1.74, 0, glowMat);
  const arm = [[taper, c1, [0, -0.2, 0], [0.18, 0.44, 0.18], [Math.PI, 0, 0]], [flare, c1, [0, -0.5, 0], [0.32, 0.34, 0.26], [Math.PI, 0, 0]], [ball, c1, [0, -0.7, 0], [0.12, 0.2, 0.12]]]; add('armR', arm, -0.32, 1.62, 0); add('armL', arm, 0.32, 1.62, 0);
  return { root, rig, parts, kind: 'ghost', height: 2.1 };
}

export const HEROES = {
  'warrior/bulwark': { armor: 'plate', cloth: 0x7a1f1f, metal: 0x8d949c, trim: 0xc2a05a, helm: 'full', weapon: 'sword', shield: true },
  'warrior/warlord': { armor: 'plate', cloth: 0x8a2418, metal: 0x5d5f66, trim: 0xa8623a, hair: 0x7a3a1c, weapon: 'great' },
  'priest/mercy': { armor: 'cloth', robe: true, cloth: 0xe6dfcf, trim: 0xd8a93c, helm: 'circlet', hair: 0xb8925a, weapon: 'staff', glow: 0xffe9a0 },
  'priest/umbral': { armor: 'cloth', robe: true, cloth: 0x3a2656, trim: 0x9a7ad0, helm: 'cowl', hood: 0x241638, weapon: 'staff', glow: 0xb070ff, eyes: 0xc890ff },
  'paladin/radiance': { armor: 'plate', cloth: 0xe8dcc0, metal: 0xc9b27a, trim: 0xf0d890, hair: 0xd8b878, weapon: 'mace', cape: 0x355a94, helm: 'circlet' },
  'paladin/aegis': { armor: 'plate', cloth: 0x2f558f, metal: 0xc4c8cc, trim: 0xd8b04c, helm: 'full', weapon: 'mace', shield: true, cape: 0x2f558f },
  'mage/frost': { armor: 'cloth', robe: true, cloth: 0x2f6aa8, trim: 0xcfe8f8, helm: 'wizard', hair: 0xe0e0e0, weapon: 'staff', glow: 0x90e0ff },
  'mage/fire': { armor: 'cloth', robe: true, cloth: 0x9a2a1a, trim: 0xf0a83c, helm: 'wizard', hair: 0x3a1a10, weapon: 'staff', glow: 0xff8a30 },
  'ranger/packlord': { armor: 'leather', cloth: 0x5a5a2c, trim: 0xa87a42, helm: 'hood', hood: 0x3f4a24, weapon: 'bow', quiver: true, cape: 0x3f4a24 },
  'ranger/trapper': { armor: 'leather', cloth: 0x6a4a2c, trim: 0xb8904a, hair: 0x8a4a22, weapon: 'bow', quiver: true, cape: 0x4a2c20 },
  'druid/grove': { armor: 'leather', robe: true, cloth: 0x4a6a34, trim: 0xb8944c, helm: 'antlers', hair: 0x5a3a20, weapon: 'staff', glow: 0xa0ff70 },
  'druid/wildfang': { cat: true, col: [0x5a3a22, 0x2c1a10], eyes: 0xa0ff60 },
};
export function buildUnit(u) {
  let m; if (u.kind === 'pet') m = quadruped({ col: [0x8a8478, 0x5c564e], eyes: 0x80d0ff });
  else if (u.side === 'party') { const h = HEROES[`${u.cls}/${u.spec}`]; m = h.cat ? quadruped(h) : humanoid(h); }
  else { const d = u.def; m = d.model === 'wolf' ? quadruped({ col: d.col, dog: d.dog, eyes: d.dog ? 0x1c120a : 0xffa030 }) : d.model === 'brute' ? abomination(d.look) : d.model === 'spider' ? spider(d) : d.model === 'ooze' ? ooze(d) : d.model === 'ghost' ? ghost(d) : humanoid(d.model === 'ghoul' ? { ...d.look, metal: 0, armor: 'leather', dead: false, eyes: 0xd0ff60, hunch: true, helm: 'none', hair: d.look.skin } : d.look); if (d.model === 'ghoul') m.hunch = 0.5; m.root.scale.setScalar(u.scale); if (d.model === 'spider') m.root.scale.multiplyScalar(0.95); }
  m.t = Math.random() * 9; m.walk = 0; m.swing = 0; m.hit = 0; m.dead = 0; m.scale = m.root.scale.x; m.height *= m.scale; return m;
}
const L = THREE.MathUtils.lerp;
/** Advance a model's pose. `speed` is ground speed in m/s. */
export function pose(m, dt, speed, casting, alive, air = 0) {
  m.t += dt; m.walk += dt * speed * (m.kind === 'quad' ? 1.9 : 1.55) / Math.sqrt(m.scale); m.amt = L(m.amt || 0, Math.min(1, speed / 5), Math.min(1, dt * 10)); m.swing = Math.max(0, m.swing - dt * 2.8); m.hit = Math.max(0, m.hit - dt * 5); m.cast = L(m.cast || 0, casting ? 1 : 0, Math.min(1, dt * 9)); m.dead = alive ? Math.max(0, m.dead - dt * 2) : Math.min(1, m.dead + dt * 1.9);
  const P = m.parts, s = Math.sin(m.walk), a = m.amt, sw = m.swing > 0 ? Math.sin((1 - m.swing) * Math.PI) : 0, br = Math.sin(m.t * 1.8) * 0.02, d = m.dead * m.dead;
  if (m.kind === 'man') {
    m.rig.position.y = Math.abs(Math.cos(m.walk)) * 0.07 * a - d * 0.1; m.rig.rotation.x = a * 0.1 + (m.hunch || 0) * 0.45 - m.hit * 0.1; P.legR.rotation.x = s * 0.85 * a - air * 0.6; P.legL.rotation.x = -s * 0.85 * a + air * 0.4;
    P.armR.rotation.set(-0.25 - s * 0.6 * a - sw * 2.1 - m.cast * 1.3, sw * 0.5, -0.12 - m.cast * 0.15); P.armL.rotation.set(-0.15 + s * 0.6 * a - m.cast * 1.55 - sw * (P.bow ? 1.4 : 0.2), 0, 0.12 + m.cast * 0.25);
    if (m.hunch) { P.armR.rotation.x -= 0.6; P.armL.rotation.x -= 0.6; } if (P.hand) P.hand.rotation.x = 0.25 - sw * 0.7 + (m.book ? 0 : P.gem ? -1.15 + m.cast * 1.3 : 0); P.body.rotation.y = s * 0.1 * a - sw * 0.45; P.body.position.y = 0.92 + br; P.head.position.y = 1.56 + br; P.head.rotation.y = sw * 0.2; if (P.cape) P.cape.rotation.x = 0.1 + a * 0.5 + Math.sin(m.t * 3) * 0.04 + (P.legL.rotation.x > 0 ? 0.03 : 0);
  } else if (m.kind === 'quad') {
    m.rig.position.y = Math.abs(s) * 0.08 * a; m.rig.rotation.x = Math.sin(m.walk * 2) * 0.05 * a - sw * 0.35; m.rig.position.z = sw * 0.5; P.l0.rotation.x = s * 0.9 * a - sw * 1.1; P.l1.rotation.x = Math.sin(m.walk + 0.7) * 0.9 * a; P.l2.rotation.x = -s * 0.9 * a; P.l3.rotation.x = -Math.sin(m.walk + 0.7) * 0.9 * a; P.head.rotation.x = br * 3 + sw * 0.5 - m.cast * 0.6; P.tail.rotation.set(Math.sin(m.t * 2) * 0.1 - a * 0.3, Math.sin(m.t * 2.6) * 0.3, 0);
  } else if (m.kind === 'brute') { // a heavy, lopsided stomp
    m.rig.position.y = Math.abs(Math.cos(m.walk)) * 0.1 * a - d * 0.1; m.rig.rotation.x = a * 0.12 + sw * 0.24 - m.hit * 0.04; m.rig.rotation.z = s * 0.07 * a; P.legR.rotation.x = s * 0.65 * a; P.legL.rotation.x = -s * 0.55 * a;
    P.armR.rotation.set(-0.35 - s * 0.35 * a - sw * 2 - m.cast * 2.1, sw * 0.4, -0.16 - m.cast * 0.1); P.armL.rotation.set(-0.45 + s * 0.45 * a - m.cast * 1.2 - sw * 0.5, 0, 0.2 + m.cast * 0.3); P.hand.rotation.x = 0.35 - sw * 0.5; P.body.scale.set(1 + br * 1.4, 1 + br, 1 + br * 1.8); P.body.rotation.y = s * 0.08 * a - sw * 0.35; P.head.rotation.set(br * 3 + m.cast * 0.2, Math.sin(m.t * 0.7) * 0.25 * (1 - a), Math.sin(m.t * 0.9) * 0.1);
  } else if (m.kind === 'spider') { m.rig.position.y = br * 2; m.rig.position.z = sw * 0.6; for (let i = 0; i < 8; i++) { const l = P['l' + i], k = Math.sin(m.walk * 1.6 + (i % 4) * 1.6 + (i % 2) * 3.1); l.rotation.y = l.userData.y + k * 0.35 * a; l.rotation.z = Math.max(0, k) * 0.25 * a * (i % 2 ? 1 : -1); } }
  else if (m.kind === 'ooze') { const k = Math.sin(m.t * 3.2) * 0.07 + sw * 0.35 + Math.sin(m.walk * 2) * 0.1 * a; m.rig.scale.set(1 - k * 0.6, 1 + k, 1 - k * 0.6 + sw * 0.4); }
  else { m.rig.position.y = 0.25 + Math.sin(m.t * 1.6) * 0.12; m.rig.rotation.x = a * 0.25; P.armR.rotation.set(-0.5 - sw * 1.8 - m.cast * 1.7, 0, -0.25 - m.cast * 0.4); P.armL.rotation.set(-0.5 - m.cast * 1.7, 0, 0.25 + m.cast * 0.4); P.head.rotation.x = -m.cast * 0.4; }
  if (m.kind === 'ooze' || m.kind === 'ghost') { const k = Math.max(0.02, 1 - d); m.root.scale.set(m.scale * (1 + d * 0.4), m.scale * k, m.scale * (1 + d * 0.4)); } else { m.rig.rotation.z = d * 1.5; if (d) m.rig.position.y += d * 0.18; }
}
