// Movement and combat animation. Every blow has a wind-up, a fast strike, a follow-through that carries past the target, and a slower recovery.
import * as THREE from 'three';
import { TEMPO } from './tempo.js';
const L = THREE.MathUtils.lerp, clamp = THREE.MathUtils.clamp, PI = Math.PI, V3 = THREE.Vector3, Q = THREE.Quaternion;

// A pose is a row of numbers:
//  0 twist  1 lean  2 roll | 3-5 right arm raise, swing, spread | 6 wrist | 7-9 left arm raise, swing, spread | 10 lunge  11 crouch  12 kick  13 spin
// Each move lists the end of its wind-up, the moment of contact and the end of its follow-through. Negative twist and swing turn to the fighter's right.
const MOVES = {
  slash: [[-0.75, -0.06, 0.06, -1.5, -1.05, 0, 0.1, -0.7, 0.2, 0.25, -0.1, 0.02], [0.1, 0.14, -0.04, -1.45, 0, 0, 1.4, -0.3, 0.2, 0.5, 0.3, 0], [0.7, 0.18, -0.08, -1, 0.8, 0, 1.75, 0.3, 0.1, 0.45, 0.34, 0]],
  backhand: [[0.7, 0.02, -0.04, -1.25, 0.85, 0, 0.5, 0.1, 0.1, 0.4, -0.05, 0.03], [-0.05, 0.12, 0.03, -1.5, 0, 0, 1.45, -0.4, 0.2, 0.4, 0.26, 0], [-0.7, 0.08, 0.07, -1.45, -0.95, 0, 1.3, -0.8, 0, 0.3, 0.3, 0]],
  chop: [[-0.25, -0.2, 0, -2.75, -0.1, 0, -0.45, -1.1, 0.1, 0.25, -0.12, 0], [0.08, 0.26, 0, -1.3, 0.1, 0, 1.25, -0.4, 0, 0.35, 0.34, 0.02], [0.2, 0.38, 0, -0.5, 0.3, 0, 1.15, 0.25, 0, 0.35, 0.36, 0.05]],
  thrust: [[-0.75, -0.04, 0, 0.35, -0.1, 0.1, -0.4, -0.9, 0.3, 0.2, -0.18, 0.03], [0.5, 0.2, 0, -1.42, -0.4, 0, 1.42, 0.1, 0.1, 0.4, 0.5, 0], [0.6, 0.24, 0, -1.4, -0.45, 0, 1.45, 0.3, 0.1, 0.45, 0.55, 0]],
  rise: [[-0.6, 0.24, 0.08, 0.35, -0.5, 0, 0.9, -0.5, 0.1, 0.3, -0.05, 0.1], [0.15, 0.02, -0.03, -1.2, 0, 0, 1.2, -0.2, 0.1, 0.4, 0.28, 0], [0.55, -0.16, -0.08, -2.5, 0.45, 0, 0.6, 0.2, 0, 0.5, 0.3, -0.03]],
  cleave: [[-1.05, -0.12, 0.12, -2.05, -0.75, 0, -0.35, 0, 0, 0, -0.16, 0.04], [0.05, 0.24, -0.06, -1.35, 0.15, 0, 1.25, 0, 0, 0, 0.42, 0], [0.95, 0.34, -0.14, -0.65, 0.75, 0, 1.6, 0, 0, 0, 0.5, 0.04]],
  recleave: [[0.95, -0.02, -0.1, -1.5, 0.95, 0, 0.1, 0, 0, 0, -0.1, 0.05], [-0.05, 0.22, 0.05, -1.4, 0.2, 0, 1.3, 0, 0, 0, 0.38, 0], [-0.95, 0.2, 0.14, -1.35, -0.45, 0, 1.35, 0, 0, 0, 0.46, 0]],
  overhead: [[-0.2, -0.32, 0, -3, 0.12, 0, -0.75, 0, 0, 0, -0.18, -0.02], [0.05, 0.34, 0, -1.15, 0.3, 0, 1.15, 0, 0, 0, 0.46, 0.03], [0.1, 0.52, 0, -0.5, 0.34, 0, 0.85, 0, 0, 0, 0.5, 0.1]],
  sweep: [[-1.15, 0.12, 0.1, -0.7, -0.55, 0, 0.3, 0, 0, 0, -0.1, 0.12], [0, 0.26, 0, -0.95, 0.25, 0, 1.2, 0, 0, 0, 0.36, 0.08], [1.1, 0.12, -0.12, -1.5, 0.7, 0, 1.3, 0, 0, 0, 0.44, 0]],
  bash: [[0.55, -0.04, 0, -0.3, -0.2, 0, 0.3, -1, 0.35, 0.1, -0.16, 0.05], [-0.65, 0.22, 0, 0.3, -0.2, 0, 0.5, -1.5, 0.5, 0, 0.52, 0], [-0.75, 0.26, 0, 0.4, -0.2, 0, 0.5, -1.55, 0.6, 0, 0.58, 0]],
  hook: [[0.6, 0, -0.05, -0.8, 0, 0, 0.3, -1.3, 0.95, 0.2, -0.1, 0.03], [-0.35, 0.16, 0.03, -0.5, -0.1, 0, 0.3, -1.5, 0.1, 0, 0.32, 0], [-0.8, 0.2, 0.08, -0.4, -0.2, 0, 0.3, -1.3, -0.4, 0, 0.36, 0]],
  kick: [[-0.3, 0.05, 0, -0.5, -0.2, 0, 0.3, -0.7, 0.2, 0.3, -0.08, 0.03, 0.6], [0.25, -0.24, 0, 0.2, -0.3, 0, 0.3, -0.9, 0.3, 0.5, 0.36, 0, -1.55], [0.2, -0.2, 0, 0.1, -0.3, 0, 0.3, -0.8, 0.3, 0.5, 0.4, 0, -1.4]],
  whirl: [[-0.9, 0, 0, -1.4, -0.7, 0, 1.2, 0, 0, 0, 0, 0.08, 0, -0.5], [0, 0.12, 0, -1.45, -0.35, 0, 1.45, 0, 0, 0, 0.1, 0.05, 0, 2.6], [0.4, 0.08, 0, -1.4, 0, 0, 1.45, 0, 0, 0, 0.1, 0.03, 0, PI * 2]],
  roar: [[0, 0.2, 0, -0.3, -0.3, -0.3, 0.3, -0.3, 0.3, 0.3, 0, 0.08], [0, -0.2, 0, -0.9, -1, -0.2, -0.2, -0.9, 1, 0.2, 0.08, -0.02], [0, -0.22, 0, -0.9, -1.1, -0.2, -0.2, -0.9, 1.1, 0.2, 0.08, -0.02]],
  stomp: [[0, -0.16, 0, -2.4, -0.2, 0, -0.4, -2.3, 0.2, 0, 0, -0.04, -0.9], [0, 0.34, 0, -0.7, -0.2, 0, 1, -0.7, 0.2, 0, 0.12, 0.1, 0], [0, 0.4, 0, -0.5, -0.2, 0, 1, -0.5, 0.2, 0, 0.12, 0.12, 0]],
  loose: [[-0.9, -0.03, 0, -1.45, 1.05, 0, 0.2, -1.52, 0.85, 0, 0, 0], [-0.95, -0.06, 0, -1.4, -0.5, 0, 0.2, -1.52, 0.9, 0, 0, 0], [-0.9, -0.05, 0, -1.1, -0.9, 0, 0.2, -1.45, 0.85, 0, 0, 0]],
  throw: [[-0.45, -0.1, 0, -2.1, -0.3, 0, -0.5, -1.2, 0.1, 0.1, -0.08, 0], [0.3, 0.16, 0, -1.55, 0, 0, 0.3, -0.5, 0.2, 0.3, 0.2, 0], [0.45, 0.2, 0, -1.35, 0.15, 0, 0.5, -0.2, 0.2, 0.35, 0.24, 0]],
  lift: [[0, 0.1, 0, -0.9, 0, 0, -0.6, -0.9, 0, 0.1, 0, 0.04], [0, -0.1, 0, -2.3, -0.25, 0, 0.6, -2.3, 0.25, 0, 0.04, -0.02], [0, -0.12, 0, -2.4, -0.4, 0, 0.7, -2.4, 0.4, 0, 0.04, -0.02]],
};
// Wardens throw their whole body into it.
const HEAVY = {
  haul: [[-0.9, -0.14, 0.14, -2.3, -0.75, 0, -0.3, -0.5, 0.5, 0.2, -0.2, 0.05], [0.1, 0.3, -0.08, -1.3, 0, 0, 1.1, 0.2, 0.2, 0.3, 0.5, 0], [0.85, 0.44, -0.2, -0.55, 0.6, 0, 1.4, 0.5, 0.1, 0.4, 0.6, 0.08]],
  slam: [[0, -0.36, 0, -2.95, 0, 0, -0.5, -2.9, 0, 0, -0.2, -0.05], [0, 0.42, 0, -1.1, 0.15, 0, 0.9, -1.1, -0.15, 0, 0.5, 0.05], [0, 0.6, 0, -0.55, 0.2, 0, 0.6, -0.5, -0.2, 0, 0.55, 0.14]],
  club: [[0.85, -0.04, -0.14, -0.6, 0.1, 0, 0.2, -1.7, 1, 0.1, -0.15, 0.04], [-0.2, 0.26, 0.05, 0.2, -0.2, 0, 0.3, -1.45, 0, 0, 0.42, 0], [-0.95, 0.32, 0.16, 0.4, -0.2, 0, 0.3, -1.1, -0.6, 0, 0.5, 0.05]],
  swat: [[0.9, 0.06, -0.1, -1.2, 0.8, 0, 0.6, -0.4, 0.3, 0.2, -0.1, 0.06], [-0.1, 0.22, 0.04, -1.45, -0.1, 0, 1.3, -0.5, 0.3, 0.3, 0.36, 0], [-0.9, 0.12, 0.16, -1.5, -0.85, 0, 1.2, -0.7, 0.3, 0.3, 0.42, 0]],
};
// Beasts: lunge, pitch, yaw, right paw, left paw, head pitch, head yaw, crouch.
const BEAST = { bite: [[-0.3, 0.1, 0, 0.25, 0.25, -0.35, 0, 0.1], [0.6, -0.1, 0, -0.7, -0.6, 0.35, 0, 0], [0.55, 0.05, 0.1, -0.3, -0.3, 0.5, 0.35, 0.02]], rake: [[-0.12, -0.2, -0.3, -1.6, 0.1, -0.1, 0.2, 0], [0.4, 0.05, 0.12, -0.7, 0.2, 0.2, -0.1, 0.03], [0.42, 0.16, 0.35, 0.4, 0.2, 0.3, -0.2, 0.06]], cuff: [[-0.12, -0.2, 0.3, 0.1, -1.6, -0.1, -0.2, 0], [0.4, 0.05, -0.12, 0.2, -0.7, 0.2, 0.1, 0.03], [0.42, 0.16, -0.35, 0.2, 0.4, 0.3, 0.2, 0.06]], maul: [[-0.25, -0.6, 0, -1.1, -1.1, 0.1, 0, -0.1], [0.55, 0.12, 0, -1, -1, 0.35, 0, 0], [0.55, 0.26, 0, 0.2, 0.2, 0.5, 0, 0.08]] };
// Slimes: lunge, height, pitch.
const BLOB = { lunge: [[-0.35, 0.72, -0.15], [0.75, 1.12, 0.3], [0.6, 0.8, 0.2]], flop: [[-0.1, 1.45, -0.25], [0.55, 0.6, 0.35], [0.5, 0.7, 0.15]] };
const SETS = { one: ['slash', 'backhand', 'chop', 'thrust', 'rise'], two: ['cleave', 'recleave', 'overhead', 'sweep'], pole: ['thrust', 'sweep', 'chop', 'thrust'], fist: ['hook', 'thrust', 'chop', 'hook', 'slash'], brute: ['haul', 'club', 'slam', 'swat'], claw: ['rake', 'cuff', 'bite', 'maul'], ooze: ['lunge', 'flop'], bow: ['loose'], cast: ['throw', 'lift'] };
/** Blows that flow well into the next one, so a fight reads as a string of attacks and not one swing repeated. */
const FLOW = { slash: ['backhand', 'rise', 'chop'], backhand: ['slash', 'chop', 'thrust'], chop: ['rise', 'backhand'], thrust: ['slash', 'backhand'], rise: ['chop', 'slash'], cleave: ['recleave', 'overhead'], recleave: ['cleave', 'sweep', 'overhead'], overhead: ['sweep', 'recleave'], sweep: ['recleave', 'overhead'] };
const ABILITY = { shieldslam: 'bash', righteousshield: 'bash', shieldblock: 'bash', avshield: 'throw', pummel: 'kick', rebuke: 'kick', countershot: 'bash', thunderclap: 'stomp', taunt: 'roar', reckoning: 'roar', charge: 'chop', revenge: 'sweep', mortal: 'overhead', heroic: 'cleave', execute: 'overhead', whirlwind: 'whirl', righthammer: 'chop', judgment: 'throw', consecration: 'stomp', layhands: 'lift', shred: 'rake', bite: 'bite', pounce: 'maul', swipe: 'cuff', skullbash: 'bite' };
const TELL = { cone: { brute: 'haul', two: 'sweep', one: 'slash', pole: 'sweep', fist: 'slash' }, ring: { brute: 'slam' }, moat: { brute: 'slam' }, buster: { brute: 'slam', two: 'overhead', one: 'chop', pole: 'thrust', fist: 'chop' }, charge: { brute: 'club' } };
const table = m => (m.kind === 'quad' ? BEAST : m.kind === 'ooze' ? BLOB : m.kind === 'brute' ? { ...MOVES, ...HEAVY } : MOVES);
const pick = a => a[Math.floor(Math.random() * a.length)];

