// Static checks: every referenced ability exists, trees make sense, every map can be walked and finished.
import assert from 'node:assert/strict';
import { A, CLASSES, LEARN_AT, LEVEL_GOAL, MAX_LEVEL, TIER_REQ, autoTalents, pointsAt, treeSpent } from '../src/classes.js';
import { FOES } from '../src/foes.js';
import { CHANCE, QUALITY, SLOTS, chanceFor, lookOf, lootFor, mendItem, rollItem, rollQuality } from '../src/gear.js';
import { BRACKETS, MAPS, bracketOf, unlocked } from '../src/maps.js';
import { DOORS, SHRINES, clearLine, findPath, free, loadMap, nearestFree, rebuildWalk } from '../src/world.js';
import { Sim, heroOf } from '../src/sim.js';
import { GLYPHS } from '../src/icons.js';

for (const [cls, C] of Object.entries(CLASSES)) {
  assert.equal(Object.keys(C.specs).length, 2, `${cls} has two trees`);
  for (const [sid, s] of Object.entries(C.specs)) {
    for (const id of [...s.bar, ...s.rot.map(r => r[0]), ...s.tree.filter(n => n.ability).map(n => n.ability)]) assert(A[id], `${sid}: ability ${id}`);
    assert(s.bar.length <= LEARN_AT.length, `${sid}: every ability has a level`);
    for (const n of s.tree) assert(GLYPHS[n.ic], `glyph ${n.ic}`);
    for (const n of s.tree) if (n.mods) for (const k of Object.keys(n.mods)) { const [a, b] = k.split('.'); if (b) assert(A[a] || ['shadow', 'fire', 'frost'].includes(a), `${sid}: modifier ${k}`); }
    assert.equal(treeSpent(s.tree, autoTalents(cls, sid, MAX_LEVEL)), pointsAt(MAX_LEVEL)); assert(autoTalents(cls, sid, LEVEL_GOAL)[s.tree.at(-1).id], `${sid}: capstone undercroftable by ${LEVEL_GOAL}`);
    const S = new Sim({ cls, spec: sid }); assert.equal(S.party.length, 3, `${sid}: three in the party`); assert.equal(S.player.abilities.length, 3, `${sid}: three abilities at level 1`);
    for (const r of ['tank', 'heal', 'dps']) assert.equal(S.party.filter(u => u.role === r).length, 1, `${sid}: one ${r}`);
  }
}
assert(pointsAt(MAX_LEVEL) > TIER_REQ[2]);
for (const id in A) assert(GLYPHS[A[id].ic], `glyph ${A[id].ic} for ${id}`);

