// The stonework of the two dungeons: towers, the hall's front with its rose window, doorways, windows, hangings, torches and vaults.
import { Frame, box, lathe, tube, slab, torus, ball, rock, sheet, leaf, pointed, archBand, spill, rand, smooth } from './kit.js';
import { C, fire, candle, chain, foliage } from './props.js';

const TAU = Math.PI * 2, H = Math.PI / 2;
const wall = (x, y, z, rot = 0) => new Frame(x, y, z, rot, { part: 'w', floor: false });
const trim = (x, y, z, rot = 0) => new Frame(x, y, z, rot, { floor: false });
const STONE = [0.9, 0.87, 0.8], TRIM = [0.8, 0.76, 0.68], SHADE = [0.62, 0.59, 0.53];

// ---------------------------------------------------------------- towers and battlements
/** An arched window in a frame of dressed stone, facing +z, its sill at y = 0. */
export function lancet(f, w, h, o = {}) {
  const glow = o.glow ?? 0xffb14a, rise = w * 1.25, straight = h - rise, frame = o.frame ?? C.pale;
  const inner = [[-w / 2, 0], [w / 2, 0], ...pointed(w / 2, rise, 8).reverse().map(([x, y]) => [x, y + straight])];
  f.add('glow', slab(inner, 0.04, 0), glow, [0, 0, 0.01]);
  for (const s of [-1, 1]) { f.add('rock', box(0.14, straight, 0.3, 0.03), frame, [s * (w / 2 + 0.07), straight / 2, 0.1]); f.add('rock', box(0.2, 0.12, 0.36, 0.02), frame, [s * (w / 2 + 0.08), straight - 0.06, 0.1]); }
  f.add('rock', archBand(w / 2, rise, 0.14, 0.3, 0.03, 8), frame, [0, straight, 0.1]); f.add('rock', archBand(w / 2 + 0.17, rise * 1.16, 0.07, 0.22, 0.015, 8), C.stone, [0, straight, 0.14]);
  f.add('rock', box(w + 0.55, 0.14, 0.46, 0.035), frame, [0, -0.07, 0.14]); f.add('rock', box(w + 0.35, 0.09, 0.34), C.stone, [0, -0.18, 0.1]);
  const bar = o.bar ?? 0x2c2824;
  f.add('iron', box(0.05, straight + rise * 0.55, 0.06), bar, [0, (straight + rise * 0.55) / 2, 0.06]);
  for (let y = 0.5; y < straight + 0.1; y += 0.62) f.add('iron', box(w, 0.035, 0.05), bar, [0, y, 0.06]);
  if (w > 0.8) for (const s of [-1, 1]) f.add('iron', archBand(w / 4 - 0.02, w * 0.4, 0.035, 0.05, 0.008, 6), bar, [s * w / 4, straight - 0.02, 0.06]);
}