/** Start a blow. `quick` shortens the wind-up for abilities that land at once; `haste` speeds the whole thing up. */
export function strike(m, { ability, quick = false, haste = 1, name } = {}) {
  const T = table(m), st = m.style || 'one';
  if (m.hold && m.act?.hold) { m.act.hold = false; m.hold = null; m.act.dur = [m.act.t, ...m.act.dur.slice(1)]; return m.act; } // let go of a blow already wound up
  let n = name || ABILITY[ability]; if (n && n === 'whirl' && m.kind !== 'man') n = null;
  if (!n || !T[n]) { const next = (FLOW[m.last] || SETS[st]).filter(x => T[x] && (st !== 'two' || SETS.two.includes(x))), all = SETS[st].filter(x => x !== m.last); n = pick(next.length && Math.random() < 0.8 ? next : all.length ? all : SETS[st]); if (n === m.last && all.length) n = pick(all); }
  if (!T[n]) n = Object.keys(T)[0]; m.last = n;
  const d = TEMPO[st].map(x => x / Math.max(0.6, haste)); if (quick) d[0] *= 0.3; if (n === 'whirl') { d[1] = 0.2; d[2] = 0.2; }
  return (m.act = { n, M: T[n], t: 0, dur: d, from: m.cur ? [...m.cur] : null, heavy: st === 'two' || st === 'brute', melee: st !== 'bow' && st !== 'cast' && !['roar', 'lift', 'throw'].includes(n) });
}
/** An enemy winding up a big attack holds the weapon back until it lands, so the swing itself is the warning. */
export function windUp(m, kind, dur) { const n = TELL[kind]?.[m.style]; if (!n) return false; const a = strike(m, { name: n }); a.dur[0] = Math.min(0.6, dur * 0.5); a.hold = true; m.hold = n; return true; }
export const swinging = m => !!m.act;

