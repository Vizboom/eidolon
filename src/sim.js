// The game simulation: units, combat, auras, threat, zones, progression.
// No rendering and no DOM, so tests can play the whole dungeon in Node.
import { A, CLASSES, RES, START_LEVEL, MAX_LEVEL, autoTalents, pointsAt } from './classes.js';
import { FOES, PACKS, lootFor } from './foes.js';
import { DOORS, SHRINES, clamp, dist, groundY, los, moveBy, nearestFree, clearLine, rebuildWalk, rng, zoneAt } from './world.js';
import { thinkAlly, thinkFoe, thinkPet } from './ai.js';

export const RUN = 7, GCD = 1.3;
export const DIFF = {
  story: { n: 'Story', hp: 0.72, dmg: 0.6, d: 'For the walk and the view. Fights forgive mistakes.' },
  normal: { n: 'Normal', hp: 1, dmg: 1, d: 'The intended run. Interrupt, and step out of the marked ground.' },
  heroic: { n: 'Heroic', hp: 1.3, dmg: 1.6, d: 'Ignore a mechanic and someone dies.' },
};
const FOE_HP = 50, FOE_DMG = 58;
const NAMES = { warrior: ['Hadric', 'Orla'], priest: ['Selene', 'Osric'], paladin: ['Aldous', 'Maren'], mage: ['Ilvane', 'Corvin'], ranger: ['Tamsin', 'Rook'], druid: ['Bryn', 'Fenn'] };
const ang = (a, b) => Math.atan2(b.x - a.x, b.z - a.z);
export const angDiff = (a, b) => { let d = (a - b) % (Math.PI * 2); if (d > Math.PI) d -= Math.PI * 2; if (d < -Math.PI) d += Math.PI * 2; return d; };

export class Sim {
  constructor({ cls, spec, name = 'Hero', diff = 'normal', seed = 7, save = null }) {
    this.rand = rng(seed); this.time = 0; this.diff = diff; this.D = DIFF[diff]; this.units = []; this.party = []; this.foes = []; this.zones = []; this.shots = []; this.listeners = [];
    this.nextId = 1; this.combat = false; this.combatT = 0; this.flags = {}; this.bossDown = {}; this.packsDown = {}; this.loot = []; this.order = null; this.shrine = 0; this.deaths = 0; this.kills = 0; this.won = false; this.meter = {}; this.fightT = 0; this.auto = false;
    for (const d of Object.values(DOORS)) d.open = false;
    this.level = save?.level ?? START_LEVEL; this.xp = save?.xp ?? 0;
    const p = this.player = this.mkAlly(cls, spec, name, true);
    p.gear = save?.gear ?? {}; p.talents = save?.talents ?? {};
    if (save) { this.flags = save.flags || {}; this.bossDown = save.bossDown || {}; this.packsDown = save.packsDown || {}; this.shrine = save.shrine || 0; this.time = save.time || 0; this.deaths = save.deaths || 0; this.kills = save.kills || 0; this.won = !!save.won; DOORS.gate.open = !!this.flags.gate; DOORS.throne.open = !!this.flags.throne; }
    rebuildWalk();
    this.formParty(save?.party);
    this.spawnAll();
    const s = SHRINES[this.shrine], at = save ? nearestFree(s.x, s.z + 1.5) || s : { x: 0, z: 159 };
    this.place(at.x, at.z, Math.PI);
    for (const u of this.party) { this.refresh(u); u.hp = u.max; }
  }
  on(fn) { this.listeners.push(fn); }
  emit(type, e = {}) { e.type = type; for (const f of this.listeners) f(e); }
  fx(kind, at, o = {}) { this.emit('fx', { kind, x: at.x, z: at.z, uid: at.id, ...o }); }
  shake(v) { this.emit('shake', { v }); }
  say(text, cls = 'info') { this.emit('say', { text, cls }); }

