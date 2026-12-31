// Builds both dungeons from the browser game's layout, with the models in Art/Tools/models standing in for its simple shapes, and writes their geometry for castle.py.
// node Art/Tools/castle.mjs <folder to write to>      Needs Playwright and Chromium.
import { createRequire } from 'module';
import fs from 'fs';
import path from 'path';
import { fileURLToPath } from 'url';
const { chromium } = createRequire('/')('playwright');
const root = path.join(path.dirname(fileURLToPath(import.meta.url)), '../../browser'), out = process.argv[2];

const shapes = `
import * as THREE from 'three';
const { Matrix4, Euler, Quaternion, Vector3, Color } = THREE;
const box = new THREE.BoxGeometry(1, 1, 1), cyl = new THREE.CylinderGeometry(0.5, 0.5, 1, 18), cone = new THREE.ConeGeometry(0.5, 1, 18), ball = new THREE.IcosahedronGeometry(0.5, 1), orb = new THREE.IcosahedronGeometry(0.5, 3);
const taper = new THREE.CylinderGeometry(0.36, 0.5, 1, 18), flare = new THREE.CylinderGeometry(0.5, 0.34, 1, 18), torus = new THREE.TorusGeometry(0.5, 0.08, 8, 28), gem = new THREE.OctahedronGeometry(0.5);
const fine = new THREE.IcosahedronGeometry(0.5, 4), mid = new THREE.IcosahedronGeometry(0.5, 2), thin = new THREE.CylinderGeometry(0.5, 0.5, 1, 8);
export const SHAPES = { box, cyl, cone, ball, orb, taper, flare, torus, gem };
export const KINDS = ['stuff', 'gold', 'iron', 'timber', 'leaf', 'rock', 'marble', 'cloth'];
const hsl = {};
export function kindOf(shape, hex) {
  new Color(hex).getHSL(hsl, THREE.SRGBColorSpace); const { h, s, l } = hsl;
  if ([0xb08a3c, 0xc8a040, 0x8a6a34, 0xc89a48].includes(hex)) return 1;
  if (l < 0.27 && s < 0.13) return 2;
  if (h > 0.2 && h < 0.42 && s > 0.12) return 4;
  if (s < 0.14 && l > 0.6) return 6;
  if (s < 0.17) return 5;
  if (h > 0.04 && h < 0.115 && l < 0.5 && s < 0.6) return 3;
  if (s > 0.3 && l < 0.42 && shape === box) return 7;
  return 0;
}
const wob = (v, k) => Math.sin(v.x * 9 * k + v.y * 5 * k) * Math.sin(v.y * 8 * k + v.z * 6 * k + 1) * 0.6 + Math.sin(v.z * 17 * k + v.x * 13 * k) * Math.sin(v.y * 19 * k) * 0.4;
/** A box with its edges taken off, as three-corner runs. */
function chamfer(sx, sy, sz) {
  const least = Math.min(sx, sy, sz), b = least < 0.07 ? 0 : Math.min(0.045, least * 0.14), H = [sx / 2, sy / 2, sz / 2], tris = [];
  const add = (a, n) => { const c = new Vector3().subVectors(a[1], a[0]).cross(new Vector3().subVectors(a[2], a[0])); if (c.dot(n) < 0) a.reverse(); for (let i = 1; i < a.length - 1; i++) tris.push([a[0], a[i], a[i + 1]]); };
  const at = (s, full) => new Vector3(...[0, 1, 2].map(k => s[k] * (full === k ? H[k] : H[k] - b)));
  for (let k = 0; k < 3; k++) { const u = (k + 1) % 3, v = (k + 2) % 3; for (const s of [-1, 1]) { const c = [[-1, -1], [1, -1], [1, 1], [-1, 1]].map(([p, q]) => { const w = []; w[k] = s; w[u] = p; w[v] = q; return at(w, k); }), n = new Vector3().setComponent(k, s); add(c, n); } }
  if (b) {
    for (let k = 0; k < 3; k++) { const u = (k + 1) % 3, v = (k + 2) % 3; for (const p of [-1, 1]) for (const q of [-1, 1]) { const w = s => { const r = []; r[k] = s; r[u] = p; r[v] = q; return r; }; add([at(w(-1), u), at(w(1), u), at(w(1), v), at(w(-1), v)], new Vector3().setComponent(u, p).setComponent(v, q)); } }
    for (const x of [-1, 1]) for (const y of [-1, 1]) for (const z of [-1, 1]) add([0, 1, 2].map(k => at([x, y, z], k)), new Vector3(x, y, z));
  }
  return tris;
}
export function bake(rows) {
  const pos = [], nor = [], col = [], uv = [], kind = [], m = new Matrix4(), nm = new THREE.Matrix3(), c = new Color(), e1 = new Vector3(), e2 = new Vector3();
  for (const [shape0, color, p, s, r] of rows) {
    const sc = typeof s === 'number' ? [s, s, s] : s, big = Math.max(...sc), k = kindOf(shape0, new Color(color).getHex());
    const q = new Quaternion().setFromEuler(new Euler(...(r || [0, 0, 0]))); let tris, smooth = false; c.set(color);
    if (shape0 === box) { m.compose(new Vector3(...p), q, new Vector3(1, 1, 1)); tris = chamfer(...sc).map(t => t.map(v => ({ v: v.clone().applyMatrix4(m) }))); }
    else {
      let shape = shape0; const round = shape === ball || shape === orb, bumpy = round && (k === 4 || k === 5) && big > 0.7;
      if (round) shape = big > 2.6 && bumpy ? fine : big > 0.9 ? orb : big > 0.4 ? mid : ball; if (shape === cyl && Math.max(sc[0], sc[2]) < 0.2) shape = thin;
      smooth = shape0 !== gem && !(bumpy && k === 5); m.compose(new Vector3(...p), q, new Vector3(...sc)); nm.getNormalMatrix(m);
      const g = shape.index ? shape.toNonIndexed() : shape, P = g.attributes.position, N = g.attributes.normal; tris = [];
      for (let i = 0; i < P.count; i += 3) tris.push([0, 1, 2].map(j => { const v = new Vector3().fromBufferAttribute(P, i + j), n = new Vector3().fromBufferAttribute(N, i + j); if (bumpy) v.multiplyScalar(1 + wob(v.clone().addScalar(p[0] * 0.37 + p[2] * 0.21), k === 4 ? 1.5 : 0.8) * (k === 4 ? 0.13 : 0.16)); return { v: v.applyMatrix4(m), n: n.applyMatrix3(nm).normalize() }; }));
    }
    for (const t of tris) {
      e1.subVectors(t[1].v, t[0].v); e2.subVectors(t[2].v, t[0].v); const f = new Vector3().crossVectors(e1, e2); if (f.lengthSq() < 1e-14) continue; f.normalize();
      const a = [Math.abs(f.x), Math.abs(f.y), Math.abs(f.z)], ax = a[1] > 0.7 ? 1 : a[0] > a[2] ? 0 : 2;
      for (const { v, n } of t) { const w = smooth ? n : f; pos.push(v.x, v.y, v.z); nor.push(w.x, w.y, w.z); col.push(c.r, c.g, c.b); kind.push(k); uv.push(...(ax === 1 ? [v.x / 2, v.z / 2] : ax === 0 ? [v.z / 2, v.y / 2] : [v.x / 2, v.y / 2])); }
    }
  }
  const o = new THREE.BufferGeometry(); for (const [n, a, w] of [['position', pos, 3], ['normal', nor, 3], ['color', col, 3], ['uv', uv, 2], ['kind', kind, 1]]) o.setAttribute(n, new THREE.Float32BufferAttribute(a, w)); return o;
}
export const bodyMat = new THREE.MeshLambertMaterial({ vertexColors: true });
export const glowMat = new THREE.MeshBasicMaterial({ vertexColors: true });
export const mix = (a, b, t) => new Color(a).lerp(new Color(b), t).getHex();
`;