export function tower(x, z, r, y0, h, roofH, lit = 3) {
  const f = wall(x, 0, z), R = r * 1.22, top = y0 + h, seg = 32, seed = rand((x * 31 + z * 7) | 0 || 3);
  f.add('wall', lathe([[r * 1.2, y0], [r * 1.2, y0 + 0.5], [r * 1.13, y0 + 0.65], [r * 1.01, y0 + h * 0.14], [r, top - 1.15]], seg, { cap: false, crease: 50 }), STONE);
  for (const [y, t] of [[y0 + h * 0.14, 0.2], [y0 + h * 0.46, 0.14], [y0 + h * 0.74, 0.14]]) f.add('slab', lathe([[r * 0.99, y - t], [r + 0.14, y - t * 0.4], [r + 0.16, y + t], [r * 0.99, y + t * 1.3]], seg, { cap: false }), TRIM);
  // corbels, and the parapet they carry
  const n = Math.round(R * 4.4);
  for (let i = 0; i < n; i++) { const a = i / n * TAU, c = f.in([Math.sin(a) * r, top, Math.cos(a) * r], [0, a, 0]); c.add('slab', box(0.3, 0.34, R - r + 0.16, 0.05), TRIM, [0, -0.2, (R - r) / 2 - 0.02]); c.add('slab', box(0.3, 0.34, (R - r) * 0.62, 0.06), SHADE, [0, -0.52, (R - r) * 0.26]); c.add('slab', box(0.3, 0.3, (R - r) * 0.32, 0.06), SHADE, [0, -0.82, (R - r) * 0.12]); }
  f.add('slab', lathe([[r * 0.9, top - 0.05], [R + 0.06, top - 0.05], [R + 0.1, top + 0.22], [R, top + 0.28]], seg, { cap: false }), TRIM);
  f.add('wall', lathe([[R, top + 0.25], [R, top + 1.05], [R - 0.42, top + 1.05], [R - 0.42, top]], seg, { cap: false, crease: 20 }), STONE);
  const merlons = Math.round(R * 2.3);
  for (let i = 0; i < merlons; i++) { const a = i / merlons * TAU, m = f.in([Math.sin(a) * (R - 0.2), top + 1.05, Math.cos(a) * (R - 0.2)], [0, a, 0]), w = R * TAU / merlons * 0.56; m.add('wall', box(w, 0.72, 0.44, 0.04), STONE, [0, 0.36, 0]); m.add('slab', box(w + 0.1, 0.13, 0.56, 0.04), TRIM, [0, 0.78, 0]); }
  // the drum under the roof, and a steep slate cap with flared eaves
  const e = top + 1.3, r2 = R - 0.55;
  f.add('wall', lathe([[r2, top], [r2, e + 0.45]], seg, { cap: false }), STONE);
  f.add('slab', lathe([[r2, e + 0.3], [r2 + 0.22, e + 0.5], [r2 + 0.16, e + 0.62]], seg, { cap: false }), TRIM);
  const eave = Math.min(R + 0.45, r2 + 0.85), peak = e + roofH + 0.4;
  f.add('wood', lathe([[r2, e + 0.5], [eave, e + 0.42]], seg, { cap: false }), [0.35, 0.3, 0.26]);
  f.add('roof', lathe([[eave, e + 0.42], [eave + 0.02, e + 0.56], [eave * 0.82, e + 0.4 + roofH * 0.16], [eave * 0.52, e + 0.4 + roofH * 0.47], [0.05, peak]], seg, { cap: false, crease: 60 }), [1, 1, 1]);
  f.add('slab', lathe([[0.3, peak - 0.5], [0.34, peak - 0.3], [0.16, peak - 0.1], [0.24, peak + 0.16], [0.1, peak + 0.36]], 12), TRIM);
  f.add('iron', tube([[0, peak, 0], [0, peak + 1.9, 0]], 0.05, 6), C.black); f.add('gold', ball(0.16, 2), C.brass, [0, peak + 0.62, 0]); f.add('gold', lathe([[0.07, 0], [0, 0.34]], 8), C.brass, [0, peak + 1.88, 0]);
  if (r > 3.5) f.add('cloth', sheet((u, v) => [u * 1.7, peak + 1.75 - v * 0.6 * (1 - u * 0.75) - u * 0.16 + Math.sin(u * 7) * 0.07, Math.sin(u * 9 + v) * 0.16 * u], 9, 3), C.red);
  // dormers in the slate
  if (r > 4) for (let i = 0; i < 4; i++) { const a = i * H + 0.5, ry = e + 0.4 + roofH * 0.2, rr = eave * 0.76, d = f.in([Math.sin(a) * rr, ry, Math.cos(a) * rr], [0, a, 0]); d.add('wall', box(0.9, 1.1, 0.9, 0.04), STONE, [0, 0.4, -0.2]); d.add('glow', box(0.34, 0.6, 0.03), 0xc88838, [0, 0.45, 0.26]); d.add('iron', box(0.04, 0.62, 0.04), C.black, [0, 0.45, 0.28]); for (const s of [-1, 1]) d.add('roof', box(0.74, 0.09, 1.1), [1, 1, 1], [s * 0.3, 1.24, -0.18], [0, 0, -s * 0.72]); }
  for (let i = 0; i < lit; i++) { const g = -0.9 + i * 0.85, y = y0 + h * (0.45 + i * 0.16), k = r * 1.0; lancet(f.in([Math.sin(g) * k, y - 0.8, Math.cos(g) * k], [0, g, 0]), 0.6, 1.7, { glow: i % 2 ? 0xffb14a : 0xff9a38 }); }
  // arrow slits round the rest
  for (let i = 0; i < 7; i++) { const g = 1.6 + i * 0.72 + seed() * 0.2, y = y0 + h * (0.24 + (i % 3) * 0.22), s = f.in([Math.sin(g) * (r + 0.02), y, Math.cos(g) * (r + 0.02)], [0, g, 0]); s.add('stuff', box(0.14, 1.1, 0.1), 0x0b0a09, [0, 0, 0]); for (const q of [-1, 1]) s.add('slab', box(0.14, 1.34, 0.18, 0.03), TRIM, [q * 0.14, 0, 0]); s.add('slab', box(0.46, 0.14, 0.22, 0.03), TRIM, [0, 0.7, 0]); s.add('slab', box(0.46, 0.14, 0.24, 0.03), TRIM, [0, -0.7, 0]); }
}

/** Battlements along one side of a wall: blocks with their copings. */
export function crenel(x0, x1, z0, z1, y, alongX) {
  const len = alongX ? x1 - x0 : z1 - z0, n = Math.floor(len / 2.2);
  const one = (cx, cz) => { const m = wall(cx, y, cz, alongX ? 0 : H); m.add('wall', box(1.25, 1.12, 0.66, 0.05), STONE, [0, 0.56, 0]); m.add('slab', box(1.42, 0.18, 0.84, 0.07), TRIM, [0, 1.2, 0]); m.add('stuff', box(0.11, 0.56, 0.68), 0x14120f, [0, 0.55, 0]); };
  for (let i = 0; i < n; i++) { const a = (alongX ? x0 : z0) + (i + 0.25) * len / n + 0.625; if (alongX) { one(a, z1 - 0.35); one(a, z0 + 0.35); } else { one(x0 + 0.35, a); one(x1 - 0.35, a); } }
  // the gaps between get a sill
  for (const k of alongX ? [z0 + 0.35, z1 - 0.35] : [x0 + 0.35, x1 - 0.35]) wall(alongX ? (x0 + x1) / 2 : k, y, alongX ? k : (z0 + z1) / 2, alongX ? 0 : H).add('slab', box(len, 0.12, 0.8, 0.04), SHADE, [0, 0.04, 0]);
}