  // --------------------------------------------------------------- units
  unit(o) {
    const u = { id: this.nextId++, x: 0, z: 0, dir: 0, hp: 1, max: 1, res: 0, auras: [], cds: {}, gcd: 0, swing: 0, alive: true, cp: 0, gear: {}, talents: {}, m: {}, s: {}, moving: 0, target: null, deadT: 0, ...o };
    this.units.push(u); return u;
  }
  mkAlly(cls, spec, name, isPlayer = false) {
    const u = this.unit({ side: 'party', cls, name, isPlayer }); this.setSpec(u, spec); this.party.push(u); return u;
  }
  setSpec(u, spec) {
    const S = CLASSES[u.cls].specs[spec];
    Object.assign(u, { spec, sp: S, role: S.role, resType: S.res, melee: !!S.melee, cp: 0, cast: null, auras: [] });
    u.res = S.res === 'rage' ? 0 : 100;
    if (u.pet && !S.pet) { this.remove(u.pet); u.pet = null; }
    if (S.pet && !u.pet) { u.pet = this.unit({ side: 'party', kind: 'pet', name: 'Ash', owner: u, x: u.x + 1.5, z: u.z, dir: u.dir, melee: true, role: 'pet', sp: { hp: 0.9, arm: 0.25 } }); this.refresh(u.pet); u.pet.hp = u.pet.max; }
  }
  remove(u) { u.gone = true; u.alive = false; this.units = this.units.filter(x => x !== u); this.foes = this.foes.filter(x => x !== u); this.emit('gone', { u }); }
  /** Three-person party: fill the two companion seats around the player's role. */
  formParty(saved) {
    for (const u of this.party.slice(1)) { if (u.pet) this.remove(u.pet); this.remove(u); }
    this.party.length = 1; const p = this.player, need = [];
    if (p.role !== 'tank') need.push(p.cls === 'warrior' ? ['paladin', 'aegis'] : ['warrior', 'bulwark']);
    if (p.role !== 'heal') need.push(p.cls === 'priest' ? ['druid', 'grove'] : ['priest', 'mercy']);
    const taken = new Set([p.cls, ...need.map(n => n[0])]);
    for (const d of [['mage', 'fire'], ['ranger', 'trapper'], ['druid', 'wildfang'], ['warrior', 'warlord'], ['mage', 'frost'], ['ranger', 'packlord']]) { if (need.length >= 2) break; if (!taken.has(d[0])) { need.push(d); taken.add(d[0]); } }
    for (const d of [['warrior', 'warlord'], ['mage', 'frost'], ['ranger', 'packlord']]) if (need.length < 2 && !need.some(n => n[1] === d[1])) need.push(d);
    (saved || need).forEach(([c, s, n], i) => {
      const u = this.mkAlly(c, s, n || NAMES[c][s.charCodeAt(0) % 2]); u.slot = i; u.react = 0.35 + this.rand() * 0.45;
      u.talents = autoTalents(c, s, this.level); u.x = p.x; u.z = p.z; this.refresh(u); u.hp = u.max;
    });
    this.emit('party');
  }
  place(x, z, dir) {
    for (const [i, u] of this.party.entries()) {
      const a = i === 1 ? -1.2 : 1.2, r = i ? 2.9 : 0, q = nearestFree(x + Math.sin(dir + Math.PI + a) * r, z + Math.cos(dir + Math.PI + a) * r) || { x, z };
      Object.assign(u, { x: q.x, z: q.z, dir, path: null, dash: null }); if (u.pet) Object.assign(u.pet, { x: q.x, z: q.z, path: null, dash: null });
    }
    this.emit('teleport');
  }
  spawnAll() {
    PACKS.forEach((p, i) => {
      if (p.boss ? this.bossDown[p.boss] : this.packsDown[i]) return;
      const list = p.boss ? [p.boss, ...(FOES[p.boss].with || [])] : p.mobs;
      list.forEach((id, k) => {
        const a = k * 2.4 + i, r = k ? 1.6 + k * 0.45 : 0, at = nearestFree(p.at[0] + Math.sin(a) * r, p.at[1] + Math.cos(a) * r);
        this.mkFoe(id, at.x, at.z, { pack: i, patrol: p.patrol ? [[at.x, at.z], [at.x + p.patrol[0] - p.at[0], at.z + p.patrol[1] - p.at[1]]] : null });
      });
    });
  }
  mkFoe(id, x, z, o = {}) {
    const def = FOES[id], u = this.unit({ side: 'foe', def, name: def.n, x, z, home: { x, z }, boss: !!def.boss, scale: def.scale || 1, dir: this.rand() * 0.8 - 0.4, threat: new Map(), ab: def.ab.map(a => ({ a, t: a.first ?? 0, used: false })), rad: 0.5 * (def.scale || 1), ...o });
    this.scaleFoe(u); u.hp = u.max; this.foes.push(u); return u;
  }
  scaleFoe(u) { const f = 1 + 0.1 * (this.level - START_LEVEL), fr = u.hp / u.max; u.lvl = this.level + (u.boss ? 2 : 1); u.max = Math.round(u.def.hp * FOE_HP * f * this.D.hp * (u.boss ? 1.45 : 1)); u.power = u.def.dmg * FOE_DMG * f * this.D.dmg; u.hp = Math.round(u.max * fr); }

  // --------------------------------------------------------------- stats
  /** Rebuild static modifiers from talents and gear. Call after either changes. */
  refresh(u) {
    if (u.side === 'foe') return;
    const L = this.level - START_LEVEL, own = u.owner || u, m = {}; const fr = u.max > 1 ? u.hp / u.max : 1;
    const add = (o, k = 1) => { for (const x in o) m[x] = (m[x] || 0) + o[x] * k; };
    for (const sid in CLASSES[own.cls].specs) for (const n of CLASSES[own.cls].specs[sid].tree) if (n.mods && own.talents[n.id]) add(n.mods, own.talents[n.id]);
    let gp = 0, gh = 0; for (const s in own.gear) { const g = own.gear[s]; gp += g.power; gh += g.hp; add({ crit: g.crit, haste: g.haste }); }
    if (!own.isPlayer) { const b = Object.keys(this.bossDown).length; gp += b * 5; gh += b * 70; }
    u.m = u.owner ? { dmg: own.m.petDmg || 0, hp: own.m.petHp || 0 } : m;
    u.power = 40 + 4 * L + gp;
    u.max = Math.round(((700 + 60 * L) * u.sp.hp + gh * (u.owner ? 0.7 : 1)) * (1 + (u.m.hp || 0))); u.hp = Math.min(u.max, Math.max(u.alive ? 1 : 0, Math.round(u.max * fr)));
    u.abilities = u.owner ? [] : this.abilitiesOf(u);
  }
  abilitiesOf(u) {
    const out = [...u.sp.bar]; for (const sid in CLASSES[u.cls].specs) for (const n of CLASSES[u.cls].specs[sid].tree) if (n.ability && u.talents[n.id] && !out.includes(n.ability) && !(A[n.ability].needsPet && !u.sp.pet)) out.push(n.ability);
    return out;
  }
  stats(u) {
    const s = { dmg: u.m.dmg || 0, heal: u.m.heal || 0, crit: 0.08 + (u.m.crit || 0), haste: u.m.haste || 0, armor: (u.sp?.arm || (u.boss ? 0.12 : 0.08)) + (u.m.armor || 0), keep: 1 - (u.m.dr || 0), regen: u.m.regen || 0, slow: 0, stun: false, root: false };
    for (const a of u.auras) {
      if (a.mods) for (const k in a.mods) if (k === 'dr') s.keep *= 1 - a.mods.dr; else s[k] = (s[k] || 0) + a.mods[k];
      if (a.slow) s.slow = Math.max(s.slow, a.slow); if (a.stun) s.stun = true; if (a.root) s.root = true;
    }
    if (u.boss) s.slow *= 0.3;
    s.speed = (u.def?.speed || RUN) * (1 - s.slow) * (s.stun || s.root ? 0 : 1); s.haste = 1 + Math.max(-0.5, s.haste);
    return (u.s = s);
  }

