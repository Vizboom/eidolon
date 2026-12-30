// Decision making for companions, pets and enemies.
import { A } from './classes.js';
import { FOES } from './foes.js';
import { clearLine, dist, findPath, free, los, moveBy, nearestFree } from './world.js';

const ang = (a, b) => Math.atan2(b.x - a.x, b.z - a.z);

/** Walk towards a point, pathing around walls when the straight line is blocked. */
export function moveTo(S, u, g, dt, stop = 0.4) {
  const d = dist(u, g); if (d <= stop || u.s.speed <= 0) { u.moving = 0; return true; }
  let to = g;
  if (!clearLine(u, g)) {
    if (!u.path || S.time > (u.pathT || 0) || Math.hypot(u.goal.x - g.x, u.goal.z - g.z) > 3) { u.path = findPath(u, g); u.pathT = S.time + 0.8 + S.rand() * 0.5; u.goal = { x: g.x, z: g.z }; }
    if (!u.path?.length) { u.moving = 0; return false; }
    while (u.path.length > 1 && dist(u, u.path[0]) < 0.7) u.path.shift(); to = u.path[0];
  } else u.path = null;
  const l = Math.max(0.01, dist(u, to)), s = Math.min(l, u.s.speed * dt), ox = u.x, oz = u.z;
  moveBy(u, (to.x - u.x) / l * s, (to.z - u.z) / l * s); u.dir = ang(u, to); u.moving = u.s.speed;
  if (Math.hypot(u.x - ox, u.z - oz) < s * 0.2) { u.stuck = (u.stuck || 0) + dt; if (u.stuck > 0.6) { u.stuck = 0; u.pathT = 0; const a = S.rand() * 6.28; moveBy(u, Math.sin(a) * 0.8, Math.cos(a) * 0.8); } } else u.stuck = 0;
  return false;
}
/** If standing in marked ground, find the nearest safe step. */
function danger(S, u, pad = 0.6) { return S.zones.some(z => z.hostile && !z.dead && (z.t > (u.react || 0.4) || z.t > z.delay) && S.inZone(z, u, pad)); }
function safeSpot(S, u) {
  for (let r = 1.5; r <= 13; r += 1.5) { const off = S.rand() * 6.28; for (let k = 0; k < 14; k++) { const a = off + k * 0.449, p = { x: u.x + Math.sin(a) * r, z: u.z + Math.cos(a) * r }; if (free(p.x, p.z) && clearLine(u, p) && !S.zones.some(z => z.hostile && S.inZone(z, p, 0.9))) return p; } }
  return null;
}