function blend(a, b, k, lag = k) { const o = []; for (let i = 0; i < b.length; i++) o[i] = L(a[i] || 0, b[i] || 0, i === 6 ? lag : k); return o; }
/** Where the blow is right now, blending out of whatever came before and back into `base`. */
function actPose(m, base, dt) {
  const a = m.act; if (!a) return base; const [w, s, f, r] = a.dur, [W, C, F] = a.M, full = x => base.map((_, i) => x[i] || 0); a.from ||= base; a.t += dt; a.phase = 0;
  if (a.hold && a.t > w) a.t = w; let t = a.t;
  if (t < w || a.hold) { const k = 1 - (1 - Math.min(1, t / Math.max(0.01, w))) ** 3, o = blend(a.from, full(W), k); if (a.hold && t >= w) { o[0] += Math.sin(m.t * 38) * 0.012; o[3] += Math.sin(m.t * 31) * 0.015; } return o; }
  if (!a.went) { a.went = true; m.whoosh = a.heavy ? 2 : 1; } t -= w; if (t < s) { const k = t / s; a.phase = 1; return blend(full(W), full(C), k * k * 0.6 + k * 0.4, k ** 3); }
  if (!a.hitDone) { a.hitDone = true; if (a.stop) { m.freeze = a.stop; } } t -= s; if (t < f) { const k = t / f; a.phase = 2; return blend(full(C), full(F), 1 - (1 - k) ** 3); }
  t -= f; const k = Math.min(1, t / r), e = k * k * (3 - 2 * k), end = [...base]; if (F[13]) end[13] = PI * 2; if (k >= 1) { m.act = null; return base; } return blend(full(F), end, e);
}
/** Hit-stop: a few hundredths of a second where the blow bites. Waits for contact if the weapon has not arrived yet. */
export function bite(m, sec) { const a = m.act; if (a && !a.hitDone) a.stop = Math.max(a.stop || 0, sec); else m.freeze = Math.max(m.freeze || 0, sec); }
/** Rock back from a hit. `dir` is the direction of the blow relative to where the body faces. */
export function flinch(m, dir, v) { m.swayVX = (m.swayVX || 0) + Math.cos(dir) * v; m.swayVZ = (m.swayVZ || 0) - Math.sin(dir) * v; m.hit = 1; }