  // ---------------------------------------------------------------- auras
  has(u, id) { return !!u && u.auras.some(a => a.id === id); }
  mine(u, id, src) { return u.auras.some(a => a.id === id && a.src === src); }
  drop(u, id) { u.auras = u.auras.filter(a => a.id !== id); }
  aura(u, a) {
    if (!u.alive || u.evade) return; const old = u.auras.find(x => x.id === a.id && (x.src === a.src || a.mods || a.stun || a.root));
    a.t = a.dur; a.next = a.every || 0; a.pow = a.src ? a.src.power : 0;
    if (old) { if (old.every) a.next = Math.min(old.next, a.next); Object.assign(old, a); } else u.auras.push(a);
    if (u.side === 'foe' && a.src?.side === 'party') this.engage(u, a.src);
    this.stats(u);
  }
  stun(src, t, dur) { if (!t.boss && t.alive) { this.aura(t, { id: 'stun', n: 'Stunned', ic: 'swirl', dur, src, debuff: true, stun: true }); if (t.cast) this.stopCast(t); } }
  chill(src, t) { this.aura(t, { id: 'chill', n: 'Chilled', ic: 'shard', dur: 6, src, debuff: true, slow: 0.4 }); }
  hot(u) { if (!this.has(u, 'hotstreak')) { this.aura(u, { id: 'hotstreak', n: 'Hot Streak', ic: 'flame', dur: 12, src: u }); this.emit('proc', { u, id: 'pyroblast' }); } }
  absorb(u, t, c, o) { this.aura(t, { ...o, src: u, absorb: c * u.power * (1 + u.s.heal) * (1 + (u.m[o.id + '.dmg'] || 0)) }); this.fx('heal', t, { c: 0xfff0b0 }); this.engageHeal(u, c * u.power * 0.5); }

