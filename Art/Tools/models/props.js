// Every standing thing in both dungeons, modelled to the look of Art/Designs/castle-look.jpg. Same places and footprints as the browser game's.
import { Frame, box, lathe, tube, slab, torus, ball, rock, sheet, leaf, bloom, pointed, archBand, flame, spill, rand, lin } from './kit.js';

const TAU = Math.PI * 2, H = Math.PI / 2;
export const C = {
  stone: 0x8a857b, dstone: 0x5e5a54, pale: 0xa9a294, marble: 0xc9c4b8, wood: 0x6a4a2c, dwood: 0x45301d, black: 0x161417, iron: 0x35323a, steel: 0x8d9096, rust: 0x5a3422,
  gold: 0xb08a3c, brass: 0x9a7a34, red: 0x6e1c22, dred: 0x4a1218, cream: 0xddd3bd, white: 0xe6e0d2, wax: 0xe8dfc4, bone: 0xc9bd9c, straw: 0xb89a4e, leaf: 0x3f5a2a, leaf2: 0x52702f, leaf3: 0x34491f,
  moss: 0x46561f, terra: 0x87543a, pewter: 0x8a8c8e, green: 0x2c4a36, blue: 0x2a4470, sack: 0x8a7450, flame: 0xff9a2a, flame2: 0xffe39a, soil: 0x3a2a1c,
};
const FLOWERS = [[0xb8283c, 0xd88a94, 0xe9e2d6], [0xd8a430, 0xe8d8a0, 0xc06428], [0x6a50a8, 0xa898c8, 0xe4dfe8]];

// ---------------------------------------------------------------- small things used again and again
export const fire = (f, p, r, h) => { f.add('glow', flame(r, h), C.flame, p); f.add('glow', flame(r * 0.5, h * 0.62), C.flame2, [p[0], p[1] + h * 0.04, p[2]]); };
export function candle(f, p, h = 0.3, r = 0.04, lit = C.flame) {
  f.add('marble', lathe([[r, 0], [r, h * 0.9], [r * 1.12, h], [r * 0.55, h * 0.97]], 8), C.wax, p);
  for (let i = 0; i < 2; i++) f.add('marble', ball(r * 0.34, 1), C.wax, [p[0] + Math.sin(i * 2.6) * r, p[1] + h * (0.72 - i * 0.22), p[2] + Math.cos(i * 2.6) * r], [0, 0, 0], [1, 2.4, 1]);
  if (lit) { f.add('glow', flame(r * 0.62, r * 3.4), lit, [p[0], p[1] + h * 1.02, p[2]]); f.add('glow', flame(r * 0.3, r * 1.9), C.flame2, [p[0], p[1] + h * 1.04, p[2]]); }
}
/** Links, one turned across the next. */
export function chain(f, a, b, col = C.iron, size = 0.11) {
  const d = [b[0] - a[0], b[1] - a[1], b[2] - a[2]], len = Math.hypot(...d), n = Math.max(1, Math.round(len / (size * 0.72)));
  const yaw = Math.atan2(d[0], d[2]), pitch = Math.acos(d[1] / (len || 1));
  for (let i = 0; i < n; i++) { const t = (i + 0.5) / n; f.in([a[0] + d[0] * t, a[1] + d[1] * t, a[2] + d[2] * t], [0, yaw, 0]).in([0, 0, 0], [pitch, 0, 0]).add('iron', torus(size * 0.36, size * 0.11, 7, 3), col, [0, 0, 0], [0, i % 2 ? H : 0, 0], [0.75, 1.35, 1]); }
}
export const goblet = (f, p, col = C.pewter) => f.add('iron', lathe([[0.055, 0], [0.012, 0.012], [0.012, 0.08], [0.045, 0.105], [0.052, 0.17], [0.044, 0.17], [0.038, 0.12]], 8), col, p);
export const plate = (f, p, r = 0.17, col = C.pewter) => f.add('iron', lathe([[r * 0.55, 0], [r, 0.022], [r, 0.03], [r * 0.6, 0.014]], 14), col, p);
export const jug = (f, p, col = C.pewter) => { f.add('iron', lathe([[0.07, 0], [0.105, 0.07], [0.095, 0.14], [0.05, 0.22], [0.062, 0.28], [0.05, 0.28]], 12), col, p); f.add('iron', tube([[0.05, 0.25, 0], [0.13, 0.22, 0], [0.13, 0.12, 0], [0.09, 0.08, 0]], 0.012, 5), col, p); };
export const bottle = (f, p, col, r = [0, 0, 0], s = 1) => { f.add('marble', lathe([[0.075, 0], [0.082, 0.02], [0.082, 0.24], [0.028, 0.34], [0.024, 0.44], [0.032, 0.45]], 10), col, p, r, s); };
export function skull(f, p, r = [0, 0, 0], s = 1) {
  const k = f.in(p, r, s);
  k.add('marble', ball(0.11, 2), C.bone, [0, 0.12, -0.015], [0, 0, 0], [0.92, 0.95, 1.08]); k.add('marble', box(0.12, 0.07, 0.09, 0.025), C.bone, [0, 0.055, 0.06]); k.add('marble', box(0.1, 0.028, 0.08, 0.01), C.bone, [0, 0.012, 0.05]);
  for (const x of [-0.04, 0.04]) k.add('stuff', ball(0.028, 1), 0x0c0a08, [x, 0.11, 0.088], [0, 0, 0], [1, 0.9, 0.6]); k.add('stuff', ball(0.012, 1), 0x1a1410, [0, 0.076, 0.102]);
}
export function bone(f, a, b, r = 0.028) { f.add('marble', tube([a, b], t => r * (1 + 0.55 * Math.pow(Math.abs(t - 0.5) * 2, 4)), 5, 5), C.bone); for (const e of [a, b]) f.add('marble', ball(r * 1.5, 1), C.bone, e); }
/** Leaves scattered over a ball of foliage, facing outwards. */
export function foliage(f, p, radius, n, col, size = 0.14, seed = 1, squash = [1, 1, 1]) {
  const r = rand(seed * 911 + 5);
  for (let i = 0; i < n; i++) {
    const y = 1 - 2 * (i + 0.5) / n, a = i * 2.39996, q = Math.sqrt(1 - y * y), k = radius * (0.82 + r() * 0.24), d = [Math.sin(a) * q, y, Math.cos(a) * q];
    f.add('leaf', leaf(size, size * 0.62), col[i % col.length], [p[0] + d[0] * k * squash[0], p[1] + d[1] * k * squash[1], p[2] + d[2] * k * squash[2]], [Math.asin(-d[1]) * 0.6 + (r() - 0.5) * 1.1 + 0.6, a + (r() - 0.5), (r() - 0.5) * 1.2], 1, { floor: undefined });
  }
}
export function roseBush(f, p, h, col, r) {
  for (let i = 0; i < 3; i++) { const a = r() * TAU, k = 0.06 + r() * 0.1; f.add('timber', tube([[p[0], p[1], p[2]], [p[0] + Math.sin(a) * k, p[1] + h * (0.55 + i * 0.2), p[2] + Math.cos(a) * k]], 0.012, 4), C.leaf3); }
  for (let i = 0; i < 9; i++) { const a = r() * TAU, y = h * (0.18 + r() * 0.75); f.add('leaf', leaf(0.13 + r() * 0.07, 0.09), [C.leaf, C.leaf2, C.leaf3][i % 3], [p[0] + Math.sin(a) * 0.05, p[1] + y, p[2] + Math.cos(a) * 0.05], [-0.25 - r() * 0.5, a, (r() - 0.5) * 0.8]); }
  f.add('stuff', bloom(0.11 + r() * 0.05), col, [p[0], p[1] + h, p[2]], [(r() - 0.5) * 0.7, r() * TAU, (r() - 0.5) * 0.7]);
  if (r() < 0.5) f.add('stuff', bloom(0.06), col, [p[0] + (r() - 0.5) * 0.3, p[1] + h * (0.55 + r() * 0.25), p[2] + (r() - 0.5) * 0.3], [(r() - 0.5) * 1.2, r() * TAU, (r() - 0.5) * 1.2]);
}
/** A square pedestal: foot, die with sunk panels, and a moulded cap. */
export function pedestal(f, w, h, col = C.stone, mat = 'rock') {
  f.add(mat, box(w * 1.18, h * 0.16, w * 1.18, 0.035), col, [0, h * 0.08, 0]); f.add(mat, box(w * 1.06, h * 0.07, w * 1.06, 0.025), col, [0, h * 0.19, 0]);
  f.add(mat, box(w * 0.9, h * 0.6, w * 0.9, 0.02), col, [0, h * 0.5, 0]);
  for (let i = 0; i < 4; i++) { const k = f.in([0, h * 0.5, 0], [0, i * H, 0]); for (const s of [-1, 1]) { k.add(mat, box(0.05, h * 0.44, 0.03), col, [s * w * 0.3, 0, w * 0.46]); k.add(mat, box(w * 0.65, 0.05, 0.03), col, [0, s * h * 0.22, w * 0.46]); } }
  f.add(mat, box(w * 1.02, h * 0.07, w * 1.02, 0.025), col, [0, h * 0.83, 0]); f.add(mat, box(w * 1.16, h * 0.13, w * 1.16, 0.035), col, [0, h * 0.935, 0]);
}
const rivets = (f, y, r, n, col = C.iron, s = 0.035) => { for (let i = 0; i < n; i++) { const t = i / n * TAU; f.add('iron', ball(s, 1), col, [Math.sin(t) * r, y, Math.cos(t) * r]); } };
/** A turned leg, its foot at y = 0. */
const leg = (f, p, h, r, col = [0.55, 0.45, 0.38], mat = 'wood') => f.add(mat, lathe([[r * 0.55, 0], [r * 0.8, h * 0.05], [r * 0.5, h * 0.1], [r * 0.62, h * 0.25], [r, h * 0.5], [r * 0.6, h * 0.66], [r * 0.82, h * 0.7], [r * 0.82, h]], 8), col, p);

