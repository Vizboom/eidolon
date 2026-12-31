// The modelling kit the castle's pieces are built from: turned profiles, cut and bevelled shapes, bent rods, cloth and foliage.
// Everything lands in one bucket per material, ready for castle.mjs to write out. Runs in the browser, beside the game's own scene.
import * as THREE from 'three';
const { Vector3: V3, Matrix4, Matrix3, Quaternion, Euler, Color } = THREE;

export const KINDS = ['stuff', 'gold', 'iron', 'timber', 'leaf', 'rock', 'marble', 'cloth'];
const TILE = { wall: 5, dark: 4.4, cobble: 6, slab: 7, wood: 2.4, roof: 3.4, grime: 5, filth: 6, paper: 2.6, hedge: 2.2, carpet: 4, gravel: 4, lawn: 5, muck: 6 };
export const buckets = new Map();
export const smooth = (a, b, x) => { const t = Math.max(0, Math.min(1, (x - a) / (b - a))); return t * t * (3 - 2 * t); };

export function rand(seed) { let s = (seed | 0) || 1; return () => { s = (s + 0x6d2b79f5) | 0; let t = Math.imul(s ^ (s >>> 15), 1 | s); t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t; return ((t ^ (t >>> 14)) >>> 0) / 4294967296; }; }

const tmp = new Color();
/** A hex colour, or three linear numbers, as linear. */
export const lin = c => (Array.isArray(c) ? c : (tmp.set(c), [tmp.r, tmp.g, tmp.b]));

function bucket(key) { let b = buckets.get(key); if (!b) buckets.set(key, (b = { pos: [], nor: [], col: [], uv: [] })); return b; }

/** Adds a shape, placed by a matrix, to a bucket. */
export function emit(key, geo, m, colour, o = {}) {
  const b = bucket(key), mat = key.slice(2), tile = TILE[mat] || 2, c = lin(colour), g = geo.index ? geo.toNonIndexed() : geo;
  const P = g.attributes.position, N = g.attributes.normal, U = geo.userData.uv ? g.attributes.uv : null, nm = new Matrix3().getNormalMatrix(m);
  const v = [new V3(), new V3(), new V3()], n = [new V3(), new V3(), new V3()], e1 = new V3(), e2 = new V3(), f = new V3();
  for (let i = 0; i < P.count; i += 3) {
    for (let j = 0; j < 3; j++) { v[j].fromBufferAttribute(P, i + j).applyMatrix4(m); n[j].fromBufferAttribute(N, i + j).applyMatrix3(nm).normalize(); }
    f.crossVectors(e1.subVectors(v[1], v[0]), e2.subVectors(v[2], v[0])); if (f.lengthSq() < 1e-13) continue; f.normalize();
    const ax = Math.abs(f.y) > 0.7 ? 1 : Math.abs(f.x) > Math.abs(f.z) ? 0 : 2;
    for (let j = 0; j < 3; j++) {
      const q = v[j]; let k = 1;
      if (o.floor !== undefined) k = 0.62 + 0.38 * smooth(o.floor, o.floor + (o.fade || 0.7), q.y); // shade where things meet the ground
      if (o.shade) k *= o.shade(q, n[j]);
      b.pos.push(q.x, q.y, q.z); b.nor.push(n[j].x, n[j].y, n[j].z); b.col.push(c[0] * k, c[1] * k, c[2] * k);
      if (U) b.uv.push(U.getX(i + j) / tile, U.getY(i + j) / tile);
      else if (ax === 1) b.uv.push(q.x / tile, q.z / tile); else if (ax === 0) b.uv.push(q.z / tile, q.y / tile); else b.uv.push(q.x / tile, q.y / tile);
    }
  }
}

const Q = new Quaternion(), E = new Euler();
export function matrix(p = [0, 0, 0], r = [0, 0, 0], s = 1) { E.set(r[0], r[1], r[2], 'XYZ'); return new Matrix4().compose(new V3(...p), Q.setFromEuler(E).clone(), typeof s === 'number' ? new V3(s, s, s) : new V3(...s)); }

/**
 * A place to build at: everything added is turned and moved to it.
 * Materials named after a surface (wood, slab, wall) show its texture; the others (iron, cloth, marble) take their colour alone.
 */