  // --------------------------------------------------------------- damage
  hit(u, t, c, s, o = {}) {
    if (!t?.alive || t.evade) return 0;
    const us = u.s.dmg === undefined ? this.stats(u) : u.s, id = o.id;
    let v = c * (o.pow ?? u.power) * (1 + us.dmg) * (1 + (u.m[s + '.dmg'] || 0)) * (1 + (id && !o.raw && u.m[id + '.dmg'] || 0)) * (0.95 + this.rand() * 0.1);
    const crit = u.side === 'party' && !o.nocrit && this.rand() < (o.crit ?? us.crit); if (crit) v *= 1.6 + (u.m.critDmg || 0);
    v = this.damage(u, t, v, s, { ...o, crit }); if (crit && o.onCrit) o.onCrit(); return v;
  }
  damage(u, t, v, s, o = {}) {
    if (!t.alive) return 0; if (!t.s.keep) this.stats(t);
    if (s === 'phys') v *= 1 - Math.min(0.7, t.s.armor); v *= Math.max(0.25, t.s.keep);
    let soaked = 0;
    for (const a of t.auras) if (a.absorb > 0 && v > 0) { const k = Math.min(a.absorb, v); a.absorb -= k; v -= k; soaked += k; if (a.absorb <= 0) a.t = 0; }
    v = Math.round(v); t.hp -= v; const own = u?.owner || u;
    if (own) this.tally(own, t.side === 'foe' ? 'dmg' : 'x', v); if (t.side === 'party' && !t.owner) this.tally(t, 'taken', v);
    this.emit('hit', { u, t, v, soaked: Math.round(soaked), s, crit: o.crit, dot: o.dot, id: o.id });
    if (t.side === 'foe') { this.engage(t, u); if (u?.alive) t.threat.set(u, (t.threat.get(u) || 0) + v * (o.threat || 1) * (u.role === 'tank' ? 5 : u.role === 'pet' ? 0.6 : 1) * (1 + (u.m?.threat || 0))); }
    else { if (t.resType === 'rage') t.res = Math.min(100, t.res + Math.min(12, 2 + v / t.max * 60)); if (u && !u.engaged && u.side === 'foe') this.engage(u, t); }
    if (t.hp <= 0) this.kill(t, u);
    return v;
  }
  heal(u, t, c, id, o = {}) {
    if (!t?.alive) return; const crit = this.rand() < u.s.crit;
    this.healFlat(u, t, c * (o.pow ?? u.power) * (1 + u.s.heal) * (1 + (u.m[id + '.dmg'] || 0)) * (0.95 + this.rand() * 0.1) * (crit ? 1.5 : 1), id, { ...o, crit });
  }
  healFlat(u, t, v, id, o = {}) {
    if (!t.alive) return; v *= 1 + (t.m.taken || 0); const real = Math.round(Math.min(v, t.max - t.hp)); t.hp += real;
    this.tally(u.owner || u, 'heal', real); this.emit('heal', { u, t, v: real, crit: o.crit, hot: o.hot, id }); if (!o.hot) this.fx('heal', t, { c: 0xa0ff9a }); this.engageHeal(u, real);
  }
  engageHeal(u, v) { const e = this.foes.filter(f => f.engaged && f.alive); for (const f of e) f.threat.set(u, (f.threat.get(u) || 0) + v * 0.4 / e.length); }
  tally(u, k, v) { if (u.side !== 'party') return; const m = this.meter[u.id] ||= { u, dmg: 0, heal: 0, taken: 0 }; if (k in m) m[k] += v; }
  taunt(u, t) { if (!t.alive) return; this.engage(t, u); const top = Math.max(0, ...t.threat.values()); t.threat.set(u, Math.max(t.threat.get(u) || 0, top * 1.15 + 50)); t.fix = u; t.fixT = 3; this.fx('mark', t, { c: 0xff5030 }); }
  kick(u, t) {
    if (t.cast?.kick) { this.emit('kick', { u, t, n: t.cast.n }); this.stopCast(t); t.lock = 2.5; if (u.isPlayer) this.kicks = (this.kicks || 0) + 1; return true; }
    return false;
  }
  stopCast(u) { if (u.cast?.zones) for (const z of u.cast.zones) z.dead = true; if (u.cast) this.emit('caststop', { u }); u.cast = null; }
  kill(t, by) {
    t.hp = 0; t.alive = false; t.deadT = 0; this.stopCast(t); t.auras = []; t.path = null; t.dash = null; this.emit('death', { t, by });
    if (t.side === 'party') { if (!t.owner) { this.say(`${t.name} has fallen.`, 'bad'); if (t.isPlayer) this.deaths++; const k = by?.def?.yell?.kill; if (k && this.time - (by.yellT || -99) > 12) { by.yellT = this.time; this.yell(by, k); } } return; }
    for (const p of this.party) if (p.target === t) p.lastTarget = t;
    this.kills++; for (const z of this.zones) if (z.src === t) z.dead = true;
    if (t.def.xp) this.gainXp(t.def.xp);
    if (t.boss) {
      const id = t.def.id; this.bossDown[id] = Math.round(this.time); if (t.def.yell?.die) this.yell(t, t.def.yell.die);
      for (const f of this.foes) if (f.def.add && f.alive && f.boss === false && f.owner2 === t) this.kill(f, by);
      const items = lootFor(id, this.player.cls, CLASSES[this.player.cls].armor, this.player.role, this.rand); if (items.length) this.loot.push({ boss: t.name, items });
      if (id === 'rusk') { this.flags.key = true; this.say('You take the Hollowmoor gate key.', 'good'); }
      if (this.bossDown.brannoc && this.bossDown.ysolde && !DOORS.throne.open) { this.openDoor('throne'); this.say('Both seals are broken. The way to the throne stands open.', 'good'); }
      for (const u of this.party) { this.refresh(u); if (u.pet) this.refresh(u.pet); }
      this.emit('boss', { id, t }); if (t.def.final) { this.won = true; this.wonAt = this.time; this.emit('won'); }
    } else if (t.pack !== undefined && !this.foes.some(f => f.pack === t.pack && f.alive)) this.packsDown[t.pack] = 1;
    this.emit('save');
  }
  yell(u, text) { this.emit('yell', { u, text }); }
  gainXp(v) {
    if (this.level >= MAX_LEVEL) return; this.xp += v; this.emit('xp', { v });
    while (this.xp >= 100 && this.level < MAX_LEVEL) {
      this.xp -= 100; this.level++;
      for (const u of this.party) { if (!u.isPlayer) u.talents = autoTalents(u.cls, u.spec, this.level, u.talents); this.refresh(u); if (u.pet) this.refresh(u.pet); if (u.alive) { u.hp = u.max; if (u.resType === 'mana') u.res = 100; } }
      this.emit('level', { level: this.level });
    }
  }
  openDoor(id) { DOORS[id].open = true; this.flags[id] = true; rebuildWalk(); this.emit('door', { id }); }