// Stonework the browser game does without.
const more = `
  {
    const keep = MAP.id === 'hollowmoor', trim = keep ? 'slab' : 'grime', open = f => { const o = { n: [], s: [], e: [], w: [] }; for (const g of FLOORS) if (g.pass || g.h && g.h < f.h && (g.ramp || g.id === 'keepdoor' || g.id === 'eastpass')) { const lo = (g.y ?? g.y0) + g.h, hi = (g.y ?? g.y1) + g.h, X = g.x0 < f.x1 && g.x1 > f.x0, Z = g.z0 < f.z1 && g.z1 > f.z0; if (X && g.z1 === f.z0) o.n.push([g.x0, g.x1, hi]); if (X && g.z0 === f.z1) o.s.push([g.x0, g.x1, lo]); if (Z && g.x1 === f.x0) o.w.push([g.z0, g.z1, hi]); if (Z && g.x0 === f.x1) o.e.push([g.z0, g.z1, lo]); } return o; };
    for (const f of FLOORS) {
      if (f.pass || f.ramp || f.open || !f.h || ['keepdoor', 'eastpass'].includes(f.id)) continue;
      const y = f.y, top = y + f.h, o = open(f), d = keep ? [0.9, 0.86, 0.78] : [0.8, 0.78, 0.7];
      for (const [k, h0, h1] of [[0.42, 0.34, 0], [0.24, 0.72, 0.34]]) { wallZ(trim, f.x0, f.x1, f.z0, f.z0 + k, top - h0, top - h1, [], d, false); wallZ(trim, f.x0, f.x1, f.z1 - k, f.z1, top - h0, top - h1, [], d, false); wallX(trim, f.x0, f.x0 + k, f.z0, f.z1, top - h0, top - h1, [], d, false); wallX(trim, f.x1 - k, f.x1, f.z0, f.z1, top - h0, top - h1, [], d, false); }
      if (keep && f.id !== 'vault') { const along = f.z1 - f.z0 > f.x1 - f.x0, n = Math.round((along ? f.z1 - f.z0 : f.x1 - f.x0) / 5.5); for (let i = 1; i < n; i++) { const a = lerp(along ? f.z0 : f.x0, along ? f.z1 : f.x1, i / n), w = [0.62, 0.56, 0.5]; if (along) { B('wood', f.x0, top - 0.75, a - 0.28, f.x1, top, a + 0.28, w); for (const [x, s] of [[f.x0, 1], [f.x1, -1]]) { B(trim, Math.min(x, x + s * 0.8), top - 1.5, a - 0.34, Math.max(x, x + s * 0.8), top - 0.75, a + 0.34, d); B(trim, Math.min(x, x + s * 0.45), top - 2.1, a - 0.28, Math.max(x, x + s * 0.45), top - 1.5, a + 0.28, d); } } else { B('wood', a - 0.28, top - 0.75, f.z0, a + 0.28, top, f.z1, w); for (const [z, s] of [[f.z0, 1], [f.z1, -1]]) { B(trim, a - 0.34, top - 1.5, Math.min(z, z + s * 0.8), a + 0.34, top - 0.75, Math.max(z, z + s * 0.8), d); B(trim, a - 0.28, top - 2.1, Math.min(z, z + s * 0.45), a + 0.28, top - 1.5, Math.max(z, z + s * 0.45), d); } } } }
      // a round-headed arch in every doorway, with a moulded surround
      for (const side of ['n', 's', 'w', 'e']) for (const [a, b, h] of o[side]) {
        const X = side === 'n' || side === 's', wall = { n: f.z0, s: f.z1, w: f.x0, e: f.x1 }[side], into = side === 'n' || side === 'w' ? 1 : -1, c = (a + b) / 2, r = (b - a) / 2, rise = Math.min(r * 0.6, h - y - 2.9), N = 16, p = (u, yy, v) => (X ? [u, yy, v] : [v, yy, u]), face = wall + into * 0.3, back = wall - into * 0.5, mt = mats[trim];
        const arc = i => { const t = -1 + 2 * i / N; return [c + t * r, h - rise * (1 - Math.sqrt(Math.max(0, 1 - t * t)))]; };
        const Q = (pts, n) => { const e1 = pts[1].map((v, i) => v - pts[0][i]), e2 = pts[2].map((v, i) => v - pts[0][i]), cr = [e1[1] * e2[2] - e1[2] * e2[1], e1[2] * e2[0] - e1[0] * e2[2], e1[0] * e2[1] - e1[1] * e2[0]]; if (cr[0] * n[0] + cr[1] * n[1] + cr[2] * n[2] < 0) pts.reverse(); quad(mt, pts, n, pts.map(q => [X ? q[0] : q[2], Math.abs(n[1]) > 0.6 ? (X ? q[2] : q[0]) : q[1]]), d); };
        for (let i = 0; i < N; i++) { const [u0, h0] = arc(i), [u1, h1] = arc(i + 1); for (const [v, s] of [[face, into], [back, -into]]) Q([p(u0, h0, v), p(u1, h1, v), p(u1, h + 0.45, v), p(u0, h + 0.45, v)], X ? [0, 0, s] : [s, 0, 0]); const l = Math.hypot(u1 - u0, h1 - h0), nu = (h1 - h0) / l, ny = -(u1 - u0) / l; Q([p(u0, h0, face), p(u1, h1, face), p(u1, h1, back), p(u0, h0, back)], X ? [nu, ny, 0] : [0, ny, nu]); }
        const V = (u0, u1, y0, y1, k) => { const q = [Math.min(wall - into * 0.02, wall + into * k), Math.max(wall - into * 0.02, wall + into * k)]; if (X) B(trim, u0, y0, q[0], u1, y1, q[1], d); else B(trim, q[0], y0, u0, q[1], y1, u1, d); };
        for (const [u0, u1] of [[a - 0.55, a], [b, b + 0.55]]) { V(u0, u1, y, h + 0.45, 0.3); V(u0 - 0.1, u1 + 0.1, y, y + 0.5, 0.42); V(u0 - 0.08, u1 + 0.08, h - rise - 0.3, h - rise, 0.4); } V(a - 0.7, b + 0.7, h + 0.45, h + 0.75, 0.42); V(c - 0.24, c + 0.24, h - 0.12, h + 0.6, 0.48);
      }
    }
    if (keep) {
      // outside: a battered foot, string courses, corbels under the battlements, buttresses and arrow slits
      const k = [0.92, 0.9, 0.86]; for (const s of [-1, 1]) { const x = s * 18.6; B('slab', Math.min(s * 4.4, s * 33), 18.2, 24, Math.max(s * 4.4, s * 33), 18.5, 24.22, k); B('wall', Math.min(s * 4.6, s * 33), 12, 24, Math.max(s * 4.6, s * 33), 14.6, 24.5, k);
        for (let i = 0; i < 28; i++) { const a = s * (4.8 + i); if (Math.abs(a) > 32) break; B('slab', a - 0.2, 22.2, 24, a + 0.2, 22.9, 24.5, k); } B('slab', Math.min(s * 4.4, s * 33.4), 22.85, 23.9, Math.max(s * 4.4, s * 33.4), 23.12, 24.62, k);
        for (const a of [12, 16.5, 21, 25.5]) { B('slab', s * a - 0.45, 15.8, 23.98, s * a + 0.45, 18, 24.12, k); P(box, 0x0c0b0a, [s * a, 16.9, 24.1], [0.16, 1.7, 0.1]); P(box, 0x0c0b0a, [s * a, 17.1, 24.1], [0.55, 0.16, 0.1]); }
        for (let z = -34; z > -78; z -= 7) { if (z === -55) continue; B('wall', Math.min(s * 17, x), 12, z - 0.8, Math.max(s * 17, x), 27, z + 0.8, k); B('slab', Math.min(s * 17, s * 18), 27, z - 0.8, Math.max(s * 17, s * 18), 29.4, z + 0.8, k); B('slab', Math.min(s * 17, s * 17.5), 32.4, z - 3.6, Math.max(s * 17, s * 17.5), 33, z + 3.4, k); }
        }
      B('slab', -33, 19.6, -28.02, -5, 19.9, -27.75, k); B('slab', 5, 19.6, -28.02, 33, 19.9, -27.75, k); B('slab', -33.3, 26.7, -28.05, 33.3, 27.05, -27.5, k);
      { // the portcullis, drawn up
        for (let x = -3.6; x <= 3.7; x += 0.6) { P(box, 0x3c3a3c, [x, 21.2, 22], [0.13, 3.4, 0.13]); P(cone, 0x3c3a3c, [x, 19.35, 22], [0.17, 0.4, 0.17], [Math.PI, 0, 0]); } for (let y = 19.8; y < 22.8; y += 0.8) P(box, 0x3c3a3c, [0, y, 22], [7.8, 0.12, 0.1]); }
    }
  }
  // ---- props`;

