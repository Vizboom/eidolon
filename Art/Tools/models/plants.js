// The trees, stones and grass the game plants by the hundred. Each comes back as one shape with the material of every corner marked.
import * as THREE from 'three';
import { Frame, buckets, KINDS, tube, rock, leaf, bloom, rand } from './kit.js';

const TAU = Math.PI * 2;
function grown(build) {
  const f = new Frame(0, 0, 0, 0, { part: 'x', floor: false }); build(f);
  const pos = [], nor = [], col = [], uv = [], kind = [];
  for (const [key, b] of buckets) if (key.startsWith('x_')) { const k = KINDS.indexOf(key.slice(2)); for (const [to, from] of [[pos, b.pos], [nor, b.nor], [col, b.col], [uv, b.uv]]) for (const v of from) to.push(v); for (let i = 0; i < b.pos.length / 3; i++) kind.push(k); buckets.delete(key); }
  const g = new THREE.BufferGeometry(); for (const [n, a, w] of [['position', pos, 3], ['normal', nor, 3], ['color', col, 3], ['uv', uv, 2], ['kind', kind, 1]]) g.setAttribute(n, new THREE.Float32BufferAttribute(a, w)); return g;
}

/** A spray of leaves round the end of a bough. */
function crown(f, at, R, n, cols, size, r) {
  for (let i = 0; i < n; i++) {
    const y = 1 - 2 * (i + 0.5) / n, a = i * 2.39996, q = Math.sqrt(1 - y * y), k = R * (0.45 + r() * 0.62);
    f.add('leaf', leaf(size * (0.8 + r() * 0.45), size * 0.6), cols[r() * cols.length | 0], [at[0] + Math.sin(a) * q * k, at[1] + y * k * 0.72, at[2] + Math.cos(a) * q * k], [(r() - 0.4) * 1.5, a + (r() - 0.5) * 2, (r() - 0.5) * 1.4]);
  }
}

export const oak = leafColour => grown(f => {
  const r = rand(311), bark = 0x3e3024, base = new THREE.Color(leafColour), cols = [0.55, 0.75, 0.95, 1.15].map(k => base.clone().multiplyScalar(k).getHex());
  f.add('timber', tube([[0, -0.1, 0], [0.06, 0.8, 0.03], [-0.05, 1.7, -0.02], [0.03, 2.6, 0.04]], t => 0.34 - t * 0.14 + Math.max(0, 0.14 - t) * 1.6, 10), bark);
  for (let i = 0; i < 5; i++) { const a = i * TAU / 5 + 0.3; f.add('timber', tube([[Math.sin(a) * 0.14, 0.34, Math.cos(a) * 0.14], [Math.sin(a) * 0.55, -0.04, Math.cos(a) * 0.55]], t => 0.13 * (1 - t * 0.7), 6), bark); }
  const ends = [[0, 4.75, 0], [1.25, 3.9, 0.4], [-1.2, 3.7, -0.5], [0.3, 3.6, -1.3], [-0.4, 3.9, 1.25], [0.95, 4.55, -0.55], [-0.85, 4.6, 0.45], [1.35, 3.25, -0.7], [-1.3, 3.15, 0.7]];
  ends.forEach((e, i) => {
    const y = 1.9 + (i % 4) * 0.22, mid = [e[0] * 0.45, (y + e[1]) / 2 + 0.25, e[2] * 0.45];
    f.add('timber', tube([[0, y, 0], mid, e], t => 0.14 * (1 - t * 0.82), 6, 9), bark);
    f.add('timber', tube([mid, [mid[0] + (r() - 0.5), mid[1] + 0.5 + r() * 0.4, mid[2] + (r() - 0.5)]], 0.035, 5), bark);
    crown(f, e, i < 5 ? 1.05 : 0.85, i < 5 ? 130 : 90, cols, 0.34, r);
  });
});

export const pine = () => grown(f => {
  const r = rand(77), greens = [0x22341f, 0x2b4226, 0x35502c, 0x1c2c1c];
  f.add('timber', tube([[0, -0.1, 0], [0, 3.5, 0], [0, 6.5, 0]], t => 0.24 * (1 - t * 0.85) + 0.02, 8, 8), 0x3a2a1e);
  for (let q = 0; q < 12; q++) {
    const y = 1.25 + q * 0.45, R = 1.75 * (1 - q / 13.5), n = 13 - (q >> 2);
    for (let i = 0; i < n; i++) {
      const a = i * TAU / n + q * 0.7 + r() * 0.25, l = R * (0.85 + r() * 0.3);
      f.add('leaf', leaf(l, l * 0.42, -0.06), greens[r() * 4 | 0], [0, y + r() * 0.2, 0], [0.3 + r() * 0.2, a, (r() - 0.5) * 0.3]);
      f.add('leaf', leaf(l * 0.62, l * 0.3, 0.1), greens[r() * 4 | 0], [Math.sin(a + 0.25) * l * 0.25, y - 0.05, Math.cos(a + 0.25) * l * 0.25], [0.45, a + 0.3, (r() - 0.5) * 0.6]);
    }
  }
  for (let i = 0; i < 14; i++) f.add('leaf', leaf(0.45, 0.16), greens[i % 4], [0, 6.2 + i * 0.05, 0], [-1.1 + r() * 0.4, i * 2.4, 0]);
});