export class Frame {
  constructor(x, y, z, rot = 0, o = {}) { this.base = matrix([x, y, z], [0, rot, 0]); this.x = x; this.y = y; this.z = z; this.rot = rot; this.part = o.part || 'p'; this.floor = o.floor === false ? undefined : y; }
  /** A frame set inside this one. */
  in(p, r = [0, 0, 0], s = 1) { const f = new Frame(0, 0, 0); f.base = this.base.clone().multiply(matrix(p, r, s)); f.part = this.part; f.floor = this.floor; const w = new V3().setFromMatrixPosition(f.base); f.x = w.x; f.y = w.y; f.z = w.z; return f; }
  add(mat, geo, colour = [1, 1, 1], p, r, s, o) { emit(mat === 'glow' || mat === 'water' ? (mat === 'glow' ? 'glow' : 'p_water') : this.part + '_' + mat, geo, this.base.clone().multiply(matrix(p, r, s)), colour, mat === 'glow' ? o : { floor: this.floor, ...o }); return this; }
}

const cache = new Map();
const once = (key, make) => { let g = cache.get(key); if (!g) cache.set(key, (g = make())); return g; };
const make = (pos, nor, uv) => { const g = new THREE.BufferGeometry(); g.setAttribute('position', new THREE.Float32BufferAttribute(pos, 3)); g.setAttribute('normal', new THREE.Float32BufferAttribute(nor, 3)); if (uv) { g.setAttribute('uv', new THREE.Float32BufferAttribute(uv, 2)); g.userData.uv = true; } return g; };

/** A block with its edges taken off. */
export function box(sx, sy, sz, b) {
  const least = Math.min(sx, sy, sz), bev = least < 0.06 ? 0 : b ?? Math.min(0.035, least * 0.18);
  return once(`box ${sx} ${sy} ${sz} ${bev}`, () => {
    const H = [sx / 2, sy / 2, sz / 2], pos = [], nor = [], a = new V3(), c = new V3(), x = new V3();
    const add = (pts, n) => { x.crossVectors(a.subVectors(pts[1], pts[0]), c.subVectors(pts[2], pts[0])); if (x.dot(n) < 0) pts.reverse(); n.normalize(); for (let i = 1; i < pts.length - 1; i++) for (const q of [pts[0], pts[i], pts[i + 1]]) { pos.push(q.x, q.y, q.z); nor.push(n.x, n.y, n.z); } };
    const at = (s, full) => new V3(...[0, 1, 2].map(k => s[k] * (full === k ? H[k] : H[k] - bev)));
    for (let k = 0; k < 3; k++) { const u = (k + 1) % 3, w = (k + 2) % 3; for (const s of [-1, 1]) add([[-1, -1], [1, -1], [1, 1], [-1, 1]].map(([p, q]) => { const z = []; z[k] = s; z[u] = p; z[w] = q; return at(z, k); }), new V3().setComponent(k, s)); }
    if (bev) {
      for (let k = 0; k < 3; k++) { const u = (k + 1) % 3, w = (k + 2) % 3; for (const p of [-1, 1]) for (const q of [-1, 1]) { const z = s => { const r = []; r[k] = s; r[u] = p; r[w] = q; return r; }; add([at(z(-1), u), at(z(1), u), at(z(1), w), at(z(-1), w)], new V3().setComponent(u, p).setComponent(w, q)); } }
      for (const i of [-1, 1]) for (const j of [-1, 1]) for (const l of [-1, 1]) add([0, 1, 2].map(k => at([i, j, l], k)), new V3(i, j, l));
    }
    return make(pos, nor);
  });
}

/**
 * Something turned: a profile of [radius, height] from the bottom up, spun round. Corners sharper than the crease stay sharp.
 * flute: [how many, how deep] cuts grooves or folds round it. arc turns only part of the way.
 */