// ---------------------------------------------------------------- furniture
const DARK = [0.5, 0.4, 0.34];
/** A high-backed carved chair, facing +z. */
export function chair(f, seat = C.red) {
  for (const x of [-0.25, 0.25]) { leg(f, [x, 0, 0.23], 0.45, 0.045); f.add('wood', box(0.07, 1.42, 0.075), DARK, [x, 0.71, -0.26]); f.add('wood', lathe([[0.02, 0], [0.05, 0.035], [0.03, 0.08], [0, 0.13]], 8), DARK, [x, 1.42, -0.26]); }
  f.add('wood', box(0.6, 0.08, 0.58, 0.02), DARK, [0, 0.47, 0]); f.add('cloth', box(0.5, 0.07, 0.47, 0.03), seat, [0, 0.53, 0.02]);
  for (const z of [-0.2, 0.2]) f.add('wood', box(0.52, 0.045, 0.045), DARK, [0, 0.17, z]); for (const x of [-0.25, 0.25]) f.add('wood', box(0.045, 0.045, 0.44), DARK, [x, 0.17, -0.02]);
  f.add('wood', archBand(0.19, 0.22, 0.07, 0.05, 0.012, 7), DARK, [0, 1.12, -0.26]); f.add('wood', box(0.5, 0.08, 0.05), DARK, [0, 0.72, -0.26]);
  f.add('wood', box(0.07, 0.6, 0.035), DARK, [0, 1.06, -0.26]); for (const x of [-0.11, 0.11]) f.add('wood', box(0.035, 0.42, 0.03), DARK, [x, 0.97, -0.26]);
  f.add('gold', ball(0.035, 1), C.brass, [0, 1.3, -0.23], [0, 0, 0], [1, 1, 0.5]);
}
/** A long cloth over a table top, hanging in folds. */
function tablecloth(f, hw, hd, top) {
  f.add('cloth', box(hw * 2 + 0.06, 0.025, hd * 2 + 0.06, 0.008), C.cream, [0, top, 0]);
  for (const s of [-1, 1]) {
    f.add('cloth', sheet((u, v) => { const z = -hd - 0.03 + u * (hd * 2 + 0.06), fold = Math.sin(u * hd * 14) * 0.035 + Math.sin(u * hd * 6.3 + 1) * 0.025; return [s * (hw + 0.03 + v * (0.05 + fold)), top - v * (0.52 + Math.sin(u * hd * 9) * 0.02), z]; }, Math.round(hd * 14), 4), C.cream);
    f.add('cloth', sheet((u, v) => { const x = -hw - 0.03 + u * (hw * 2 + 0.06), fold = Math.sin(u * hw * 14) * 0.035; return [x, top - v * 0.52, s * (hd + 0.03 + v * (0.05 + fold))]; }, Math.round(hw * 14), 4), C.cream);
  }
}
function fineTable(f, p, r) {
  const { hw, hd } = p, top = 1.03;
  for (const x of [-1, 1]) for (const z of [-1, -0.34, 0.34, 1]) leg(f, [x * (hw - 0.14), 0, z * (hd - 0.2)], 0.95, 0.09);
  f.add('wood', box(hw * 2, 0.1, hd * 2), DARK, [0, 0.95, 0]); tablecloth(f, hw, hd, top);
  f.add('cloth', box(hw * 0.7, 0.008, hd * 2 + 0.08), C.dred, [0, top + 0.016, 0]); for (const s of [-1, 1]) f.add('gold', box(0.03, 0.006, hd * 2 + 0.1), C.brass, [s * hw * 0.32, top + 0.022, 0]);
  for (let i = 0; i < 4; i++) {
    const z = -hd + 1 + i * (hd * 2 - 2) / 3;
    for (const s of [-1, 1]) { chair(f.in([s * (hw + 0.42), 0, z + (r() - 0.5) * 0.14], [0, -s * H + (r() - 0.5) * 0.25, 0])); plate(f, [s * (hw - 0.3), top + 0.02, z]); goblet(f, [s * (hw - 0.55), top + 0.02, z + 0.24], i % 2 ? C.pewter : C.brass); }
  }
  for (let i = 0; i < 3; i++) {
    const z = -hd + 1.65 + i * (hd * 2 - 3.3) / 2;
    if (i === 1) { f.add('iron', lathe([[0.12, 0], [0.028, 0.03], [0.022, 0.2], [0.04, 0.24]], 10), C.brass, [0, top + 0.02, z]); candle(f, [0, top + 0.26, z], 0.2, 0.03); for (const s of [-1, 1]) { f.add('iron', tube([[0, top + 0.16, z], [0, top + 0.17, z + s * 0.14], [0, top + 0.25, z + s * 0.17]], 0.012, 5), C.brass); candle(f, [0, top + 0.25, z + s * 0.17], 0.18, 0.028); } }
    else { jug(f, [(r() - 0.5) * 0.5, top + 0.02, z]); f.add('stuff', ball(0.13, 2), 0x8a5a28, [0.28, top + 0.09, z + 0.35], [0, r() * 3, 0], [1.25, 0.6, 0.9]); plate(f, [-0.22, top + 0.02, z - 0.35], 0.24); for (let k = 0; k < 5; k++) f.add('stuff', ball(0.055, 1), k % 2 ? 0x8a1e1c : 0x74822c, [-0.22 + Math.sin(k * 1.3) * 0.1, top + 0.09 + (k > 3 ? 0.07 : 0), z - 0.35 + Math.cos(k * 1.3) * 0.1]); }
  }
  candle(f, [0, top + 0.02, 0.62], 0.34, 0.045);
}
function plankTable(f, p, r) {
  const { hw, hd } = p; for (let i = 0; i < 4; i++) f.add('wood', box(hw * 2, 0.11, hd / 2 - 0.02), [0.7 - (i % 2) * 0.12, 0.6, 0.5], [0, 0.95, -hd * 0.75 + i * hd / 2]);
  for (const x of [-1, 1]) { for (const z of [-1, 1]) f.add('wood', box(0.12, 1.02, 0.12), DARK, [x * (hw - 0.25), 0.45, z * hd * 0.45], [-z * 0.22, 0, 0]); f.add('wood', box(0.1, 0.1, hd * 1.4), DARK, [x * (hw - 0.25), 0.4, 0]); }
  f.add('wood', box(hw * 1.6, 0.09, 0.09), DARK, [0, 0.4, 0]); jug(f, [-hw * 0.5, 1.01, 0.1]); plate(f, [0.2, 1.01, -0.1], 0.2); goblet(f, [0.6, 1.01, 0.2]); candle(f, [hw * 0.75, 1.01, -0.2], 0.16, 0.035);
  f.add('iron', box(0.38, 0.015, 0.12), C.steel, [-0.15, 1.02, 0.3], [0, 0.7, 0]); f.add('wood', box(0.18, 0.05, 0.06), DARK, [-0.36, 1.03, 0.47], [0, 0.7, 0]);
}
function armchair(f, w, col) {
  const h = w / 2;
  for (const x of [-h - 0.08, h + 0.08]) for (const z of [-0.45, 0.45]) leg(f, [x, 0, z], 0.28, 0.07, DARK);
  f.add('wood', box(w + 0.38, 0.12, 1.08, 0.03), DARK, [0, 0.32, 0]); f.add('cloth', box(w + 0.2, 0.18, 0.95, 0.07), col, [0, 0.46, 0.04]); f.add('wood', box(w + 0.3, 1.0, 0.08, 0.02), DARK, [0, 0.9, -0.48]);
  const seats = Math.max(1, Math.round(w / 1.05));
  for (let i = 0; i < seats; i++) {
    const x = -h + (i + 0.5) * w / seats, cw = w / seats - 0.04;
    f.add('cloth', box(cw, 0.17, 0.82, 0.08), col, [x, 0.6, 0.08]); f.add('cloth', box(cw, 0.72, 0.2, 0.09), col, [x, 1.02, -0.36], [-0.12, 0, 0]);
    for (const [a, b] of [[-0.22, 1.18], [0.22, 1.18], [0, 0.98]]) f.add('cloth', ball(0.028, 1), C.dred, [x + a * cw, b, -0.245]);
  }
  for (const s of [-1, 1]) {
    f.add('cloth', box(0.2, 0.36, 0.95, 0.08), col, [s * (h + 0.09), 0.66, 0.04]); f.add('cloth', lathe([[0.12, -0.45], [0.13, 0.45]], 12), col, [s * (h + 0.11), 0.86, 0.04], [H, 0, 0]);
    f.add('wood', torus(0.085, 0.035, 14, 6), DARK, [s * (h + 0.11), 0.86, 0.5]); f.add('wood', box(0.09, 0.62, 0.09), DARK, [s * (h + 0.14), 0.62, -0.46]); f.add('wood', lathe([[0.04, 0], [0.075, 0.05], [0.04, 0.1], [0, 0.16]], 8), DARK, [s * (h + 0.14), 1.44, -0.46]);
  }
  f.add('wood', tube([[-h - 0.14, 1.36, -0.47], [-h * 0.5, 1.42, -0.48], [0, 1.54, -0.48], [h * 0.5, 1.42, -0.48], [h + 0.14, 1.36, -0.47]], 0.055, 6), DARK); f.add('gold', ball(0.055, 1), C.brass, [0, 1.55, -0.43], [0, 0, 0], [1.4, 1, 0.5]);
}
function bookcase(f, p, r) {
  const d = p.hd, W = d * 2;
  f.add('wood', box(0.12, 3.8, W), [0.32, 0.26, 0.22], [0, 1.9, 0]);
  for (const s of [-1, 1]) {
    for (const z of [-d + 0.07, 0, d - 0.07]) { f.add('wood', box(0.42, 3.72, 0.13), DARK, [s * 0.27, 1.9, z]); f.add('wood', box(0.05, 3.1, 0.07), [0.75, 0.62, 0.5], [s * 0.49, 1.95, z]); f.add('gold', box(0.04, 0.09, 0.11), C.brass, [s * 0.5, 3.52, z]); }
    for (let q = 0; q < 5; q++) f.add('wood', box(0.42, 0.06, W - 0.1), DARK, [s * 0.27, 0.32 + q * 0.82, 0]);
    for (let q = 0; q < 4; q++) {
      let z = -d + 0.18; const y = 0.35 + q * 0.82;
      while (z < d - 0.24) {
        if (Math.abs(z) < 0.12) { z = 0.12; continue; }
        const t = 0.05 + r() * 0.09, h = 0.4 + r() * 0.26, col = [0x5a1a1c, 0x1e3454, 0x2c4430, 0x6a4a26, 0x3a2440, 0x2a2420][r() * 6 | 0];
        if (r() < 0.05) { for (let i = 0; i < 3; i++) f.add('cloth', box(0.26, 0.06, 0.3 - i * 0.03), [0x5a1a1c, 0x1e3454, 0x6a4a26][i], [s * 0.3, y + 0.04 + i * 0.065, z + 0.17], [0, (r() - 0.5) * 0.3, 0]); z += 0.36; continue; }
        const lean = r() < 0.07 ? 0.3 : 0; f.add('cloth', box(0.27, h, t * 0.92, 0), col, [s * 0.3, y + h / 2, z + t / 2 + (lean ? 0.07 : 0)], [lean, 0, 0]);
        if (!lean) for (const k of [0.16, 0.82]) f.add('gold', box(0.012, 0.022, t * 0.9, 0), C.brass, [s * 0.438, y + h * k, z + t / 2]);
        z += t + (lean ? 0.16 : 0.004);
      }
    }
    for (const [y, o, t] of [[3.74, 0.5, 0.12], [3.86, 0.58, 0.12], [3.98, 0.52, 0.1]]) f.add('wood', box(o, t, W + o * 0.3), DARK, [s * o / 2, y, 0]);
    f.add('wood', box(0.52, 0.22, W + 0.08), DARK, [s * 0.26, 0.11, 0]);
  }
}
function desk(f) {
  for (const s of [-1, 1]) { for (const z of [-0.52, 0.52]) leg(f, [s * 1.3, 0, z], 0.9, 0.08, DARK); f.add('wood', box(0.72, 0.62, 1.12), DARK, [s * 0.92, 0.6, 0]); for (let i = 0; i < 3; i++) { f.add('wood', box(0.62, 0.17, 0.04), [0.7, 0.56, 0.44], [s * 0.92, 0.4 + i * 0.2, 0.57]); f.add('gold', ball(0.028, 1), C.brass, [s * 0.92, 0.4 + i * 0.2, 0.61]); } }
  f.add('wood', box(2.9, 0.1, 1.36, 0.03), DARK, [0, 0.95, 0]); f.add('cloth', box(2.1, 0.015, 0.9), C.green, [0, 1.006, 0.04]);
  for (let i = 0; i < 4; i++) f.add('marble', box(0.34, 0.006, 0.46, 0), C.cream, [-0.3 + i * 0.05, 1.018 + i * 0.008, 0.12 - i * 0.03], [0, 0.15 * i - 0.1, 0]);
  f.add('iron', lathe([[0.065, 0], [0.07, 0.05], [0.035, 0.09], [0.022, 0.11]], 10), C.black, [0.2, 1.01, 0.3]); f.add('marble', leaf(0.42, 0.09, 0.2), C.white, [0.2, 1.11, 0.3], [-1.1, 0.5, 0]);
  [[0x5a1a1c, 0], [0x1e3454, 0.09], [0x6a4a26, 0.18]].forEach(([c, y], i) => { f.add('cloth', box(0.44 - i * 0.05, 0.085, 0.58 - i * 0.06), c, [0.8, 1.055 + y, -0.14], [0, 0.3 + i * 0.17, 0]); });
  f.add('iron', lathe([[0.12, 0], [0.025, 0.035], [0.02, 0.22], [0.05, 0.25]], 10), C.brass, [-1, 1.01, -0.3]); candle(f, [-1, 1.26, -0.3], 0.24, 0.032);
}
function sideboard(f, r) {
  for (const x of [-1.62, 1.62]) for (const z of [-0.36, 0.36]) leg(f, [x, 0, z], 0.2, 0.09, DARK);
  f.add('wood', box(3.4, 0.9, 0.86), DARK, [0, 0.66, 0]); for (const x of [-1.7, -0.57, 0.57, 1.7]) f.add('wood', box(0.1, 0.94, 0.94), DARK, [x, 0.66, 0]);
  for (const s of [-1, 0, 1]) { const x = s * 1.135; f.add('wood', box(0.94, 0.68, 0.05), [0.68, 0.53, 0.42], [x, 0.62, 0.44]); f.add('wood', archBand(0.27, 0.2, 0.06, 0.03, 0.01, 6), DARK, [x, 0.66, 0.475]); for (const q of [-1, 1]) f.add('wood', box(0.05, 0.36, 0.03), DARK, [x + q * 0.3, 0.48, 0.475]); f.add('wood', box(0.66, 0.05, 0.03), DARK, [x, 0.3, 0.475]); f.add('gold', torus(0.045, 0.01, 10, 5), C.brass, [x + 0.3, 0.62, 0.49]); }
  f.add('marble', box(3.62, 0.09, 1.08, 0.025), 0x9a948a, [0, 1.16, 0]);
  for (const x of [-1.25, -0.8, 0.95]) f.add('iron', lathe([[0.1, 0], [0.23, 0.03], [0.235, 0.04], [0.1, 0.025]], 14), C.pewter, [x, 1.46, -0.3], [H - 0.15, 0, 0]);
  jug(f, [-0.5, 1.21, 0.12]); goblet(f, [0.55, 1.21, 0.1]); goblet(f, [0.75, 1.21, -0.05]);
  f.add('marble', lathe([[0.11, 0], [0.19, 0.12], [0.2, 0.22], [0.09, 0.36], [0.12, 0.44], [0.1, 0.44]], 14), 0x2c4668, [0.1, 1.21, 0]);
  for (let i = 0; i < 7; i++) roseBush(f, [0.1 + Math.sin(i * 2.3) * 0.06, 1.55, Math.cos(i * 2.3) * 0.06], 0.2 + r() * 0.24, FLOWERS[0][i % 3], r);
  candle(f, [1.35, 1.21, 0.1], 0.3, 0.04);
}
function harpsichord(f) {
  const out = [[-0.72, -1.6], [0.72, -1.6], [0.72, -0.5], [0.34, 0.5], [0.14, 1.2], [0.02, 1.6], [-0.72, 1.6]];
  f.add('wood', slab(out, 0.4, 0.04), [0.62, 0.3, 0.2], [0, 1.0, 0], [H, 0, 0]); f.add('gold', slab(out.map(([x, z]) => [x * 1.03, z * 1.02]), 0.035, 0.01), C.brass, [0, 1.215, 0], [H, 0, 0]);
  f.add('wood', slab(out.map(([x, z]) => [x * 0.96, z * 0.98]), 0.04, 0.012), [0.5, 0.24, 0.16], [0, 1.25, 0], [H, 0, 0]);
  f.add('wood', box(0.04, 0.4, 0.8, 0.008), DARK, [-0.36, 1.46, -0.5], [0, 0, -0.28]); for (const z of [-0.68, -0.32]) f.add('marble', box(0.006, 0.34, 0.32, 0), C.cream, [-0.39, 1.47, z], [0, 0, -0.28]); candle(f, [-0.2, 1.27, 0.35], 0.2, 0.028);
  f.add('wood', box(0.34, 0.07, 2.3), DARK, [-0.82, 0.96, -0.3]);
  for (let i = 0; i < 28; i++) f.add('marble', box(0.26, 0.035, 0.072, 0.006), 0xe8e2cc, [-0.86, 1.02, -1.4 + i * 0.078]);
  for (let i = 0; i < 27; i++) if (![2, 6].includes(i % 7)) f.add('marble', box(0.16, 0.04, 0.038, 0.004), 0x141012, [-0.81, 1.05, -1.361 + i * 0.078]);
  for (const [x, z] of [[-0.6, -1.45], [0.6, -1.45], [-0.6, 0.6], [-0.3, 1.4]]) leg(f, [x, 0, z], 0.8, 0.09, C.brass, 'gold');
  const s = f.in([-1.6, 0, 0]); for (const x of [-0.25, 0.25]) for (const z of [-0.55, 0.55]) leg(s, [x, 0, z], 0.45, 0.05, DARK); s.add('wood', box(0.62, 0.08, 1.3), DARK, [0, 0.47, 0]); s.add('cloth', box(0.56, 0.09, 1.22, 0.04), C.blue, [0, 0.54, 0]);
}
function harp(f) {
  f.add('gold', box(0.62, 0.12, 1.45, 0.04), C.brass, [0, 0.06, 0]); f.add('gold', box(0.5, 0.1, 1.3, 0.03), C.gold, [0, 0.17, 0]);
  f.add('gold', lathe([[0.13, 0], [0.085, 0.1], [0.07, 0.3], [0.09, 0.34], [0.065, 0.4], [0.062, 2.45], [0.09, 2.5], [0.07, 2.58], [0.12, 2.7], [0.1, 2.76], [0, 2.86]], 16, { flute: [10, 0.14] }), C.gold, [0, 0.22, 0.62]);
  f.add('gold', tube([[0, 2.72, 0.62], [0, 2.96, 0.3], [0, 2.7, -0.05], [0, 2.56, -0.4], [0, 2.82, -0.66]], t => 0.075 - t * 0.02, 8), C.gold); f.add('gold', torus(0.09, 0.028, 14, 6), C.brass, [0, 2.86, -0.62], [0, H, 0]);
  f.add('wood', tube([[0, 0.3, 0.16], [0, 2.76, -0.66]], t => 0.17 - t * 0.11, 8), [0.95, 0.66, 0.4]); f.add('gold', tube([[0, 0.34, 0.34], [0, 2.72, -0.56]], 0.022, 5), C.brass);
  for (let i = 0; i < 16; i++) { const k = (i + 0.5) / 16, z = 0.5 - k * 0.95; f.add('marble', tube([[0, 0.45 + (0.5 - z) * 1.02, z - 0.1], [0, 2.74 + Math.sin(k * 3.6) * 0.14 - k * 0.14, z]], 0.0045, 3), C.cream); }
}
function throne(f) {
  f.add('slab', box(4.2, 0.22, 3.4, 0.05), [0.5, 0.48, 0.52], [0, 0.11, 0]); f.add('slab', box(3.5, 0.22, 2.8, 0.05), [0.45, 0.43, 0.48], [0, 0.33, -0.1]); f.add('cloth', box(1.7, 0.03, 1.5), C.dred, [0, 0.45, 0.45]); f.add('cloth', box(1.7, 0.2, 0.03), C.dred, [0, 0.33, 1.32]);
  const k = 0x1d1b22, k2 = 0x2b2833, t = f.in([0, 0.44, -0.2]);
  t.add('iron', box(1.7, 0.66, 1.45, 0.06), k, [0, 0.36, 0]); for (const s of [-1, 0, 1]) t.add('iron', archBand(0.17, 0.3, 0.08, 0.08, 0.02, 7), k2, [s * 0.5, 0.18, 0.74]);
  t.add('cloth', box(1.34, 0.16, 1.2, 0.07), C.red, [0, 0.77, 0.1]);
  // the back: a tall pointed panel between two needle-crowned posts
  const back = [[-0.8, 0], [0.8, 0], ...pointed(0.8, 1.25, 8).reverse().map(([x, y]) => [x, y + 2.75])];
  t.add('iron', slab(back, 0.3, 0.05), k, [0, 0.7, -0.78]); t.add('cloth', slab([[-0.5, 0], [0.5, 0], ...pointed(0.5, 0.8, 7).reverse().map(([x, y]) => [x, y + 1.9])], 0.08, 0.035), C.red, [0, 0.95, -0.6]);
  t.add('iron', archBand(0.52, 0.86, 0.11, 0.14, 0.03, 9), k2, [0, 2.87, -0.62]); for (const s of [-1, 1]) t.add('iron', box(0.11, 1.95, 0.14), k2, [s * 0.57, 1.9, -0.62]);
  for (const s of [-1, 1]) {
    for (const [x, h, r] of [[0.93, 3.9, 0.15], [0.62, 3.6, 0.07]]) { t.add('iron', box(r * 1.7, h, r * 1.7, 0.03), k, [s * x, h / 2 + 0.3, -0.82]); t.add('iron', lathe([[r * 1.5, 0], [r * 1.5, 0.1], [r * 0.9, 0.16], [r * 0.55, 0.6], [r * 0.8, 0.68], [0, 1.6 * (r / 0.15) + 0.4]], 4, { crease: 20 }), k2, [s * x, h + 0.3, -0.82], [0, H / 2, 0]); for (let i = 0; i < 3; i++) t.add('iron', box(r * 2.4, 0.09, r * 2.4, 0.02), k2, [s * x, h * (0.36 + i * 0.28), -0.82]); }
    t.add('iron', box(0.3, 0.14, 1.45, 0.05), k2, [s * 0.93, 1.34, 0.02]); t.add('iron', box(0.16, 0.6, 0.16), k, [s * 0.93, 0.98, 0.62]); t.add('iron', ball(0.16, 2), k2, [s * 0.93, 1.44, 0.74]); skull(t, [s * 0.93, 1.45, 0.78], [0.1, 0, 0], 1.2);
    for (let i = 0; i < 4; i++) { const y = 3.0 + i * 0.32, x = 0.82 - i * 0.2; t.add('iron', lathe([[0.075, 0], [0, 0.5 - i * 0.05]], 4), k2, [s * x, y + 0.6, -0.78], [0, 0, -s * (0.6 - i * 0.1)]); }
  }
  t.add('iron', lathe([[0.12, 0], [0.07, 0.2], [0.14, 0.34], [0, 1.25]], 4, { crease: 20 }), k2, [0, 4.68, -0.78]); t.add('gold', torus(0.24, 0.045, 24, 8), C.gold, [0, 3.62, -0.6]); t.add('gold', ball(0.13, 0), 0x8a1420, [0, 3.62, -0.6], [0, 0, 0], [1, 1.5, 0.6]);
  for (let i = 0; i < 8; i++) t.add('gold', lathe([[0.035, 0], [0, 0.17]], 4), C.brass, [Math.sin(i * TAU / 8) * 0.31, 3.62 + Math.cos(i * TAU / 8) * 0.31, -0.6], [0, 0, -i * TAU / 8]);
}