export function thinkAlly(S, u, dt) {
  u.moving = 0; const p = S.player, foes = S.foes.filter(f => f.alive && f.engaged);
  if (u.dodge) { if (S.time > u.dodge.until || moveTo(S, u, u.dodge, dt, 0.3)) u.dodge = null; else return; }
  if (foes.length && danger(S, u)) { const s = safeSpot(S, u); if (s) { S.stopCast(u); u.dodge = { ...s, until: S.time + 2.2 }; moveTo(S, u, u.dodge, dt, 0.3); return; } }

  if (foes.length) {
    const k = u.abilities.find(id => A[id].kick && id !== 'avshield' && !u.cds[id]);
    if (k) { const f = foes.find(f => f.cast?.kick && f.cast.t > Math.max(0.7 + u.react * 0.6, f.cast.dur * 0.5) && (!f.cast.claim || f.cast.claim === u) && dist(u, f) < S.reach(u, A[k], f)); if (f) { f.cast.claim = u; S.cast(u, k, f); } }
  }
  let t = null; const tank = S.party.find(x => x.role === 'tank' && x.alive) || S.party.find(x => x.alive);
  if (u.role === 'tank') {
    const loose = foes.filter(f => f.target && f.target.role !== 'tank').sort((a, b) => dist(u, a) - dist(u, b));
    const tn = u.cls === 'warrior' ? 'taunt' : 'reckoning'; if (loose[0] && u.abilities.includes(tn) && !u.cds[tn]) S.cast(u, tn, loose.find(f => dist(u, f) < 22) || loose[0]);
    t = u.target?.alive && u.target.engaged && u.target.side === 'foe' && !(loose.length && !loose.includes(u.target) && S.time > (u.swapT || 0)) ? u.target : null;
    if (!t) { t = loose[0] || foes.sort((a, b) => dist(u, a) - dist(u, b))[0]; u.swapT = S.time + 2; }
    if (!t && S.order?.type === 'pull' && S.order.t.alive) t = S.order.t;
  } else if (foes.length) {
    const lead = p.role !== 'heal' && p.target?.side === 'foe' && p !== u ? p.target : tank?.target?.side === 'foe' ? tank.target : null;
    t = lead?.alive && lead.engaged ? lead : foes.sort((a, b) => a.hp - b.hp)[0];
    const add = foes.find(f => f.def.add); if (add && !u.isPlayer && u.role === 'dps' && p.target !== t) t = add;
  }
  u.target = t;
  const ready = !t || u.role === 'tank' || (t.engaged && S.time - t.engT > (p.role === 'tank' || tank !== u ? 1.4 : 0));

  if (t && !u.cast) {
    if (u.melee) {
      const r = t.rad + 1.9; let g = t;
      if (u.role !== 'tank') { const a = t.dir + Math.PI + ((u.slot || 0) - 1) * 0.5; const q = { x: t.x + Math.sin(a) * r * 0.8, z: t.z + Math.cos(a) * r * 0.8 }; if (free(q.x, q.z)) g = q; }
      if (dist(u, t) > r + 0.9 || (g !== t && !S.behind(u, t) && t.target !== u && dist(u, g) > 1.4)) { if (ready) moveTo(S, u, g, dt, g === t ? r : 0.5); }
    } else {
      const want = u.role === 'heal' && tank && tank !== u ? tank : t, r = u.role === 'heal' ? 20 : 23; if (dist(u, want) > r || !los(u, want)) moveTo(S, u, want, dt, 3); else if (dist(u, t) > 29 && u.role !== 'heal') moveTo(S, u, t, dt, 3);
    }
  } else if (!t && !u.cast) follow(S, u, dt);

  if (u.cast || (u.gcd > 0.05)) return;
  if (u.role !== 'heal' && (!t || !ready)) return;
  const live = S.party.filter(x => x.alive), low = live.reduce((a, b) => (b.hp / b.max < a.hp / a.max ? b : a), u);
  const c = { S, u, t: t || { hp: 0, max: 1, auras: [], alive: false }, low, lowPct: low.hp / low.max, tank: tank || u, tankPct: tank ? tank.hp / tank.max : 1, hurt: live.filter(x => x.hp / x.max < 0.78).length, me: u.hp / u.max, res: u.res, combat: foes.length > 0, n: t ? S.foesNear(t, 7, u).length : 0, nMe: S.foesNear(u, 7, u).length };
  for (const [id, cond, sel] of u.sp.rot) {
    if (!u.abilities.includes(id) || u.cds[id]) continue; const a = A[id]; if (a.tgt === 'enemy' && !t) continue; if (!t && a.tgt === 'self' && u.role !== 'heal') continue;
    if (cond && !cond(c)) continue; const tgt = sel === 'low' ? low : sel === 'tank' ? c.tank : sel === 'self' ? u : t;
    if (u.moving > 0 && (a.cast || a.chan) && !a.moving) { if (sel && dist(u, tgt) < 26 && los(u, tgt)) u.moving = 0; else continue; }
    const why = S.cast(u, id, tgt); if (!why) return;
    if (sel && (why === 'Out of range' || why === 'No line of sight')) { moveTo(S, u, tgt, dt, 4); return; }
  }
}
function follow(S, u, dt) {
  const p = S.player; if (p === u) return; if (!p.alive) return; const d = dist(u, p);
  if (d > 38) { const a = p.dir + Math.PI, q = nearestFree(p.x + Math.sin(a) * 4, p.z + Math.cos(a) * 4, 4); if (q) { u.x = q.x; u.z = q.z; u.path = null; S.emit('blink', { u }); } return; }
  const a = p.dir + Math.PI + (u.slot % 2 ? 1.2 : -1.2), r = 2.9; let g = { x: p.x + Math.sin(a) * r, z: p.z + Math.cos(a) * r }; if (!free(g.x, g.z) || !clearLine(p, g)) g = { x: p.x, z: p.z };
  const gd = dist(u, g); if (u.goF ? gd > 0.7 : gd > (p.moving ? 1.5 : 3)) { u.goF = true; if (moveTo(S, u, g, dt, g.x === p.x ? 2.2 : 0.6)) u.goF = false; } else { u.goF = false; u.dir += Math.atan2(Math.sin(p.dir - u.dir), Math.cos(p.dir - u.dir)) * Math.min(1, dt * 2); }
}
export function thinkPet(S, u, dt) {
  u.moving = 0; const o = u.owner; let t = o.target?.side === 'foe' ? o.target : null; if (t && (!t.alive || !t.engaged)) t = null; if (!t && S.combat) t = S.foes.filter(f => f.alive && f.engaged).sort((a, b) => dist(u, a) - dist(u, b))[0];
  u.target = t; if (t) { if (dist(u, t) > t.rad + 2) moveTo(S, u, t, dt, t.rad + 1.6); else u.dir = ang(u, t); return; }
  if (dist(u, o) > 38) { u.x = o.x; u.z = o.z; return; } const g = { x: o.x + Math.sin(o.dir + 1.6) * 1.8, z: o.z + Math.cos(o.dir + 1.6) * 1.8 }; if (dist(u, g) > (o.moving ? 0.8 : 2.4)) moveTo(S, u, free(g.x, g.z) ? g : o, dt, 0.6);
}