/** Hang the upper body from the hips, so a twist carries shoulders, arms, head and weapon together. */
function torso(m) {
  const P = m.parts, y = P.legR.position.y, g = new THREE.Group(); g.position.y = y; g.rotation.order = 'YXZ'; m.rig.add(g); for (const n of ['body', 'head', 'armR', 'armL', 'cape']) if (P[n]) { P[n].position.y -= y; g.add(P[n]); P[n].userData.y = P[n].position.y; }
  P.armR.rotation.order = P.armL.rotation.order = 'YXZ'; m.hip = y; return (m.torso = g);
}
const DOWN = new V3(0, -1, 0), a1 = new V3(), a2 = new V3(), q1 = new Q();
function grip(m) { // put the left hand on the haft
  const P = m.parts, R = P.armR, H = P.hand; a1.set(0, 0, -0.24).applyEuler(H.rotation).add(H.position).applyEuler(R.rotation).add(R.position).sub(P.armL.position).normalize(); q1.setFromUnitVectors(DOWN, a1); P.armL.quaternion.copy(q1);
}

/**
 * Advance a model. `mv` describes how it is moving over the ground: speed, forward and sideways parts, whether it is casting, alive, in the air, on guard,
 * and `leanX`/`leanZ`, the tilt its own acceleration asks for.
 */