// ---------------------------------------------------------------- lights
function chandelier(f, p) {
  const h = p.h, k = 0x262228, ring = (r, y, t, tall) => f.add('iron', lathe([[r - t, y - tall], [r + t, y - tall], [r + t, y + tall], [r - t, y + tall], [r - t, y - tall]], 40, { cap: false }), k);
  ring(1.74, h - 0.02, 0.045, 0.085); ring(1.58, h - 0.05, 0.02, 0.02); ring(0.92, h + 0.68, 0.035, 0.06);
  for (let i = 0; i < 36; i++) { const g = i * TAU / 36; f.add('iron', box(0.05, 0.05, 0.03), C.iron, [Math.sin(g) * 1.79, h - 0.02, Math.cos(g) * 1.79], [0, g, 0]); }
  chain(f, [0, h + 2.35, 0], [0, h + 3.7, 0], k, 0.17); f.add('iron', torus(0.13, 0.035, 14, 6), k, [0, h + 2.28, 0]);
  f.add('iron', lathe([[0.04, 0], [0.16, 0.12], [0.06, 0.24], [0.05, 0.5], [0.11, 0.56], [0.04, 0.62]], 10), k, [0, h + 1.6, 0]);
  for (let i = 0; i < 9; i++) {
    const g = i * TAU / 9, s = Math.sin(g), c = Math.cos(g);
    f.add('iron', lathe([[0.11, -0.02], [0.13, 0.04], [0.09, 0.05]], 10), k, [s * 1.7, h + 0.06, c * 1.7]); candle(f, [s * 1.7, h + 0.1, c * 1.7], 0.36, 0.055);
    f.add('iron', lathe([[0.045, 0], [0, -0.3]].reverse(), 6), k, [s * 1.74, h - 0.08, c * 1.74]);
    if (i % 3 === 0) chain(f, [s * 1.72, h + 0.08, c * 1.72], [s * 0.1, h + 2.2, c * 0.1], k, 0.14);
    f.add('iron', tube([[s * 1.7, h - 0.02, c * 1.7], [s * 1.0, h - 0.24, c * 1.0], [s * 0.45, h + 0.02, c * 0.45], [0, h - 0.06, 0]], 0.028, 5), k);
  }
  for (let i = 0; i < 5; i++) { const g = i * TAU / 5 + 0.3, s = Math.sin(g), c = Math.cos(g); f.add('iron', lathe([[0.08, -0.02], [0.1, 0.03], [0.07, 0.04]], 8), k, [s * 0.92, h + 0.74, c * 0.92]); candle(f, [s * 0.92, h + 0.77, c * 0.92], 0.28, 0.045); f.add('iron', tube([[s * 0.92, h + 0.68, c * 0.92], [s * 0.5, h + 0.55, c * 0.5], [0, h + 0.8, 0]], 0.02, 5), k); }
  f.add('iron', tube([[0, h - 0.06, 0], [0, h + 1.65, 0]], 0.035, 6), k);
  // the hanging lozenge the painting shows under the ring
  f.add('iron', slab([[0, -0.5], [0.26, -0.05], [0, 0.4], [-0.26, -0.05]], 0.08, 0.025), k, [0, h - 0.34, 0]); f.add('gold', slab([[0, -0.28], [0.13, -0.04], [0, 0.2], [-0.13, -0.04]], 0.11, 0.02), C.brass, [0, h - 0.34, 0]);
}
function candelabra(f) {
  const k = 0x2a262c;
  for (let i = 0; i < 3; i++) { const g = i * TAU / 3, s = Math.sin(g), c = Math.cos(g); f.add('iron', tube([[s * 0.06, 0.36, c * 0.06], [s * 0.18, 0.2, c * 0.18], [s * 0.32, 0.04, c * 0.32], [s * 0.4, 0.1, c * 0.4]], 0.028, 5), k); f.add('iron', torus(0.06, 0.012, 10, 4), k, [s * 0.19, 0.27, c * 0.19], [0, g + H, 0]); }
  f.add('iron', lathe([[0.07, 0], [0.035, 0.1], [0.03, 0.55], [0.07, 0.6], [0.03, 0.68], [0.028, 1.28], [0.055, 1.33], [0.03, 1.4], [0.05, 1.46]], 8), k, [0, 0.3, 0]);
  for (let i = 0; i < 4; i++) { const g = i * H, s = Math.sin(g), c = Math.cos(g); f.add('iron', tube([[0, 1.42, 0], [s * 0.22, 1.4, c * 0.22], [s * 0.38, 1.52, c * 0.38], [s * 0.4, 1.64, c * 0.4]], 0.018, 5), k); f.add('iron', lathe([[0.07, 0], [0.08, 0.025], [0.05, 0.03]], 8), k, [s * 0.4, 1.63, c * 0.4]); candle(f, [s * 0.4, 1.65, c * 0.4], 0.32, 0.038); }
  f.add('iron', lathe([[0.07, 0], [0.08, 0.025], [0.05, 0.03]], 8), k, [0, 1.76, 0]); candle(f, [0, 1.78, 0], 0.36, 0.042);
}
function lantern(f) {
  const k = 0x232126;
  f.add('rock', lathe([[0.3, 0], [0.3, 0.1], [0.22, 0.16]], 8, { crease: 20 }), C.dstone);
  f.add('iron', lathe([[0.17, 0.12], [0.11, 0.2], [0.085, 0.5], [0.11, 0.55], [0.055, 0.66], [0.045, 2.2], [0.075, 2.25], [0.04, 2.34], [0.07, 2.42]], 10, { flute: [8, 0.12] }), k);
  f.add('iron', box(0.62, 0.035, 0.035), k, [0, 2.2, 0]); for (const s of [-1, 1]) { f.add('iron', torus(0.075, 0.012, 12, 4, Math.PI * 1.6), k, [s * 0.18, 2.12, 0]); f.add('iron', ball(0.03, 1), k, [s * 0.32, 2.2, 0]); }
  f.add('iron', box(0.3, 0.05, 0.3, 0.01), k, [0, 2.44, 0]);
  for (const x of [-1, 1]) for (const z of [-1, 1]) f.add('iron', tube([[x * 0.12, 2.46, z * 0.12], [x * 0.18, 2.94, z * 0.18]], 0.014, 4), k);
  f.add('glow', lathe([[0.075, 0], [0.11, 0.38]], 4, { crease: 20 }), 0xc8802c, [0, 2.5, 0], [0, H / 2, 0]); fire(f, [0, 2.6, 0], 0.075, 0.24);
  f.add('iron', box(0.42, 0.05, 0.42, 0.012), k, [0, 2.96, 0]); f.add('iron', lathe([[0.34, 0], [0.1, 0.2], [0.05, 0.24]], 4, { crease: 20 }), k, [0, 2.98, 0], [0, H / 2, 0]); f.add('iron', lathe([[0.02, 0], [0.055, 0.06], [0.015, 0.1], [0, 0.2]], 8), k, [0, 3.21, 0]);
}