/** Puts the models of Art/Tools/models where the browser game has its own simple shapes. */
function remodel(swap, between) {
  swap("import { bake, SHAPES, bodyMat } from './models.js';", "import { bake, SHAPES, bodyMat } from './models.js';\nimport * as KIT from '/src/castle/kit.js';\nimport * as ARCH from '/src/castle/arch.js';\nimport * as PL from '/src/castle/plants.js';\nimport { dress } from '/src/castle/props.js';");
  between('  const crenel = ', '  const gable =', '  const crenel = ARCH.crenel, tower = ARCH.tower;\n');
  // Hollowmoor's front, pictures, windows and hangings
  between('  E(cyl, 0xffa040, [0, 31.5, -27.9]', '  const O = { hall:', '  ARCH.hallFront(); ARCH.outerGate();\n');
  between('  for (const [x, z, y] of [[-13.8', "  wallZ('wall', -60, -38, 35.6", '  [[-13.8, -49, 19.4], [-13.8, -57.5, 19.4], [-13.8, -72.5, 19.4], [13.8, -47.5, 19.4], [13.8, -58.5, 19.4], [-17.8, -101, 22.5], [17.8, -101, 22.5], [-17.8, -116, 22.5], [17.8, -116, 22.5], [22.2, -46, 19.6], [22.2, -60, 19.6]].forEach(([x, z, y], i) => { const k = x < 0 || x === 22.2 ? 1 : -1; ARCH.portrait(x - k * 0.13, z, y, k, i); });\n');
  between('  // tall windows\n', '  for (const [x, z, y, w] of', '  for (const z of [-44, -53, -62]) ARCH.hallWindow(49.98, 23.1, z, -1, 1.7, 6.2, 0xffd89c, false);\n  for (const x of [-13.98, 13.98]) for (const z of [-37, -45, -61, -69]) ARCH.hallWindow(x, 22, z, x < 0 ? 1 : -1, 1.1, 3.2, 0xffd090, true);\n  for (const x of [-17.98, 17.98]) for (const z of [-105, -120]) ARCH.hallWindow(x, 26, z, x < 0 ? 1 : -1, 1.6, 5.2, 0xffc080, true);\n');
  between('  for (const [x, z, y, w] of', '  } else {', '  for (const [x, z, y, w] of [[-13.98, -53, 23, 0], [13.98, -53, 23, 0], [-9, -31.02, 22, 1], [9, -31.02, 22, 1], [-11, -90.02, 27, 1], [11, -90.02, 27, 1]]) ARCH.wallBanner(x, z, y, w, w ? -1 : x < 0 ? 1 : -1);\n\n');
  swap('P(ball, i % 2 ? 0x5a564a : 0x6a6458, [x, y + 0.1, z], [1.6, 0.8, 1.6], [i, s, 0]);', 'ARCH.lip(x, y + 0.1, z, i, s);');
  swap('grating(50.86, -110, v.y);', 'ARCH.grating(50.86, v.y, -110);');
  // the Undercroft's vaults and outer wall
  swap("B('grime', Math.min(x, x + s * 0.7), f.y, z - 0.7, Math.max(x, x + s * 0.7), f.y + f.h, z + 0.7, [0.8, 0.78, 0.72]);", 'ARCH.pilaster(x, f.y, z, f.h, s * Math.PI / 2);');
  between('P(cyl, 0x4a3a2c, [x, y, z + 0.3]', '\n    // ceiling ribs', 'ARCH.outfall(x, y, z, f.y); } }');
  swap("B('wood', x - 0.3, f.y + f.h - 0.6, f.z0, x + 0.3, f.y + f.h, f.z1, [0.5, 0.46, 0.42]);", 'ARCH.beam(x, f.y + f.h, f.z0, f.z1);');
  swap("for (const x of [a - 0.7, b]) B('slab', x, -14, 37, x + 0.7, h, 38, [0.8, 0.78, 0.7]); B('slab', a - 1.1, h, 37, b + 1.1, h + 0.9, 38.1, [0.8, 0.78, 0.7]);", 'const y0 = a === -4 ? -6 : -7.5; ARCH.portal(ARCH.wallAt((a + b) / 2, y0, 37.4), (b - a) / 2, h - y0);');
  between('{ P(cyl, 0x4a3a2c, [x, 1.5, 37.8]', '\n    for (const x of [-36, -26', 'ARCH.outfall(x, 1.5, 37.4, -4, 1.9);');
  swap("{ E(box, 0xffa040, [x, 17.6, 37.04], [0.9, 2.6, 0.1]); P(box, 0x4a443e, [x, 16.1, 37.1], [1.4, 0.3, 0.4]); }", 'ARCH.windowAt(x, 16.3, 37.02, 0, 0.9, 2.6, 0xffa040);');
  // hedges
  swap("B('hedge', x, T(z) - 1, Math.min(z, z + s), x + 1, T(z) + H, Math.max(z, z + s));", "{ B('hedge', x, T(z) - 1, Math.min(z, z + s), x + 1, T(z) + H, Math.max(z, z + s)); ARCH.hedgeTop(x, T(z) - 1, Math.min(z, z + s), x + 1, T(z) + H, Math.max(z, z + s)); }");
  swap("B('hedge', Math.min(x, x + s), Math.min(T(z), T(z + 1)) - 1, z, Math.max(x, x + s), T(z + 0.5) + H, z + 1);", "{ B('hedge', Math.min(x, x + s), Math.min(T(z), T(z + 1)) - 1, z, Math.max(x, x + s), T(z + 0.5) + H, z + 1); ARCH.hedgeTop(Math.min(x, x + s), Math.min(T(z), T(z + 1)) - 1, z, Math.max(x, x + s), T(z + 0.5) + H, z + 1); }");
  swap('P(orb, 0x47682f, [x, T(z) + 2.5, z], 1.25);', 'ARCH.finialBush(x, T(z) + 2.5, z);');
  // standing things, torches, and what is planted
  swap('    switch (p.type) {', "    if (!dress(p, y, { under: MAP.id === 'undercroft', wet: !!floorAt(p.x, p.z) })) switch (p.type) {");
  between('  for (const t of TORCHES) if (!t.bare) {', '\n\n  for (const k in mats)', "  for (const t of TORCHES) if (!t.bare) { const f = floorAt(t.x, t.z); let dx = 0, dz = 0; if (f) { const [d, a, b] = [[t.x - f.x0, -1, 0], [f.x1 - t.x, 1, 0], [t.z - f.z0, 0, -1], [f.z1 - t.z, 0, 1]].sort((p, q) => p[0] - q[0])[0]; if (d < 1.3) { dx = a * d; dz = b * d; } } ARCH.torch(t, dx, dz); }");
  swap('  terrain(scene, low); const doors', "  for (const [k, b] of KIT.buckets) { const g = new THREE.BufferGeometry(); for (const [n, a, w] of [['position', b.pos, 3], ['normal', b.nor, 3], ['uv', b.uv, 2], ['color', b.col, 3]]) g.setAttribute(n, new THREE.Float32BufferAttribute(a, w)); const m = new THREE.Mesh(g, bodyMat); m.userData.k = k; scene.add(m); } KIT.buckets.clear();\n  terrain(scene, low); const doors");
  between('  const shade = k =>', '  const put = (geo', '  const R = rng(42), pine = PL.pine(), dead = PL.dead(), oak = PL.oak(th.leaf), rockG = PL.stones(), tuft = PL.tuft();\n');
  between('.map(([a, b]) => bake([[gem', '; for (let i = 0; i < (low ? 700', '.map(([a, b]) => PL.flowers(a, b))');
}