// ----------------------------------------------------------------- enemies
export function thinkFoe(S, e, dt) {
  e.moving = 0;
  if (e.evade) { if (moveTo(S, e, e.home, dt, 0.6) || (e.evT = (e.evT || 0) + dt) > 8) { e.x = e.home.x; e.z = e.home.z; e.evade = false; e.evT = 0; e.hp = e.max; } else e.hp = Math.min(e.max, e.hp + e.max * dt * 0.4); return; }
  if (!e.engaged) {
    const r = e.boss ? 12 : 9.5;
    for (const p of S.party) if (p.alive && dist(e, p) < r && los(e, p)) { S.engage(e, p); break; }
    if (!e.engaged && e.patrol) { const g = e.patrol[e.pi || 0]; if (e.wait > 0) e.wait -= dt; else { const sp = e.s.speed; e.s.speed = 2.2; if (moveTo(S, e, { x: g[0], z: g[1] }, dt, 0.8)) { e.pi = 1 - (e.pi || 0); e.wait = 3; } e.s.speed = sp; if (e.moving) e.moving = 2.2; } }
    return;
  }
  // Pick a target: highest threat, with a 10% margin before switching.
  let best = null, bt = -1; for (const [u, v] of e.threat) if (u.alive && !u.gone && v > bt) { bt = v; best = u; }
  if (!best) best = S.party.filter(p => p.alive && dist(p, e) < 45).sort((a, b) => dist(a, e) - dist(b, e))[0];
  if (e.fixT > 0 && e.fix?.alive) best = e.fix;
  if (!best || (dist(e, e.home) > 75 && !e.def.add)) { const pk = S.foes.filter(f => f.alive && f.engaged && f.pack === e.pack); for (const f of pk.length ? pk : [e]) S.resetFoe(f); return; }
  if (!e.target?.alive || best === e.fix && e.fixT > 0 || bt > (e.threat.get(e.target) || 0) * 1.1) e.target = best;
  const t = e.target;

  if (e.cast) { const c = e.cast; c.t += dt; if (c.face) e.dir += Math.atan2(Math.sin(ang(e, c.face) - e.dir), Math.cos(ang(e, c.face) - e.dir)) * Math.min(1, dt * 8); if (c.t >= c.dur) { e.cast = null; S.emit('castdone', { u: e, n: c.n }); c.fin(); } return; }
  const pct = e.hp / e.max; for (const s of e.ab) s.t -= dt;
  if (!(e.lock > 0) && S.time - e.engT > 1) for (const s of e.ab) {
    const a = s.a; if (a.once ? s.used || pct > a.at : s.t > 0) continue; if (a.phase && pct > a.phase) continue;
    if ((a.k === 'cone' || a.k === 'buster') && dist(e, t) > 4.5 + e.rad) continue; if (e.nextAb > S.time && !a.once) continue;
    if (begin(S, e, a, t)) { s.t = (a.every || 0) * (0.92 + S.rand() * 0.16); s.used = true; e.nextAb = S.time + a.cast + (e.boss ? 1.6 : 2); return; }
    s.t = 2;
  }
  const rg = e.def.ranged, need = rg ? rg - 2 : 1.7 + e.rad; if (dist(e, t) > need || !los(e, t)) moveTo(S, e, t, dt, rg ? 4 : need - 0.2); else e.dir += Math.atan2(Math.sin(ang(e, t) - e.dir), Math.cos(ang(e, t) - e.dir)) * Math.min(1, dt * 7);
  for (const o of S.foes) if (o !== e && o.alive && o.engaged) { const d = dist(e, o), m = (e.rad + o.rad) * 1.15; if (d < m && !e.boss) { const a = d > 0.01 ? ang(o, e) : e.id; moveBy(e, Math.sin(a) * (m - d) * dt * 4, Math.cos(a) * (m - d) * dt * 4); } }
}
function begin(S, e, a, t) {
  const live = S.party.filter(p => p.alive); if (!live.length) return false; const c = { n: a.n, t: 0, dur: a.cast, kick: !!a.kick, foe: a, zones: [] }; const sch = a.s || 'phys';
  const strike = (p, k = a.c) => S.hit(e, p, k, sch, { id: a.n, nocrit: true });
  const blast = z => { S.fx(z.shape === 'cone' ? 'cone' : 'burst', z, { r: z.r, dir: z.dir, half: z.half, s: sch }); for (const p of live) for (const q of [p, p.pet]) if (q?.alive && S.inZone(z, q, 0)) { strike(q, q.owner ? a.c * 0.4 : a.c); if (a.root) S.aura(q, { id: 'net', n: 'Netted', ic: 'web', dur: a.root, src: e, debuff: true, root: true }); } if (a.pool) { z.dur = a.pool; z.every = 1; z.coef = 0.4; z.s = sch; z.next = 1; z.id = a.n; } };
  const mark = o => { const z = S.zone({ src: e, delay: a.cast, r: a.r, boom: blast, s: sch, ...o }); c.zones.push(z); return z; };
  const others = live.filter(p => p.role !== 'tank'), pick = () => (others.length ? others : live)[Math.floor(S.rand() * (others.length || live.length))];
  const raidCol = { frost: 0xa0e0ff, fire: 0xff7030 }[sch] || 0x9040ff; c.fin = () => {};
  if (a.k === 'cone') { e.dir = ang(e, t); mark({ shape: 'cone', half: 0.75, dir: e.dir, x: e.x, z: e.z }); }
  else if (a.k === 'ring') mark({ x: e.x, z: e.z });
  else if (a.k === 'moat') mark({ shape: 'moat', hole: a.hole, x: e.x, z: e.z });
  else if (a.k === 'circle') { const pool = [...live].sort(() => S.rand() - 0.5).slice(0, a.count || 1); for (const p of pool) mark({ x: p.x, z: p.z }); c.zones.forEach(z => (z.free = true)); }
  else if (a.k === 'buster') { c.face = t; c.fin = () => { if (t.alive && dist(e, t) < 7 + e.rad) { S.emit('swing', { u: e, t, big: true }); strike(t); S.shake(0.15); } }; }
  else if (a.k === 'bolt') { const p = S.rand() < 0.5 ? t : pick(); if (!los(e, p)) return false; c.face = p; c.fin = () => S.shots.push({ src: e, t: p, x: e.x, z: e.z, h: 1.5, c: e.def.caster || 0xa8d8ff, sp: 24, id: S.nextId++, ic: 'orb', go: () => strike(p) }); }
  else if (a.k === 'raid') c.fin = () => { S.fx('nova', e, { r: 22, c: raidCol }); S.shake(0.4); let n = 0; for (const p of live) if (p.alive && dist(p, e) < 45) { strike(p); n++; S.fx('tether', e, { to: p, c: raidCol }); } if (a.drain) e.hp = Math.min(e.max, e.hp + e.max * a.drain * n); };
  else if (a.k === 'heal') { const f = S.foes.filter(f => f.alive && f.engaged && f.hp < f.max * 0.75 && dist(f, e) < 28).sort((x, y) => x.hp / x.max - y.hp / y.max)[0]; if (!f) return false; c.fin = () => { if (f.alive) { f.hp = Math.min(f.max, f.hp + a.c * e.power); S.fx('heal', f, { c: 0xa060ff }); } }; }
  else if (a.k === 'summon') c.fin = () => { for (let i = 0; i < a.count; i++) { const g = i * 6.28 / a.count + e.dir, q = nearestFree(e.x + Math.sin(g) * 5, e.z + Math.cos(g) * 5); if (!q) continue; const f = S.mkFoe(a.add, q.x, q.z, { owner2: e, pack: undefined }); f.home = { ...e.home }; f.dir = e.dir; S.fx('spark', f, { c: 0xa060ff }); S.engage(f, pick()); } };
  else if (a.k === 'charge') { const p = others.filter(q => los(e, q)).sort((x, y) => dist(y, e) - dist(x, e))[0] || t; e.dir = ang(e, p); mark({ x: p.x, z: p.z, r: a.r }); c.zones[0].free = true; const to = { x: p.x, z: p.z }; c.fin = () => { const q = nearestFree(to.x, to.z); if (q) e.dash = { ...q, sp: 34, t: 1.5 }; S.shake(0.3); }; }
  else if (a.k === 'buff') c.fin = () => { S.aura(e, { id: a.n, n: a.n, ic: 'flame', dur: 999, src: e, mods: a.mods }); S.fx('nova', e, { r: 8, c: 0xff3020 }); S.shake(0.5); };
  if (a.yell) S.yell(e, e.def.yell[a.yell]); else if (a.k === 'summon' && e.boss) S.yell(e, `${a.n}!`);
  e.cast = c; S.emit('caststart', { u: e, a, foe: true }); return true;
}
export { FOES };