export const dead = () => grown(f => {
  const r = rand(19), bark = 0x4c4038;
  const limb = (from, dir, len, rad, depth) => {
    const mid = [from[0] + dir[0] * len * 0.5 + (r() - 0.5) * len * 0.3, from[1] + dir[1] * len * 0.5 + (r() - 0.5) * len * 0.2, from[2] + dir[2] * len * 0.5 + (r() - 0.5) * len * 0.3];
    const end = [from[0] + dir[0] * len, from[1] + dir[1] * len, from[2] + dir[2] * len];
    f.add('timber', tube([from, mid, end], t => rad * (1 - t * 0.55), depth ? 7 : 5, 6), bark);
    if (depth > 0) for (let i = 0; i < 3; i++) { const a = r() * TAU, up = 0.35 + r() * 0.6, q = Math.sqrt(1 - up * up); limb(i ? mid : end, [Math.sin(a) * q, up, Math.cos(a) * q], len * (0.55 + r() * 0.2), rad * 0.45, depth - 1); }
  };
  limb([0, -0.1, 0], [0.04, 0.999, 0.02], 2.5, 0.32, 0);
  for (let i = 0; i < 5; i++) { const a = i * TAU / 5, up = 0.62; limb([0.05, 1.6 + i * 0.2, 0], [Math.sin(a) * 0.78, up, Math.cos(a) * 0.78], 1.6 + r() * 0.5, 0.15, 2); }
  for (let i = 0; i < 5; i++) { const a = i * TAU / 5; f.add('timber', tube([[Math.sin(a) * 0.1, 0.3, Math.cos(a) * 0.1], [Math.sin(a) * 0.55, -0.04, Math.cos(a) * 0.55]], t => 0.12 * (1 - t * 0.7), 6), bark); }
});

export const stones = () => grown(f => {
  f.add('rock', rock(0.66, 3, 0.26, 2), 0x6b665f, [0, 0.18, 0], [0, 0.4, 0], [1.1, 0.72, 0.95]);
  f.add('rock', rock(0.34, 8, 0.3, 1), 0x5d5953, [0.62, 0.1, 0.4], [0.2, 1.2, 0], [1, 0.8, 1]);
  f.add('rock', rock(0.18, 5, 0.3, 1), 0x646058, [-0.55, 0.06, 0.45]);
  for (let i = 0; i < 16; i++) f.add('leaf', leaf(0.16, 0.12, 0.1), i % 2 ? 0x46561f : 0x394a1c, [Math.sin(i * 2.4) * (0.2 + (i % 5) * 0.06), 0.6 - (i % 5) * 0.06, Math.cos(i * 2.4) * (0.2 + (i % 5) * 0.06)], [0.3, i * 2.4, 0]);
});

export const tuft = () => grown(f => {
  const r = rand(5), cols = [0x5c6c30, 0x74803e, 0x4a5c28, 0x86844a];
  for (let i = 0; i < 26; i++) { const a = i * 2.4, k = (i % 7) * 0.028; f.add('leaf', leaf(0.3 + r() * 0.3, 0.035, 0.18), cols[r() * 4 | 0], [Math.sin(a) * k, 0, Math.cos(a) * k], [-1.45 + r() * 0.55, a, 0]); }
  for (let i = 0; i < 3; i++) { const a = i * 2.1; f.add('timber', tube([[0, 0, 0], [Math.sin(a) * 0.1, 0.42, Math.cos(a) * 0.1]], 0.005, 3), 0x7a7044); f.add('leaf', leaf(0.06, 0.05), 0xc8c0a0, [Math.sin(a) * 0.1, 0.42, Math.cos(a) * 0.1], [-0.5, a, 0]); }
});

/** A clump of the neat garden's flowers, in two colours. */
export const flowers = (a, b) => grown(f => {
  const r = rand(a & 1023);
  for (let i = 0; i < 16; i++) { const t = i * 2.4; f.add('leaf', leaf(0.3, 0.14, 0.3), i % 2 ? 0x54783a : 0x41602c, [Math.sin(t) * 0.05, 0.06 + r() * 0.22, Math.cos(t) * 0.05], [-0.35 - r() * 0.5, t, 0]); }
  [[0.1, 0.62, 0.08, a], [-0.18, 0.52, 0.02, b], [0.05, 0.46, -0.22, a], [0.2, 0.38, -0.02, b], [-0.06, 0.4, 0.2, a]].forEach(([x, y, z, c]) => { f.add('timber', tube([[x * 0.3, 0, z * 0.3], [x * 0.8, y * 0.7, z * 0.8], [x, y, z]], 0.012, 3), 0x3c5226); f.add('stuff', bloom(0.12), c, [x, y, z], [(r() - 0.5) * 0.8, r() * 6, (r() - 0.5) * 0.8]); });
});