for (const [id, M] of Object.entries(MAPS)) {
  loadMap(M); const say = m => `${id}: ${m}`; assert.equal(M.id, id); assert(bracketOf(M).min === M.min && bracketOf(M).max === M.max, say('bracket'));
  assert.equal(SHRINES.length, M.shrines.length, say('shrine names')); assert(SHRINES.every(s => s.name), say('shrine names'));
  for (const p of M.packs) { assert(free(...p.at), say(`spawn ${p.at}`)); if (p.patrol) assert(free(...p.patrol) && clearLine({ x: p.at[0], z: p.at[1] }, { x: p.patrol[0], z: p.patrol[1] }), say(`patrol ${p.patrol}`)); for (const m of p.mobs || [p.boss]) assert(FOES[m], say(m)); }
  const bosses = M.packs.filter(p => p.boss).map(p => p.boss); assert.equal(bosses.length, 5, say('five bosses'));
  for (const b of [...Object.keys(M.seal.needs), M.final, M.optional, ...(M.gate.key ? [M.gate.key] : [])]) assert(bosses.includes(b), say(b)); assert(FOES[M.final].final);
  for (const f of [...M.mouths, ...M.inside, ...M.sideZones]) assert(M.floors.some(q => q.id === f), say(f));
  const to = p => findPath({ x: 0, z: 159 }, { x: p[0], z: p[1] }, 1e5), final = M.packs.find(p => p.boss === M.final).at, inner = M.packs.find(p => p.boss === Object.keys(M.seal.needs)[0]).at;
  assert(to(M.gate.at), say('the gate can be undercrofted')); for (const s of M.gate.switches || []) assert(to([s.x, s.z]), say(s.label));
  assert(to(inner), say('the hidden way in bypasses the locked gate')); assert(!to(final), say('the last boss is sealed'));
  assert(to(M.gate.winch), say('the winch can be undercrofted from inside'));
  DOORS[M.seal.door].open = true; rebuildWalk(); for (const p of M.packs) assert(to(p.at), say(`pack ${p.at} can be undercrofted`)); for (const s of SHRINES) assert(to([s.x, s.z]) && nearestFree(s.x, s.z + 1.5, 3), say(`shrine ${s.name}`));
  DOORS[M.gate.door].open = true; rebuildWalk(); assert(to(final), say('finishable'));
  for (const b of bosses) for (let k = 0; k < 20; k++) for (const it of lootFor(FOES[b], { cls: 'mage', armor: 'cloth', role: 'dps', rand: Math.random, lvl: 9, table: bracketOf(M).quality })) { assert(SLOTS[it.slot]); assert(it.power > 0 && it.hp > 0); assert.equal(it.q, 'common', 'levels 1 to 15 drop common items'); assert(!it.crit && !it.haste); }
}
for (const b of BRACKETS) for (const q in b.quality) assert(QUALITY[q]); { let n = 0; for (let i = 0; i < 4000; i++) if (rollQuality(BRACKETS[2].quality, Math.random) === 'rare') n++; assert(n > 120 && n < 380, 'rares are rare'); }

// The Undercroft stays shut until Hollowmoor Keep is cleared, and killed slimes come apart until only the smallest are left.
assert(unlocked('hollowmoor')); assert(!unlocked('undercroft', {})); assert(unlocked('undercroft', { hollowmoor: 1 }));
for (const [id, f] of Object.entries(FOES)) if (f.split) { assert(FOES[f.split.to], id); assert(FOES[f.split.to].hp < f.hp && FOES[f.split.to].dmg < f.dmg, `${id} breaks into weaker slimes`); assert.equal(!!FOES[f.split.to].add, !!f.add, id); }
{ const S = new Sim({ cls: 'mage', spec: 'fire', map: 'undercroft' }), i = S.map.packs.findIndex(p => p.mobs?.join() === 'greatsludge,greatsludge'), live = () => S.foes.filter(f => f.pack === i && f.alive), seen = [];
  while (live().length) { seen.push(live().length); assert(!S.packsDown[i]); S.kill(live()[0], S.player); } assert.equal(Math.max(...seen) > 2, true); assert.equal(seen.length, 2 * (1 + 2 * (1 + 3))); assert(S.packsDown[i]);
  const b = S.foes.find(f => f.def.id === 'curdle'); S.mkFoe('tallowAdd', b.x, b.z, { owner2: b, pack: undefined }); S.kill(b, S.player); assert(!S.foes.some(f => f.alive && f.def.add), 'a dead boss leaves no slimes behind'); }