  // ------------------------------------------------------------- targeting
  foesNear(p, r, u) { return this.foes.filter(f => f.alive && !f.evade && Math.hypot(f.x - p.x, f.z - p.z) <= r + f.rad && (!u || u.isPlayer || f.engaged)); }
  friendsNear(p, r) { return this.party.filter(f => f.alive && dist(f, p) <= r); }
  behind(u, t) { return Math.abs(angDiff(t.dir, ang(u, t))) < 1.2; }
  reach(u, a, t) { return (a.range || 0) + (t.rad || 0.5) + 0.3; }
  cost(u, a) { return a.cost ? Math.round(a.cost * (1 + (u.m[a.id + '.cost'] || 0))) : 0; }
  cdOf(u, a) { return Math.max(0.5, (a.cd || 0) + (u.m[a.id + '.cd'] || 0)); }
  castOf(u, a) { return a.instantIf && this.has(u, a.instantIf) ? 0 : Math.max(0.5, a.cast + (u.m[a.id + '.cast'] || 0)) / u.s.haste; }
  /** Pick the unit an ability will land on, following WoW-style assist rules. */
  resolve(u, a, t) {
    if (a.tgt === 'self') return u;
    if (a.tgt === 'friend') return t?.side === 'party' && !t.owner && t.alive ? t : u;
    if (t?.side === 'party') t = t.target; if (t?.side === 'foe' && t.alive) return t;
    if (!u.isPlayer) return null;
    let best = null, bs = 1e9; for (const f of this.foes) { if (!f.alive || f.evade) continue; const d = dist(u, f); if (d > 32 || !los(u, f)) continue; const s = d + Math.abs(angDiff(ang(u, f), u.dir)) * 8 - (f.engaged ? 12 : 0); if (s < bs) { bs = s; best = f; } }
    return best;
  }
  /** Why the ability can't be used right now, or '' if it can. */
  check(u, a, t) {
    if (!u.alive) return 'You are dead'; if (u.s.stun) return 'Stunned';
    if ((u.cds[a.id] || 0) > 0) return 'Not ready yet'; if (!a.nogcd && u.gcd > 0) return 'Not ready yet';
    if (u.cast && !(a.nogcd && !a.cast)) return 'Already casting';
    if (this.cost(u, a) > u.res) return `Not enough ${RES[u.resType].n.toLowerCase()}`;
    if (a.finisher && !u.cp) return 'Needs combo points'; if (a.needsPet && !u.pet?.alive) return 'Your wolf is down';
    if (!t) return 'No target';
    if (t !== u) {
      const d = dist(u, t); if (d > this.reach(u, a, t)) return 'Out of range'; if (a.minRange && d < a.minRange) return 'Too close';
      if (!los(u, t)) return 'No line of sight'; if (a.below && t.hp / t.max > a.below) return `Target must be below ${a.below * 100}% health`;
      if (u.s.root && (a.id === 'charge' || a.id === 'pounce')) return 'Rooted';
    }
    if (u.moving > 0 && ((a.cast && this.castOf(u, a) > 0) || a.chan) && !a.moving) return 'Can\'t cast while moving';
    return '';
  }
  cast(u, id, target) {
    const a = A[id], t = this.resolve(u, a, target); const why = this.check(u, a, t); if (why) return why;
    if (u.isPlayer && a.tgt === 'enemy') { if (u.target?.side !== 'party') u.target = t; u.auto = true; }
    if (t !== u && !(u.isPlayer && u.steer)) u.dir = ang(u, t);
    const ct = a.cast ? this.castOf(u, a) : 0; if (!a.nogcd) u.gcd = Math.max(0.8, GCD / u.s.haste);
    if (ct > 0) { u.cast = { a, n: a.n, t: 0, dur: ct, target: t }; this.emit('caststart', { u, a }); return ''; }
    if (a.chan) { this.pay(u, a); u.cast = { a, n: a.n, t: 0, dur: a.chan / u.s.haste, target: t, chan: true, tick: a.tick / u.s.haste, next: 0 }; this.emit('caststart', { u, a }); return ''; }
    this.pay(u, a); this.release(u, a, t); return '';
  }
  pay(u, a) { u.res = clamp(u.res - this.cost(u, a) + (a.gain || 0), 0, 100); if (a.cd) u.cds[a.id] = this.cdOf(u, a); if (a.instantIf) this.drop(u, a.instantIf); }
  release(u, a, t) {
    let cp = 0; if (a.finisher) { cp = u.cp; u.cp = 0; } else if (a.cp) u.cp = Math.min(5, u.cp + a.cp);
    this.emit('use', { u, a, t });
    const go = () => { if (a.tgt === 'self' || t.alive) a.run(this, u, t, a, cp); };
    if (a.proj) this.shots.push({ src: u, t, x: u.x, z: u.z, h: 1.3, c: a.proj, sp: a.ic === 'arrow' || a.ic === 'arrows' || a.ic === 'target' ? 42 : 26, go, ic: a.ic, id: this.nextId++, big: a.id === 'pyroblast' || a.id === 'comet' }); else go();
  }
  dash(u, t) { const a = ang(t, u), r = t.rad + 1.4, p = nearestFree(t.x + Math.sin(a) * r, t.z + Math.cos(a) * r, 4); if (p) { u.dash = { ...p, sp: 30, t: 1.2 }; u.path = null; } }
  leap(u, d) {
    const g = { x: u.x, z: u.z }; moveBy(g, Math.sin(u.dir) * d, Math.cos(u.dir) * d);
    if (d > 0) { u.x = g.x; u.z = g.z; this.emit('blink', { u }); } else u.dash = { ...g, sp: 24, t: 1, face: u.dir, hop: true };
    u.path = null;
  }
  mendPet(u) { const p = u.pet; if (!p) return; if (!p.alive) { this.revive(p, 0.6); p.x = u.x; p.z = u.z; } else this.aura(p, { id: 'mendpet', n: 'Mend Pet', ic: 'heart', dur: 8, src: u, every: 1, hot: 1.1, ab: 'mendpet' }); }

  // ---------------------------------------------------------------- zones
  zone(o) { const z = { id2: this.nextId++, t: 0, delay: 0, dur: 0, every: 1, next: 0, shape: 'circle', dir: 0, ...o }; z.hostile = z.src.side === 'foe'; this.zones.push(z); this.emit('zone', { z }); return z; }
  inZone(z, u, pad = 0) {
    const d = Math.hypot(u.x - z.x, u.z - z.z); if (d > z.r + pad) return false;
    return z.shape !== 'cone' || d < 1.2 || Math.abs(angDiff(z.dir, Math.atan2(u.x - z.x, u.z - z.z))) < z.half + pad / Math.max(2, d);
  }
  stepZones(dt) {
    for (const z of this.zones) {
      if (z.dead) continue; z.t += dt; if (z.t < z.delay) continue;
      if (z.boom) { const b = z.boom; z.boom = null; b(z); this.emit('zoneboom', { z }); if (!z.dur) { z.dead = true; continue; } }
      if (z.t > z.delay + z.dur) { z.dead = true; continue; }
      if ((z.next -= dt) <= 0) {
        z.next = z.every; const list = z.hostile ? this.party.concat(this.party.map(p => p.pet).filter(Boolean)) : this.foes;
        for (const t of list) if (t.alive && this.inZone(z, t, z.hostile ? -0.2 : t.rad)) {
          if (!z.hostile && !t.engaged && !z.src.isPlayer) continue;
          this.hit(z.src, t, z.coef, z.s, { id: z.id, dot: true, raw: true, threat: z.threat, nocrit: z.hostile }); if (z.chill) this.chill(z.src, t);
        }
      }
    }
    this.zones = this.zones.filter(z => { if (z.dead) this.emit('zonegone', { z }); return !z.dead; });
  }

