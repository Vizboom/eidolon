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

// ------------------------------------------------------------ current map
// The active dungeon. loadMap() refills these in place, so importers always see the live map.
export let MAP = null;
/** PITS are holes knocked in a floor during a run, as [x0, x1, z0, z1]. */
export const FLOORS = [], PROPS = [], SHRINES = [], TORCHES = [], DOORS = {}, PITS = [];
const SEGS = [];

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
  for (const [x0, x1, z0, z1] of MAP.lawns || []) { const ox = Math.max(x0 - x, x - x1), oz = Math.max(z0 - z, z - z1), d = ox > 0 && oz > 0 ? Math.hypot(ox, oz) : Math.max(ox, oz); best = Math.min(best, d); add(Math.max(0, d), MAP.terrace(z)); }
  for (const c of MAP.clearings) { const d = Math.hypot(x - c.x, z - c.z); best = Math.min(best, d - c.r); add(Math.max(0, d - c.r * 0.6), c.y); }
  return { d: best, y: sum / wsum, road };
}
/** Landscape height. */
export const terrainH = (x, z) => MAP.terrain(x, z, corridor(x, z));
export const floorAt = (x, z) => { for (let i = FLOORS.length - 1; i >= 0; i--) { const f = FLOORS[i]; if (x >= f.x0 && x <= f.x1 && z >= f.z0 && z <= f.z1) return f; } return null; };
export function groundY(x, z) {
  const f = floorAt(x, z);
  if (!f) return terrainH(x, z);
  if (!f.ramp) return f.y;
  return f.ramp === 'z' ? lerp(f.y0, f.y1, (z - f.z0) / (f.z1 - f.z0)) : lerp(f.y0, f.y1, (x - f.x0) / (f.x1 - f.x0));
}
export function zoneAt(x, z) {
  const f = floorAt(x, z);
  if (f) return { id: f.id, name: f.zone, indoor: !f.open };
  for (const a of MAP.areas) if (a.length === 5 ? x >= a[1] && x <= a[2] && z >= a[3] && z <= a[4] : Math.hypot(x - a[1], z - a[2]) < a[3]) return { id: a[0], name: a[0] };
  return { id: 'road', name: MAP.road };
}

/** Make a dungeon the active map: copies its data in, places torches and builds the navigation grid. */
export function loadMap(m) {
  MAP = m; for (const a of [FLOORS, PROPS, SHRINES, TORCHES, SEGS, PITS]) a.length = 0; for (const k in DOORS) delete DOORS[k];
  FLOORS.push(...m.floors); for (const p of m.paths) for (let i = 1; i < p.pts.length; i++) SEGS.push({ a: p.pts[i - 1], b: p.pts[i], w: p.w });
  PROPS.push(...m.props.map(p => ({ rot: 0, ...p }))); for (const k in m.doors) DOORS[k] = { ...m.doors[k], open: false };
  PROPS.filter(p => p.type === 'shrine').forEach((p, i) => SHRINES.push({ id: i, x: p.x, z: p.z, name: m.shrines[i] }));
  for (const [x, z, h, c = 0] of m.torches || autoTorches()) TORCHES.push({ x, z, y: groundY(x, z) + h, c });
  const lit = { campfire: 0.9, lantern: 2.7, hearth: 1, cauldron: 0.3, candelabra: 1.95 };
  for (const p of PROPS) if (p.type in lit) TORCHES.push({ x: p.x + (p.type === 'hearth' ? (p.side || (p.x < 0 ? 1 : -1)) : 0), z: p.z, y: groundY(p.x, p.z) + lit[p.type], c: 0, bare: true });
  for (const d of Object.values(DOORS)) d.y = groundY((d.x0 + d.x1) / 2, (d.z0 + d.z1) / 2);
  raster(); rebuildWalk();
}
/** Sconces along room walls, away from doorways. */
function autoTorches() {
  const out = [], c = 0, inside = (x, z) => !!floorAt(x, z);
  for (const f of FLOORS) {
    if (f.open) continue; const put = (x, z, ox, oz) => { if (!inside(x + ox * 1.4, z + oz * 1.4) && !inside(x + ox * 1.4 + oz * 1.6, z + oz * 1.4 + ox * 1.6) && !inside(x + ox * 1.4 - oz * 1.6, z + oz * 1.4 - ox * 1.6)) out.push([x, z, f.pass ? 2.5 : 3.5, c]); };
    const nx = Math.max(1, Math.round((f.x1 - f.x0) / 15)), nz = Math.max(1, Math.round((f.z1 - f.z0) / 15));
    for (let i = 0; i < nx; i++) { const x = lerp(f.x0, f.x1, (i + 0.5) / nx); put(x, f.z0 + 0.4, 0, -1); put(x, f.z1 - 0.4, 0, 1); }
    for (let i = 0; i < nz; i++) { const z = lerp(f.z0, f.z1, (i + 0.5) / nz); put(f.x0 + 0.4, z, -1, 0); if (!f.pass) put(f.x1 - 0.4, z, 1, 0); }
  }
  return out;
}

// ------------------------------------------------------------------- grid
export const G = { x0: -80, z0: -140, c: 0.5, w: 320, h: 632 };
const N = G.w * G.h;
const base = new Uint8Array(N), sight = new Uint8Array(N), walk = new Uint8Array(N);
const idx = (x, z) => { const i = Math.floor((x - G.x0) / G.c), j = Math.floor((z - G.z0) / G.c); return i < 0 || j < 0 || i >= G.w || j >= G.h ? -1 : j * G.w + i; };
function raster() {
  for (let j = 0; j < G.h; j++) for (let i = 0; i < G.w; i++) {
    const x = G.x0 + (i + 0.5) * G.c, z = G.z0 + (j + 0.5) * G.c;
    let ok = !!floorAt(x, z);
    if (!ok && z > 36.5 && corridor(x, z).d < 0 && !(MAP.blocked && MAP.blocked(x, z))) ok = true;
    base[j * G.w + i] = sight[j * G.w + i] = ok ? 1 : 0;
  }
  for (const p of PROPS) {
    const hw = p.hw ?? p.r, hd = p.hd ?? p.r; if (!hw) continue;
    for (let x = p.x - hw; x <= p.x + hw; x += 0.25) for (let z = p.z - hd; z <= p.z + hd; z += 0.25) {
      if (p.r && Math.hypot(x - p.x, z - p.z) > p.r) continue;
      const k = idx(x, z); if (k >= 0) { base[k] = 0; if (p.tall) sight[k] = 0; }
    }
  }
}
export function rebuildWalk() {
  const src = base.slice();
  for (const d of Object.values(DOORS)) if (!d.open) for (let x = d.x0 + 0.1; x < d.x1; x += 0.5) for (let z = d.z0; z < d.z1; z += 0.5) src[idx(x, z)] = 0;
  for (const [x0, x1, z0, z1] of PITS) for (let x = x0 - 0.2; x < x1 + 0.3; x += 0.25) for (let z = z0 - 0.2; z < z1 + 0.3; z += 0.25) src[idx(x, z)] = 0;
  walk.fill(0);
  for (let j = 1; j < G.h - 1; j++) for (let i = 1; i < G.w - 1; i++) {
    const k = j * G.w + i;
    if (src[k] && src[k - 1] && src[k + 1] && src[k - G.w] && src[k + G.w]) walk[k] = 1;
  }
}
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