// ---------------------------------------------------------------- doorways and the hall's front
/** A gothic doorway round a square opening: orders of mouldings on colonettes, facing +z, its floor at y = 0. */
export function portal(f, half, height, o = {}) {
  const spring = height - Math.min(half * 0.95, height - 3.2), rise = half * 1.02;
  // fills the square corners of the opening above the arch
  const under = pointed(half, rise, 12).map(([x, y]) => [x, y + spring]), mid = under.length >> 1;
  for (const [s, part] of [[-1, under.slice(0, mid + 1)], [1, under.slice(mid)]]) {
    const apex = under[mid][1], pts = [...part, ...(s < 0 ? [[0, Math.max(height, apex)], [-half, Math.max(height, apex)]] : [[half, Math.max(height, apex)], [0, Math.max(height, apex)]])];
    f.add('slab', slab(pts, 0.55, 0.02), SHADE, [0, 0, -0.3]);
  }
  for (let k = 0; k < 3; k++) {
    const x = half + 0.06 + k * 0.4, d = 0.3 + k * 0.24;
    f.add('rock', archBand(x, rise * (x / half), 0.3, d, 0.07, 14), k === 1 ? C.stone : C.pale, [0, spring, d / 2]);
    f.add('rock', tube(pointed(x + 0.33, rise * (x / half) + 0.36, 12).map(([px, py]) => [px, py + spring, d + 0.02]), 0.075, 6, 0, true), C.stone);
    for (const s of [-1, 1]) {
      const cx = s * (x + 0.15);
      f.add('rock', lathe([[0.2, 0], [0.22, 0.18], [0.16, 0.24], [0.19, 0.34], [0.125, 0.44], [0.12, spring - 0.42], [0.17, spring - 0.36], [0.13, spring - 0.3], [0.2, spring - 0.1], [0.23, spring - 0.02]], 12), k === 1 ? C.pale : C.stone, [cx, 0, d - 0.06]);
      f.add('rock', box(0.4, 0.14, 0.44, 0.03), C.pale, [cx, spring + 0.04, d - 0.1]);
      for (let i = 0; i < 6; i++) f.add('rock', leaf(0.24, 0.15, 0.5), C.pale, [cx + Math.sin(i) * 0.12, spring - 0.3, d - 0.06 + Math.cos(i) * 0.12], [-1.2, i, 0]);
    }
  }
  for (const s of [-1, 1]) f.add('slab', box(1.35, 0.3, 1.05, 0.08), TRIM, [s * (half + 0.72), 0.15, 0.4]);
  if (o.shield !== false) { const y = spring + rise + 0.55; const arms = [[-0.45, 0.52], [0.45, 0.52], [0.45, 0], [0, -0.56], [-0.45, 0]]; f.add('rock', slab(arms.map(([a, b]) => [a * 1.2, b * 1.18]), 0.3, 0.06), C.pale, [0, y, 0.82]); f.add('cloth', slab(arms, 0.36, 0.05), C.dred, [0, y, 0.84]); f.add('gold', slab([[-0.45, -0.04], [0, 0.22], [0.45, -0.04], [0.45, -0.2], [0, 0.04], [-0.45, -0.2]], 0.4, 0.04), C.brass, [0, y, 0.86]); }
}

/** A long cloth banner on its rod, swallow-tailed, with a gold device. Faces +z, hung from y = 0. */
export function banner(f, w, h, col = C.red) {
  f.add('iron', tube([[-w / 2 - 0.14, 0, 0.14], [w / 2 + 0.14, 0, 0.14]], 0.035, 8), C.black); for (const s of [-1, 1]) f.add('gold', ball(0.075, 1), C.brass, [s * (w / 2 + 0.17), 0, 0.14]);
  const hang = (u, v) => [(u - 0.5) * w, -v * (h - (Math.abs(u - 0.5) < 0.5 ? (0.5 - Math.abs(u - 0.5)) * w * 0.7 : 0) * smooth(0.55, 1, v)), 0.14 + Math.sin(u * 11) * 0.035 * smooth(0, 0.3, v) + Math.sin(v * 5) * 0.02];
  f.add('cloth', sheet(hang, 12, 10), col);
  for (const u of [0.07, 0.93]) f.add('gold', sheet((a, v) => { const p = hang(u + (a - 0.5) * 0.055, v); p[2] += 0.014; return p; }, 1, 10, 0.004), C.brass);
  const y = -h * 0.34, k = w * 0.3;
  f.add('gold', torus(k * 0.72, k * 0.1, 24, 5), C.gold, [0, y, 0.2]); f.add('gold', slab([[0, -k], [k * 0.22, -k * 0.2], [k * 0.62, k * 0.2], [k * 0.2, k * 0.18], [0, k * 0.9], [-k * 0.2, k * 0.18], [-k * 0.62, k * 0.2], [-k * 0.22, -k * 0.2]], 0.035, 0.008), C.brass, [0, y, 0.2]);
}