  // --------------------------------------------------------------- combat
  engage(f, by) {
    if (f.side !== 'foe' || !f.alive || f.evade) return; if (f.engaged) return;
    const src = by?.owner || by, pack = f.pack === undefined ? [f] : this.foes.filter(x => x.pack === f.pack && x.alive && !x.evade);
    for (const x of pack) { if (x.engaged) continue; this.scaleFoe(x); x.engaged = true; x.engT = this.time; for (const a of x.ab) a.t = (a.a.first ?? 0) * (0.85 + this.rand() * 0.3); if (src) x.threat.set(by, (x.threat.get(by) || 0) + 1); if (x.boss) { this.emit('pull', { u: x }); if (x.def.yell?.pull) this.yell(x, x.def.yell.pull); } }
    this.emit('aggro', { u: f });
  }
  resetFoe(f) {
    if (f.def.add) return this.remove(f); this.stopCast(f);
    Object.assign(f, { engaged: false, evade: true, target: null, fix: null, path: null, dash: null, auras: [], lock: 0 }); f.threat.clear(); for (const a of f.ab) a.used = false;
  }
  revive(u, frac) { u.alive = true; u.hp = Math.round(u.max * frac); u.res = u.resType === 'rage' ? 0 : 60; u.auras = []; u.cast = null; u.dash = null; this.stats(u); this.emit('revive', { u }); this.fx('beam', u, { c: 0xffe9a0 }); }
  get wiped() { return this.party.every(u => !u.alive); }
  /** After a wipe: wake at the last shrine. */
  releaseSpirit() {
    if (!this.wiped) return; for (const f of [...this.foes]) if (f.alive && (f.engaged || f.evade || f.def.add)) { this.resetFoe(f); if (!f.gone) { f.x = f.home.x; f.z = f.home.z; f.evade = false; f.hp = f.max; } }
    this.zones.forEach(z => this.emit('zonegone', { z })); this.zones = []; this.shots = []; this.order = null;
    const s = SHRINES[this.shrine], p = nearestFree(s.x, s.z + 1.5) || s; this.place(p.x, p.z, Math.PI);
    for (const u of this.party) { this.revive(u, 1); u.res = u.resType === 'rage' ? 0 : 100; u.cds = {}; if (u.pet) this.revive(u.pet, 1); }
    this.player.target = null; this.combat = false; this.emit('save');
  }
  interactAt() {
    const p = this.player; if (!p.alive) return null; const near = (x, z, r) => Math.hypot(p.x - x, p.z - z) < r;
    if (!DOORS.gate.open && near(6, 18.6, 3.5)) return { label: 'Turn the winch', use: () => { this.openDoor('gate'); this.say('The portcullis grinds open.', 'good'); } };
    if (!DOORS.gate.open && near(0, 23, 5.5)) return this.flags.key ? { label: 'Unlock the gate', use: () => { this.openDoor('gate'); this.say('The key turns. The portcullis grinds open.', 'good'); } } : { label: 'Try the gate', use: () => { this.flags.tried = true; this.say('Locked. There must be a key, or another way in.', 'warn'); this.emit('quest'); } };
    if (!DOORS.throne.open && near(0, -76, 4)) return { label: 'Examine the seal', use: () => this.say(`The door is bound by grief and by fang. Seals broken: ${!!this.bossDown.brannoc + !!this.bossDown.ysolde} of 2.`, 'warn') };
    if (near(-1.8, 95.2, 3)) return { label: 'Read the journal', use: () => { this.flags.journal = true; this.emit('journal'); this.emit('quest'); } };
    return null;
  }
  quest() {
    const b = this.bossDown, p = this.player, out = []; const inside = p.z < 20 && !(p.x < -40 && p.z > -34);
    if (this.won) return [['The Hollow King is dead', true]];
    if (!this.flags.gate && !this.flags.inside) {
      out.push(['Find a way into Hollowmoor Keep', false]); if (this.flags.tried || this.flags.key) out.push([this.flags.key ? 'Use the gate key at Hollowmoor Gate' : 'Rusk holds the gate key: camp east of Ashwick', false, 1]);
      if (this.flags.journal) out.push(['Or: the old drain in the ravine, west of the upper road', false, 1]); return out;
    }
    if (!b.brannoc || !b.ysolde) out.push(['Break the throne room seals', false]);
    out.push(['Kennelmaster Brannoc, the Lower Ward', !!b.brannoc, 1], ['Sister Ysolde, the Chapel of Tears', !!b.ysolde, 1]);
    if (b.brannoc && b.ysolde) out.push(['Slay Lord Malreth on his throne', false]);
    if (this.flags.seenDrain && !b.gristle) out.push(['Optional: the thing in the cistern', false, 1]);
    return out;
  }