const page = `<!doctype html><script type="importmap">{"imports":{"three":"/vendor/three.module.js"}}</script><script type="module">
import * as THREE from 'three'; import * as W from '/src/world.js'; import { MAPS } from '/src/maps.js'; import { buildWorld } from '/src/scene.js'; import { bake, SHAPES } from '/src/shapes.js';
const list = Array.isArray(MAPS) ? MAPS : Object.values(MAPS);
let parts = [];
window.go = id => {
  W.loadMap(list.find(m => m.id === id)); const scene = new THREE.Scene(); buildWorld(scene, false); scene.updateMatrixWorld(true); parts = [];
  scene.traverse(m => { if (m.isPoints || !m.isMesh || m.material.transparent || m.userData.door) return; let g = m.geometry; if (g.index) g = g.toNonIndexed(); if (!g.attributes.position.count) return; if (!m.isInstancedMesh) { g = g.clone(); g.applyMatrix4(m.matrixWorld); }
    const A = n => g.attributes[n] ? Float32Array.from(g.attributes[n].array) : null, o = { name: m.userData.k || (m.material.isMeshBasicMaterial ? 'glow' : g.attributes.kind ? 'props' : 'ground'), pos: A('position'), nor: A('normal'), col: A('color'), uv: A('uv'), kind: A('kind') };
    if (m.isInstancedMesh) { o.name = 'plant'; o.inst = Float32Array.from(m.instanceMatrix.array); } parts.push(o); });
  return { parts: parts.map(q => ({ name: q.name, tris: q.pos.length / 9, inst: q.inst ? q.inst.length / 16 : 0 })), torches: W.TORCHES.map(t => [t.x, t.y, t.z, t.bare ? 1 : 0]), props: W.PROPS.filter(p => ['shrine', 'chandelier', 'vat', 'cauldron'].includes(p.type)).map(p => [p.type, p.x, W.groundY(p.x, p.z), p.z, p.h || 0]) };
};
window.data = (i, key) => { const a = parts[i][key]; if (!a) return ''; const u = new Uint8Array(a.buffer); let t = ''; for (let k = 0; k < u.length; k += 32768) t += String.fromCharCode.apply(null, u.subarray(k, k + 32768)); return btoa(t); };
window.ready = true;
</script>`;