/** The front of the hall, facing the court at z = -28: buttresses, tall windows, banners and the great rose window. */
export function hallFront() {
  const z = -28, floor = 14;
  portal(wall(0, floor, z), 3, 6.7);
  for (const a of [-27.5, -22, -16.2, -11, -5.3, 5.3, 11, 16.2, 22, 27.5]) {
    const b = wall(a, floor, z);
    b.add('slab', box(1.6, 0.5, 1.3, 0.08), TRIM, [0, 0.25, 0.5]); b.add('wall', box(1.25, 5.2, 1.0, 0.05), STONE, [0, 2.9, 0.46]);
    b.add('slab', slab([[0, 0], [1.14, 0], [1.14, 0.18], [0, 1.0]], 1.42, 0.05), TRIM, [0, 5.45, 0], [0, -H, 0]);
    b.add('wall', box(1.0, 4.8, 0.62, 0.05), STONE, [0, 8.2, 0.28]); b.add('slab', box(1.18, 0.16, 0.8, 0.05), TRIM, [0, 8.0, 0.3]);
    b.add('slab', slab([[0, 0], [0.72, 0], [0.72, 0.14], [0, 0.66]], 1.14, 0.04), TRIM, [0, 10.55, 0], [0, -H, 0]);
    b.add('slab', box(0.55, 1.5, 0.5, 0.05), TRIM, [0, 11.8, 0.2]); b.add('slab', box(0.72, 0.16, 0.66, 0.05), TRIM, [0, 12.6, 0.2]);
    b.add('slab', lathe([[0.42, 0], [0.04, 1.25]], 4, { crease: 20 }), TRIM, [0, 12.66, 0.2], [0, H / 2, 0]); b.add('slab', ball(0.13, 1), TRIM, [0, 13.98, 0.2]);
    for (let i = 0; i < 3; i++) for (const s of [-1, 1]) b.add('rock', leaf(0.2, 0.14, 0.4), C.pale, [s * (0.26 - i * 0.07), 12.95 + i * 0.3, 0.2], [-0.7, s * H, 0]);
  }
  for (const x of [-24.75, -19.1, -13.6, -8.15, 8.15, 13.6, 19.1, 24.75]) lancet(wall(x, 19.5, z), 0.95, 3.9, { glow: 0xff9a38 });
  for (const x of [-6.8, 6.8]) banner(trim(x, 23.4, z), 1.25, 5.2);
  // smaller windows low down, and lamps either side of the door
  for (const x of [-24.75, -19.1, -13.6, 13.6, 19.1, 24.75]) lancet(wall(x, 16, z), 0.55, 1.5, { glow: 0xc87028 });
  for (const s of [-1, 1]) { const l = trim(s * 6.6, 16.9, z); l.add('iron', tube([[0, 0.3, 0], [0, 0.55, 0.45], [0, 0.38, 0.55]], 0.03, 6), C.black); l.add('iron', box(0.3, 0.05, 0.3), C.black, [0, 0.32, 0.55]); l.add('glow', box(0.2, 0.34, 0.2), 0xffb040, [0, 0.11, 0.55]); for (const a of [-1, 1]) for (const b of [-1, 1]) l.add('iron', box(0.035, 0.42, 0.035), C.black, [a * 0.12, 0.1, 0.55 + b * 0.12]); l.add('iron', lathe([[0.22, 0], [0, 0.18]], 4), C.black, [0, 0.34, 0.55], [0, H / 2, 0]); l.add('iron', box(0.28, 0.05, 0.28), C.black, [0, -0.1, 0.55]); }
  // the rose window, high in the gable
  const w = wall(0, 35.2, -27.8), R = 2.55;
  w.add('glow', lathe([[0, 0], [R, 0]], 48, { cap: false }), 0x5a4426, [0, 0, 0.03], [H, 0, 0]);
  for (const [rr, t, d, col] of [[R + 0.62, 0.17, 0.3, C.stone], [R + 0.26, 0.24, 0.5, C.pale], [R, 0.14, 0.36, C.stone]]) w.add('rock', torus(rr, t, 56, 8), col, [0, 0, 0.14], [0, 0, 0], [1, 1, d / (t * 2)]);
  for (let i = 0; i < 24; i++) { const a = i / 24 * TAU; w.add('rock', ball(0.13, 1), C.pale, [Math.cos(a) * (R + 0.46), Math.sin(a) * (R + 0.46), 0.3]); }
  w.add('rock', torus(0.62, 0.13, 32, 8), C.pale, [0, 0, 0.18]); w.add('rock', ball(0.26, 2), C.pale, [0, 0, 0.14], [0, 0, 0], [1, 1, 0.7]);
  for (let i = 0; i < 12; i++) {
    const a = i / 12 * TAU, s = w.in([0, 0, 0.16], [0, 0, a]);
    s.add('rock', tube([[0, 0.66, 0], [0, R - 0.55, 0]], 0.085, 8), C.pale);
    const t = w.in([0, 0, 0.16], [0, 0, a + TAU / 24]);
    t.add('rock', archBand(0.31, 0.46, 0.11, 0.16, 0.03, 7), C.pale, [0, R - 0.56, 0]); t.add('rock', torus(0.14, 0.05, 16, 6), C.stone, [0, R - 0.5, 0]); t.add('rock', torus(0.2, 0.055, 16, 6), C.stone, [0, 1.12, 0]);
  }
  // coping up the slopes of the gable, and a finial on top
  const slope = Math.atan2(11, 17), run = Math.hypot(17, 11);
  for (const s of [-1, 1]) { const c = wall(s * 8.5, 38.5, -27.8, 0).in([0, 0, 0], [0, 0, -s * slope]); c.add('slab', box(run, 0.42, 0.6, 0.08), TRIM, [0, 0.12, 0]); for (let i = 1; i < 12; i++) c.add('rock', leaf(0.5, 0.3, 0.5), C.pale, [-run / 2 + i * run / 12, 0.34, 0.1], [-0.5, s * H, 0]); }
  const tip = wall(0, 44, -27.8); tip.add('slab', box(0.7, 0.7, 0.6, 0.08), TRIM, [0, 0.35, 0]); tip.add('slab', box(0.26, 1.6, 0.26, 0.05), TRIM, [0, 1.5, 0]); tip.add('slab', box(1.0, 0.24, 0.24, 0.05), TRIM, [0, 1.75, 0]);
}