// ---------------------------------------------------------------- stonework and statuary
function hearth(f) {
  const s = C.pale, d = C.dstone;
  f.add('slab', box(4.7, 0.16, 1.1, 0.04), [0.45, 0.42, 0.4], [0, 0.08, 0.9]);
  for (const k of [-1, 1]) {
    f.add('slab', box(0.85, 2.55, 1.5, 0.05), [0.75, 0.72, 0.66], [k * 1.75, 1.28, 0]);
    f.add('rock', lathe([[0.2, 0], [0.2, 0.18], [0.13, 0.28], [0.12, 1.9], [0.17, 2.02], [0.15, 2.1], [0.24, 2.3]], 12), s, [k * 1.55, 0.14, 0.82]);
    f.add('rock', box(0.55, 0.16, 0.55), s, [k * 1.55, 2.52, 0.82]);
    f.add('rock', slab([[0, 0], [0.34, 0], [0.34, -0.14], [0.2, -0.22], [0.14, -0.42], [0, -0.5]], 0.24, 0.03), s, [k * 1.75, 3.1, 0.78], [0, -H, 0]);
  }
  // a flat pointed arch over the fire
  const under = pointed(1.33, 1.45, 10).map(([x, y]) => [x, y * 0.62 + 1.4]);
  f.add('slab', slab([[-2.18, 2.85], [-2.18, 1.4], ...under, [2.18, 1.4], [2.18, 2.85]].map(p => p), 0.3, 0.04), [0.72, 0.69, 0.63], [0, 0, 0.66]);
  f.add('rock', archBand(1.33, 0.9, 0.14, 0.12, 0.03, 10), s, [0, 1.4, 0.82]);
  f.add('stuff', box(2.7, 2.2, 0.4), 0x0e0a08, [0, 1.15, -0.25]); for (const k of [-1, 1]) f.add('stuff', box(0.2, 2.2, 1.1), 0x1a120c, [k * 1.36, 1.15, 0.15]);
  f.add('rock', box(4.6, 0.14, 1.85, 0.04), s, [0, 3.02, 0.1]); f.add('rock', box(5.0, 0.2, 2.05, 0.06), s, [0, 3.2, 0.1]); f.add('rock', box(4.75, 0.09, 1.9, 0.03), d, [0, 3.35, 0.08]);
  f.add('slab', slab([[-1.95, 0], [1.95, 0], [1.2, 5.6], [-1.2, 5.6]], 1.5, 0.08), [0.66, 0.63, 0.58], [0, 3.36, -0.1]); f.add('rock', box(2.7, 0.18, 1.75, 0.05), s, [0, 6.4, -0.1]);
  // arms carved on the breast
  const arms = [[-0.55, 0.62], [0.55, 0.62], [0.55, 0], [0, -0.68], [-0.55, 0]];
  f.add('rock', slab(arms.map(([x, y]) => [x * 1.16, y * 1.13]), 0.14, 0.035), s, [0, 4.65, 0.66], [-0.11, 0, 0]); f.add('cloth', slab(arms, 0.18, 0.03), C.dred, [0, 4.65, 0.68], [-0.11, 0, 0]);
  f.add('gold', slab([[-0.55, -0.08], [0, 0.24], [0.55, -0.08], [0.55, -0.26], [0, 0.04], [-0.55, -0.26]], 0.2, 0.02), C.brass, [0, 4.65, 0.7], [-0.11, 0, 0]);
  // irons, logs and fire
  for (const k of [-1, 1]) { f.add('iron', box(0.07, 0.62, 0.07), C.iron, [k * 0.75, 0.45, 0.82]); f.add('iron', ball(0.085, 2), C.brass, [k * 0.75, 0.82, 0.82]); f.add('iron', box(0.07, 0.07, 0.7), C.iron, [k * 0.75, 0.24, 0.5]); }
  for (let i = 0; i < 4; i++) f.add('iron', box(1.7, 0.045, 0.045), C.iron, [0, 0.3, 0.25 + i * 0.16]);
  for (const [x, y, z, a] of [[-0.2, 0.42, 0.55, 0.16], [0.18, 0.42, 0.3, -0.22], [0, 0.6, 0.42, 0.05]]) { f.add('timber', tube([[x - 0.7, y, z - a], [x + 0.7, y + 0.04, z + a]], 0.11, 8), 0x3a2414); f.add('glow', tube([[x - 0.3, y - 0.085, z - a * 0.4], [x + 0.3, y - 0.07, z + a * 0.4]], 0.04, 5), 0xc83c0c); }
  for (const [x, z, r, h] of [[0, 0.42, 0.24, 0.85], [-0.38, 0.5, 0.16, 0.55], [0.36, 0.36, 0.18, 0.66], [0.12, 0.56, 0.1, 0.36]]) fire(f, [x, 0.45, z], r, h);
}
/** A clustered column of the great hall. */
function pillar(f, p) {
  const h = p.h || (Math.abs(p.x) > 10 ? 15 : 11), tint = [0.74, 0.7, 0.63], band = [0.62, 0.58, 0.52];
  f.add('slab', box(2.35, 0.34, 2.35, 0.06), band, [0, 0.17, 0]); f.add('slab', box(2.06, 0.26, 2.06, 0.05), tint, [0, 0.47, 0]);
  const shaft = (x, z, r) => { f.add('slab', lathe([[r * 1.55, 0.6], [r * 1.6, 0.72], [r * 1.3, 0.8], [r * 1.14, 0.9], [r * 1.34, 1.0], [r, 1.12], [r * 0.95, h - 1.5], [r * 1.16, h - 1.42], [r * 0.98, h - 1.34], [r * 1.05, h - 1.12], [r * 1.55, h - 0.66], [r * 1.62, h - 0.56]], 16), tint, [x, 0, z]); };
  shaft(0, 0, 0.56); for (let i = 0; i < 4; i++) { const g = i * H + H / 2; shaft(Math.sin(g) * 0.66, Math.cos(g) * 0.66, 0.24); }
  for (const y of [1.35, h * 0.52]) { f.add('rock', torus(0.6, 0.09, 24, 6), C.dstone, [0, y, 0], [H, 0, 0]); for (let i = 0; i < 4; i++) { const g = i * H + H / 2; f.add('rock', torus(0.27, 0.06, 16, 6), C.dstone, [Math.sin(g) * 0.66, y, Math.cos(g) * 0.66], [H, 0, 0]); } }
  // carved leaves round the capital
  for (let i = 0; i < 16; i++) { const g = i * TAU / 16, big = i % 2 === 0, R = 0.86 + (big ? 0.12 : 0); f.add('rock', leaf(big ? 0.62 : 0.44, 0.3, 0.45), C.pale, [Math.sin(g) * 0.72 * (big ? 1.1 : 1), h - 1.2, Math.cos(g) * 0.72 * (big ? 1.1 : 1)], [-1.22, g, 0]); f.add('rock', ball(0.07, 1), C.pale, [Math.sin(g) * R, h - 0.62 - (big ? 0 : 0.18), Math.cos(g) * R]); }
  f.add('slab', box(2.2, 0.22, 2.2, 0.05), band, [0, h - 0.46, 0]); f.add('slab', box(2.52, 0.3, 2.52, 0.08), tint, [0, h - 0.19, 0]);
}
/** The pillars of the cellars: stone under Hollowmoor, great riveted pipes in the Undercroft. */
function column(f, p, r, under) {
  const k = p.big ? 2.2 : 1, h = p.big ? 18 : 9;
  if (!under) {
    f.add('slab', box(1.8 * k, 0.4, 1.8 * k, 0.07), [0.6, 0.56, 0.5], [0, 0.2, 0]);
    f.add('slab', lathe([[0.86 * k, 0.38], [0.9 * k, 0.56], [0.72 * k, 0.72], [0.66 * k, 0.86], [0.62 * k, h - 0.9], [0.74 * k, h - 0.82], [0.66 * k, h - 0.7], [0.95 * k, h - 0.24], [0.95 * k, h - 0.2]], 18), [0.7, 0.66, 0.6]);
    f.add('slab', box(2 * k, 0.24, 2 * k, 0.06), [0.6, 0.56, 0.5], [0, h - 0.12, 0]); return;
  }
  const R = 0.6 * k, rust = 0x4a3024, dark = 0x2a2220;
  f.add('iron', lathe([[R * 1.5, 0], [R * 1.52, 0.16], [R * 1.3, 0.22], [R * 1.28, 0.42], [R * 1.06, 0.5]], 24), dark); rivets(f, 0.19, R * 1.44, 12, rust, 0.055 * k);
  f.add('iron', lathe([[R, 0.4], [R, h]], 24, { cap: false }), rust);
  for (const y of [h * 0.3, h * 0.62, h - 0.22]) { for (const dy of [-0.13, 0.13]) { f.add('iron', lathe([[R, -0.11], [R * 1.24, -0.1], [R * 1.24, 0.1], [R, 0.11]], 24, { cap: false }), dark, [0, y + dy, 0]); rivets(f, y + dy, R * 1.25, 14, rust, 0.045 * k); } }
  for (const g of [0.4, 3.5]) f.add('iron', box(0.1 * k, h - 0.9, 0.04), dark, [Math.sin(g) * R, h / 2, Math.cos(g) * R], [0, g, 0]);
  // rust runs and slime round the foot
  for (let i = 0; i < 14; i++) { const g = r() * TAU, y = [h * 0.3, h * 0.62][r() * 2 | 0] - 0.3, l = 0.3 + r() * 1.1; f.add('stuff', box(0.05 + r() * 0.09, l, 0.012, 0), r() < 0.7 ? 0x5c2e14 : 0x39461a, [Math.sin(g) * (R + 0.004), y - l / 2, Math.cos(g) * (R + 0.004)], [0, g, 0]); }
  f.add('leaf', torus(R * 1.46, 0.06, 28, 6), C.moss, [0, 0.14, 0], [H, 0, 0]); for (let i = 0; i < 18; i++) { const g = r() * TAU; f.add('leaf', ball(0.07 + r() * 0.09, 1), C.moss, [Math.sin(g) * R * (1.35 + r() * 0.25), 0.04 + r() * 0.24, Math.cos(g) * R * (1.35 + r() * 0.25)], [0, g, 0], [1, 0.5, 1]); }
  if (r() < 0.6) { const g = r() * TAU, s = f.in([0, h * 0.62 + 0.4, 0], [0, g, 0]); s.add('iron', tube([[0, 0, R], [0, 0, R + 0.34]], 0.17, 10), dark); s.add('iron', torus(0.2, 0.05, 16, 6), rust, [0, 0, R + 0.34]); chain(s, [0, -0.15, R + 0.28], [0, -1.7, R + 0.16], C.iron, 0.14); }
}
/** A robed figure, standing with its feet at y = 0. */
function figure(f, mat, col, variant, weep) {
  const drape = [[0.5, 0], [0.47, 0.12], [0.37, 0.55], [0.3, 0.95], [0.245, 1.18], [0.27, 1.32], [0.31, 1.52], [0.3, 1.64], [0.16, 1.73], [0.09, 1.8], [0.085, 1.9]];
  f.add(mat, lathe(drape, 40, { flute: [13, 0.11], fold: [0, 1.5] }), col, [0, 0, 0], [0, 0, 0], [1, 1, 0.82]);
  f.add(mat, ball(0.145, 2), col, [0, 2.0, weep ? 0.06 : 0], [weep ? 0.35 : 0.05, 0, 0], [0.9, 1.08, 0.95]); f.add(mat, ball(0.035, 1), col, [0, 1.98, weep ? 0.2 : 0.14], [0, 0, 0], [0.8, 1.3, 1]);
  for (const s of [-1, 1]) f.add(mat, box(0.035, 0.016, 0.02), col, [s * 0.048, 2.03, weep ? 0.19 : 0.132]);
  f.add(mat, torus(0.245, 0.028, 28, 5), col, [0, 1.18, 0], [H, 0, 0], [1, 0.82, 1]); f.add(mat, box(0.07, 0.62, 0.025), col, [0.07, 0.86, 0.27], [-0.14, 0, 0.04]); f.add(mat, box(0.06, 0.5, 0.025), col, [-0.03, 0.92, 0.265], [-0.12, 0, -0.05]);
  // hood or veil
  const hood = [[0.3, -0.34], [0.22, -0.12], [0.185, 0.02], [0.165, 0.12], [0.09, 0.19], [0, 0.21]];
  f.add(mat, lathe(hood, 18, { arc: Math.PI * 1.34, cap: false, flute: [9, 0.07] }), col, [0, 2.0, -0.015], [0, H * 0.66, 0]);
  f.add(mat, lathe(hood.map(([a, b]) => [a * 0.93, b * 0.95]).reverse(), 18, { arc: Math.PI * 1.34, cap: false, flute: [9, 0.07] }), col, [0, 2.0, -0.015], [0, H * 0.66, 0]); // its lining
  const arm = (s, elbow, hand) => { f.add(mat, tube([[s * 0.27, 1.6, 0], elbow, hand], t => 0.105 - t * 0.055, 10), col); f.add(mat, ball(0.055, 1), col, hand); };
  if (weep) {
    for (const s of [-1, 1]) arm(s, [s * 0.3, 1.45, 0.28], [s * 0.05, 1.92, 0.24]);
    for (const s of [-1, 1]) { const w = f.in([s * 0.22, 1.55, -0.24], [0, s * 0.45, 0]); w.add(mat, slab([[0, -0.1], [s * 0.28, 0.45], [s * 0.62, 0.8], [s * 0.86, 0.72], [s * 0.82, 0.3], [s * 0.66, -0.35], [s * 0.45, -1.0], [s * 0.3, -1.5], [s * 0.2, -0.9]], 0.07, 0.02), col); for (let i = 0; i < 7; i++) w.add(mat, leaf(0.75 - i * 0.05, 0.16, 0.06), col, [s * (0.78 - i * 0.085), 0.55 - i * 0.14, 0.05], [H + 0.02, 0, s * (0.1 + i * 0.05)]); }
    return;
  }
  if (variant) { arm(1, [0.46, 1.5, 0.14], [0.52, 1.95, 0.24]); arm(-1, [-0.42, 1.3, 0.16], [-0.14, 1.22, 0.36]); f.add(mat, lathe([[0.05, 0], [0.12, 0.08], [0.15, 0.2], [0.12, 0.2], [0.04, 0.12]], 12), col, [0.54, 1.98, 0.25]); f.add(mat, slab([[-0.13, -0.16], [0.13, -0.16], [0.15, 0.16], [-0.15, 0.16]], 0.07, 0.015), col, [-0.1, 1.24, 0.38], [-0.35, 0.2, 0]); }
  else { for (const s of [-1, 1]) arm(s, [s * 0.4, 1.26, 0.18], [s * 0.05, 1.36, 0.36]); f.add(mat, box(0.075, 1.28, 0.03, 0.008), col, [0, 0.68, 0.45]); f.add(mat, box(0.36, 0.06, 0.07), col, [0, 1.33, 0.44]); f.add(mat, lathe([[0.025, 0], [0.025, 0.16], [0.045, 0.19], [0, 0.23]], 8), col, [0, 1.36, 0.44]); }
}
function statue(f, p) {
  if (p.marble) { pedestal(f, 1.6, 1.22, C.stone); figure(f.in([0, 1.22, 0], [0, 0, 0], 1.35), 'marble', C.marble, Math.abs(p.x * 3 + p.z | 0) % 2); return; }
  pedestal(f, 1.75, 1.0, C.dstone); figure(f.in([0, 1.0, 0], [0, 0, 0], 1.4), 'rock', p.weep ? 0x8f9aa4 : C.stone, 0, p.weep);
}
function shrine(f) {
  const s = C.stone, d = C.dstone;
  f.add('rock', lathe([[1.0, 0], [0.98, 0.16]], 8, { crease: 20 }), s); f.add('rock', lathe([[0.74, 0.16], [0.72, 0.32]], 8, { crease: 20 }), d); f.add('rock', lathe([[0.5, 0.32], [0.48, 0.5]], 8, { crease: 20 }), s);
  f.add('rock', lathe([[0.34, 0.5], [0.36, 0.62], [0.24, 0.72], [0.2, 1.9], [0.3, 2.0], [0.27, 2.08], [0.46, 2.3], [0.48, 2.42], [0.4, 2.46]], 8, { crease: 25 }), s);
  for (let i = 0; i < 4; i++) { const k = f.in([0, 0, 0], [0, i * H, 0]); k.add('rock', archBand(0.085, 0.16, 0.045, 0.05, 0.012, 6), d, [0, 1.4, 0.2]); k.add('rock', box(0.04, 0.5, 0.04), d, [0, 1.02, 0.22]); k.add('rock', lathe([[0.04, 0], [0.07, 0.1], [0.03, 0.17], [0, 0.36]], 6), s, [0.3, 2.44, 0.3]); k.add('glow', box(0.03, 0.16, 0.008, 0), 0x3a90c0, [0, 1.62, 0.222]); }
  // the light that keeps it, held in a crown of stone claws
  f.add('glow', lathe([[0, 0], [0.2, 0.36], [0, 0.8]], 6, { cap: false, crease: 10 }), 0x80d8ff, [0, 2.56, 0]); f.add('glow', lathe([[0, 0], [0.08, 0.12], [0, 0.3]], 4, { cap: false, crease: 10 }), 0xd8f4ff, [0.27, 2.62, 0.1], [0.2, 0, -0.3]); f.add('glow', lathe([[0, 0], [0.06, 0.1], [0, 0.24]], 4, { cap: false, crease: 10 }), 0xd8f4ff, [-0.25, 2.86, -0.1], [-0.2, 0, 0.3]);
  f.add('leaf', torus(0.9, 0.05, 24, 5), C.moss, [0, 0.17, 0], [H, 0, 0]);
}
function urn(f, p, r) {
  pedestal(f, 0.66, 0.6, C.stone);
  f.add('marble', lathe([[0.22, 0], [0.22, 0.05], [0.09, 0.1], [0.08, 0.18], [0.2, 0.23], [0.36, 0.4], [0.43, 0.56], [0.4, 0.62], [0.33, 0.68], [0.4, 0.74], [0.47, 0.8], [0.47, 0.84], [0.38, 0.82]], 24), C.pale, [0, 0.6, 0]);
  f.add('marble', lathe([[0.405, 0], [0.445, 0.02], [0.405, 0.04]], 24, { cap: false }), C.pale, [0, 1.14, 0]);
  for (let i = 0; i < 18; i++) { const g = i * TAU / 18; f.add('marble', ball(0.045, 1), C.pale, [Math.sin(g) * 0.33, 0.93, Math.cos(g) * 0.33], [0, g, 0], [0.8, 2.4, 0.8]); }
  for (const s of [-1, 1]) f.add('marble', tube([[s * 0.38, 1.1, 0], [s * 0.58, 1.18, 0], [s * 0.56, 1.34, 0], [s * 0.44, 1.38, 0]], 0.028, 6), C.pale);
  foliage(f, [0, 1.5, 0], 0.34, 90, [C.leaf, C.leaf2, C.leaf3], 0.15, (p.x * 7 + p.z) | 0, [1.25, 0.7, 1.25]);
  const col = FLOWERS[Math.abs(p.z | 0) % 3]; for (let i = 0; i < 16; i++) { const a = i * 2.4, k = 0.1 + (i % 4) * 0.09; f.add('stuff', bloom(0.09), col[i % 3], [Math.sin(a) * k, 1.74 - k * 0.45 + (r() - 0.5) * 0.08, Math.cos(a) * k], [Math.cos(a) * k * 1.6, a, -Math.sin(a) * k * 1.6]); }
}
function bench(f) {
  f.add('marble', box(2.45, 0.11, 0.74, 0.04), C.pale, [0, 0.52, 0.02]); f.add('marble', box(2.3, 0.05, 0.6), C.stone, [0, 0.45, 0.02]);
  const end = [[-0.34, 0], [0.34, 0], [0.34, 0.08], [0.2, 0.14], [0.13, 0.28], [0.24, 0.42], [0.28, 0.46], [-0.28, 0.46], [-0.24, 0.42], [-0.13, 0.28], [-0.2, 0.14], [-0.34, 0.08]];
  for (const s of [-1, 1]) f.add('rock', slab(end, 0.22, 0.035), C.stone, [s * 0.92, 0, 0.02], [0, H, 0]);
  f.add('marble', box(2.45, 0.12, 0.13, 0.04), C.pale, [0, 1.16, -0.33]); f.add('marble', box(2.3, 0.08, 0.1), C.pale, [0, 0.68, -0.33]);
  for (let i = 0; i < 11; i++) f.add('marble', lathe([[0.045, 0], [0.028, 0.06], [0.06, 0.16], [0.025, 0.36], [0.045, 0.42]], 8), C.pale, [-1 + i * 0.2, 0.7, -0.33]);
  for (const s of [-1, 1]) { f.add('marble', box(0.14, 0.68, 0.15), C.pale, [s * 1.14, 0.9, -0.33]); f.add('marble', ball(0.095, 2), C.pale, [s * 1.14, 1.3, -0.33]); }
}
function fountain(f, p) {
  const k = p.s || 1, g = f.in([0, 0, 0], [0, 0, 0], k), m = C.pale;
  g.add('rock', lathe([[2.72, 0], [2.72, 0.14], [2.56, 0.2]], 8, { crease: 20 }), C.dstone);
  g.add('marble', lathe([[2.4, 0.18], [2.46, 0.26], [2.4, 0.32], [2.4, 0.66], [2.55, 0.72], [2.58, 0.8], [2.46, 0.86], [2.24, 0.84], [2.18, 0.76], [2.16, 0.3], [2.4, 0.18]], 8, { crease: 25, cap: false }), m);
  for (let i = 0; i < 8; i++) { const a = i * TAU / 8 + TAU / 16; g.add('marble', archBand(0.3, 0.2, 0.07, 0.06, 0.015, 6), C.stone, [Math.sin(a) * 2.21, 0.38, Math.cos(a) * 2.21], [0, a, 0]); g.add('marble', box(0.22, 0.5, 0.2, 0.04), C.stone, [Math.sin(a - TAU / 16) * 2.44, 0.46, Math.cos(a - TAU / 16) * 2.44], [0, a - TAU / 16, 0]); }
  g.add('water', lathe([[0, 0.66], [2.2, 0.66]], 8, { cap: false }), 0x3c6470);
  g.add('marble', lathe([[0.8, 0.3], [0.82, 0.62], [0.55, 0.8], [0.32, 1.0], [0.24, 1.3], [0.34, 1.62], [0.22, 1.78], [0.4, 1.86], [1.25, 2.12], [1.34, 2.2], [1.3, 2.28], [1.18, 2.26], [0.5, 2.1], [0.24, 2.16]], 24), m);
  for (let i = 0; i < 14; i++) { const a = i * TAU / 14; g.add('marble', ball(0.1, 1), C.stone, [Math.sin(a) * 0.93, 2.0, Math.cos(a) * 0.93], [0, a, 0], [1.3, 0.55, 0.8]); }
  g.add('water', lathe([[0, 2.23], [1.2, 2.23]], 24, { cap: false }), 0x4a7884);
  g.add('marble', lathe([[0.24, 2.1], [0.16, 2.35], [0.12, 2.75], [0.2, 2.9], [0.12, 3.02], [0.62, 3.24], [0.68, 3.32], [0.62, 3.38], [0.24, 3.26], [0.1, 3.32]], 20), m);
  g.add('water', lathe([[0, 3.34], [0.6, 3.34]], 20, { cap: false }), 0x5a8894);
  g.add('marble', lathe([[0.1, 3.3], [0.07, 3.55], [0.14, 3.68], [0.07, 3.8], [0.1, 3.9], [0, 4.08]], 12), m);
  // falling water
  for (let i = 0; i < 12; i++) { const a = i * TAU / 12, s = Math.sin(a), c = Math.cos(a); g.add('water', tube([[s * 1.3, 2.22, c * 1.3], [s * 1.52, 2.1, c * 1.52], [s * 1.72, 1.55, c * 1.72], [s * 1.84, 0.68, c * 1.84]], t => 0.035 - t * 0.015, 5), 0xbfe0ee); g.add('marble', torus(0.11, 0.015, 12, 4), 0xcfe4ec, [s * 1.84, 0.675, c * 1.84], [H, 0, 0]); }
  for (let i = 0; i < 6; i++) { const a = i * TAU / 6 + 0.4, s = Math.sin(a), c = Math.cos(a); g.add('water', tube([[s * 0.66, 3.33, c * 0.66], [s * 0.8, 3.18, c * 0.8], [s * 0.96, 2.25, c * 0.96]], 0.02, 5), 0xbfe0ee); }
  g.add('water', tube([[0, 4.05, 0], [0.04, 4.5, 0.02], [0.1, 4.2, 0.06], [0.2, 3.4, 0.12]], t => 0.04 - t * 0.022, 5), 0xd8eef6);
}
function bed(f, p, r) {
  const w = p.hw, d = p.hd, cols = FLOWERS[Math.abs(Math.round(p.z / 7 + Math.abs(p.x))) % 3];
  f.add('stuff', box(w * 2 - 0.3, 0.26, d * 2 - 0.3, 0.06), C.soil, [0, 0.11, 0]);
  // a stone kerb, and a clipped box hedge inside it
  for (const s of [-1, 1]) {
    f.add('rock', box(w * 2 + 0.14, 0.14, 0.16, 0.03), C.stone, [0, 0.07, s * (d + 0.02)]); f.add('rock', box(0.16, 0.14, d * 2 - 0.1, 0.03), C.stone, [s * (w + 0.02), 0.07, 0]);
    f.add('leaf', box(w * 2 - 0.1, 0.38, 0.26, 0.1), C.leaf3, [0, 0.3, s * (d - 0.17)]); f.add('leaf', box(0.26, 0.38, d * 2 - 0.5, 0.1), C.leaf3, [s * (w - 0.17), 0.3, 0]);
    for (let i = 0; i < w * 18; i++) f.add('leaf', leaf(0.1, 0.07), r() < 0.5 ? C.leaf : C.leaf2, [-w + 0.1 + r() * (w * 2 - 0.2), 0.46 + r() * 0.05, s * (d - 0.17) + (r() - 0.5) * 0.24], [(r() - 0.5) * 1.3, r() * TAU, (r() - 0.5) * 0.8]);
    for (let i = 0; i < d * 18; i++) f.add('leaf', leaf(0.1, 0.07), r() < 0.5 ? C.leaf : C.leaf2, [s * (w - 0.17) + (r() - 0.5) * 0.24, 0.46 + r() * 0.05, -d + 0.2 + r() * (d * 2 - 0.4)], [(r() - 0.5) * 1.3, r() * TAU, (r() - 0.5) * 0.8]);
  }
  for (let i = 0; i < w * d * 85; i++) f.add('leaf', leaf(0.24 + (i % 4) * 0.035, 0.17, 0.2), [0x57793a, 0x6b8c3e, C.leaf2][i % 3], [(r() * 2 - 1) * (w - 0.45), 0.25 + r() * 0.08, (r() * 2 - 1) * (d - 0.45)], [-0.2 - r() * 0.4, r() * TAU, (r() - 0.5) * 0.4], 1, { floor: undefined });
  const n = Math.min(48, Math.round(w * d * 3.6));
  const nx = Math.max(2, Math.round(Math.sqrt(n * w / d))), nz = Math.ceil(n / nx);
  for (let i = 0; i < n; i++) { const x = ((i % nx + 0.5 + (r() - 0.5) * 0.7) / nx * 2 - 1) * (w - 0.45), z = (((i / nx | 0) + 0.5 + (r() - 0.5) * 0.7) / nz * 2 - 1) * (d - 0.45); roseBush(f, [x, 0.22, z], 0.3 + r() * 0.45, cols[r() * 3 | 0], r); }
}
function topiary(f, p) {
  f.add('stuff', lathe([[0.3, 0], [0.42, 0.56], [0.52, 0.6], [0.52, 0.72], [0.43, 0.72], [0.4, 0.64]], 16), C.terra); f.add('stuff', torus(0.37, 0.025, 20, 5), C.terra, [0, 0.3, 0], [H, 0, 0]); f.add('stuff', lathe([[0, 0.66], [0.42, 0.66]], 14, { cap: false }), C.soil);
  f.add('timber', tube([[0, 0.6, 0], [0.03, 1.0, -0.02], [-0.02, 1.4, 0.02], [0, 2.0, 0]], 0.06, 8), 0x4a3422);
  const col = [C.leaf, C.leaf2, C.leaf3], seed = (p.x * 13 + p.z) | 0;
  const clump = (y, rx, ry, n) => { f.add('leaf', ball(1, 2), C.leaf3, [0, y, 0], [0, 0, 0], [rx * 0.86, ry * 0.86, rx * 0.86]); foliage(f, [0, y, 0], 1, n, col, 0.14, seed + (y * 10 | 0), [rx, ry, rx]); };
  if (p.k === 0) { f.add('leaf', lathe([[0.62, 0], [0.56, 0.3], [0, 2.5]], 14), C.leaf3, [0, 1.0, 0]); const R = rand(seed + 3); for (let i = 0; i < 520; i++) { const t = i / 520, a = i * 2.4, k = (1 - t) * 0.68 + 0.03; f.add('leaf', leaf(0.14, 0.09), col[i % 3], [Math.sin(a) * k, 1.0 + t * 2.62, Math.cos(a) * k], [0.2 + R() * 0.7, a, (R() - 0.5)]); } }
  else if (p.k === 1) { clump(1.62, 0.7, 0.66, 320); clump(2.7, 0.45, 0.44, 180); }
  else for (let i = 0; i < 4; i++) clump(1.25 + i * 0.56, 0.72 - i * 0.14, 0.3, 240 - i * 45);
}
function barrow(f, p, r) {
  const g = 0x55643c;
  f.add('wood', slab([[-0.6, 0], [0.55, 0], [0.82, 0.46], [-0.86, 0.46]], 0.07, 0.015), [0.8, 0.85, 0.55], [-0.42, 0.46, 0], [0, H, 0]); f.add('wood', slab([[-0.6, 0], [0.55, 0], [0.82, 0.46], [-0.86, 0.46]], 0.07, 0.015), [0.8, 0.85, 0.55], [0.42, 0.46, 0], [0, H, 0]);
  f.add('wood', box(0.84, 0.06, 1.14), DARK, [0, 0.49, 0.02]); for (const [z, a] of [[0.7, 0.45], [-0.73, -0.45]]) f.add('wood', box(0.86, 0.52, 0.06), [0.8, 0.85, 0.55], [0, 0.68, z], [a, 0, 0]);
  f.add('wood', torus(0.3, 0.05, 20, 6), DARK, [0, 0.3, 0.84], [0, H, 0]); f.add('iron', torus(0.355, 0.018, 24, 4), C.iron, [0, 0.3, 0.84], [0, H, 0]); for (let i = 0; i < 4; i++) f.add('wood', box(0.05, 0.6, 0.04), DARK, [0, 0.3, 0.84], [i * H / 2, 0, 0]);
  for (const s of [-1, 1]) { f.add('wood', tube([[s * 0.1, 0.3, 0.84], [s * 0.36, 0.45, 0.4], [s * 0.42, 0.52, -0.8], [s * 0.46, 0.68, -1.45]], 0.035, 6), DARK); f.add('wood', box(0.07, 0.48, 0.07), DARK, [s * 0.36, 0.24, -0.45], [0.12, 0, 0]); }
  f.add('stuff', ball(0.5, 1), C.soil, [0, 0.72, 0], [0, 0, 0], [0.8, 0.5, 1.15]); foliage(f, [0, 0.95, 0], 0.4, 70, [C.leaf, C.leaf2, g], 0.18, 7, [0.9, 0.5, 1.3]); for (let i = 0; i < 5; i++) f.add('stuff', ball(0.09, 1), i % 2 ? 0x8a9a4a : 0x9a6a2a, [(r() - 0.5) * 0.5, 0.95 + r() * 0.1, (r() - 0.5) * 0.9]);
}
function ironLeaf(f, p, s, col) { f.add('iron', leaf(0.22 * s, 0.11 * s, 0.1), col, p, [-H, 0, 0]); }
function irongate(f) {
  const k = 0x1f1d22;
  for (const s of [-1, 1]) {
    const g = f.in([s * 5, 0, 0]);
    g.add('slab', box(1.5, 0.45, 1.5, 0.07), [0.55, 0.52, 0.48], [0, 0.22, 0]); g.add('slab', box(1.22, 3.3, 1.22, 0.05), [0.75, 0.72, 0.66], [0, 2.05, 0]);
    for (let i = 0; i < 4; i++) { const e = g.in([0, 2.0, 0], [0, i * H, 0]); e.add('rock', archBand(0.26, 0.4, 0.09, 0.09, 0.02, 8), C.stone, [0, 0.55, 0.62]); for (const q of [-1, 1]) e.add('rock', box(0.09, 1.7, 0.07), C.stone, [q * 0.3, -0.3, 0.62]); }
    g.add('rock', box(1.45, 0.16, 1.45, 0.05), C.pale, [0, 3.76, 0]); g.add('rock', box(1.75, 0.22, 1.75, 0.08), C.pale, [0, 3.93, 0]); g.add('rock', lathe([[0.55, 0], [0.3, 0.14], [0.18, 0.2], [0.3, 0.3], [0.5, 0.5], [0.52, 0.68], [0.36, 0.88], [0.12, 0.96], [0.16, 1.02], [0, 1.16]], 16), C.pale, [0, 4.04, 0]);
  }
  const top = x => 3.1 + Math.cos(x / 4.4 * 1.4) * 0.7;
  for (let i = 0; i <= 26; i++) { const x = -4.3 + i * 8.6 / 26, h = top(x); f.add('iron', tube([[x, 0.05, 0], [x, h, 0]], 0.04, 6), k); f.add('iron', lathe([[0.03, 0], [0.085, 0.09], [0, 0.34]], 4, { crease: 10 }), k, [x, h, 0], [0, H / 2, 0]); if (i < 26) f.add('iron', tube([[x + 0.165, 0.3, 0], [x + 0.165, 0.95, 0]], 0.022, 5), k); }
  for (const y of [0.3, 0.95, 2.55]) f.add('iron', box(8.7, 0.09, 0.09), k, [0, y, 0]);
  f.add('iron', tube([...Array(13)].map((_, i) => { const x = -4.3 + i * 8.6 / 12; return [x, top(x) - 0.3, 0]; }), 0.045, 6), k);
  for (let i = 0; i < 11; i++) { const x = -3.9 + i * 0.78; for (const s of [-1, 1]) f.add('iron', torus(0.15, 0.02, 14, 4, Math.PI * 1.5), k, [x + s * 0.17, 2.76, 0], [0, 0, s > 0 ? Math.PI * 0.75 : -Math.PI * 0.25]); }
  for (const s of [-1, 1]) { const c = f.in([s * 1.7, 1.72, 0]); for (const z of [-0.09, 0.09]) { c.add('gold', torus(0.42, 0.035, 32, 6), C.brass, [0, 0, z]); c.add('gold', slab([[0, -0.3], [0.2, 0], [0, 0.34], [-0.2, 0]], 0.05, 0.015), C.gold, [0, 0, z]); for (let i = 0; i < 8; i++) ironLeaf(c, [Math.sin(i * TAU / 8) * 0.56, Math.cos(i * TAU / 8) * 0.56, z], 0.9, C.brass); } }
}