const b = await chromium.launch(), p = await b.newPage(); p.on('pageerror', e => { console.error(String(e)); process.exitCode = 1; });
const models = path.join(path.dirname(fileURLToPath(import.meta.url)), 'models');
await p.route('**/*', r => {
  const u = new URL(r.request().url()).pathname; if (u === '/') return r.fulfill({ contentType: 'text/html', body: page });
  if (u.startsWith('/src/castle/')) return r.fulfill({ contentType: 'text/javascript', body: fs.readFileSync(path.join(models, path.basename(u)), 'utf8') });
  let t; try { t = fs.readFileSync(path.join(root, u), 'utf8'); } catch { return r.fulfill({ status: 404, body: '' }); }
  if (u.endsWith('/shapes.js')) t = shapes;
  if (u.endsWith('/scene.js')) {
    const swap = (a, c) => { if (t.split(a).length !== 2) throw new Error('scene.js has changed near: ' + a); t = t.replace(a, () => c); };
    /** Replaces everything from the first mark up to the second. */
    const between = (a, b, c) => { const i = t.indexOf(a), j = t.indexOf(b, i + a.length); if (i < 0 || j < 0 || t.indexOf(a, i + 1) >= 0) throw new Error('scene.js has changed near: ' + a); t = t.slice(0, i) + c + t.slice(j); };
    // The browser game walks through walls, so its outer wall can cross the side passages. Here they need openings.
    swap("wallX('wall', -17, -15.5, -79, -28, 12, 33)", "wallX('wall', -17, -15.5, -79, -28, 12, 33, [[-56, -50, 19.9]])"); swap("wallX('wall', 15.5, 17, -79, -28, 12, 33)", "wallX('wall', 15.5, 17, -79, -28, 12, 33, [[-56, -50, 19.9]])");
    swap('  // ---- props\n', more + '\n'); swap('b.mesh = m;', 'b.mesh = m; m.userData.k = k;'); swap('scene.add(gate, throne);', 'gate.userData.door = slab.userData.door = true; seals.forEach(m => (m.userData.door = true)); scene.add(gate, throne);');
    remodel(swap, between);
  }
  return r.fulfill({ contentType: 'text/javascript', body: t });
});
await p.goto('http://castle.test/'); await p.waitForFunction('window.ready');
for (const id of ['hollowmoor', 'undercroft']) {
  const d = await p.evaluate(i => window.go(i), id), bin = fs.openSync(path.join(out, id + '.bin'), 'w'); let at = 0, total = 0;
  for (let i = 0; i < d.parts.length; i++) for (const key of ['pos', 'nor', 'col', 'uv', 'kind', 'inst']) { const u = Buffer.from(await p.evaluate(([i, k]) => window.data(i, k), [i, key]), 'base64'); if (!u.length) continue; fs.writeSync(bin, u); d.parts[i][key] = [at, u.length / 4]; at += u.length / 4; }
  fs.closeSync(bin); fs.writeFileSync(path.join(out, id + '.json'), JSON.stringify(d));
  for (const q of d.parts) total += q.tris * (q.inst[1] ? 1 : 1);
  console.log(id, total | 0, 'triangles', d.torches.length, 'torches', d.parts.map(q => `${q.name}:${q.tris | 0}${q.inst ? 'x' + q.inst[1] / 16 : ''}`).join(' '));
}
await b.close();