export function lathe(profile, segs = 20, o = {}) {
  return once(`lathe ${JSON.stringify(profile)} ${segs} ${JSON.stringify(o)}`, () => {
    const pts = profile.slice(); if (o.cap === false && pts.length === 2 && pts[0][1] === pts[1][1] && pts[0][0] < pts[1][0]) pts.reverse(); // a lone disc is a surface seen from above
    if (o.cap !== false) { if (pts[0][0] > 0) pts.unshift([0, pts[0][1]]); if (pts[pts.length - 1][0] > 0) pts.push([0, pts[pts.length - 1][1]]); }
    const sn = []; for (let i = 0; i < pts.length - 1; i++) { const dr = pts[i + 1][0] - pts[i][0], dy = pts[i + 1][1] - pts[i][1], l = Math.hypot(dr, dy) || 1; sn.push([dy / l, -dr / l]); }
    const lim = Math.cos((o.crease ?? 38) * Math.PI / 180);
    const at = (i, seg) => { const other = i === seg ? seg - 1 : seg + 1, a = sn[seg], b = sn[other]; if (!b || a[0] * b[0] + a[1] * b[1] < lim) return a; const x = a[0] + b[0], y = a[1] + b[1], l = Math.hypot(x, y) || 1; return [x / l, y / l]; };
    const arc = o.arc ?? Math.PI * 2, [fn, fd] = o.flute || [0, 0], pos = [], nor = [], uv = [];
    const rad = (r, t) => (fn ? r * (1 + fd * (Math.abs(Math.cos(t * fn / 2)) - 0.6) * (o.fold ? smooth(o.fold[1], o.fold[0], 0) || 1 : 1)) : r);
    const R = Math.max(...pts.map(p => p[0]));
    for (let i = 0; i < pts.length - 1; i++) {
      const [r0, y0] = pts[i], [r1, y1] = pts[i + 1], n0 = at(i, i), n1 = at(i + 1, i); if (r0 === 0 && r1 === 0) continue;
      for (let s = 0; s < segs; s++) {
        const t0 = s / segs * arc, t1 = (s + 1) / segs * arc;
        const v = (r, y, t, n) => { const q = rad(r, t); let nx = n[0] * Math.sin(t), nz = n[0] * Math.cos(t); if (fn && n[0]) { const d = -fd * Math.sign(Math.cos(t * fn / 2)) * Math.sin(t * fn / 2) * fn / 2; nx -= d * Math.cos(t) * n[0]; nz += d * Math.sin(t) * n[0]; } const l = Math.hypot(nx, n[1], nz) || 1; return { p: [Math.sin(t) * q, y, Math.cos(t) * q], n: [nx / l, n[1] / l, nz / l], u: [t * R, Math.abs(n[1]) > 0.75 ? r : y] }; };
        const a = v(r0, y0, t0, n0), b = v(r0, y0, t1, n0), c = v(r1, y1, t1, n1), d = v(r1, y1, t0, n1);
        for (const tri of [[a, b, c], [a, c, d]]) for (const q of tri) { pos.push(...q.p); nor.push(...q.n); uv.push(...q.u); }
      }
    }
    return make(pos, nor, uv);
  });
}

/** A rod bent along points; r may change along it. straight keeps the corners. */
export function tube(points, r, radial = 6, segs, straight) {
  const key = typeof r === 'function' ? null : `tube ${JSON.stringify(points)} ${r} ${radial} ${segs} ${straight}`;
  const build = () => {
    const P = points.map(p => new V3(...p)), curve = P.length > 2 && !straight ? new THREE.CatmullRomCurve3(P) : null, n = segs || (curve ? (points.length - 1) * 4 : points.length - 1);
    const path = []; for (let i = 0; i <= n; i++) path.push(curve ? curve.getPoint(i / n) : straight || P.length > 2 ? P[i] : new V3().lerpVectors(P[0], P[1], i / n));
    const T = path.map((p, i) => new V3().subVectors(path[Math.min(n, i + 1)], path[Math.max(0, i - 1)]).normalize());
    let N = new V3(0, 1, 0); if (Math.abs(T[0].y) > 0.9) N = new V3(1, 0, 0); N.sub(T[0].clone().multiplyScalar(N.dot(T[0]))).normalize();
    const rings = path.map((p, i) => { N.sub(T[i].clone().multiplyScalar(N.dot(T[i]))).normalize(); const B = new V3().crossVectors(T[i], N), k = typeof r === 'function' ? r(i / n) : r; return [...Array(radial + 1)].map((_, j) => { const t = j / radial * Math.PI * 2, d = N.clone().multiplyScalar(Math.cos(t)).addScaledVector(B, Math.sin(t)); return [p.clone().addScaledVector(d, k), d]; }); });
    const pos = [], nor = [], push = (q, d) => { pos.push(q.x, q.y, q.z); nor.push(d.x, d.y, d.z); };
    for (let i = 0; i < n; i++) for (let j = 0; j < radial; j++) { const a = rings[i][j], b = rings[i][j + 1], c = rings[i + 1][j + 1], d = rings[i + 1][j]; for (const q of [a, b, c, a, c, d]) push(...q); }
    for (const [i, s] of [[0, -1], [n, 1]]) { const d = T[i].clone().multiplyScalar(s); for (let j = 0; j < radial; j++) { push(path[i], d); push(rings[i][s < 0 ? j + 1 : j][0], d); push(rings[i][s < 0 ? j : j + 1][0], d); } }
    return make(pos, nor);
  };
  return key ? once(key, build) : build();
}

