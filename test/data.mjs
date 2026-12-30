// Static checks: every referenced ability exists, trees make sense, every map can be walked and finished.
import assert from 'node:assert/strict';
import { A, CLASSES, LEARN_AT, LEVEL_GOAL, MAX_LEVEL, TIER_REQ, autoTalents, pointsAt, treeSpent } from '../src/classes.js';
import { FOES, QUALITY, SLOTS, lootFor, rollQuality } from '../src/foes.js';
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
  for (const b of bosses) for (const it of lootFor(b, 'mage', 'cloth', 'dps', Math.random, 9, bracketOf(M).quality)) { assert(SLOTS[it.slot]); assert(it.power > 0 && it.hp > 0); assert.equal(it.q, 'common', 'levels 1 to 15 drop common items'); assert(!it.crit && !it.haste); }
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
console.log('data ok');
