// Map layout, ground height, navigation grid and pathfinding.
// Pure data and maths: nothing here touches the DOM or Three.js.
// Axes: x is east, z is south, y is up. The road starts south and climbs north.

export const clamp = (v, a, b) => (v < a ? a : v > b ? b : v);
export const lerp = (a, b, t) => a + (b - a) * t;
export const smooth = (a, b, v) => { const t = clamp((v - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); };
export const dist = (a, b) => Math.hypot(a.x - b.x, a.z - b.z);
export function rng(seed) {
  return () => { seed = (seed + 0x6d2b79f5) | 0; let t = Math.imul(seed ^ (seed >>> 15), 1 | seed); t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t; return ((t ^ (t >>> 14)) >>> 0) / 4294967296; };
}
const hash = (x, z) => { const s = Math.sin(x * 127.1 + z * 311.7) * 43758.5453; return s - Math.floor(s); };
export function noise(x, z) {
  const xi = Math.floor(x), zi = Math.floor(z), xf = x - xi, zf = z - zi;
  const u = xf * xf * (3 - 2 * xf), v = zf * zf * (3 - 2 * zf);
  return lerp(lerp(hash(xi, zi), hash(xi + 1, zi), u), lerp(hash(xi, zi + 1), hash(xi + 1, zi + 1), u), v);
}

// ---------------------------------------------------------------- outdoors
export const PATHS = [
  { w: 6.5, pts: [[0, 166, 0], [4, 142, 0.5], [-6, 121, 2], [4, 100, 4.5], [14, 80, 8], [5, 63, 12], [0, 50, 14], [0, 46, 14]] },   // main road
  { w: 5, pts: [[8, 98, 4.5], [24, 92, 5.5], [40, 88, 6]] },                                   // deserter camp
  { w: 4.5, pts: [[4, 64, 12], [-18, 66, 9.5], [-36, 58, 6], [-49, 48, 2.6], [-49, 38, 2]] },  // hidden ravine trail
];
export const CLEARINGS = [
  { x: 0, z: 160, r: 11, y: 0 }, { x: 6, z: 100, r: 19, y: 4.5 }, { x: 42, z: 87, r: 14, y: 6 }, { x: -20, z: 65, r: 8, y: 9.5 },
];
const SEGS = [];
for (const p of PATHS) for (let i = 1; i < p.pts.length; i++) SEGS.push({ a: p.pts[i - 1], b: p.pts[i], w: p.w });

/** Signed distance to the walkable outdoor corridor (negative = on it) and blended height. */
export function corridor(x, z) {
  let best = 1e9, sum = 0, wsum = 0, road = 1e9;
  const add = (d, y) => { const w = 1 / (d * d * d * d + 0.5); sum += w * y; wsum += w; };
  for (const s of SEGS) {
    const dx = s.b[0] - s.a[0], dz = s.b[1] - s.a[1];
    const t = clamp(((x - s.a[0]) * dx + (z - s.a[1]) * dz) / (dx * dx + dz * dz), 0, 1);
    const d = Math.hypot(x - s.a[0] - dx * t, z - s.a[1] - dz * t);
    best = Math.min(best, d - s.w); road = Math.min(road, d - s.w * 0.45); add(d, lerp(s.a[2], s.b[2], t));
  }
  for (const c of CLEARINGS) { const d = Math.hypot(x - c.x, z - c.z); best = Math.min(best, d - c.r); add(Math.max(0, d - c.r * 0.6), c.y); }
  return { d: best, y: sum / wsum, road };
}
export function terrainH(x, z) {
  const c = corridor(x, z);
  let h = c.y + smooth(0, 13, c.d) * (3.5 + noise(x * 0.07, z * 0.07) * 9) + (noise(x * 0.35, z * 0.35) - 0.5) * 0.35;
  const k = smooth(28, 32, z) * (1 - smooth(42, 47, z)) * smooth(-68, -58, x) * (1 - smooth(60, 72, x));
  h = lerp(h, 1.6 + noise(x * 0.2, z * 0.2) * 0.8, k * (x < -34 ? smooth(46, 42, z) * 0 + 1 : 1));
  const plateau = 1 - smooth(29, 34, z);
  h = lerp(h, 13.9, plateau);
  const edge = Math.max(smooth(66, 84, Math.abs(x)), smooth(-134, -148, z));
  return lerp(h, z < 34 ? -12 : h + 8, z < 34 ? edge * plateau : edge * 0.6);
}

// ----------------------------------------------------------------- floors
// Later entries win where rectangles overlap. `ramp` = [y at z0/x0, y at z1/x1].
export const FLOORS = [
  { id: 'bridge', x0: -4, x1: 4, z0: 24, z1: 48, y: 14 },
  { id: 'gate', x0: -4, x1: 4, z0: 20, z1: 24, y: 14 },
  { id: 'courtyard', x0: -30, x1: 30, z0: -28, z1: 20, y: 14 },
  { id: 'steps', x0: -5, x1: 5, z0: -28, z1: -23, ramp: 'z', y0: 15.2, y1: 14 },
  { id: 'keepdoor', x0: -3, x1: 3, z0: -31, z1: -28, y: 15.2 },
  { id: 'hall', x0: -14, x1: 14, z0: -76, z1: -31, y: 15.2 },
  { id: 'eastpass', x0: 14, x1: 22, z0: -56, z1: -50, y: 15.2 },
  { id: 'chapel', x0: 22, x1: 50, z0: -68, z1: -38, y: 15.2 },
  { id: 'weststair', x0: -26, x1: -14, z0: -56, z1: -50, ramp: 'x', y0: 9, y1: 15.2 },
  { id: 'crypt', x0: -56, x1: -26, z0: -72, z1: -34, y: 9 },
  { id: 'drain2', x0: -52, x1: -46, z0: -34, z1: -12, ramp: 'z', y0: 9, y1: 5 },
  { id: 'cistern', x0: -60, x1: -42, z0: -12, z1: 8, y: 5 },
  { id: 'drain1', x0: -52, x1: -46, z0: 8, z1: 37, ramp: 'z', y0: 5, y1: 2 },
  { id: 'antechamber', x0: -4, x1: 4, z0: -90, z1: -76, ramp: 'z', y0: 18, y1: 15.2 },
  { id: 'throne', x0: -18, x1: 18, z0: -130, z1: -90, y: 18 },
];
export const floorAt = (x, z) => { for (let i = FLOORS.length - 1; i >= 0; i--) { const f = FLOORS[i]; if (x >= f.x0 && x <= f.x1 && z >= f.z0 && z <= f.z1) return f; } return null; };
export function groundY(x, z) {
  const f = floorAt(x, z);
  if (!f) return terrainH(x, z);
  if (!f.ramp) return f.y;
  return f.ramp === 'z' ? lerp(f.y0, f.y1, (z - f.z0) / (f.z1 - f.z0)) : lerp(f.y0, f.y1, (x - f.x0) / (f.x1 - f.x0));
}
export const ZONES = {
  bridge: 'The Broken Span', gate: 'Hollowmoor Gate', courtyard: 'The Lower Ward', steps: 'The Lower Ward', keepdoor: 'The Great Hall', hall: 'The Great Hall',
  eastpass: 'Chapel of Tears', chapel: 'Chapel of Tears', weststair: 'The Ossuary', crypt: 'The Ossuary', drain2: 'The Old Drains', cistern: 'The Sunken Cistern',
  drain1: 'The Old Drains', antechamber: 'The King\'s Stair', throne: 'Throne of the Hollow King',
};
export const OUTDOOR = new Set(['bridge', 'gate', 'courtyard', 'steps']);
export function zoneAt(x, z) {
  const f = floorAt(x, z);
  if (f) return { id: f.id, name: ZONES[f.id], indoor: !OUTDOOR.has(f.id) };
  if (x > 26 && z < 110) return { id: 'camp', name: 'Deserters\' Camp' };
  if (x < -9 && z < 76) return { id: 'ravine', name: 'Widow\'s Ravine' };
  if (Math.hypot(x - 6, z - 100) < 21) return { id: 'village', name: 'Ashwick, abandoned' };
  return { id: 'road', name: 'Hollowmoor Road' };
}

// ------------------------------------------------------------------ props
// r = collision radius, or hw/hd = collision half extents. tall = blocks sight.
export const PROPS = [];
const P = (type, x, z, o = {}) => PROPS.push({ type, x, z, rot: 0, ...o });
// starting camp
P('wagon', -6.5, 163, { rot: 0.5, r: 1.8 }); P('campfire', 3.5, 163, { r: 0.8 }); P('tent', 8, 165, { rot: -0.7, r: 2 }); P('signpost', 5.6, 146, { r: 0.3 });
P('shrine', -5, 153, { r: 0.8 }); P('gibbet', -11.5, 126, { r: 0.4 }); P('lantern', 9.8, 137, { r: 0.25 }); P('lantern', -12, 114, { r: 0.25 });
// Ashwick
P('house', -6, 108, { rot: 0, hw: 3.6, hd: 3, tall: true }); P('house', 17, 110, { rot: 1, hw: 3, hd: 3.6, tall: true }); P('house', -6, 92, { rot: 0, hw: 3.6, hd: 3, tall: true, ruin: true });
P('house', 21, 99, { rot: 1, hw: 2.6, hd: 3.2, tall: true, ruin: true }); P('well', 6, 100, { r: 1.5 }); P('shrine', 12, 92, { r: 0.8 }); P('cart', 0, 101, { rot: 1.1, r: 1.3 });
P('journal', -1.8, 95.2, { r: 0 });
P('lantern', 11.5, 104, { r: 0.25 });
// Deserter camp
P('campfire', 42, 88, { r: 0.9 }); P('tent', 49, 82, { rot: -0.9, r: 2.2 }); P('tent', 50, 92, { rot: -1.9, r: 2.2 }); P('tent', 40, 97, { rot: 3.1, r: 2.2 }); P('banner', 36, 79, { r: 0.3 }); P('crates', 45, 78, { r: 1.2 });
// upper road
P('lantern', 20.2, 78, { r: 0.25 }); P('gibbet', 12.6, 65, { r: 0.4 }); P('shrine', 6, 53.5, { r: 0.8 }); P('lantern', -5.3, 50, { r: 0.25 });
P('signpost', -6.6, 62, { r: 0.3, west: true }); P('boulder', -14, 70, { r: 1.2 }); P('boulder', -26, 66, { r: 1.3 }); P('webs', -22, 69.5, { r: 1 }); P('webs', -40, 60.4, { r: 0.8 });
// courtyard
P('well', -12, 2, { r: 1.7 }); P('hay', 25, 14, { r: 1.7 }); P('hay', 26.5, 10, { r: 1.5 }); P('kennel', 26.5, -4, { hw: 2.6, hd: 1.8 }); P('kennel', 26.5, -11, { hw: 2.6, hd: 1.8 }); P('kennel', 26.5, -18, { hw: 2.6, hd: 1.8 });
P('dummy', -24, 12, { r: 0.5 }); P('dummy', -24, 8, { r: 0.5 }); P('rack', -28.6, 3, { rot: Math.PI / 2, hw: 0.5, hd: 1.6 }); P('crates', -26, -22, { r: 1.7 }); P('cart', 10, 15, { rot: 0.4, r: 1.4 });
P('statue', -9, -21, { r: 1.2 }); P('statue', 9, -21, { r: 1.2 }); P('shrine', -8.5, 15.5, { r: 0.8 }); P('winch', 6, 18.6, { r: 0.7 });
// great hall
for (const z of [-37, -45, -61, -69]) for (const x of [-9, 9]) P('pillar', x, z, { r: 1.1, tall: true });
P('table', -4.5, -41, { hw: 1, hd: 4 }); P('table', 4.5, -41, { hw: 1, hd: 4 }); P('table', -4.5, -66, { hw: 1, hd: 3.6 }); P('table', 4.5, -66, { hw: 1, hd: 3.6 });
P('shrine', 11.8, -34, { r: 0.8 }); P('hearth', 0, 0, { x: -13.2, z: -41, rot: Math.PI / 2, hw: 0.9, hd: 2.2 }); P('hearth', 0, 0, { x: 13.2, z: -66, rot: -Math.PI / 2, hw: 0.9, hd: 2.2 });
// chapel
for (const x of [27, 31.5, 36]) for (const z of [-46, -60]) P('pew', x, z, { hw: 0.55, hd: 4 });
P('altar', 46.5, -53, { hw: 1, hd: 2.2 }); for (const z of [-42, -64]) P('statue', 44, z, { r: 1.2, weep: true });
// ossuary
for (const z of [-40, -48, -58, -66]) for (const x of [-34, -45]) P('sarcophagus', x, z, { hw: 1.1, hd: 1.9 });
P('bones', -53.5, -53, { r: 1.2 }); P('bones', -29, -69, { r: 1.2 });
P('shrine', -29, -37.5, { r: 0.8 });
// cistern
P('column', -57, -8, { r: 0.8, tall: true }); P('column', -57, 4, { r: 0.8, tall: true }); P('column', -45, -8, { r: 0.8, tall: true }); P('column', -45, 4, { r: 0.8, tall: true });
// throne
for (const z of [-97, -106, -115, -124]) for (const x of [-12.5, 12.5]) P('pillar', x, z, { r: 1.2, tall: true });
P('throne', 0, -126.5, { hw: 1.8, hd: 1.4 });

export const SHRINES = PROPS.filter(p => p.type === 'shrine').map((p, i) => ({ id: i, x: p.x, z: p.z, name: ['Roadside', 'Ashwick', 'Broken Span', 'Lower Ward', 'Great Hall', 'Ossuary'][i] }));
export const TORCHES = [
  [-5.2, 24.6, 4.4], [5.2, 24.6, 4.4], [-29.6, -8, 3.6], [-29.6, 14, 3.6], [29.6, 4, 3.6], [-7, -27.6, 4.4], [7, -27.6, 4.4], [-18, -27.6, 3.6], [18, -27.6, 3.6], [16, 19.6, 3.6], [-16, 19.6, 3.6],
  [-13.6, -36, 3.6], [13.6, -45, 3.6], [-13.6, -61, 3.6], [-13.6, -72, 3.6], [13.6, -72, 3.6], [-7, -75.6, 3.6], [7, -75.6, 3.6], [18, -50.4, 3], [-20, -50.4, 3],
  [22.4, -44, 3.6], [22.4, -62, 3.6], [36, -38.4, 3.6], [36, -67.6, 3.6], [49.6, -46, 3.6], [49.6, -60, 3.6],
  [-26.4, -44, 3, 1], [-26.4, -62, 3, 1], [-40, -34.4, 3, 1], [-40, -71.6, 3, 1], [-55.6, -44, 3, 1], [-55.6, -62, 3, 1],
  [-46.4, 26, 2.4, 1], [-51.6, 14, 2.4, 1], [-42.4, -2, 3, 1], [-59.6, -2, 3, 1], [-46.4, -24, 2.4, 1], [-53.4, 37.6, 3, 1],
  [-3.6, -83, 3, 2], [3.6, -87, 3, 2], [-17.6, -98, 4, 2], [17.6, -98, 4, 2], [-17.6, -112, 4, 2], [17.6, -112, 4, 2], [-8, -129.6, 4, 2], [8, -129.6, 4, 2],
].map(([x, z, h, c = 0]) => ({ x, z, y: groundY(clamp(x, -200, 200), z) + h, c }));
for (const p of PROPS) {
  if (p.type === 'campfire') TORCHES.push({ x: p.x, z: p.z, y: groundY(p.x, p.z) + 0.9, c: 0, bare: true });
  if (p.type === 'lantern') TORCHES.push({ x: p.x, z: p.z, y: groundY(p.x, p.z) + 2.7, c: 0, bare: true });
  if (p.type === 'hearth') TORCHES.push({ x: p.x + (p.x < 0 ? 1 : -1), z: p.z, y: groundY(p.x, p.z) + 1, c: 0, bare: true });
}

// ------------------------------------------------------------------- grid
export const G = { x0: -80, z0: -140, c: 0.5, w: 320, h: 632 };
const N = G.w * G.h;
export const DOORS = {
  gate: { x0: -4, x1: 4, z0: 21.4, z1: 22.6, open: false, y: 14 },
  throne: { x0: -4, x1: 4, z0: -78.5, z1: -77.5, open: false, y: 15.2 },
};
const base = new Uint8Array(N), sight = new Uint8Array(N), walk = new Uint8Array(N);
const idx = (x, z) => { const i = Math.floor((x - G.x0) / G.c), j = Math.floor((z - G.z0) / G.c); return i < 0 || j < 0 || i >= G.w || j >= G.h ? -1 : j * G.w + i; };
(function raster() {
  for (let j = 0; j < G.h; j++) for (let i = 0; i < G.w; i++) {
    const x = G.x0 + (i + 0.5) * G.c, z = G.z0 + (j + 0.5) * G.c;
    let ok = !!floorAt(x, z);
    if (!ok && z > 36.5 && corridor(x, z).d < 0 && !(z < 47 && x > -36)) ok = true;
    base[j * G.w + i] = sight[j * G.w + i] = ok ? 1 : 0;
  }
  for (const p of PROPS) {
    const hw = p.hw ?? p.r, hd = p.hd ?? p.r; if (!hw) continue;
    for (let x = p.x - hw; x <= p.x + hw; x += 0.25) for (let z = p.z - hd; z <= p.z + hd; z += 0.25) {
      if (p.r && Math.hypot(x - p.x, z - p.z) > p.r) continue;
      const k = idx(x, z); if (k >= 0) { base[k] = 0; if (p.tall) sight[k] = 0; }
    }
  }
})();
export function rebuildWalk() {
  const src = base.slice();
  for (const d of Object.values(DOORS)) if (!d.open) for (let x = d.x0 + 0.1; x < d.x1; x += 0.5) for (let z = d.z0; z < d.z1; z += 0.5) src[idx(x, z)] = 0;
  walk.fill(0);
  for (let j = 1; j < G.h - 1; j++) for (let i = 1; i < G.w - 1; i++) {
    const k = j * G.w + i;
    if (src[k] && src[k - 1] && src[k + 1] && src[k - G.w] && src[k + G.w]) walk[k] = 1;
  }
}
rebuildWalk();
export const free = (x, z) => { const k = idx(x, z); return k >= 0 && walk[k] === 1; };
const seeCell = (x, z) => { const k = idx(x, z); if (k < 0 || !sight[k]) return false; for (const d of Object.values(DOORS)) if (!d.open && x > d.x0 && x < d.x1 && z > d.z0 && z < d.z1) return false; return true; };
function ray(a, b, test) {
  const d = dist(a, b), n = Math.ceil(d / 0.4);
  for (let i = 1; i < n; i++) { const t = i / n; if (!test(lerp(a.x, b.x, t), lerp(a.z, b.z, t))) return false; }
  return true;
}
export const los = (a, b) => ray(a, b, seeCell);
export const clearLine = (a, b) => ray(a, b, free) && free(b.x, b.z);
export function nearestFree(x, z, max = 12) {
  if (free(x, z)) return { x, z };
  for (let r = 0.5; r <= max; r += 0.5) for (let a = 0; a < 16; a++) { const px = x + Math.cos(a * Math.PI / 8) * r, pz = z + Math.sin(a * Math.PI / 8) * r; if (free(px, pz)) return { x: px, z: pz }; }
  return null;
}
/** Move with wall sliding. Mutates u.x/u.z; returns true if it moved. */
export function moveBy(u, dx, dz) {
  const len = Math.hypot(dx, dz); if (len < 1e-5) return false;
  const steps = Math.ceil(len / 0.3); let moved = false;
  for (let s = 0; s < steps; s++) {
    const sx = dx / steps, sz = dz / steps;
    if (free(u.x + sx, u.z + sz)) { u.x += sx; u.z += sz; moved = true; continue; }
    let done = false;
    for (const a of [0.45, -0.45, 0.9, -0.9, 1.3, -1.3]) {
      const c = Math.cos(a), n = Math.sin(a), k = Math.cos(a) * 0.9 + 0.1;
      const mx = (sx * c - sz * n) * k, mz = (sx * n + sz * c) * k;
      if (free(u.x + mx, u.z + mz)) { u.x += mx; u.z += mz; done = moved = true; break; }
    }
    if (!done) { if (!free(u.x, u.z)) { const p = nearestFree(u.x, u.z); if (p) { u.x = p.x; u.z = p.z; } } break; }
  }
  return moved;
}

// ------------------------------------------------------------------- A*
const CW = G.w >> 1, CH = G.h >> 1, CN = CW * CH;
const gs = new Float32Array(CN), from = new Int32Array(CN), mark = new Int32Array(CN); let stamp = 0;
const cx = i => G.x0 + (i % CW) + 0.5, cz = i => G.z0 + Math.floor(i / CW) + 0.5;
const cellFree = i => { const x = cx(i), z = cz(i); return free(x - 0.25, z - 0.25) || free(x + 0.25, z + 0.25); };
const cellOf = (x, z) => clamp(Math.floor(z - G.z0), 0, CH - 1) * CW + clamp(Math.floor(x - G.x0), 0, CW - 1);
export function findPath(a, b, limit = 14000) {
  if (clearLine(a, b)) return [{ x: b.x, z: b.z }];
  const goal = nearestFree(b.x, b.z); if (!goal) return null;
  const s = cellOf(a.x, a.z), g = cellOf(goal.x, goal.z); stamp += 2;
  const heap = [], H = i => { const dx = Math.abs(cx(i) - cx(g)), dz = Math.abs(cz(i) - cz(g)); return Math.max(dx, dz) + 0.414 * Math.min(dx, dz); };
  const push = (i, f) => { let n = heap.length; heap.push([f, i]); while (n) { const p = (n - 1) >> 1; if (heap[p][0] <= heap[n][0]) break; [heap[p], heap[n]] = [heap[n], heap[p]]; n = p; } };
  const pop = () => { const top = heap[0], l = heap.pop(); if (heap.length) { heap[0] = l; let n = 0; for (;;) { let c = 2 * n + 1; if (c >= heap.length) break; if (c + 1 < heap.length && heap[c + 1][0] < heap[c][0]) c++; if (heap[c][0] >= heap[n][0]) break; [heap[c], heap[n]] = [heap[n], heap[c]]; n = c; } } return top[1]; };
  gs[s] = 0; from[s] = -1; mark[s] = stamp; push(s, H(s)); let it = 0;
  while (heap.length && it++ < limit) {
    const c = pop(); if (c === g) {
      const pts = []; for (let i = c; i !== -1; i = from[i]) pts.push({ x: cx(i), z: cz(i) });
      pts.reverse(); pts[pts.length - 1] = goal;
      const out = []; let cur = a, i = 0;
      while (i < pts.length) { let j = Math.min(pts.length - 1, i + 14); while (j > i && !clearLine(cur, pts[j])) j--; out.push(pts[j]); cur = pts[j]; i = j + 1; }
      return out;
    }
    if (mark[c] === stamp + 1) continue; mark[c] = stamp + 1;
    const ci = c % CW;
    for (let dz = -1; dz <= 1; dz++) for (let dx = -1; dx <= 1; dx++) {
      if (!dx && !dz) continue; const n = c + dz * CW + dx, ni = ci + dx;
      if (ni < 0 || ni >= CW || n < 0 || n >= CN || mark[n] === stamp + 1 || (!cellFree(n) && n !== g)) continue;
      if (dx && dz && (!cellFree(c + dx) || !cellFree(c + dz * CW))) continue;
      const ng = gs[c] + (dx && dz ? 1.414 : 1);
      if (mark[n] !== stamp || ng < gs[n]) { gs[n] = ng; from[n] = c; mark[n] = stamp; push(n, ng + H(n)); }
    }
  }
  return null;
}