/** The outer gate on the bridge, facing the gardens at z = 24. */
export function outerGate() {
  portal(wall(0, 14, 24), 4, 6.5);
  for (const x of [-12, 12]) { const b = trim(x, 21.4, 24); banner(b, 1.5, 5); }
  for (const x of [-27, -18, 18, 27]) lancet(wall(x, 18.6, 24), 0.6, 1.8, { glow: 0xff9a38 });
}

// ---------------------------------------------------------------- windows and hangings indoors
/** A tall window on a side wall; dir; dir is the way it looks into the room along x. */
export function hallWindow(x, y, z, dir, w, h, glow, curtains) {
  const f = trim(x, y - h / 2, z, dir * H);
  lancet(f, w, h, { glow, bar: 0x241e1a, frame: C.pale });
  if (!curtains) return;
  for (const s of [-1, 1]) {
    f.add('cloth', sheet((u, v) => { const pinch = 1 - 0.55 * Math.exp(-((v - 0.66) ** 2) / 0.012); return [s * (w / 2 + 0.3 + (u - 0.2) * 0.62 * pinch), h + 0.35 - v * (h + 0.8), 0.26 + Math.sin(u * 14) * 0.07 * pinch]; }, 10, 14), C.dred);
    f.add('gold', torus(0.14, 0.03, 16, 6), C.brass, [s * (w / 2 + 0.34), h + 0.35 - 0.66 * (h + 0.8), 0.28], [H, 0, 0], [1.3, 1, 1]);
  }
  f.add('iron', tube([[-w / 2 - 0.85, h + 0.4, 0.3], [w / 2 + 0.85, h + 0.4, 0.3]], 0.04, 8), C.black); for (const s of [-1, 1]) f.add('gold', ball(0.09, 1), C.brass, [s * (w / 2 + 0.9), h + 0.4, 0.3]);
}
export const wallAt = (x, y, z, rot = 0) => wall(x, y, z, rot);
export const windowAt = (x, y, z, rot, w, h, glow) => lancet(wall(x, y, z, rot), w, h, { glow });
export function portrait(x, z, y, dir, i) {
  const f = trim(x, y, z, dir * H), r = rand(i * 97 + 11), w = 1.0, h = 1.34;
  f.add('stuff', box(w * 2 - 0.3, h * 2 - 0.3, 0.05), 0x2a201c, [0, 0, 0.02]);
  for (const [a, t, d, col] of [[0, 0.17, 0.14, C.gold], [0.15, 0.07, 0.1, 0x6a5426], [-0.1, 0.05, 0.18, C.brass]]) { const W = w - a, Hh = h - a; for (const s of [-1, 1]) { f.add('gold', box(W * 2 + t, t, d, t * 0.35), col, [0, s * Hh, d / 2]); f.add('gold', box(t, Hh * 2 - t, d, t * 0.35), col, [s * W, 0, d / 2]); } }
  for (const a of [-1, 1]) for (const b of [-1, 1]) f.add('gold', ball(0.11, 1), C.gold, [a * w, b * h, 0.16], [0, 0, 0], [1, 1, 0.5]);
  f.add('gold', slab([[-0.34, 0], [-0.14, 0.2], [0, 0.34], [0.14, 0.2], [0.34, 0]], 0.1, 0.03), C.gold, [0, h + 0.08, 0.09]);
  // the sitter
  const coat = [0x45141c, 0x16243e, 0x1e3424, 0x2c2030][i % 4], hair = [0x2a1a12, 0x8a8478, 0x4a2a14, 0x14100e][(i + 1) % 4], skin = 0xb08c74;
  f.add('cloth', slab([[-0.62, -0.98], [0.62, -0.98], [0.54, -0.4], [0.36, -0.18], [0.14, -0.06], [-0.14, -0.06], [-0.36, -0.18], [-0.54, -0.4]], 0.04, 0.012), coat, [0, 0, 0.06]);
  f.add('marble', slab([[-0.12, -0.14], [0.12, -0.14], [0.11, 0.16], [-0.11, 0.16]], 0.04, 0.01), 0x9a7862, [0, 0, 0.065]);
  f.add('marble', ball(0.26, 2), skin, [0, 0.36, 0.06], [0, 0, (r() - 0.5) * 0.2], [0.85, 1.12, 0.22]);
  f.add('stuff', ball(0.3, 2), hair, [0, 0.46, 0.045], [0, 0, 0], [1, i % 2 ? 1.25 : 1.05, 0.16]);
  for (const s of [-1, 1]) f.add('stuff', ball(0.026, 1), 0x1a120e, [s * 0.08, 0.39, 0.12], [0, 0, 0], [1.3, 0.8, 0.5]);
  f.add('marble', slab([[-0.19, -0.02], [0, -0.16], [0.19, -0.02], [0.08, 0.06], [-0.08, 0.06]], 0.045, 0.008), 0xd8d0c0, [0, -0.04, 0.08]);
  if (i % 3 === 0) f.add('gold', torus(0.17, 0.018, 20, 4, Math.PI), C.gold, [0, -0.24, 0.09], [0, 0, Math.PI]);
}
export function wallBanner(x, z, y, alongX, dir) { banner(trim(x, y + 2.4, z, alongX ? (dir > 0 ? 0 : Math.PI) : dir * H), 1.7, 4.8); }
/** Wainscot round a room: skirting, a moulded cap, and stiles between sunk panels. from and to run along one wall; face turns the panel's front into the room. */
export function wainscot(x0, z0, x1, z1, y, h, face) {
  const len = Math.hypot(x1 - x0, z1 - z0); if (len < 0.3) return;
  const f = trim((x0 + x1) / 2, y, (z0 + z1) / 2, face);
  f.add('wood', box(len, 0.16, 0.08, 0.02), [0.45, 0.36, 0.3], [0, 0.08, 0.05]); f.add('wood', box(len, 0.08, 0.14, 0.02), [0.62, 0.5, 0.42], [0, h + 0.02, 0.06]); f.add('wood', box(len, 0.1, 0.07, 0.02), [0.5, 0.4, 0.33], [0, h - 0.1, 0.035]);
  const n = Math.max(1, Math.round(len / 1.15));
  for (let i = 0; i <= n; i++) f.add('wood', box(0.13, h - 0.2, 0.07, 0.02), [0.5, 0.4, 0.33], [-len / 2 + Math.min(len - 0.07, Math.max(0.07, i * len / n)), (h - 0.1) / 2 + 0.05, 0.035]);
  for (let i = 0; i < n; i++) { const x = -len / 2 + (i + 0.5) * len / n, pw = len / n - 0.32; if (pw > 0.2) f.add('wood', box(pw, h - 0.55, 0.05, 0.022), [0.7, 0.57, 0.47], [x, h / 2 - 0.02, 0.02]); }
}