  // ----------------------------------------------------------------- step
  step(dt) {
    if (!this.won || this.combat) this.time += dt; const p = this.player;
    for (const u of this.units) {
      const f = u.side === 'foe'; if (!u.alive) { u.deadT += dt; continue; } if (f && !u.engaged && !u.evade && dist(u, p) > 65) continue;
      this.stats(u); this.tick(u, dt); if (!u.alive) continue;
      if (u.dash) { const d = u.dash, l = Math.hypot(d.x - u.x, d.z - u.z), s = d.sp * dt; d.t -= dt; if (l <= s || d.t < 0) { if (l <= s) { u.x = d.x; u.z = d.z; } u.dash = null; } else { u.x += (d.x - u.x) / l * s; u.z += (d.z - u.z) / l * s; if (d.face === undefined) u.dir = Math.atan2(d.x - u.x, d.z - u.z); } u.moving = 0; continue; }
      if (u.s.stun) { u.moving = 0; continue; }
      if (f) thinkFoe(this, u, dt); else if (u.owner) thinkPet(this, u, dt); else if (!u.isPlayer || this.auto) thinkAlly(this, u, dt); else this.playerStep(u, dt);
      this.autoAttack(u, dt);
    }
    for (const s of this.shots) { const t = s.t, d = Math.hypot(t.x - s.x, t.z - s.z), m = s.sp * dt; if (!t.alive && !t.deadT) s.dead = true; if (d <= m + 0.4) { s.dead = true; s.x = t.x; s.z = t.z; this.emit('impact', { s }); s.go(); } else { s.x += (t.x - s.x) / d * m; s.z += (t.z - s.z) / d * m; } }
    this.shots = this.shots.filter(s => !s.dead); this.stepZones(dt); this.world(dt);
  }
  tick(u, dt) {
    for (const k in u.cds) if ((u.cds[k] -= dt) <= 0) delete u.cds[k]; u.gcd = Math.max(0, u.gcd - dt); if (u.fixT > 0) u.fixT -= dt; if (u.lock > 0) u.lock -= dt;
    if (u.auras.length) {
      for (const a of [...u.auras]) { a.t -= dt; if (a.every && (a.next -= dt) <= 0) { a.next += a.every; if (a.dot) { const v = this.hit(a.src, u, a.dot, a.s, { id: a.ab || a.id, pow: a.pow, dot: true }); if (a.leech) this.healFlat(a.src, a.src, v * a.leech, a.id, { hot: true }); } if (a.hot) this.heal(a.src, u, a.hot, a.ab, { pow: a.pow, hot: true }); if (!u.alive) return; } }
      if (u.auras.some(a => a.t <= 0)) { u.auras = u.auras.filter(a => a.t > 0); this.stats(u); }
    }
    if (u.side === 'party') {
      const r = u.resType, k = 1 + u.s.regen; if (r === 'rage') { if (!this.combat) u.res = Math.max(0, u.res - 2 * dt); } else if (r) u.res = Math.min(100, u.res + dt * (r === 'mana' ? (this.combat ? 1.5 : 7) : r === 'focus' ? 5.5 : 10.5) * k * (r === 'mana' ? 1 : u.s.haste));
      if (!this.combat) u.hp = Math.min(u.max, u.hp + u.max * 0.05 * dt);
    }
    const c = u.cast; if (!c || u.side === 'foe') return; const a = c.a;
    if ((u.moving > 0 && !a.moving) || (a.tgt !== 'self' && !c.target.alive)) return this.stopCast(u);
    c.t += dt;
    if (c.chan) { while (c.next <= c.t && c.next < c.dur - 0.01) { c.next += c.tick; if (a.tgt === 'self' || (c.target.alive && los(u, c.target))) a.run(this, u, c.target, a, 0); } if (c.t >= c.dur) u.cast = null; }
    else if (c.t >= c.dur) { u.cast = null; if (this.cost(u, a) <= u.res && (a.tgt === 'self' || los(u, c.target))) { this.pay(u, a); this.release(u, a, c.target); } }
    if (u.queue && u.isPlayer && !u.cast) { const q = u.queue; u.queue = null; if (this.time < q.until) this.cast(u, q.id, q.t); }
  }
  playerStep(u, dt) {
    const i = u.input; u.moving = 0; if (i && (i.x || i.z) && u.s.speed > 0) { const l = Math.hypot(i.x, i.z), back = i.back ? 0.6 : 1, v = u.s.speed * back * dt / Math.max(1, l); moveBy(u, i.x * v, i.z * v); u.moving = u.s.speed * back; }
    if (u.queue && !u.cast && u.gcd <= 0) { const q = u.queue; u.queue = null; if (this.time < q.until) this.cast(u, q.id, q.t); }
    if (u.target?.gone) u.target = null;
  }
  /** Player button press: casts now, or queues if nearly ready. */
  press(id, target) {
    const u = this.player, a = A[id], why = this.cast(u, id, target); if (!why) return '';
    const left = Math.max(u.gcd, u.cds[id] || 0, u.cast && !u.cast.chan ? u.cast.dur - u.cast.t : 0);
    if (left > 0 && left < 0.45 && (why === 'Not ready yet' || why === 'Already casting')) { u.queue = { id, t: target, until: this.time + 0.6 }; return ''; } return why;
  }
  autoAttack(u, dt) {
    u.swing -= dt; if (u.swing > 0 || u.cast || !u.alive) return;
    const t = u.side === 'foe' ? (u.engaged && u.target) : u.isPlayer && !this.auto ? (u.auto && (u.target?.side === 'party' ? u.target.target : u.target)) : u.target;
    if (!t || !t.alive || t.side === u.side || t.evade) return; const d = dist(u, t);
    if (u.side === 'foe') { const rg = u.def.ranged; if (d > (rg || 2.4 + u.rad) + 0.6 || !los(u, t)) return; u.swing = 2 / u.s.haste; u.dir = ang(u, t); this.emit('swing', { u, t }); if (rg) this.shots.push({ src: u, t, x: u.x, z: u.z, h: 1.4, c: u.def.caster || 0xc8b890, sp: 26, id: this.nextId++, ic: u.def.caster ? 'orb' : 'arrow', go: () => this.hit(u, t, 0.8, u.def.caster ? 'shadow' : 'phys', { id: 'auto', nocrit: true }) }); else this.hit(u, t, 1, 'phys', { id: 'auto', nocrit: true }); return; }
    if (u.owner) { if (d > 3 + t.rad) return; u.swing = 1.5 / u.s.haste; this.emit('swing', { u, t }); this.hit(u, t, 0.62, 'phys', { id: 'auto' }); if (this.has(u, 'pcleave')) for (const e of this.foesNear(u, 5, u)) if (e !== t) this.hit(u, e, 0.4, 'phys', { id: 'auto' }); return; }
    const bow = u.cls === 'ranger'; if (!u.melee && !bow) return; if (d > (bow ? 30 : 3.4) + t.rad || !los(u, t)) return;
    u.swing = (u.resType === 'energy' ? 1.2 : 2) / u.s.haste; if (!u.steer) u.dir = ang(u, t); this.emit('swing', { u, t }); if (u.resType === 'rage') u.res = Math.min(100, u.res + 9);
    const c = u.resType === 'energy' ? 0.36 : 0.55; if (bow) this.shots.push({ src: u, t, x: u.x, z: u.z, h: 1.3, c: 0xe8d8a0, sp: 42, ic: 'arrow', id: this.nextId++, go: () => this.hit(u, t, 0.42, 'phys', { id: 'auto' }) }); else this.hit(u, t, c, 'phys', { id: 'auto', threat: 1.2 });
  }
  world(dt) {
    const p = this.player, was = this.combat, alive = this.party.filter(u => u.alive);
    this.combat = this.foes.some(f => f.alive && f.engaged);
    if (this.combat && !was) { this.combatT = 0; if (this.time - (this.lastFight || -99) > 3) { this.meter = {}; this.fightT = 0; } this.emit('combat', { on: true }); }
    if (!this.combat && was) { this.lastFight = this.time; this.order = null; this.restT = 0; this.emit('combat', { on: false }); }
    if (this.combat) { this.combatT += dt; this.fightT += dt; if (!alive.length) for (const f of [...this.foes]) if (f.engaged) this.resetFoe(f); }
    else if (alive.length && alive.length < this.party.length) { this.restT = (this.restT || 0) + dt; if (this.restT > 3) for (const u of this.party) if (!u.alive) { const at = alive[0]; this.revive(u, 0.5); if (dist(u, at) > 25) { u.x = at.x; u.z = at.z; } } }
    if (!this.combat) for (const u of this.party) if (u.pet && !u.pet.alive && u.alive && u.pet.deadT > 5) { this.revive(u.pet, 0.6); u.pet.x = u.x; u.pet.z = u.z; }
    if (alive.length && p.alive) for (const s of SHRINES) if (s.id !== this.shrine && dist(s, p) < 6 && !this.combat) { this.shrine = s.id; this.say(`${s.name} shrine attuned. You will wake here if the party falls.`, 'good'); this.fx('beam', s, { c: 0x80d8ff }); this.emit('save'); }
    const z = zoneAt(p.x, p.z); if (z.name !== this.zoneName) { this.zoneName = z.name; if (z.id === 'cistern' || z.id === 'drain1') this.flags.seenDrain = true; if (z.id === 'crypt' || z.id === 'courtyard' || z.id === 'hall') this.flags.inside = true; this.emit('area', { z }); this.emit('quest'); }
    if (this.foes.some(f => !f.alive && f.deadT > 25)) for (const f of [...this.foes]) if (!f.alive && f.deadT > 25) this.remove(f);
  }
  learn(id) { this.player.talents[id] = (this.player.talents[id] || 0) + 1; this.refresh(this.player); if (this.player.pet) this.refresh(this.player.pet); this.emit('talents'); this.emit('save'); }
  respec(spec) { const p = this.player; p.talents = {}; const roleWas = p.role; if (spec !== p.spec) this.setSpec(p, spec); this.refresh(p); if (p.role !== roleWas) this.formParty(); this.place(p.x, p.z, p.dir); this.emit('talents'); this.emit('save'); }
  equip(it) { this.player.gear[it.slot] = it; this.refresh(this.player); if (this.player.pet) this.refresh(this.player.pet); this.emit('gear'); this.emit('save'); }
  pointsLeft() { return pointsAt(this.level) - Object.values(this.player.talents).reduce((a, b) => a + b, 0); }
  save() { const p = this.player; return { v: 1, cls: p.cls, spec: p.spec, name: p.name, diff: this.diff, level: this.level, xp: this.xp, gear: p.gear, talents: p.talents, flags: this.flags, bossDown: this.bossDown, packsDown: this.packsDown, shrine: this.shrine, time: this.time, deaths: this.deaths, kills: this.kills, won: this.won, party: this.party.slice(1).map(u => [u.cls, u.spec, u.name]) }; }
}
export { ang, clearLine, groundY };
