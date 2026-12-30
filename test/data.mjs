// Static checks: every referenced ability exists, trees are completable, spawns are reachable.
import assert from 'node:assert/strict';
import { A, CLASSES, autoTalents, treeSpent, MAX_LEVEL, TIER_REQ } from '../src/classes.js';
import { FOES, PACKS, SLOTS, lootFor } from '../src/foes.js';
import { free, findPath, DOORS, SHRINES, rebuildWalk, nearestFree } from '../src/world.js';
import { Sim } from '../src/sim.js';
import { GLYPHS } from '../src/icons.js';

for (const [cls, C] of Object.entries(CLASSES)) {
  assert.equal(Object.keys(C.specs).length, 2, `${cls} has two trees`);
  for (const [sid, s] of Object.entries(C.specs)) {
    for (const id of [...s.bar, ...s.rot.map(r => r[0]), ...s.tree.filter(n => n.ability).map(n => n.ability)]) assert(A[id], `${sid}: ability ${id}`);
    for (const n of s.tree) assert(GLYPHS[n.ic], `glyph ${n.ic}`);
    for (const n of s.tree) if (n.mods) for (const k of Object.keys(n.mods)) { const [a, b] = k.split('.'); if (b) assert(A[a] || ['shadow', 'fire', 'frost'].includes(a), `${sid}: modifier ${k}`); }
    const t = autoTalents(cls, sid, MAX_LEVEL); assert(t[s.tree.at(-1).id], `${sid}: capstone reachable`); assert.equal(treeSpent(s.tree, t), 15);
    const S = new Sim({ cls, spec: sid }); assert.equal(S.party.length, 3, `${sid}: three in the party`);
    assert.equal(S.party.filter(u => u.role === 'tank').length, 1, `${sid}: one tank`); assert.equal(S.party.filter(u => u.role === 'heal').length, 1, `${sid}: one healer`); assert.equal(S.party.filter(u => u.role === 'dps').length, 1, `${sid}: one damage dealer`);
  }
}
for (const id in A) assert(GLYPHS[A[id].ic], `glyph ${A[id].ic} for ${id}`);
for (const p of PACKS) { assert(free(...p.at), `spawn ${p.at}`); if (p.patrol) assert(free(...p.patrol), `patrol ${p.patrol}`); for (const m of p.mobs || [p.boss]) assert(FOES[m], m); }
for (const d of Object.values(DOORS)) d.open = false; rebuildWalk();
const start = { x: 0, z: 159 };
assert(findPath(start, { x: 0, z: 0 }, 1e5), 'the drain route bypasses the locked gate');
assert(!findPath(start, { x: 0, z: -110 }, 1e5), 'the throne room is sealed');
for (const s of SHRINES) assert(nearestFree(s.x, s.z + 1.5, 3), `shrine ${s.name}`);
for (const b of ['rusk', 'gristle', 'brannoc', 'ysolde', 'malreth']) for (const it of lootFor(b, 'mage', 'cloth', 'dps', Math.random)) { assert(SLOTS[it.slot]); assert(it.power > 0); }
// Saving and loading keeps progress.
const S = new Sim({ cls: 'mage', spec: 'fire' }); S.gainXp(250); S.learn('i1'); S.openDoor('gate');
const R = new Sim({ cls: 'mage', spec: 'fire', save: JSON.parse(JSON.stringify(S.save())) });
assert.equal(R.level, 12); assert.equal(R.player.talents.i1, 1); assert(DOORS.gate.open); assert.equal(R.pointsLeft(), S.pointsLeft());
console.log('data ok');