// ---------------------------------------------------------------- torches, vaults and drains
/** An iron bracket holding a torch at (t.x, t.y, t.z); dx, dz point to the wall behind, if there is one. */
export function torch(t, dx, dz) {
  const f = trim(t.x, t.y, t.z), k = 0x2a2624;
  f.add('timber', lathe([[0.035, -0.75], [0.055, -0.3], [0.07, -0.06]], 8), 0x3a2414);
  f.add('cloth', lathe([[0.075, -0.14], [0.1, -0.06], [0.095, 0.06], [0.06, 0.1]], 10, { flute: [7, 0.18] }), 0x241a12);
  f.add('iron', lathe([[0.075, -0.19], [0.12, -0.12], [0.11, -0.1]], 10, { cap: false }), k); for (const y of [-0.34, -0.62]) f.add('iron', torus(0.07, 0.018, 12, 5), k, [0, y, 0], [H, 0, 0]);
  if (dx || dz) {
    const w = f.in([0, 0, 0], [0, Math.atan2(dx, dz), 0]), d = Math.max(0.16, Math.hypot(dx, dz) - 0.03);
    w.add('iron', box(0.16, 0.6, 0.05, 0.015), k, [0, -0.42, d]); for (const y of [-0.18, -0.66]) { w.add('iron', ball(0.03, 1), 0x4a3c30, [0, y, d - 0.035]); }
    w.add('iron', tube([[0, -0.34, 0], [0, -0.34, d]], 0.025, 5), k); w.add('iron', tube([[0, -0.62, 0.05], [0, -0.66, d * 0.6], [0, -0.3, d]], 0.022, 5), k);
  }
  fire(f, [0, 0.04, 0], 0.11, 0.46);
}
/** A hewn beam under the Undercroft's ceiling, strapped with iron, on stone corbels. */
export function beam(x, y, z0, z1) {
  const len = z1 - z0, f = trim(x, y, (z0 + z1) / 2), r = rand((x * 13 + z0) | 0 || 5);
  f.add('timber', box(0.52, 0.56, len, 0.09), 0x3c2a1a, [0, -0.3, 0]);
  for (let i = 0; i < len / 0.9; i++) f.add('timber', box(0.012, 0.04, 0.6 + r() * 1.4, 0), 0x1a100a, [(r() < 0.5 ? -1 : 1) * 0.262, -0.1 - r() * 0.4, -len / 2 + r() * len]);
  for (let q = -len / 2 + 2.2; q < len / 2 - 1; q += 4.4) { f.add('iron', box(0.56, 0.6, 0.16, 0.012), 0x2a221e, [0, -0.3, q]); for (const s of [-1, 1]) f.add('iron', ball(0.035, 1), 0x5a3a26, [s * 0.285, -0.3, q]); }
  for (const [e, s] of [[-len / 2, 1], [len / 2, -1]]) { const c = f.in([0, -0.6, e], [0, s > 0 ? 0 : Math.PI, 0]); c.add('grime', slab([[0, 0], [0.9, 0], [0.9, -0.18], [0.66, -0.26], [0.5, -0.6], [0.2, -0.72], [0.16, -1.05], [0, -1.15]], 0.66, 0.05), [0.85, 0.82, 0.74], [0, 0.02, 0], [0, -H, 0]); }
}
/** One stone of the broken lip round a hole in a ceiling. */
export function lip(x, y, z, i, turn) {
  const f = trim(x, y, z, turn);
  f.add('rock', rock(0.82, i % 7, 0.34, 1), i % 2 ? 0x5a564a : 0x6a6458, [0, 0, 0], [i * 0.7, 0, i * 0.3], [1.1, 0.55, 0.9]);
  f.add('slab', box(0.9, 0.34, 0.6, 0.07), [0.5, 0.48, 0.42], [0.2, -0.18, 0.5], [0.3 + (i % 3) * 0.2, i, 0.2]);
  if (i % 3 === 0) for (let k = 0; k < 14; k++) f.add('leaf', leaf(0.26, 0.16), k % 2 ? C.moss : C.leaf3, [Math.sin(k * 2.4) * 0.5, -0.3 - (k % 5) * 0.16, 0.6 + Math.cos(k * 2.4) * 0.3], [1.1 + (k % 3) * 0.2, k, 0]);
}
/** A buttress against a cellar wall, its head swelling into the vault. face turns +z into the room. */
export function pilaster(x, y, z, h, face) {
  const f = wall(x, y, z, face);
  f.add('grime', box(1.66, 0.45, 0.95, 0.08), [0.7, 0.68, 0.6], [0, 0.22, 0.42]); f.add('grime', box(1.34, h - 1.6, 0.7, 0.05), [0.82, 0.8, 0.72], [0, (h - 1.6) / 2 + 0.4, 0.34]);
  f.add('grime', box(1.5, 0.2, 0.86, 0.05), [0.66, 0.63, 0.56], [0, h - 1.15, 0.38]);
  for (const [dy, d, w] of [[-0.9, 0.86, 1.34], [-0.62, 1.14, 1.44], [-0.32, 1.46, 1.54]]) f.add('grime', box(w, 0.31, d, 0.09), [0.76, 0.73, 0.66], [0, h + dy, d / 2]);
  for (const s of [-1, 1]) f.add('grime', archBand(1.0, 0.9, 0.34, 0.34, 0.06, 8), [0.72, 0.7, 0.62], [s * 1.67, h - 1.25, 0.18]);
}
/** A broken main sticking out of the wall, weeping. */
export function outfall(x, y, z, floor, s = 1) {
  const f = trim(x, y, z).in([0, 0, 0], [0, 0, 0], s), rust = 0x4a3424;
  f.add('iron', lathe([[0.52, 0], [0.52, 0.85], [0.44, 0.85], [0.44, 0.1]], 24, { cap: false }), rust, [0, 0, 0], [H, 0, 0]);
  f.add('stuff', lathe([[0, 0.12], [0.44, 0.12]], 20, { cap: false }), 0x070805, [0, 0, 0], [H, 0, 0]);
  for (const d of [0.08, 0.76]) { f.add('iron', torus(0.56, 0.07, 30, 7), 0x2c241c, [0, 0, d]); for (let i = 0; i < 9; i++) { const a = i * TAU / 9; f.add('iron', ball(0.045, 1), 0x6a4a30, [Math.sin(a) * 0.56, Math.cos(a) * 0.56, d + 0.07]); } }
  for (let i = -2; i <= 2; i++) f.add('iron', tube([[i * 0.17, -0.42 + Math.abs(i) * 0.05, 0.8], [i * 0.17, 0.42 - Math.abs(i) * 0.05, 0.8]], 0.028, 6), 0x2c241c);
  chain(f, [-0.5, 0.35, 0.8], [-0.62, -1.0, 0.5], C.iron, 0.12);
  const drop = (y - floor) / s;
  const r = rand((x * 37 + z) | 0 || 3);
  for (let i = 0; i < 9; i++) {
    const dx = (r() - 0.5) * 0.36, k = 0.86 + r() * 0.2, wob = r() * 6;
    f.add('water', tube([...Array(9)].map((_, q) => { const v = q / 8; return [dx * (1 + v * 1.4) + Math.sin(wob + v * 9) * 0.025, -0.36 - v * v * (drop - 0.36), 0.8 + Math.sin(Math.min(1, v * 1.4) * 1.57) * 0.22 * k]; }), t => (0.014 + r() * 0.004 + 0.02 * (i < 3 ? 1 : 0)) * (1 - t * 0.35), 5), i % 3 ? 0x5a6a20 : 0x7c8c34);
  }
  for (let i = 0; i < 16; i++) f.add('water', ball(0.02 + r() * 0.045, 1), 0x8c9c40, [(r() - 0.5) * 1.1, -drop + 0.08 + r() * 0.2, 0.9 + r() * 0.4]);
  f.add('water', spill(0.7, x * 3 | 0, 0.3), 0x323c12, [0, -drop + 0.04, 0.95]);
  for (let i = 0; i < 12; i++) { const a = i * 0.53; f.add('leaf', ball(0.1 + (i % 3) * 0.05, 1), C.moss, [Math.sin(a * 3) * 0.55, -drop + 0.05, 0.3 + Math.abs(Math.cos(a * 2)) * 0.5], [0, a, 0], [1.4, 0.35, 1]); }
}
/** Kerb stones along one edge of a drain. */
export function kerb(x0, z0, x1, z1, y) {
  const len = Math.hypot(x1 - x0, z1 - z0), n = Math.max(1, Math.round(len / 0.9)), yaw = Math.atan2(x1 - x0, z1 - z0), r = rand((x0 * 17 + z0 * 3) | 0 || 9);
  const f = wall((x0 + x1) / 2, y, (z0 + z1) / 2, yaw);
  for (let i = 0; i < n; i++) f.add('grime', box(0.34, 0.13 + r() * 0.03, len / n - 0.03, 0.035), [0.95 - r() * 0.25, 0.9 - r() * 0.22, 0.8 - r() * 0.2], [(r() - 0.5) * 0.03, 0.02, -len / 2 + (i + 0.5) * len / n], [0, (r() - 0.5) * 0.04, 0]);
}
/** A barred outfall through a wall that faces -x, lit green from behind. */
export function grating(x, y, z) {
  const f = trim(x, y, z, -H);
  f.add('glow', slab([[-1.8, 0], [1.8, 0], ...pointed(1.8, 1.6, 10).reverse().map(([a, b]) => [a, b + 2.3])], 0.08, 0), 0x36481a);
  for (let i = 0; i < 9; i++) { const a = -1.6 + i * 0.4; f.add('iron', tube([[a, 0, 0.14], [a, 2.4 + Math.sqrt(Math.max(0, 1 - (a / 1.8) ** 2)) * 1.3, 0.14]], 0.06, 7), 0x241c16); }
  for (const h of [0.7, 1.9, 3.0]) f.add('iron', box(3.5, 0.13, 0.09), 0x241c16, [0, h, 0.16]);
  const s = wall(x, y, z, -H);
  for (const k of [-1, 1]) for (let q = 0; q < 5; q++) s.add('grime', box(0.66 - (q % 2) * 0.14, 0.45, 0.66, 0.07), [0.86, 0.82, 0.72], [k * (2.1 + (q % 2) * 0.07), 0.23 + q * 0.46, 0.24]);
  for (let i = 0; i <= 14; i++) { const p = pointed(2.1, 1.95, 7)[i], a = pointed(2.1, 1.95, 7)[Math.max(0, i - 1)], b = pointed(2.1, 1.95, 7)[Math.min(14, i + 1)]; s.add('grime', box(0.55, 0.52, 0.7, 0.08), [0.84, 0.8, 0.7], [p[0], p[1] + 2.3, 0.25], [0, 0, Math.atan2(b[1] - a[1], b[0] - a[0])]); }
}
/** Leaves standing proud of a clipped hedge, which is otherwise a plain block. */
export function hedgeTop(x0, y0, z0, x1, y1, z1) {
  const f = trim(0, 0, 0), r = rand((x0 * 29 + z0 * 7) | 0 || 3), col = [C.leaf, C.leaf2, C.leaf3], w = x1 - x0, d = z1 - z0;
  const tuft = (x, y, z, up) => f.add('leaf', leaf(0.13 + r() * 0.07, 0.1), col[r() * 3 | 0], [x, y, z], up ? [(r() - 0.5) * 1.4, r() * TAU, (r() - 0.5) * 1.2] : [-0.3 - r() * 1.2, r() * TAU, (r() - 0.5)], 1, {});
  for (let i = 0; i < w * d * 14; i++) tuft(x0 + r() * w, y1 - 0.02 + r() * 0.07, z0 + r() * d, true);
  const h = Math.min(1.5, y1 - y0);
  for (let i = 0; i < w * h * 3; i++) for (const z of [z0 - 0.02, z1 + 0.02]) tuft(x0 + r() * w, y1 - r() * h, z, false);
  for (let i = 0; i < d * h * 3; i++) for (const x of [x0 - 0.02, x1 + 0.02]) tuft(x, y1 - r() * h, z0 + r() * d, false);
}
/** The clipped ball on a hedge's corner post. */
export function finialBush(x, y, z) { const f = trim(x, y, z); f.add('leaf', ball(0.54, 2), C.leaf3); foliage(f, [0, 0, 0], 0.62, 230, [C.leaf, C.leaf2, C.leaf3], 0.14, (x * 7 + z) | 0); }