// ---------------------------------------------------------------- the grounds' and cellars' odds and ends
function barrel(f, h = 1.1, R = 0.43, r, lid = true) {
  const n = 18; // staves, bulging at the middle
  for (let i = 0; i < n; i++) { const a = i * TAU / n, shade = 0.75 + (r ? r() : (i * 7 % 5) / 5) * 0.4; f.add('wood', lathe([[R * 0.84, 0], [R * 0.95, h * 0.22], [R, h * 0.5], [R * 0.95, h * 0.78], [R * 0.84, h]], 2, { arc: TAU / n * 0.93, cap: false }), [shade, shade * 0.9, shade * 0.8], [0, 0, 0], [0, a, 0]); }
  for (const [y, k] of [[0.04, 0.855], [0.2, 0.952], [0.8, 0.952], [0.96, 0.855]]) f.add('iron', lathe([[R * k + 0.005, -0.028], [R * k + 0.02, 0], [R * k + 0.005, 0.028]], 24, { cap: false }), 0x3a3430, [0, y * h, 0]);
  if (lid) { f.add('wood', lathe([[0, h * 0.95], [R * 0.82, h * 0.95]], 18, { cap: false }), [0.7, 0.6, 0.5]); for (const x of [-0.45, 0, 0.45]) f.add('wood', box(0.015, 0.006, R * 1.45, 0), [0.2, 0.15, 0.1], [x * R, h * 0.954, 0]); f.add('wood', lathe([[0.035, 0], [0.028, 0.04]], 8), DARK, [R * 0.4, h * 0.955, R * 0.1]); }
}
function cask(f) {
  const g = f.in([0, 1.3, -1.05], [H, 0, 0]); barrel(g, 2.1, 1.14, null, false);
  for (const y of [0.1, 2.0]) g.add('wood', lathe([[0, 0], [0.98, 0]], 28, { cap: false }), [0.75, 0.6, 0.48], [0, y, 0], [y < 1 ? Math.PI : 0, 0, 0]);
  g.add('wood', torus(0.62, 0.04, 28, 5), DARK, [0, 2.01, 0], [H, 0, 0]); f.add('gold', tube([[0, 0.66, 1.0], [0, 0.66, 1.24], [0, 0.55, 1.26]], 0.05, 8), C.brass); f.add('gold', box(0.18, 0.05, 0.05), C.brass, [0, 0.74, 1.18]);
  for (const z of [-0.7, 0.7]) { f.add('wood', slab([[-1.2, 0], [1.2, 0], [1.2, 0.62], [0.8, 0.62], [0.55, 0.32], [0, 0.22], [-0.55, 0.32], [-0.8, 0.62], [-1.2, 0.62]], 0.3, 0.05), DARK, [0, 0, z]); }
}
function crates(f, r) {
  const crate = (s, p, ry) => {
    const g = f.in(p, [0, ry, 0]), t = s * 0.09;
    g.add('wood', box(s * 0.9, s * 0.9, s * 0.9, 0.01), [0.5, 0.42, 0.33], [0, 0, 0]);
    for (const x of [-1, 1]) for (const z of [-1, 1]) g.add('wood', box(t, s, t), [0.78, 0.66, 0.5], [x * (s - t) / 2, 0, z * (s - t) / 2]);
    for (const y of [-1, 1]) for (const q of [-1, 1]) { g.add('wood', box(s, t, t), [0.78, 0.66, 0.5], [0, y * (s - t) / 2, q * (s - t) / 2]); g.add('wood', box(t, t, s), [0.78, 0.66, 0.5], [q * (s - t) / 2, y * (s - t) / 2, 0]); }
    for (let i = 0; i < 4; i++) { const e = g.in([0, 0, 0], [0, i * H, 0]); e.add('wood', box(t * 0.8, s * 1.18, t * 0.4), [0.68, 0.56, 0.42], [0, 0, s * 0.462], [0, 0, i % 2 ? 0.76 : -0.76]); }
  };
  crate(1, [0, 0.5, 0], 0); crate(0.8, [0.98, 0.4, 0.5], 0.5); crate(0.66, [0.08, 1.33, 0], 0.4);
  barrel(f.in([-0.86, 0, 0.72]), 1, 0.36, r);
  for (let i = 0; i < 2; i++) { const x = 0.3 + i * 0.55; f.add('cloth', lathe([[0.24, 0], [0.3, 0.14], [0.27, 0.36], [0.13, 0.5], [0.07, 0.55], [0.12, 0.64]], 12, { flute: [7, 0.1] }), C.sack, [x - 0.5, 0, -0.88 + i * 0.12], [0.06, i * 2, (i - 0.5) * 0.2]); }
}
function winerack(f, p, r) {
  const d = p.hd;
  f.add('wood', box(d * 2, 2.8, 0.08), [0.3, 0.24, 0.2], [0, 1.4, -0.34]);
  for (let i = 0; i <= 4; i++) f.add('wood', box(0.1, 2.85, 0.78), DARK, [-d + i * d / 2, 1.42, 0]);
  for (let q = 0; q <= 4; q++) f.add('wood', box(d * 2 + 0.1, 0.08, 0.8), DARK, [0, 0.14 + q * 0.67, 0]);
  for (let q = 0; q < 4; q++) for (let i = 0; i < 4; i++) for (const [x, y] of [[-0.24, 0.1], [0, 0.1], [0.24, 0.1], [-0.12, 0.31], [0.12, 0.31]]) if (r() < 0.78) bottle(f, [-d + (i + 0.5) * d / 2 + x, 0.18 + q * 0.67 + y - 0.02, -0.14], r() < 0.6 ? 0x1c3424 : 0x3c1418, [H, 0, 0], [1.15, 1.15, 1.15]);
}
function winch(f) {
  for (const s of [-1, 1]) { f.add('wood', box(0.14, 1.5, 0.14), DARK, [s * 0.52, 0.72, 0.22], [0.2, 0, 0]); f.add('wood', box(0.14, 1.5, 0.14), DARK, [s * 0.52, 0.72, -0.22], [-0.2, 0, 0]); f.add('wood', box(0.16, 0.12, 0.9), DARK, [s * 0.52, 0.06, 0]); f.add('iron', box(0.19, 0.1, 0.24), C.iron, [s * 0.52, 1.3, 0]); }
  f.add('wood', lathe([[0.19, -0.5], [0.19, 0.5]], 12), [0.6, 0.5, 0.4], [0, 1.3, 0], [0, 0, H]);
  for (let i = 0; i < 14; i++) f.add('cloth', torus(0.215, 0.028, 16, 5), C.sack, [-0.36 + i * 0.052, 1.3, 0], [0, H, 0]);
  f.add('cloth', tube([[0.36, 1.3, 0.2], [0.36, 0.5, 0.42], [0.1, 0.06, 0.6], [-0.4, 0.05, 0.55]], 0.028, 5), C.sack);
  const w = f.in([0.74, 1.3, 0], [0, H, 0]); w.add('wood', torus(0.52, 0.055, 28, 6), [0.7, 0.55, 0.42]); for (let i = 0; i < 6; i++) { w.add('wood', box(0.055, 1.02, 0.045), DARK, [0, 0, 0], [0, 0, i * Math.PI / 6]); const a = i * TAU / 6; w.add('wood', tube([[Math.sin(a) * 0.52, Math.cos(a) * 0.52, 0], [Math.sin(a) * 0.68, Math.cos(a) * 0.68, 0]], 0.028, 6), DARK); } w.add('iron', ball(0.1, 2), C.iron, [0, 0, 0.05]);
}
function gibbet(f) {
  const k = 0x26221f;
  f.add('timber', box(0.28, 4.2, 0.28, 0.04), 0x3a2a1a, [0, 2.1, 0]); f.add('timber', box(2.1, 0.22, 0.24), 0x3a2a1a, [0.82, 3.98, 0]); f.add('timber', box(0.14, 1.25, 0.16), 0x3a2a1a, [0.46, 3.55, 0], [0, 0, -0.82]); f.add('rock', rock(0.5, 3), C.dstone, [0, 0.05, 0], [0, 0, 0], [1.2, 0.5, 1.2]);
  chain(f, [1.5, 3.9, 0], [1.5, 3.16, 0], k, 0.12);
  const c = f.in([1.5, 1.34, 0]);
  for (let i = 0; i < 10; i++) { const a = i * TAU / 10; c.add('iron', tube([[Math.sin(a) * 0.3, 0, Math.cos(a) * 0.3], [Math.sin(a) * 0.4, 0.55, Math.cos(a) * 0.4], [Math.sin(a) * 0.4, 1.3, Math.cos(a) * 0.4], [Math.sin(a) * 0.22, 1.68, Math.cos(a) * 0.22], [0, 1.82, 0]], 0.02, 5), k); }
  for (const [y, R] of [[0.02, 0.31], [0.55, 0.41], [1.3, 0.41]]) c.add('iron', torus(R, 0.028, 24, 5), k, [0, y, 0], [H, 0, 0]); c.add('iron', lathe([[0, 0], [0.3, 0]], 16, { cap: false }), k);
  skull(c, [0.02, 1.12, 0.04], [0.45, 0.3, 0.25]); c.add('marble', tube([[0, 1.1, 0], [-0.03, 0.55, -0.05]], 0.03, 6), C.bone); for (let i = 0; i < 5; i++) c.add('marble', torus(0.16 - i * 0.012, 0.016, 14, 4, Math.PI * 1.55), C.bone, [-0.02, 0.95 - i * 0.08, 0], [H, 0, Math.PI * 0.72]);
  bone(c, [0.14, 0.95, 0.02], [0.3, 0.55, 0.14], 0.022); bone(c, [-0.18, 0.95, 0], [-0.26, 0.5, -0.1], 0.022); bone(c, [0, 0.5, 0], [0.3, 0.1, 0.1], 0.03); bone(c, [-0.06, 0.5, 0], [-0.14, -0.3, 0.16], 0.03);
}
function cell(f, p, r) {
  const w = p.hw, d = p.hd, k = 0x2b2826, rust = 0x42281c;
  const run = (a, b, s, gate) => { const n = Math.round((b - a) / 0.34); for (let i = 0; i <= n; i++) { const t = a + (b - a) * i / n; if (gate && gate(t)) continue; const q = s(t); f.add('iron', tube([[q[0], 0.04, q[1]], [q[0], 3.28, q[1]]], 0.032, 6), r() < 0.3 ? rust : k); f.add('iron', lathe([[0.045, 0], [0, 0.14]], 4), k, [q[0], 3.28, q[1]]); } };
  run(-w, w, t => [t, -d]); run(-d, d, t => [-w, t]); run(-d, d, t => [w, t]); run(-w, w, t => [t, d], p.open ? t => t > -0.4 * w && t < 0.4 * w : null);
  for (const y of [0.12, 1.55, 3.08]) { for (const s of [-1, 1]) { f.add('iron', box(0.08, 0.1, d * 2), k, [s * w, y, 0]); if (!(p.open && s > 0 && y < 3)) f.add('iron', box(w * 2, 0.1, 0.08), k, [0, y, s * d]); else for (const q of [-1, 1]) f.add('iron', box(w * 0.6, 0.1, 0.08), k, [q * w * 0.7, y, d]); } }
  for (const x of [-w, w]) for (const z of [-d, d]) { f.add('iron', box(0.18, 3.45, 0.18), k, [x, 1.72, z]); f.add('iron', ball(0.12, 1), k, [x, 3.5, z]); rivets(f.in([x, 0, z]), 1.55, 0.13, 6, rust, 0.028); }
  if (p.open) { const g = f.in([-0.4 * w, 0, d], [0, -1.9, 0]); for (let i = 0; i <= 6; i++) g.add('iron', tube([[i * w * 0.8 / 6, 0.14, 0], [i * w * 0.8 / 6, 2.9, 0]], 0.03, 6), k); for (const y of [0.14, 1.55, 2.9]) g.add('iron', box(w * 0.8, 0.09, 0.07), k, [w * 0.4, y, 0]); g.add('iron', box(0.24, 0.3, 0.12), rust, [w * 0.74, 1.4, 0]); }
  else { f.add('iron', box(0.3, 0.38, 0.12), rust, [0.4 * w, 1.55, d + 0.03]); f.add('iron', torus(0.05, 0.012, 10, 4), k, [0.4 * w, 1.49, d + 0.1]); }
  f.add('stuff', box(1.9, 0.1, 1.2, 0.04), C.soil, [-w * 0.45, 0.05, -d * 0.45]); for (let i = 0; i < 90; i++) f.add('stuff', box(0.3 + r() * 0.25, 0.012, 0.018, 0), C.straw, [-w * 0.45 + (r() - 0.5) * 2, 0.1 + r() * 0.08, -d * 0.45 + (r() - 0.5) * 1.3], [(r() - 0.5) * 0.3, r() * TAU, (r() - 0.5) * 0.3]);
  skull(f, [w * 0.42, 0.02, d * 0.3], [0, r() * 3, 0.3]); bone(f, [w * 0.1, 0.05, -0.1], [w * 0.55, 0.05, 0.15]); bone(f, [w * 0.2, 0.05, 0.35], [w * 0.45, 0.05, -0.3], 0.022);
  barrel(f.in([w * 0.62, 0, -d * 0.6]), 0.45, 0.22, r, false); chain(f, [-w + 0.08, 1.7, d * 0.4], [-w + 0.4, 0.12, d * 0.45], k, 0.12); f.add('iron', torus(0.11, 0.025, 14, 5), k, [-w + 0.08, 1.75, d * 0.4], [0, H, 0]);
}
function rack(f, r) {
  for (const x of [-1.45, 1.45]) { f.add('wood', box(0.16, 1.7, 0.16), DARK, [x, 0.85, 0]); f.add('wood', box(0.18, 0.12, 0.9), DARK, [x, 0.06, 0.1]); f.add('wood', box(0.1, 0.8, 0.1), DARK, [x, 0.42, 0.26], [-0.5, 0, 0]); }
  for (const y of [0.35, 1.45]) f.add('wood', box(3.06, 0.14, 0.2), DARK, [0, y, 0]);
  for (let i = 0; i < 5; i++) {
    const g = f.in([-1.05 + i * 0.52, 0, 0.14], [-0.13, 0, (r() - 0.5) * 0.06]);
    if (i % 2 === 0) { g.add('timber', tube([[0, 0.05, 0], [0, 2.15, 0]], 0.028, 6), 0x4a3420); g.add('iron', slab([[0, 0.42], [0.075, 0.14], [0.03, 0], [-0.03, 0], [-0.075, 0.14]], 0.025, 0.008), C.steel, [0, 2.12, 0]); g.add('cloth', torus(0.035, 0.016, 10, 4), C.dred, [0, 2.1, 0], [H, 0, 0]); }
    else { g.add('iron', slab([[-0.055, 0], [0.055, 0], [0.05, 1.05], [0, 1.2], [-0.05, 1.05]], 0.02, 0.008), C.steel, [0, 0.42, 0]); g.add('iron', box(0.32, 0.05, 0.06), C.iron, [0, 1.63, 0]); g.add('cloth', tube([[0, 1.65, 0], [0, 1.92, 0]], 0.024, 6), 0x2c1c12); g.add('iron', ball(0.045, 1), C.iron, [0, 1.95, 0]); }
  }
}
function hooks(f, p, r) {
  f.add('timber', box(4.6, 0.2, 0.22, 0.04), 0x30241a, [0, p.h + 0.3, 0]);
  for (let k = -1; k <= 1; k++) {
    const x = k * 1.5, n = 2.2 + r() * 1.4, h = p.h - n;
    chain(f, [x, p.h + 0.22, 0], [x, h + 0.12, 0], 0x2c2824, 0.14);
    f.add('iron', tube([[x, h + 0.12, 0], [x, h - 0.05, 0], [x + 0.14, h - 0.2, 0], [x + 0.28, h - 0.08, 0], [x + 0.26, h + 0.04, 0]], t => 0.035 * (1 - Math.max(0, t - 0.75) * 3), 6), 0x6a625a);
    if (k !== 0 || r() < 0.5) {
      const s = f.in([x + 0.14, h - 0.22, 0], [0, r() * TAU, (r() - 0.5) * 0.1]);
      s.add('stuff', lathe([[0.07, -1.28], [0.21, -1.12], [0.24, -0.94], [0.19, -0.74], [0.28, -0.52], [0.31, -0.36], [0.2, -0.18], [0.09, -0.08], [0.05, 0]], 20, { flute: [5, 0.16] }), 0x6e2c26, [0, 0, 0], [0, 0, 0], [1, 1, 0.62]); s.add('stuff', box(0.05, 0.86, 0.04), 0x2a0c0a, [0, -0.68, 0.17]); for (const q of [-1, 1]) { s.add('marble', tube([[q * 0.03, -0.3, 0.17], [q * 0.05, -1.05, 0.15]], 0.016, 5), 0xc8b898); s.add('stuff', tube([[q * 0.22, -0.36, 0], [q * 0.38, -0.66, 0.04], [q * 0.3, -0.92, 0.1]], t => 0.09 - t * 0.055, 8), 0x7a453a); }
      for (let i = 0; i < 6; i++) s.add('marble', torus(0.235 - Math.abs(i - 2) * 0.012, 0.022, 18, 5, Math.PI * 1.25), 0xbfae90, [0, -0.34 - i * 0.12, 0.012], [H, 0, -Math.PI * 0.12]);
      for (const q of [-1, 1]) { s.add('stuff', tube([[q * 0.1, -1.1, 0], [q * 0.15, -1.45, 0.02], [q * 0.12, -1.66, 0]], t => 0.085 - t * 0.04, 8), 0x7a453a); s.add('marble', ball(0.05, 1), 0xbfae90, [q * 0.12, -1.7, 0]); }
    }
  }
}
function mortuary(f, p, r) {
  const { hw, hd } = p;
  for (const x of [-1, 1]) f.add('slab', slab([[-hd * 0.62, 0], [hd * 0.62, 0], [hd * 0.62, 0.12], [hd * 0.34, 0.28], [hd * 0.34, 0.66], [hd * 0.62, 0.82], [hd * 0.62, 0.9], [-hd * 0.62, 0.9], [-hd * 0.62, 0.82], [-hd * 0.34, 0.66], [-hd * 0.34, 0.28], [-hd * 0.62, 0.12]], 0.38, 0.05), [0.5, 0.49, 0.45], [x * hw * 0.6, 0, 0], [0, H, 0]);
  f.add('slab', box(hw * 2, 0.16, hd * 2, 0.05), [0.66, 0.65, 0.6], [0, 0.98, 0]);
  for (const s of [-1, 1]) { f.add('rock', box(hw * 2, 0.05, 0.09, 0.02), C.stone, [0, 1.08, s * (hd - 0.05)]); f.add('rock', box(0.09, 0.05, hd * 2 - 0.18, 0.02), C.stone, [s * (hw - 0.05), 1.08, 0]); }
  for (let i = 0; i < 5; i++) f.add('marble', spill(0.12 + r() * 0.24, i, 0.45), 0x3a0e0a, [(r() - 0.5) * hw, 1.064 + i * 0.0006, (r() - 0.5) * hd], [0, r() * 3, 0], [1.3, 1, 0.8]);
  f.add('stuff', box(0.06, 0.5, 0.012), 0x3a0e0a, [0.3, 0.8, hd + 0.002]);
  bone(f, [-0.7, 1.09, 0.1], [-0.1, 1.09, -0.22]); skull(f, [-hw * 0.6, 1.06, 0.3], [0, 0.8, 0]);
  f.add('iron', box(0.36, 0.02, 0.22), C.steel, [hw * 0.4, 1.08, -0.1], [0, 0.6, 0]); f.add('wood', box(0.2, 0.05, 0.06), DARK, [hw * 0.4 + 0.22, 1.09, -0.25], [0, 0.6, 0]);
  f.add('iron', box(0.5, 0.012, 0.03, 0), C.steel, [hw * 0.5, 1.07, 0.3], [0, -0.3, 0]); f.add('iron', torus(0.06, 0.012, 10, 4), C.iron, [hw * 0.55, 1.07, 0.45], [H, 0, 0]); barrel(f.in([hw + 0.35, 0, -hd * 0.4]), 0.5, 0.24, r, false);
}
function vat(f, r) {
  const n = 26;
  for (let i = 0; i < n; i++) { const a = i * TAU / n, k = 0.7 + r() * 0.45; f.add('wood', lathe([[1.94, 0.16], [2.06, 1.3], [2.0, 2.68]], 3, { arc: TAU / n * 0.95, cap: false }), [0.7 * k, 0.62 * k, 0.48 * k], [0, 0, 0], [0, a, 0]); f.add('wood', box(0.46, 0.12, 0.2), DARK, [Math.sin(a + TAU / n / 2) * 1.93, 2.68, Math.cos(a + TAU / n / 2) * 1.93], [0, a + TAU / n / 2, 0]); }
  for (const [y, R] of [[0.42, 1.99], [1.45, 2.065], [2.42, 2.03]]) { f.add('iron', lathe([[R + 0.01, -0.09], [R + 0.04, -0.07], [R + 0.04, 0.07], [R + 0.01, 0.09]], 48, { cap: false }), 0x34302a, [0, y, 0]); rivets(f, y, R + 0.045, 26, 0x55402c, 0.035); }
  for (let i = 0; i < 4; i++) { const a = i * H + 0.4; f.add('rock', box(0.6, 0.34, 0.6, 0.06), C.dstone, [Math.sin(a) * 1.6, 0.17, Math.cos(a) * 1.6], [0, a, 0]); }
  f.add('glow', lathe([[0, 2.5], [1.92, 2.5]], 36, { cap: false }), 0x77771e);
  for (let i = 0; i < 16; i++) { const a = i * 2.1, k = 0.25 + (i % 7) * 0.22; f.add('glow', ball(0.07 + (i % 4) * 0.05, 1), i % 3 ? 0xa8a43c : 0x8c9030, [Math.sin(a) * k, 2.5, Math.cos(a) * k], [0, 0, 0], [1, 0.55, 1]); }
  for (let i = 0; i < 6; i++) { const a = i * 1.7 + 1, l = 0.7 + r() * 1.3; f.add('stuff', tube([[Math.sin(a) * 1.9, 2.75, Math.cos(a) * 1.9], [Math.sin(a) * 2.1, 2.66, Math.cos(a) * 2.1], [Math.sin(a) * 2.1, 2.7 - l, Math.cos(a) * 2.1]], t => 0.07 * (1 - t * 0.6), 6), 0x6e7022); f.add('stuff', ball(0.07, 1), 0x6e7022, [Math.sin(a) * 2.1, 2.66 - l, Math.cos(a) * 2.1]); }
  const l = f.in([2.3, 0, 0], [0, H, 0]); for (const s of [-0.28, 0.28]) l.add('wood', tube([[s, 0, 0.26], [s, 2.9, -0.2]], 0.045, 6), DARK); for (let i = 1; i < 9; i++) l.add('wood', box(0.6, 0.05, 0.08), DARK, [0, i * 0.32, 0.26 - i * 0.0508]);
  f.add('wood', tube([[-1.0, 3.3, 0.5], [0.3, 2.5, -0.3]], 0.06, 7), DARK);
}
function cauldron(f) {
  f.add('iron', lathe([[0.35, 0.22], [0.7, 0.35], [0.92, 0.65], [0.94, 0.95], [0.82, 1.26], [0.78, 1.34], [0.9, 1.4], [0.9, 1.48], [0.76, 1.46], [0.72, 1.36]], 28), 0x1c1a1c);
  for (const y of [0.64, 1.2]) f.add('iron', torus(y < 1 ? 0.93 : 0.85, 0.028, 32, 5), 0x34302e, [0, y, 0], [H, 0, 0]);
  for (let i = 0; i < 3; i++) { const a = i * TAU / 3; f.add('iron', tube([[Math.sin(a) * 0.55, 0.42, Math.cos(a) * 0.55], [Math.sin(a) * 0.8, 0.2, Math.cos(a) * 0.8], [Math.sin(a) * 0.86, 0, Math.cos(a) * 0.86]], 0.07, 7), 0x1c1a1c); }
  for (const s of [-1, 1]) { f.add('iron', torus(0.13, 0.03, 16, 6), 0x34302e, [s * 0.98, 1.15, 0]); }
  f.add('glow', lathe([[0, 1.36], [0.74, 1.36]], 24, { cap: false }), 0x8a4416); for (let i = 0; i < 9; i++) f.add('glow', ball(0.05 + (i % 3) * 0.035, 1), 0xc0742a, [Math.sin(i * 2.4) * (0.12 + i * 0.06), 1.36, Math.cos(i * 2.4) * (0.12 + i * 0.06)], [0, 0, 0], [1, 0.6, 1]);
  for (let i = 0; i < 4; i++) f.add('timber', tube([[-0.95, 0.08 + i * 0.012, 0], [0.95, 0.1 + i * 0.012, 0]], 0.08, 7), 0x3a2414, [0, 0, 0], [0, i * 0.8, 0]);
  for (let i = 0; i < 7; i++) fire(f, [Math.sin(i * 0.9) * 0.62, 0.1, Math.cos(i * 0.9) * 0.62], 0.11, 0.34 + (i % 3) * 0.08);
}
function campfire(f, r) {
  for (let i = 0; i < 11; i++) { const a = i * TAU / 11; f.add('rock', rock(0.19, i), i % 2 ? C.stone : C.dstone, [Math.sin(a) * 0.74, 0.09, Math.cos(a) * 0.74], [0, a, 0], [1, 0.75, 1]); }
  f.add('stuff', lathe([[0, 0.03], [0.62, 0.03]], 16, { cap: false }), 0x1c1816); for (let i = 0; i < 24; i++) f.add('glow', ball(0.03 + r() * 0.03, 0), r() < 0.5 ? 0xd85010 : 0x902808, [(r() - 0.5) * 0.75, 0.06, (r() - 0.5) * 0.75]);
  for (let i = 0; i < 5; i++) { const a = i * TAU / 5; f.add('timber', tube([[Math.sin(a) * 0.62, 0.08, Math.cos(a) * 0.62], [Math.sin(a) * 0.06, 0.48, Math.cos(a) * 0.06]], 0.075, 7), 0x2e1c10); }
  for (const [x, z, R, h] of [[0, 0, 0.2, 0.72], [-0.16, 0.1, 0.12, 0.46], [0.18, -0.08, 0.13, 0.5], [0.05, 0.19, 0.09, 0.34]]) fire(f, [x, 0.14, z], R, h);
  for (let i = 0; i < 3; i++) { const a = i * TAU / 3 + 0.5; f.add('iron', tube([[Math.sin(a) * 0.95, 0, Math.cos(a) * 0.95], [0, 1.72, 0]], 0.022, 5), C.iron); }
  chain(f, [0, 1.68, 0], [0, 1.12, 0], C.iron, 0.09); f.add('iron', lathe([[0.1, 0], [0.22, 0.08], [0.24, 0.2], [0.2, 0.3], [0.23, 0.33], [0.19, 0.31]], 14), 0x1c1a1c, [0, 0.78, 0]); f.add('iron', torus(0.22, 0.01, 16, 4, Math.PI), C.iron, [0, 1.09, 0]);
}
function tent(f, r) {
  // a ridge tent, its flaps tied back at the front (+z)
  const W = 1.75, D = 1.9, Ht = 2.35, sag = (u, v) => Math.sin(u * Math.PI) * 0.1 * Math.sin(v * Math.PI);
  for (const s of [-1, 1]) f.add('cloth', sheet((u, v) => [s * (W * v - sag(u, v) * 0.5), Ht * (1 - v) - sag(u, v), -D + u * D * 2], 10, 8), 0x7a6648);
  f.add('cloth', slab([[-W, 0], [W, 0], [0, Ht]], 0.03, 0), 0x6a583e, [0, 0, -D + 0.02]);
  for (const s of [-1, 1]) f.add('cloth', sheet((u, v) => { const x = s * (W * v * (1 - u * 0.62) + u * 0.04), y = Ht * (1 - v); return [x, y, D + u * 0.12 + Math.sin(u * 9) * 0.04 * v]; }, 6, 8), 0x8a7452);
  for (const z of [-D + 0.08, D - 0.08]) f.add('timber', tube([[0, 0, z], [0, Ht + 0.12, z]], 0.05, 7), 0x4a3420); f.add('timber', tube([[0, Ht + 0.02, -D - 0.15], [0, Ht + 0.02, D + 0.2]], 0.045, 7), 0x4a3420);
  for (const s of [-1, 1]) for (const z of [-D, 0, D]) { f.add('cloth', tube([[s * W * 0.55, Ht * 0.45, z], [s * (W + 0.75), 0.02, z + (z ? Math.sign(z) * 0.25 : 0)]], 0.012, 4), C.sack); f.add('timber', tube([[s * (W + 0.75), 0, z + (z ? Math.sign(z) * 0.25 : 0)], [s * (W + 0.85), 0.2, z]], 0.028, 5), 0x3a2a18); }
  f.add('cloth', box(0.9, 0.14, 2.0, 0.06), 0x54422c, [-0.6, 0.07, -0.4]); f.add('cloth', lathe([[0.18, -0.4], [0.19, 0.4]], 12), C.dred, [-0.6, 0.24, -1.2], [0, 0, H]); barrel(f.in([0.9, 0, -1.1]), 0.6, 0.26, r);
}
function sarcophagus(f, p, r) {
  const slid = r() < 0.4;
  f.add('slab', box(2.3, 0.22, 3.9, 0.06), [0.46, 0.45, 0.41], [0, 0.11, 0]); f.add('slab', box(1.9, 0.72, 3.45, 0.04), [0.56, 0.55, 0.5], [0, 0.58, 0]); f.add('rock', box(2.12, 0.1, 3.68, 0.03), C.stone, [0, 0.27, 0]); f.add('rock', box(2.12, 0.1, 3.68, 0.03), C.stone, [0, 0.9, 0]);
  for (const s of [-1, 1]) for (let i = 0; i < 6; i++) { const z = -1.4 + i * 0.56; f.add('rock', archBand(0.17, 0.22, 0.06, 0.06, 0.015, 6), C.stone, [s * 0.96, 0.52, z], [0, H, 0]); f.add('rock', box(0.06, 0.24, 0.07), C.stone, [s * 0.96, 0.42, z - 0.22]); f.add('rock', box(0.06, 0.24, 0.07), C.stone, [s * 0.96, 0.42, z + 0.22]); }
  const lid = f.in([slid ? 0.36 : 0, 1.05, 0], [0, slid ? 0.11 : 0, 0]);
  lid.add('slab', box(2.16, 0.16, 3.74, 0.06), [0.6, 0.59, 0.54], [0, 0, 0]); lid.add('slab', box(1.86, 0.1, 3.44, 0.05), [0.6, 0.59, 0.54], [0, 0.12, 0]);
  // the one inside, carved as they lay
  lid.add('rock', box(0.72, 0.12, 0.6, 0.05), C.stone, [0, 0.22, -1.32]); lid.add('rock', ball(0.22, 2), C.pale, [0, 0.4, -1.3], [0, 0, 0], [0.95, 0.9, 1.1]);
  lid.add('rock', lathe([[0.1, -1.25], [0.19, -1.1], [0.2, -0.5], [0.24, 0.1], [0.34, 0.6], [0.32, 0.86], [0.12, 1.02]], 24, { flute: [11, 0.1] }), C.pale, [0, 0.3, 0.02], [-H, 0, 0], [1, 1, 0.55]);
  for (const s of [-1, 1]) lid.add('rock', tube([[s * 0.3, 0.34, -0.75], [s * 0.33, 0.4, -0.35], [s * 0.04, 0.53, -0.42]], 0.07, 8), C.pale);
  lid.add('rock', box(0.06, 0.04, 1.2), C.stone, [0, 0.53, 0.18]); lid.add('rock', box(0.34, 0.045, 0.07), C.stone, [0, 0.54, -0.3]); for (const s of [-1, 1]) lid.add('rock', ball(0.11, 1), C.pale, [s * 0.1, 0.34, 1.34], [-0.4, 0, 0], [0.8, 1.2, 0.8]);
  if (slid) { f.add('stuff', box(1.6, 0.05, 3.1), 0x050505, [0, 0.93, 0]); bone(f, [-0.8, 0.98, -0.6], [-0.7, 0.98, 0.3]); }
}
function bones(f, r) {
  for (let i = 0; i < 9; i++) { const x = r() * 1.8 - 0.9, z = r() * 1.8 - 0.9, a = r() * TAU, l = 0.25 + r() * 0.3; if (i % 3 === 0) skull(f, [x, 0.02, z], [(r() - 0.5) * 0.9, a, (r() - 0.5) * 0.9]); else bone(f, [x - Math.sin(a) * l, 0.05, z - Math.cos(a) * l], [x + Math.sin(a) * l, 0.05 + r() * 0.2, z + Math.cos(a) * l], 0.022 + r() * 0.016); }
  for (let i = 0; i < 4; i++) f.add('marble', torus(0.3 - i * 0.02, 0.022, 16, 5, Math.PI), C.bone, [0.2, 0, -0.2 + i * 0.13], [0, 0.3, 0]);
  for (let i = 0; i < 16; i++) f.add('marble', box(0.14, 0.03, 0.035, 0.008), C.bone, [(r() - 0.5) * 2.2, 0.02, (r() - 0.5) * 2.2], [0, r() * 3, 0]);
}
function rubble(f, p, r) {
  const s = p.s || 1;
  f.add('rock', rock(2 * s, 11, 0.22, 2), C.dstone, [0, -0.1, 0], [0, 0, 0], [1, 0.42, 0.95]);
  for (let i = 0; i < 46; i++) { const t = i * 2.4, k = 0.3 + r() * 1.9, y = Math.max(0.08, (0.95 - k * 0.34) * s); if (i % 3) f.add('rock', rock(0.14 + r() * 0.24, i % 12, 0.34), [0x8a8070, 0x746c60, 0x625c52][i % 3], [Math.sin(t) * k * s, y, Math.cos(t) * k * s], [r() * 3, t, r() * 3], s); else f.add('slab', box((0.5 + r() * 0.6) * s, (0.24 + r() * 0.24) * s, (0.36 + r() * 0.3) * s, 0.05), [0.56, 0.52, 0.46], [Math.sin(t) * k * s, y, Math.cos(t) * k * s], [(r() - 0.5) * 1.1, t, (r() - 0.5) * 1.1]); }
  f.add('cloth', sheet((u, v) => [(-0.4 + u * 1.6) * s, (1.02 - v * 0.55 + Math.sin(u * 8) * 0.04) * s, (0.3 + v * 1.7 + Math.sin(v * 7) * 0.06) * s], 8, 8), C.dred);
  f.add('timber', box(0.3, 3.6 * s, 0.3, 0.05), 0x3c2a1a, [-0.9 * s, 1.15 * s, 0], [0.5, 0.3, 0.8]); f.add('timber', box(0.24, 2.4 * s, 0.24, 0.04), 0x2e2014, [0.7 * s, 0.7 * s, -0.9 * s], [-1.1, -0.6, 0.3]);
  if (s > 1) { const c = f.in([1.2, 1.2, -0.6], [1.1, 0.3, 0]); c.add('gold', torus(0.95, 0.07, 40, 7), C.gold); c.add('gold', torus(0.55, 0.045, 30, 6), C.gold, [0, 0, 0.22]); for (let i = 0; i < 8; i++) { const a = i * TAU / 8; c.add('gold', tube([[Math.cos(a) * 0.95, Math.sin(a) * 0.95, 0], [Math.cos(a) * 0.55, Math.sin(a) * 0.55, 0.22]], 0.03, 5), C.brass); c.add('marble', lathe([[0.04, 0], [0.04, 0.2]], 8), C.wax, [Math.cos(a) * 0.95, Math.sin(a) * 0.95, 0.06], [H, 0, 0]); } }
}
function altar(f) {
  f.add('slab', box(2.1, 0.2, 4.5, 0.06), [0.46, 0.45, 0.42], [0, 0.1, 0]); f.add('slab', box(1.5, 0.8, 3.8, 0.04), [0.58, 0.56, 0.5], [0, 0.6, 0]); f.add('rock', box(1.84, 0.14, 4.2, 0.04), C.pale, [0, 1.06, 0]);
  for (const s of [-1, 1]) for (let i = 0; i < 6; i++) { const z = -1.55 + i * 0.62; f.add('rock', archBand(0.18, 0.28, 0.07, 0.07, 0.02, 7), C.stone, [s * 0.76, 0.55, z], [0, H, 0]); }
  f.add('cloth', box(1.9, 0.02, 2.2), C.white, [0, 1.14, 0]); for (const s of [-1, 1]) f.add('cloth', sheet((u, v) => [s * (0.94 + v * 0.05 + Math.sin(u * 30) * 0.02 * v), 1.14 - v * 0.6 - (u > 0.4 && u < 0.6 ? v * 0.14 : 0), -1.1 + u * 2.2], 22, 3), C.white);
  for (const s of [-1.75, -1.3, 1.3, 1.75]) { f.add('iron', lathe([[0.11, 0], [0.03, 0.04], [0.025, 0.2], [0.07, 0.23]], 10), C.pewter, [0, 1.13, s]); candle(f, [0, 1.36, s], 0.34, 0.045, 0x80c8ff); }
  skull(f, [0.1, 1.15, 0.45], [0, 1.4, 0]); const b = f.in([0, 1.16, -0.35], [0, 0.2, 0]); b.add('cloth', box(0.6, 0.04, 0.44), C.black, [0, 0, 0]); for (const s of [-1, 1]) b.add('marble', box(0.27, 0.05, 0.4, 0.018), C.cream, [s * 0.14, 0.035, 0], [0, 0, -s * 0.12]);
  goblet(f, [-0.2, 1.15, 0.05], C.brass);
}
function cottage(f, p, r) {
  const w = p.hw - 0.3, d = p.hd - 0.3, h = 3, beam = 0x2e2016, plaster = 0xb8ad94;
  f.add('wall', box(w * 2 + 0.3, 1.0, d * 2 + 0.3, 0.06), [0.85, 0.82, 0.76], [0, 0.4, 0]);
  f.add('stuff', box(w * 2, h - 0.3, d * 2), plaster, [0, 2.05, 0]);
  for (const x of [-w, -w * 0.36, w * 0.36, w]) for (const z of [-d, d]) f.add('timber', box(0.18, h - 0.3, 0.1), beam, [x, 2.05, z * 1.005]);
  for (const z of [-d, -d / 3, d / 3, d]) for (const x of [-w, w]) f.add('timber', box(0.1, h - 0.3, 0.18), beam, [x * 1.005, 2.05, z]);
  for (const y of [0.98, 2.3, 3.5]) { for (const z of [-d, d]) f.add('timber', box(w * 2 + 0.18, 0.18, 0.12), beam, [0, y, z * 1.008]); for (const x of [-w, w]) f.add('timber', box(0.12, 0.18, d * 2 + 0.18), beam, [x * 1.008, y, 0]); }
  for (const s of [-1, 1]) for (const z of [-d, d]) f.add('timber', box(0.13, 1.55, 0.09), beam, [s * w * 0.68, 2.9, z * 1.012], [0, 0, s * 0.75]);
  // gable ends and the roof over them
  const rise = w * 0.92, eave = 3.55, out = w + 0.45, len = d + 0.45;
  for (const z of [-d + 0.03, d - 0.03]) { f.add('stuff', slab([[-w, eave], [w, eave], [0, eave + rise]], 0.1, 0), plaster, [0, 0, z]); f.add('timber', box(0.14, rise, 0.14), beam, [0, eave + rise / 2, z * 1.02]); f.add('timber', box(w, 0.12, 0.14), beam, [0, eave + rise * 0.45, z * 1.02]); }
  const slope = Math.atan2(rise, w), run = Math.hypot(out, out * rise / w);
  for (const s of [-1, 1]) {
    const roof = f.in([0, eave + rise + 0.06, 0], [0, 0, -s * slope]);
    for (let q = 0; q < 12; q++) for (let i = 0; i < 11; i++) { const z = -len + (i + 0.5 + (q % 2) * 0.5) * len * 2 / 11.5; roof.add('stuff', box(run / 12 + 0.07, 0.06, len * 2 / 11.5 - 0.03, 0.012), r() < 0.3 ? 0x3c4252 : r() < 0.5 ? 0x4a5062 : 0x434859, [s * (q + 0.5) * run / 12, 0.02 + q * 0.001, z], [0, 0, s * 0.045]); }
    for (const z of [-len, len]) roof.add('timber', box(run, 0.16, 0.09), beam, [s * run / 2, -0.03, z]);
  }
  f.add('timber', box(0.2, 0.16, len * 2 + 0.1), beam, [0, eave + rise + 0.12, 0]);
  for (const s of [-1, 1]) { const win = f.in([s * w * 0.66, 1.85, d + 0.02]); win.add('glow', box(0.74, 0.86, 0.03), 0xd8a050, [0, 0, 0]); for (const x of [-0.4, 0, 0.4]) win.add('timber', box(x ? 0.1 : 0.05, 0.96, 0.08), beam, [x, 0, 0.02]); for (const y of [-0.46, 0, 0.46]) win.add('timber', box(0.9, y ? 0.1 : 0.05, 0.08), beam, [0, y, 0.02]); win.add('timber', box(1.06, 0.1, 0.22), beam, [0, -0.55, 0.06]); foliage(win, [0, -0.52, 0.14], 0.14, 40, [C.leaf, C.leaf2], 0.1, 3, [3.2, 0.8, 1]); for (let i = 0; i < 6; i++) win.add('stuff', bloom(0.055), FLOWERS[0][i % 3], [-0.4 + i * 0.16, -0.42 + r() * 0.08, 0.18]);
    for (const q of [-1, 1]) win.add('wood', box(0.3, 0.92, 0.06), [0.45, 0.62, 0.42], [q * 0.62, 0, 0.03]); }
  const door = f.in([0, 1.85, d + 0.03]); door.add('wood', slab([[-0.55, -0.95], [0.55, -0.95], ...pointed(0.55, 0.62, 7).reverse().map(([x, y]) => [x, y + 0.45])], 0.1, 0.02), [0.5, 0.55, 0.38], [0, 0, 0]);
  door.add('rock', archBand(0.55, 0.62, 0.16, 0.18, 0.03, 8), C.stone, [0, 0.45, 0.01]); for (const s of [-1, 1]) door.add('rock', box(0.16, 1.42, 0.18), C.stone, [s * 0.63, -0.25, 0.01]);
  for (const y of [-0.55, 0.3]) door.add('iron', box(0.85, 0.07, 0.03), C.iron, [-0.08, y, 0.07]); door.add('iron', torus(0.07, 0.014, 14, 5), C.iron, [0.3, -0.12, 0.08]); f.add('rock', box(1.5, 0.16, 0.7, 0.04), C.dstone, [0, 0.82, d + 0.4]);
  const c = f.in([w * 0.55, 0, -d * 0.4]); c.add('wall', box(0.66, 3.6, 0.66, 0.05), [0.75, 0.68, 0.6], [0, h + 1.7, 0]); c.add('rock', box(0.82, 0.16, 0.82, 0.04), C.stone, [0, h + 3.55, 0]); for (const x of [-0.16, 0.16]) c.add('stuff', lathe([[0.12, 0], [0.1, 0.34], [0.12, 0.36], [0.08, 0.36]], 10), C.terra, [x, h + 3.62, 0]);
}
function ruinedHouse(f, p, r) {
  const w = p.hw - 0.3, d = p.hd - 0.3;
  const wallRun = (x0, z0, x1, z1, hs) => { const len = Math.hypot(x1 - x0, z1 - z0), n = Math.round(len / 0.6), yaw = Math.atan2(x1 - x0, z1 - z0) - H; for (let i = 0; i < n; i++) { const t = (i + 0.5) / n, top = hs * (1 - 0.55 * t) + r() * 0.5; for (let q = 0; q * 0.32 < top; q++) f.add('rock', box(len / n + 0.02, 0.31, 0.42, 0.06), [0x8a8272, 0x7a7264, 0x968c7a][(i + q) % 3], [x0 + (x1 - x0) * t + (q % 2) * 0.12, 0.16 + q * 0.32, z0 + (z1 - z0) * t], [0, yaw, (r() - 0.5) * 0.05]); } };
  wallRun(-w, -d, -w, d, 3); wallRun(-w, -d, w, -d, 2.4);
  f.add('timber', box(0.26, 4.4, 0.26, 0.04), 0x2e2014, [0.6, 1.5, 0.4], [0.3, 0.4, 1]); f.add('timber', box(0.24, 4, 0.24, 0.04), 0x241810, [-0.6, 1.6, -0.6], [1, 0.4, 0.2]);
  for (let i = 0; i < 24; i++) f.add('rock', rock(0.14 + r() * 0.24, i % 9, 0.3), C.dstone, [w * 0.6 + (r() - 0.5) * 2.4, 0.12 + r() * 0.3, d * 0.5 + (r() - 0.5) * 1.8], [r() * 3, r() * 3, r() * 3]);
  foliage(f, [-w + 0.4, 0.4, d * 0.6], 0.55, 130, [C.leaf, C.leaf3], 0.16, 5, [1, 0.7, 1.3]);
}
function kennel(f, p, r) {
  const W = 5.2, D = 3.4;
  for (let i = 0; i < 16; i++) for (const z of [-D / 2, D / 2]) f.add('wood', box(W / 16 - 0.02, 1.8, 0.08), [0.8 + r() * 0.2, 0.7, 0.55], [-W / 2 + (i + 0.5) * W / 16, 0.9, z]);
  for (let i = 0; i < 10; i++) f.add('wood', box(0.08, 1.8, D / 10 - 0.02), [0.78, 0.68, 0.55], [W / 2, 0.9, -D / 2 + (i + 0.5) * D / 10]);
  for (const z of [-D / 2, -0.56, 0.56, D / 2]) f.add('wood', box(0.14, 1.9, 0.14), DARK, [-W / 2, 0.95, z]);
  for (const x of [-W / 2, 0, W / 2]) for (const z of [-D / 2, D / 2]) f.add('wood', box(0.16, 1.95, 0.16), DARK, [x, 0.97, z]);
  f.add('wood', box(0.12, 0.62, 1.1), DARK, [-W / 2, 1.6, 0]); f.add('stuff', box(0.02, 1.4, 1.1), 0x0a0806, [-W / 2 + 0.3, 0.7, 0]);
  const rise = 0.8, a = Math.atan2(rise, D / 2 + 0.35), run = Math.hypot(rise, D / 2 + 0.35);
  for (const s of [-1, 1]) { const roof = f.in([0, 1.86 + rise, 0], [s * a, 0, 0]); for (let i = 0; i < 20; i++) roof.add('wood', box(W / 20 + 0.01, 0.07, run), [0.5 + r() * 0.2, 0.4, 0.32], [-W / 2 - 0.15 + (i + 0.5) * (W + 0.3) / 20, 0.03 * (i % 2), s * run / 2]); }
  for (const x of [-W / 2, W / 2]) f.add('wood', slab([[-D / 2, 0], [D / 2, 0], [0, rise - 0.08]], 0.09, 0.01), DARK, [x, 1.82, 0], [0, H, 0]);
  for (let i = 0; i < 70; i++) f.add('stuff', box(0.3, 0.012, 0.02, 0), C.straw, [-W / 2 - 0.4 + (r() - 0.5), 0.03 + r() * 0.08, (r() - 0.5) * 1.6], [(r() - 0.5) * 0.3, r() * 3, 0]);
  f.add('iron', lathe([[0.16, 0], [0.24, 0.1], [0.2, 0.1], [0.14, 0.04]], 14), C.pewter, [-W / 2 - 0.45, 0, 1.0]); chain(f, [-W / 2 - 0.06, 0.6, -0.75], [-W / 2 - 0.9, 0.04, -1.1], C.iron, 0.11);
  bone(f, [-W / 2 - 0.8, 0.04, 0.3], [-W / 2 - 0.5, 0.04, 0.55], 0.022);
}
function ruingate(f, p, r) {
  for (const s of [-1, 1]) {
    for (let q = 0; q < 9 + s; q++) f.add('rock', box(1.55 - (q % 2) * 0.12, 0.4, 1.55 - ((q + 1) % 2) * 0.12, 0.07), [0x6e6858, 0x5e594c, 0x787060][(q + s + 3) % 3], [s * 4.2 + (r() - 0.5) * 0.08, 0.2 + q * 0.4, (r() - 0.5) * 0.08], [0, (r() - 0.5) * 0.1, s * q * 0.004]);
    const top = (9 + s) * 0.4; f.add('rock', box(1.95, 0.24, 1.95, 0.07), C.dstone, [s * 4.24, top + 0.12, 0], [0, 0.1, s * 0.06]); f.add('rock', rock(0.45, 7 + s, 0.3), C.dstone, [s * 4.2, top + 0.55, 0]);
    foliage(f, [s * 4.45, 0.3, 0.65], 0.85, 220, [C.leaf3, C.leaf, C.moss], 0.18, 9 + s, [1.3, 0.62, 1]); foliage(f, [s * 4.0, top + 0.1, 0.5], 0.55, 120, [C.moss, C.leaf3], 0.16, 4 + s, [1.3, 0.55, 1.2]);
    for (let i = 0; i < 5; i++) { const x = s * 4.2 + (r() - 0.5) * 1.2, len = 1 + r() * 2; f.add('leaf', tube([[x, top, 0.82], [x + 0.14, top - len * 0.5, 0.84], [x - 0.08, top - len, 0.8]], 0.012, 4), C.leaf3); for (let k = 0; k < len * 9; k++) f.add('leaf', leaf(0.13, 0.1), r() < 0.5 ? C.leaf : C.moss, [x + (r() - 0.5) * 0.24, top - r() * len, 0.84], [-1.2 + (r() - 0.5), r() * 0.8 - 0.4, r() * 2]); }
  }
  f.add('timber', box(7.4, 0.42, 0.52, 0.06), 0x2e2014, [-0.2, 3.72, 0], [0, 0, 0.06]);
  if (p.dark) {
    f.add('stuff', box(7, 4.2, 0.15), 0x050504, [0, 1.5, -0.75]);
    for (let i = 0; i < 10; i++) f.add('iron', tube([[-3.15 + i * 0.7, 0, -0.4], [-3.15 + i * 0.7, 3.5, -0.4]], 0.06, 7), 0x3a2a20);
    for (const y of [0.9, 2.6]) f.add('iron', box(7, 0.14, 0.1), 0x3a2a20, [0, y, -0.4]);
    foliage(f, [0, 4.7, -1.6], 1.6, 520, [C.leaf3, C.leaf, C.moss], 0.3, 21, [3.2, 1.1, 1.3]);
  } else for (const s of [-1, 1]) {
    const g = f.in([s * 3.4, 0, 0.5], [0, -s * 1.15, 0]);
    for (let i = 0; i < 6; i++) { const x = -s * i * 0.34; g.add('iron', tube([[x, 0.1, 0], [x, 2.7 - (i % 3) * 0.14, 0]], 0.045, 6), 0x3a2a20); g.add('iron', lathe([[0.03, 0], [0.08, 0.09], [0, 0.28]], 4), 0x3a2a20, [x, 2.7 - (i % 3) * 0.14, 0]); }
    for (const y of [0.45, 2.2]) g.add('iron', box(1.95, 0.11, 0.08), 0x3a2a20, [-s * 0.85, y, 0]);
  }
}
function midden(f, p, r) {
  const s = p.s || 1;
  f.add('stuff', rock(1.6 * s, 5, 0.2, 2), 0x35291a, [0, -0.1 * s, 0], [0, 0, 0], [1.05, 0.55, 0.95]); f.add('stuff', rock(0.95 * s, 9, 0.24, 2), 0x443c22, [0.6 * s, 0.4 * s, 0.2], [0, 1, 0], [1, 0.7, 0.9]);
  for (let i = 0; i < 70; i++) {
    const t = i * 2.4, k = Math.sqrt(r()) * 1.55, x = Math.sin(t) * k * s, z = Math.cos(t) * k * s, y = Math.max(0.04, (0.92 - k * k * 0.34) * s), rot = [r() * 3, t, r() * 3];
    if (i % 7 === 0) f.add('stuff', leaf(0.4, 0.3, 0.4), 0x55662a, [x, y, z], [(r() - 0.5), t, (r() - 0.5)]);
    else if (i % 7 === 1) bone(f, [x - 0.2, y, z], [x + 0.18, y + 0.1, z + 0.1], 0.02);
    else if (i % 7 === 2) f.add('wood', box(0.08, 0.05, 0.7 * s), DARK, [x, y, z], [(r() - 0.5), t, (r() - 0.5)]);
    else if (i % 7 === 3) f.add('stuff', lathe([[0.1, 0], [0.19, 0.12], [0.14, 0.24], [0.17, 0.28]], 9, { arc: Math.PI * 1.5, cap: false }), C.terra, [x, y - 0.08, z], rot);
    else f.add('stuff', rock(0.07 + r() * 0.14, i % 8, 0.35), [0x52482a, 0x3a3018, 0x5c4a28, 0x44501c, 0x6a5a40][i % 5], [x, y, z], rot, [1, 0.6, 1]);
  }
  barrel(f.in([1.3 * s, 0.12, -0.5 * s], [1.3, 0.5, 0.2]), 0.8, 0.3, r, false); if (s > 0.8) f.add('wood', torus(0.4, 0.05, 18, 5, Math.PI * 1.7), DARK, [-1.1 * s, 0.4 * s, 0.7 * s], [0.6, 0.4, 0.2]);
}
function signpost(f, p) {
  f.add('rock', rock(0.28, 2, 0.3), C.dstone, [0, 0.04, 0], [0, 0, 0], [1, 0.55, 1]); f.add('timber', box(0.17, 2.55, 0.17, 0.03), 0x4a3320, [0, 1.27, 0]); f.add('iron', lathe([[0.14, 0], [0.03, 0.14], [0.055, 0.19], [0, 0.26]], 4), C.iron, [0, 2.54, 0], [0, H / 2, 0]);
  const arm = (y, ry, w) => { const g = f.in([0, y, 0.02], [0, ry, 0]); g.add('wood', slab([[-0.12, -0.16], [w, -0.16], [w + 0.22, 0], [w, 0.16], [-0.12, 0.16]], 0.07, 0.012), [0.75, 0.62, 0.45], [0, 0, 0.09]); for (let i = 0; i < 5; i++) g.add('stuff', box(0.1 + (i % 2) * 0.05, 0.035, 0.005, 0), 0x1c1208, [0.16 + i * w * 0.17, 0.01, 0.128]); g.add('iron', ball(0.022, 1), C.iron, [0, 0, 0.13]); };
  arm(2.12, p.west ? Math.PI - 0.3 : 0.28, 1.05); arm(1.7, p.west ? -0.9 : 2.2, 0.8);
}
function journal(f) {
  const g = f.in([0, 0.06, 0], [0, 0.5, 0]);
  g.add('cloth', box(0.62, 0.035, 0.46, 0.012), 0x4a2418, [0, 0, 0]);
  for (const s of [-1, 1]) { g.add('marble', box(0.28, 0.05, 0.42, 0.018), C.cream, [s * 0.145, 0.035, 0], [0, 0, -s * 0.09]); for (let i = 0; i < 7; i++) g.add('stuff', box(0.2 - (i % 3) * 0.03, 0.001, 0.016, 0), 0x2a1c10, [s * 0.14, 0.064 - s * 0.0, -0.15 + i * 0.05], [0, 0, -s * 0.09]); }
  g.add('cloth', box(0.03, 0.004, 0.62, 0), C.red, [0.02, 0.066, 0.08]);
}
function wagon(f, p, r) {
  for (let i = 0; i < 9; i++) f.add('wood', box(0.18, 0.09, 3.1), [0.7 + r() * 0.25, 0.6, 0.45], [-0.76 + i * 0.19, 0.9, 0]);
  for (const s of [-1, 1]) {
    for (const y of [1.08, 1.34]) f.add('wood', box(0.08, 0.18, 3.1), DARK, [s * 0.88, y, 0]); for (const z of [-1.45, -0.5, 0.5, 1.45]) f.add('wood', box(0.12, 0.62, 0.12), DARK, [s * 0.9, 1.16, z]);
    for (const z of [-0.95, 0.95]) { const w = f.in([s * 1.06, 0.62, z], [0, H, 0]); w.add('wood', torus(0.55, 0.065, 26, 6), [0.6, 0.48, 0.36]); w.add('iron', torus(0.62, 0.022, 30, 4), C.iron); for (let i = 0; i < 6; i++) w.add('wood', box(0.07, 1.1, 0.055), DARK, [0, 0, 0], [0, 0, i * Math.PI / 6]); w.add('wood', lathe([[0.13, -0.11], [0.09, 0.11]], 10), DARK, [0, 0, 0], [H, 0, 0]); }
    f.add('wood', tube([[s * 0.42, 0.85, 1.5], [s * 0.36, 0.62, 3.0]], 0.05, 7), DARK);
  }
  for (const z of [-1.55, 1.55]) f.add('wood', box(1.8, 0.45, 0.08), DARK, [0, 1.17, z]);
  if (p.type === 'wagon') { for (const z of [-1.3, 0, 1.3]) f.add('wood', torus(0.9, 0.035, 24, 5, Math.PI), DARK, [0, 1.42, z]); f.add('cloth', sheet((u, v) => [Math.cos(u * Math.PI) * (0.94 - Math.sin(v * 9) ** 2 * 0.02), 1.42 + Math.sin(u * Math.PI) * (0.96 - Math.sin(v * 9) ** 2 * 0.04), -1.45 + v * 2.9], 14, 12), 0xa89876); }
  else { f.add('stuff', ball(0.8, 2), C.straw, [0, 1.1, 0], [0, 0, 0], [1, 0.55, 1.6]); for (let i = 0; i < 160; i++) f.add('stuff', box(0.34, 0.012, 0.016, 0), r() < 0.5 ? C.straw : 0x9a7c34, [(r() - 0.5) * 1.6, 1.12 + r() * 0.42, (r() - 0.5) * 2.7], [(r() - 0.5) * 0.8, r() * 3, (r() - 0.5) * 0.8]); }
}
/** A giant of the rose garden or the back woods, and the bits a map seldom asks for. */
function hedge(f, p, r) { for (let i = 0; i < 7; i++) { const x = -p.hw + (i + 0.5) * p.hw * 2 / 7; f.add('leaf', ball(0.8, 2), C.leaf3, [x, 0.75, 0], [0, 0, 0], [1.1, 1 + r() * 0.2, 1.15]); foliage(f, [x, 0.8, 0], 0.95, 150, [C.leaf3, C.leaf], 0.2, i + 3, [1.05, 1.05, 1.1]); } for (let i = 0; i < 12; i++) f.add('stuff', bloom(0.11), 0xe4e0ec, [(r() * 2 - 1) * p.hw, 0.6 + r() * 1.1, 0.95 + r() * 0.1], [0.9, r() * 3, 0]); }
function tree(f, r) {
  f.add('timber', tube([[0, 0, 0], [0.08, 1.4, 0.03], [-0.04, 2.8, -0.05], [0.02, 3.8, 0]], t => 0.34 - t * 0.16, 10), 0x55504a);
  for (let i = 0; i < 7; i++) { const a = i * 0.9, y = 2.6 + (i % 3) * 0.5, e = [Math.sin(a) * 1.3, y + 1.5, Math.cos(a) * 1.3]; f.add('timber', tube([[0, y, 0], [e[0] * 0.55, y + 0.95, e[2] * 0.55], e], t => 0.13 * (1 - t * 0.75), 7), 0x55504a); foliage(f, e, 0.72, 150, [0xc8c8da, 0xe0dcea, 0xb4b6c8], 0.17, i + 11, [1.1, 0.75, 1.1]); }
}
function banner(f) { f.add('wood', tube([[0, 0, 0], [0, 4, 0]], 0.065, 8), DARK); f.add('wood', tube([[0, 3.82, 0], [1.15, 3.82, 0]], 0.035, 6), DARK); f.add('gold', lathe([[0.03, 0], [0.09, 0.1], [0, 0.26]], 8), C.brass, [0, 3.98, 0]); f.add('cloth', sheet((u, v) => [0.08 + u * 1.02, 3.8 - v * (1.5 + (Math.abs(u - 0.5) < 0.2 ? -0.24 * (1 - Math.abs(u - 0.5) * 5) : 0)), Math.sin(u * 7 + v * 3) * 0.05 * v], 10, 8), 0x7a3a1c); f.add('gold', slab([[0, -0.2], [0.16, 0], [0, 0.22], [-0.16, 0]], 0.03, 0.008), C.brass, [0.6, 3.1, 0.04]); }