// Saving and loading keeps the run; moving on keeps only the hero.
const S = new Sim({ cls: 'mage', spec: 'fire', map: 'undercroft' }); S.gainXp(400); S.learn('i1'); S.openDoor('gate'); assert(S.level > 3); assert(S.player.abilities.length > 3);
const kept = JSON.parse(JSON.stringify(S.save())); assert.equal(kept.v, 2); assert.equal(kept.map, 'undercroft');
const R = new Sim({ ...kept, seed: 1, save: kept }); assert.equal(R.level, S.level); assert.equal(R.player.talents.i1, 1); assert(DOORS.gate.open); assert.equal(R.pointsLeft(), S.pointsLeft());
const N = new Sim({ ...heroOf(kept), map: 'hollowmoor', hero: heroOf(kept) }); assert.equal(N.level, S.level); assert(!DOORS.gate.open); assert.equal(N.map.id, 'hollowmoor'); assert(N.foes.every(f => Math.abs(f.lvl - N.level) <= 1));
S.gainXp(1e6); assert.equal(S.level, MAX_LEVEL); assert(S.foes.every(f => f.lvl <= 15));
{ // loot is a chance, never a promise, and no two pieces look alike
  for (const k in CHANCE) for (const p of CHANCE[k]) assert(p > 0 && p < 1, 'nothing drops for certain');
  assert(!chanceFor(FOES.sludgeling).length && !chanceFor(FOES.skeletonAdd).length, 'pieces of slimes and raised dead drop nothing');
  const o = { cls: 'warrior', armor: 'plate', role: 'tank', rand: Math.random, lvl: 5 }; let none = 0; for (let i = 0; i < 2000; i++) { const l = lootFor(FOES.rusk, o); if (!l.length) none++; assert.equal(new Set(l.map(x => x.slot)).size, l.length); } assert(none > 400 && none < 720, `bosses can drop nothing (${none})`);
  const { lookKey } = { lookKey: it => { const l = lookOf(it); return [it.slot, it.mat, l.form, l.orn, l.c1, l.c2, l.c3, l.a.toFixed(2), l.b.toFixed(2)].join(); } }, seen = new Set(); let n = 0;
  for (const [cls, armor] of [['warrior', 'plate'], ['mage', 'cloth'], ['druid', 'leather']]) for (const slot in SLOTS) for (let i = 0; i < 700; i++) { const it = rollItem({ slot, cls, armor, role: 'dps', rand: Math.random, lvl: 8 }); assert(it.n && !/undefined|NaN/.test(it.n + it.kind), it.n); assert.deepEqual(lookOf(JSON.parse(JSON.stringify(it))), lookOf(it)); seen.add(lookKey(it)); n++; } assert.equal(seen.size, n, 'every piece looks different');
  const old = { slot: 'head', q: 'common', lvl: 4, n: 'Mourner\'s Hood of Force', power: 3, hp: 11 }, a = mendItem(old, 'mage', 'cloth'); assert(a.n === old.n && a.power === 3 && a.seed === mendItem(old, 'mage', 'cloth').seed, 'old items keep their stats');
}
{ // damage lands when the weapon does, and the player has a little momentum
  const S = new Sim({ cls: 'warrior', spec: 'warlord', map: 'hollowmoor' }), p = S.player, f = S.foes[0]; for (const u of S.party.slice(1)) u.alive = false; S.place(f.x, f.z + 2, Math.PI); f.hp = f.max = 1e6; S.engage(f, p); p.target = f; p.auto = true; p.max = p.hp = 1e6;
  let t = 0, swung = -1, hit = -1; S.on(e => { if (e.u !== p) return; if (e.type === 'swing' && swung < 0) swung = t; if (e.type === 'hit' && hit < 0) hit = t; }); for (; t < 5 && hit < 0; t += 0.01) S.step(0.01); assert(swung >= 0 && hit - swung > 0.25 && hit - swung < 0.5, `contact after the wind-up (${swung}, ${hit})`);
  const R = new Sim({ cls: 'mage', spec: 'frost', map: 'hollowmoor' }), q = R.player; q.input = { x: 0, z: -1 }; R.step(0.016); assert(Math.abs(q.vz) < 3, 'speed builds'); for (let i = 0; i < 40; i++) R.step(0.016); assert(q.vz < -6.8, 'reaches full speed'); q.input = null; R.step(0.016); assert(q.moving === 0 && q.vz < -3, 'free to cast while the body settles'); for (let i = 0; i < 30; i++) R.step(0.016); assert(q.vz === 0, 'comes to rest');
}
console.log('data ok');