export function pose(m, dt, mv) {
  if (m.freeze > 0) { m.freeze -= dt; dt *= 0.06; }
  const sub = m.act && m.act.t + dt > m.act.dur[0] && !m.act.hold && m.act.t < m.act.dur[0] + m.act.dur[1] + m.act.dur[2] ? Math.ceil(dt / 0.006) : 1; // fine steps while the blade is moving
  for (let i = 0; i < sub; i++) advance(m, dt / sub, mv);
}
function advance(m, dt, mv) {
  const { speed = 0, fwd = speed, side = 0, casting = false, alive = true, air = 0, guard = 0, leanX = 0, leanZ = 0 } = mv;
  m.t += dt; const back = fwd < -0.3 ? -1 : 1, was = Math.sin(m.walk); m.walk += dt * speed * back * (m.kind === 'quad' ? 1.9 : 1.32 + 0.9 / (1 + speed)) / Math.sqrt(m.scale);
  m.amt = L(m.amt || 0, Math.min(1, speed / 3), Math.min(1, dt * 12)); m.run = L(m.run || 0, clamp(speed / 7, 0, 1.2), Math.min(1, dt * 9)); m.hit = Math.max(0, m.hit - dt * 5); m.cast = L(m.cast || 0, casting && !m.hold ? 1 : 0, Math.min(1, dt * 9)); m.guard = L(m.guard || 0, guard, Math.min(1, dt * 6)); m.land = Math.max(0, (m.land || 0) - dt * 4.5); m.dead = alive ? Math.max(0, m.dead - dt * 2) : Math.min(1, m.dead + dt * 1.9); if (!alive) { m.act = null; m.hold = null; }
  const P = m.parts, s = Math.sin(m.walk), a = m.amt, A = 0.3 + 0.6 * m.run, br = Math.sin(m.t * 1.8) * 0.02, d = m.dead * m.dead, g = m.guard * (1 - a * 0.7), drop = Math.sin(Math.min(1, m.land) * PI) * 0.12; if (a > 0.3 && Math.sign(s) !== Math.sign(was)) m.foot = s > 0 ? 1 : -1;
  // A damped spring carries leaning, stopping and being hit through one body.
  const sx = m.swayX || 0, sz = m.swayZ || 0; m.swayVX = (m.swayVX || 0) + ((leanX - sx) * 150 - (m.swayVX || 0) * 15) * dt; m.swayVZ = (m.swayVZ || 0) + ((leanZ - sz) * 150 - (m.swayVZ || 0) * 15) * dt; m.swayX = clamp(sx + m.swayVX * dt, -0.6, 0.6); m.swayZ = clamp(sz + m.swayVZ * dt, -0.5, 0.5);
  const sr = m.rig; if (m.kind === 'man' || m.kind === 'brute') biped(m, dt, { s, a, A, br, g, air, drop, fwd, side, back });
  else if (m.kind === 'quad') {
    const base = [0, Math.sin(m.walk * 2) * 0.05 * a, 0, s * 0.95 * A * a, Math.sin(m.walk + 0.7) * 0.95 * A * a, br * 3 + g * 0.12 - m.cast * 0.6, 0, g * 0.07], v = actPose(m, base, dt); m.cur = v; const flex = Math.sin(m.walk + 0.5) * a * m.run;
    sr.position.set(0, Math.abs(Math.cos(m.walk)) * 0.11 * a - v[7] - drop, v[0] * (1 - a * 0.5)); sr.rotation.set(v[1] + m.swayX * 0.5 + flex * 0.07, v[2], m.swayZ * 0.6); P.l0.rotation.x = v[3]; P.l1.rotation.x = v[4]; P.l2.rotation.x = -s * 0.95 * A * a + g * 0.15; P.l3.rotation.x = -Math.sin(m.walk + 0.7) * 0.95 * A * a + g * 0.15; P.head.rotation.set(v[5] - v[1] * 0.6, v[6], 0); P.body.rotation.x = -flex * 0.05; P.tail.rotation.set(Math.sin(m.t * 2) * 0.1 - a * 0.35 - g * 0.2, Math.sin(m.t * 2.6) * 0.3 - m.swayZ, 0);
  } else if (m.kind === 'ooze') {
    const hopk = Math.abs(Math.sin(m.walk * 0.9)), base = [0, 1 + Math.sin(m.t * 3.2) * 0.06 + (hopk - 0.5) * 0.24 * a, 0], v = actPose(m, base, dt); m.cur = v; const wob = 1 / Math.sqrt(Math.max(0.3, v[1])); sr.position.set(0, hopk * 0.14 * a, v[0]); sr.scale.set(wob * (1 - Math.abs(m.swayZ) * 0.3), v[1] * (1 - m.hit * 0.12), wob * (1 + m.hit * 0.1)); sr.rotation.set(v[2] + m.swayX, 0, m.swayZ);
  } else {
    actPose(m, new Array(14).fill(0), dt); const x = m.act, sw = x ? Math.sin(Math.min(1, x.t / (x.dur[0] + x.dur[1] + x.dur[2])) * PI) : 0;
    if (m.kind === 'spider') { sr.position.y = br * 2; sr.position.z = sw * 0.6; for (let i = 0; i < 8; i++) { const l = P['l' + i], k = Math.sin(m.walk * 1.6 + (i % 4) * 1.6 + (i % 2) * 3.1); l.rotation.y = l.userData.y + k * 0.35 * a; l.rotation.z = Math.max(0, k) * 0.25 * a * (i % 2 ? 1 : -1); } }
    else { sr.position.y = 0.25 + Math.sin(m.t * 1.6) * 0.12; sr.rotation.x = a * 0.25; P.armR.rotation.set(-0.5 - sw * 1.8 - m.cast * 1.7, 0, -0.25 - m.cast * 0.4); P.armL.rotation.set(-0.5 - m.cast * 1.7, 0, 0.25 + m.cast * 0.4); P.head.rotation.x = -m.cast * 0.4; }
  }
  if (m.kind === 'ooze' || m.kind === 'ghost') { const k = Math.max(0.02, 1 - d); m.root.scale.set(m.scale * (1 + d * 0.4), m.scale * k, m.scale * (1 + d * 0.4)); } else if (d) { sr.rotation.z += d * 1.5; sr.rotation.x *= 1 - d; sr.position.y += d * 0.1; }
  if (m.act?.phase) trail(m);
}
function biped(m, dt, { s, a, A, br, g, air, drop, fwd, side, back }) {
  const P = m.parts, T = m.torso || torso(m), brute = m.kind === 'brute', two = m.style === 'two' && !brute && P.hand, staff = !!P.gem && m.style === 'cast', bow = !!P.bow, sh = !!P.shield, c = m.cast, idle = 1 - a, look = Math.sin(m.t * 0.55 + m.walk) * 0.1 * idle * (1 - m.guard);
  let base;
  if (brute) base = [s * 0.16 * a - g * 0.12, 0.08 + a * 0.12 + g * 0.08 + br, Math.sin(m.t * 0.9) * 0.02, -0.3 - s * 0.45 * a - g * 0.3 - c * 2, 0, -0.16, 0.3, -0.35 + s * 0.5 * a - g * 0.35 - c * 1.2, 0.1, 0.2 + c * 0.3, 0, 0];
  else {
    base = [s * 0.2 * a * A - g * (two ? 0.5 : sh ? -0.1 : 0.3) + look * 0.4, 0.02 + m.run * 0.13 + g * 0.07 + br, Math.sin(m.t * 0.7) * 0.012 * idle, -0.14 - s * 0.85 * A * a - g * 0.55 - c * 1.3, g * 0.15, -0.1 - c * 0.15, staff ? -0.95 + c * 1.35 : 0.25 + g * 0.35, -0.1 + s * 0.85 * A * a - g * (sh ? 0.95 : 0.5) - c * 1.55, g * (sh ? 0.25 : 0.1), 0.12 + c * 0.25 + g * 0.08, 0, 0];
    if (two) { base[3] = -0.62 - s * 0.16 * a - g * 0.25 - c * 1.5; base[4] = 0.55 - g * 0.1; base[6] = 0.1 - a * 0.25 + g * 0.35; }
    if (bow) { base[7] = L(base[7], -1.52, c); base[8] = L(base[8], 0.85, c); base[0] = L(base[0], -0.9, c); base[3] = L(base[3], -1.45, c); base[4] = L(0, 1, c); }
    if (m.hunch) { base[3] -= 0.6; base[7] -= 0.6; }
  } base[12] = 0; base[13] = 0;
  const v = actPose(m, base, dt); m.cur = v; const acting = m.act ? 1 : 0, still = 1 - a * 0.75;
  // Legs step along the line of travel, whatever way the chest faces.
  const h = a > 0.05 ? Math.atan2(side, Math.max(0.01, Math.abs(fwd))) * back : 0; m.head = L(m.head || 0, clamp(h, -1.45, 1.45), Math.min(1, dt * 12)); const w = s * (brute ? 0.62 : 1) * A * a, split = (v[10] * (acting ? 0.95 : 0) + g * 0.2) * still, ch = Math.cos(m.head), shd = Math.sin(m.head), low = g * 0.09 * still;
  let r = w * ch + split - air * 0.6, l = -w * ch - split * 0.9 + air * 0.4; r = L(r, v[12], v[12] ? 1 : 0); P.legR.rotation.set(r, 0, -w * shd - low); P.legL.rotation.set(l, 0, w * shd + low);
  const reach = m.hip * (1 - Math.cos(Math.min(Math.abs(r), Math.abs(l)) || (split ? split * 0.8 : 0))) * (v[12] ? 0 : 1);
  m.rig.position.set(0, Math.abs(Math.cos(m.walk)) * (brute ? 0.1 : 0.03 + 0.06 * m.run) * a - reach * (1 - air) - drop - Math.max(-0.04, v[11]) * 0.6, v[10] * still); m.rig.rotation.set(m.swayX * 0.45 + (m.hunch || 0) * 0.45, v[13], m.swayZ * 0.6 + (brute ? s * 0.07 * a : 0));
  T.rotation.set(v[1] + m.swayX * 0.55, v[0], v[2] + m.swayZ * 0.4 - (brute ? 0 : s * 0.03 * a)); T.position.y = m.hip - Math.max(0, v[11]) * 0.4;
  P.armR.rotation.set(v[3], v[4], v[5]); P.armL.rotation.set(v[7], v[8], v[9]); if (P.hand) P.hand.rotation.x = v[6] + (m.book ? -v[6] + 0.25 : 0); if (two && c < 0.5 && m.last !== 'kick') grip(m); else if (two && c < 0.5 && !m.act) grip(m);
  P.head.rotation.set(-v[1] * 0.75 - m.swayX * 0.4 + br, -v[0] * 0.8 + look, Math.sin(m.t * 0.9) * (brute ? 0.1 : 0.01)); P.body.position.y = P.body.userData.y + br * 0.5; if (brute) P.body.scale.set(1 + br * 1.4, 1 + br, 1 + br * 1.8);
  if (P.cape) { const want = 0.08 + m.run * 0.75 + Math.sin(m.t * 3 + m.walk) * 0.05 * (0.4 + a) + Math.max(0, -m.swayX) + (m.act ? Math.abs(v[0]) * 0.3 : 0); m.capeV = (m.capeV || 0) + ((want - (m.capeA || 0)) * 60 - (m.capeV || 0) * 9) * dt; m.capeA = (m.capeA || 0) + m.capeV * dt; P.cape.rotation.set(Math.max(0.03, m.capeA), 0, -m.swayZ * 0.8 - v[0] * 0.12); }
}