/** Stands one thing from the layout. Returns false for anything it does not know, which the game's own shapes then draw. */
export function dress(p, y, ctx) {
  const f = new Frame(p.x, y, p.z, p.rot || 0), r = rand((p.x * 91 + p.z * 17) | 0 || 7);
  switch (p.type) {
    case 'pillar': pillar(f, p); break;
    case 'column': column(f, p, r, ctx.under); break;
    case 'chandelier': chandelier(f, p); break;
    case 'candelabra': candelabra(f); break;
    case 'lantern': lantern(f); break;
    case 'table': (p.fine ? fineTable : plankTable)(f, p, r); break;
    case 'chairs': for (let i = 0; i < 4; i++) chair(f.in([0, 0, -p.hd + 0.7 + i * (p.hd * 2 - 1.4) / 3], [0, H + (r() - 0.5) * 0.2, 0]), C.blue); break;
    case 'armchair': case 'sofa': armchair(f, p.type === 'sofa' ? 3.1 : 1.0, p.x < -20 ? 0x2f4a2e : p.x > 20 ? 0x2a4266 : 0x6a1e26); break;
    case 'bookcase': bookcase(f, p, r); break;
    case 'desk': desk(f); break;
    case 'sideboard': sideboard(f, r); break;
    case 'harpsichord': harpsichord(f); break;
    case 'harp': harp(f); break;
    case 'plant': f.add('marble', lathe([[0.24, 0], [0.26, 0.05], [0.2, 0.1], [0.36, 0.3], [0.42, 0.55], [0.3, 0.74], [0.36, 0.82], [0.3, 0.8]], 20), 0x2c4668); f.add('gold', torus(0.42, 0.018, 28, 5), C.brass, [0, 0.55, 0], [H, 0, 0]); for (let i = 0; i < 22; i++) { const a = i * 2.4, k = 0.35 + (i % 4) * 0.16; f.add('leaf', sheet((u, v) => { const t = v, w = Math.sin(t * Math.PI * 0.92 + 0.12) * 0.09; return [(u - 0.5) * w * 2, t * (1.5 - k * 0.6) - t * t * k * 1.1, t * t * k * 1.6 + Math.abs(u - 0.5) * 0.06]; }, 2, 7, 0.004), [C.leaf, C.leaf2, 0x5c7c38][i % 3], [0, 0.76, 0], [0, a, 0]); } break;
    case 'throne': throne(f); break;
    case 'hearth': hearth(f); break;
    case 'statue': statue(f, p); break;
    case 'shrine': shrine(f); break;
    case 'urn': urn(f, p, r); break;
    case 'bench': bench(f); break;
    case 'fountain': fountain(f, p); break;
    case 'bed': bed(f, p, r); break;
    case 'topiary': topiary(f, p); break;
    case 'barrow': barrow(f, p, r); break;
    case 'irongate': irongate(f); break;
    case 'barrel': barrel(f, 1.12, 0.45, r); break;
    case 'cask': cask(f); break;
    case 'crates': crates(f, r); break;
    case 'winerack': winerack(f, p, r); break;
    case 'winch': winch(f); break;
    case 'gibbet': gibbet(f); break;
    case 'cell': cell(f, p, r); break;
    case 'rack': rack(f, r); break;
    case 'hooks': hooks(f, p, r); break;
    case 'slab': mortuary(f, p, r); break;
    case 'vat': vat(f, r); break;
    case 'cauldron': cauldron(f); break;
    case 'campfire': campfire(f, r); break;
    case 'tent': tent(f, r); break;
    case 'sarcophagus': sarcophagus(f, p, r); break;
    case 'bones': bones(f, r); break;
    case 'rubble': rubble(f, p, r); break;
    case 'altar': altar(f); break;
    case 'house': (p.fine ? cottage : p.ruin ? ruinedHouse : cottage)(f, p, r); break;
    case 'kennel': kennel(f, p, r); break;
    case 'ruingate': ruingate(f, p, r); break;
    case 'midden': midden(f, p, r); break;
    case 'signpost': signpost(f, p); break;
    case 'journal': journal(f); break;
    case 'wagon': case 'cart': wagon(f, p, r); break;
    case 'hedge': hedge(f, p, r); break;
    case 'tree': tree(f, r); break;
    case 'banner': banner(f); break;
    case 'puddle': { const s = p.s || 1, col = p.c || (ctx.wet ? 0x2a3010 : 0x3c4418); f.add('water', spill(s * 0.42, p.x * 7 + p.z | 0, 0.34), col, [0, 0.022, 0], [0, p.x, 0], [1.1, 1, 0.82]); f.add('stuff', spill(s * 0.5, p.x * 7 + p.z | 0, 0.34), 0x1e1a0c, [0, 0.008, 0], [0, p.x, 0], [1.1, 1, 0.82]); for (let i = 0; i < 9; i++) f.add('water', ball(0.02 + r() * 0.04, 1), col, [(r() - 0.5) * s * 0.6, 0.02, (r() - 0.5) * s * 0.5], [0, 0, 0], [1, 0.45, 1]); break; }
    default: return false;
  }
  return true;
}