/** A flat outline cut out and given thickness, with bevelled edges. The outline lies in x and y; the thickness in z. */
export function slab(outline, depth, bevel = 0.02, holes = []) {
  return once(`slab ${JSON.stringify(outline)} ${depth} ${bevel} ${JSON.stringify(holes)}`, () => {
    const path = (pts, p) => { pts.forEach(([x, y], i) => (i ? p.lineTo(x, y) : p.moveTo(x, y))); return p; };
    const s = path(outline, new THREE.Shape()); for (const h of holes) s.holes.push(path(h, new THREE.Path()));
    const b = Math.min(bevel, depth * 0.3);
    const g = new THREE.ExtrudeGeometry(s, { depth: depth - 2 * b, bevelEnabled: b > 0, bevelThickness: b, bevelSize: b, bevelOffset: -b, bevelSegments: 1, curveSegments: 4 });
    g.translate(0, 0, -(depth - 2 * b) / 2); g.computeVertexNormals(); g.userData.uv = false; return g;
  });
}

export const torus = (R, r, seg = 32, rs = 8, arc = Math.PI * 2) => once(`torus ${R} ${r} ${seg} ${rs} ${arc}`, () => { const g = new THREE.TorusGeometry(R, r, rs, seg, arc); g.userData.uv = false; return g; });
export const ball = (r, detail = 2) => once(`ball ${r} ${detail}`, () => { detail = Math.min(detail, r < 0.075 ? 0 : r < 0.2 ? 1 : 2); const g = new THREE.IcosahedronGeometry(r, detail); const n = g.attributes.normal, p = g.attributes.position; for (let i = 0; i < p.count; i++) { const v = new V3().fromBufferAttribute(p, i).normalize(); n.setXYZ(i, v.x, v.y, v.z); } g.userData.uv = false; return g; });

/** A lumpy stone or heap, flat-faced. */
export const rock = (r, seed, k = 0.28, detail = 1) => once(`rock ${r} ${seed} ${k} ${detail}`, () => {
  const g = new THREE.IcosahedronGeometry(r, detail), p = g.attributes.position, R = rand(seed * 7919 + 13), o = [R() * 9, R() * 9, R() * 9];
  for (let i = 0; i < p.count; i++) { const v = new V3().fromBufferAttribute(p, i), d = v.clone().normalize(); v.multiplyScalar(1 + k * (Math.sin(d.x * 3.1 + o[0]) * Math.sin(d.y * 4.3 + o[1]) + Math.sin(d.z * 5.7 + o[2]) * 0.6 + Math.sin((d.x + d.y) * 9 + o[0]) * 0.25)); p.setXYZ(i, v.x, v.y, v.z); }
  g.computeVertexNormals(); g.userData.uv = false; return g;
});

/** A sheet of cloth, or anything thin, from a function of two numbers 0 to 1. Both sides are made. */
export function sheet(fn, nu, nv, thick = 0.008) {
  const P = [], N = []; for (let j = 0; j <= nv; j++) for (let i = 0; i <= nu; i++) P.push(new V3(...fn(i / nu, j / nv)));
  const at = (i, j) => P[j * (nu + 1) + i];
  for (let j = 0; j <= nv; j++) for (let i = 0; i <= nu; i++) { const du = new V3().subVectors(at(Math.min(nu, i + 1), j), at(Math.max(0, i - 1), j)), dv = new V3().subVectors(at(i, Math.min(nv, j + 1)), at(i, Math.max(0, j - 1))); const n = new V3().crossVectors(du, dv); if (n.lengthSq() < 1e-12) n.set(0, 1, 0); N.push(n.normalize()); }
  const pos = [], nor = [];
  for (const side of [1, -1]) for (let j = 0; j < nv; j++) for (let i = 0; i < nu; i++) { const id = [[i, j], [i + 1, j], [i + 1, j + 1], [i, j], [i + 1, j + 1], [i, j + 1]]; for (const [a, b] of id) { const k = b * (nu + 1) + a, n = N[k]; const q = P[k].clone().addScaledVector(n, thick * 0.5 * side); pos.push(q.x, q.y, q.z); nor.push(n.x * side, n.y * side, n.z * side); } }
  return make(pos, nor);
}