// ------------------------------------------------------------- weapon trails
const trails = new Set(), N = 48, trailMat = new THREE.MeshBasicMaterial({ vertexColors: true, transparent: true, depthWrite: false, side: THREE.DoubleSide, blending: THREE.AdditiveBlending, fog: false });
function trail(m) {
  const a = m.act, H = m.parts.hand; if (!H || !a.melee || a.n === 'kick' || a.n === 'bash' || a.n === 'hook' || a.n === 'club' || !m.root.parent) return;
  if (m.blade === undefined) { m.blade = 0; for (const c of H.children) if (c.geometry) { c.geometry.computeBoundingBox(); m.blade = Math.max(m.blade, c.geometry.boundingBox.max.z); } } if (m.blade < 0.4) return;
  let t = m.trail; if (!t || t.dead || t.act !== a) { const g = new THREE.BufferGeometry(); g.setAttribute('position', new THREE.BufferAttribute(new Float32Array(N * 6), 3)); g.setAttribute('color', new THREE.BufferAttribute(new Float32Array(N * 6), 3)); const id = []; for (let i = 0; i < N - 1; i++) id.push(i * 2, i * 2 + 1, i * 2 + 2, i * 2 + 1, i * 2 + 3, i * 2 + 2); g.setIndex(id); t = m.trail = { act: a, pts: [], mesh: new THREE.Mesh(g, trailMat), k: a.heavy ? 0.26 : 0.17, col: m.foe ? [1, 0.72, 0.55] : [1, 0.95, 0.82] }; t.mesh.frustumCulled = false; m.root.parent.add(t.mesh); trails.add(t); }
  m.root.updateMatrixWorld(true); a1.set(0, 0, m.blade * 0.98).applyMatrix4(H.matrixWorld); a2.set(0, 0, m.blade * 0.45).applyMatrix4(H.matrixWorld); t.pts.push({ x: a1.x, y: a1.y, z: a1.z, u: a2.x, v: a2.y, w: a2.z, age: 0 }); if (t.pts.length > N) t.pts.shift();
}
export function stepTrails(dt) {
  for (const t of trails) {
    for (const p of t.pts) p.age += dt; t.pts = t.pts.filter(p => p.age < 0.17); if (t.pts.length < 2) { t.mesh.visible = false; if (!t.pts.length) { t.dead = true; t.mesh.removeFromParent(); t.mesh.geometry.dispose(); trails.delete(t); } continue; }
    const P = t.mesh.geometry.attributes.position, C = t.mesh.geometry.attributes.color; t.pts.forEach((p, i) => { P.array.set([p.x, p.y, p.z, p.u, p.v, p.w], i * 6); const k = (1 - p.age / 0.17) ** 1.5 * t.k * Math.min(1, i / 4); C.array.set([t.col[0] * k, t.col[1] * k, t.col[2] * k, 0, 0, 0], i * 6); }); P.needsUpdate = C.needsUpdate = true; t.mesh.geometry.setDrawRange(0, (t.pts.length - 1) * 6); t.mesh.visible = true;
  }
}