/** A leaf or a petal: pointed, folded along its middle, lying in x and z from its stalk. One face, for materials seen from both sides. */
export const leaf = (l, w, curl = 0.25) => once(`leaf ${l} ${w} ${curl}`, () => {
  const tip = [0, l * curl * 0.3, l], base = [0, 0, 0], a = [-w / 2, l * curl, l * 0.45], b = [w / 2, l * curl, l * 0.45], mid = [0, l * curl * 0.45, l * 0.5];
  const pos = [], nor = []; for (const t of [[base, mid, a], [a, mid, tip], [base, b, mid], [b, tip, mid]]) { const [p, q, s] = t.map(x => new V3(...x)); const n = new V3().crossVectors(q.clone().sub(p), s.clone().sub(p)).normalize(); if (n.y < 0) n.negate(); for (const x of t) { pos.push(...x); nor.push(n.x, n.y, n.z); } }
  return make(pos, nor);
});

/** A full flower: rings of cupped petals, both sides made. */
export const bloom = (r, petals = 5) => once(`bloom ${r} ${petals}`, () => {
  const pos = [], nor = [];
  for (const [ring, k, lift, n] of [[1, 1, 0.28, petals], [0.66, 0.8, 0.62, petals], [0.36, 0.55, 0.95, 3]]) for (let i = 0; i < n; i++) {
    const t = i / n * Math.PI * 2 + ring * 2, s = Math.PI / n * 1.25, R = r * ring;
    const c = new V3(0, r * 0.12 * k, 0), a = new V3(Math.sin(t - s) * R * 0.8, R * lift * 0.8, Math.cos(t - s) * R * 0.8), b = new V3(Math.sin(t + s) * R * 0.8, R * lift * 0.8, Math.cos(t + s) * R * 0.8), m = new V3(Math.sin(t) * R, R * lift, Math.cos(t) * R);
    for (const tri of [[c, a, m], [c, m, b]]) { const q = new V3().crossVectors(tri[1].clone().sub(tri[0]), tri[2].clone().sub(tri[0])).normalize(); for (const side of [1, -1]) for (const v of side > 0 ? tri : [tri[0], tri[2], tri[1]]) { pos.push(v.x, v.y + (side < 0 ? -0.004 : 0), v.z); nor.push(q.x * side, q.y * side, q.z * side); } }
  }
  return make(pos, nor);
});

/** A flat spill on a floor: an uneven round patch at height 0, seen from above. */
export const spill = (r, seed, ragged = 0.3) => once(`spill ${r} ${seed} ${ragged}`, () => {
  const R = rand(seed * 131 + 7), o = [R() * 6, R() * 6, R() * 6], n = 40, pts = [...Array(n)].map((_, i) => { const t = i / n * Math.PI * 2, k = r * (1 + ragged * (Math.sin(t * 2 + o[0]) * 0.6 + Math.sin(t * 3 + o[1]) * 0.5 + Math.sin(t * 7 + o[2]) * 0.2)); return [Math.sin(t) * k, 0, Math.cos(t) * k]; });
  const pos = [], nor = []; for (let i = 0; i < n; i++) for (const q of [[0, 0, 0], pts[i], pts[(i + 1) % n]]) { pos.push(...q); nor.push(0, 1, 0); }
  return make(pos, nor);
});

/** The outline of a pointed arch of half-width w and rise h, from its left foot over to its right. */
export function pointed(w, h, n = 10) {
  const c = (h * h - w * w) / (2 * w), R = w + c, top = Math.atan2(h, -c), out = [];
  for (let i = 0; i <= n; i++) { const t = Math.PI + (top - Math.PI) * (i / n); out.push([c + Math.cos(t) * R, Math.sin(t) * R]); }
  for (let i = n - 1; i >= 0; i--) out.push([-out[i][0], out[i][1]]);
  return out;
}

/** A stone band following an arch: between an inner pointed arch and one `wide` outside it. */
export function archBand(w, h, wide, depth, bevel = 0.04, n = 10) {
  const inner = pointed(w, h, n), outer = pointed(w + wide, h + wide * (h / w > 1 ? 1.2 : 1), n);
  return slab([...outer, ...inner.slice().reverse()], depth, bevel);
}

/** A round flame, taller than wide. */
export const flame = (r, h) => lathe([[0, 0], [r * 0.75, h * 0.12], [r, h * 0.28], [r * 0.7, h * 0.52], [r * 0.3, h * 0.76], [0, h]], 7, { cap: false, crease: 80 });
