// Plays whole dungeons headlessly with AI in every seat.
// Usage: node test/sim.mjs [class] [spec] [difficulty]   VERBOSE=1 for per-fight detail
// Each spec starts at level 1, clears both dungeons in order, and takes the front door in one and the hidden way in the other; then again with the doors swapped.
import { Sim, heroOf } from '../src/sim.js';
import { CLASSES, autoTalents } from '../src/classes.js';
import { MAPS, unlocked } from '../src/maps.js';
import { moveTo } from '../src/ai.js';
import { DOORS, dist, findPath } from '../src/world.js';

const DT = 1 / 20, V = process.env.VERBOSE;
const worth = it => (it ? it.power * 8 + it.hp : 0);
export function play({ cls, spec, map, hero = null, diff = 'normal', seed = 7, route = 'gate' }) {
  const S = new Sim({ cls, spec, diff, seed, map, hero }), M = S.map; S.auto = true; const p = S.player, log = [], from = S.level; let wipes = 0, bad = '';
  const learn = () => { p.talents = autoTalents(cls, spec, S.level, p.talents); S.refresh(p); }; learn();
  S.on(e => { if (e.type === 'level') learn(); if (e.type === 'boss') { const l = S.loot.pop(); if (l) { const best = l.items.sort((a, b) => (worth(b) - worth(p.gear[b.slot])) - (worth(a) - worth(p.gear[a.slot])))[0]; if (worth(best) > worth(p.gear[best.slot])) S.equip(best); } } });
  const run = (goal, done, max) => { let t = 0; while (!done() && t < max) { S.step(DT); t += DT; if (!isFinite(p.x + p.hp + p.res)) { bad = 'NaN'; return false; } if (S.wiped) { wipes++; S.releaseSpirit(); if (wipes > 6) return false; } if (!S.combat && p.alive && S.party.every(u => u.alive && u.hp > u.max * 0.8)) goal(); } return done(); };
  const walk = (x, z, r = 2.5) => run(() => moveTo(S, p, { x, z }, DT, r - 0.5), () => p.alive && !S.combat && Math.hypot(p.x - x, p.z - z) < r, 400);
  const end = (ok, why) => ({ ok, why, log, wipes, from, level: S.level, time: Math.round(S.time / 60), hero: heroOf(JSON.parse(JSON.stringify(S.save()))) });
  const left = M.packs.map((k, i) => i).filter(i => !M.packs[i].way || M.packs[i].way === route); let gone = route !== 'gate';
  while (left.length) {
    // Head for the open packs in listed order; on the hidden route, whichever is nearest on foot.
    let i = left[0]; const inside = k => k.at[1] < 37;
    if (inside(M.packs[i])) {
      if (!gone) { gone = true; for (const s of M.gate.switches || []) { if (!walk(s.x, s.z)) return end(false, `could not reach: ${s.label}`); S.interactAt()?.use(); } walk(...M.gate.at, 3); S.interactAt()?.use(); if (!DOORS[M.gate.door].open) return end(false, 'gate stayed shut'); }
      if (route !== 'gate') { let bd = 1e9; for (const j of left) { const a = M.packs[j].at, r = findPath(p, { x: a[0], z: a[1] }, 1e5); if (!r) continue; let d = 0, q = p; for (const n of r) { d += dist(q, n); q = n; } if (d < bd) { bd = d; i = j; } } }
    }
    left.splice(left.indexOf(i), 1); const k = M.packs[i];
    const mobs = () => S.foes.filter(f => f.pack === i && f.alive), w0 = wipes, lv = S.level; let low = 1; const hook = e => { if (e.type === 'hit' && e.t.side === 'party' && !e.t.owner) low = Math.min(low, e.t.hp / e.t.max); }; S.on(hook);
    const ok = run(() => { const f = mobs()[0]; if (!f) return; if (dist(p, f) < 9) { p.target = f; S.engage(f, p); } moveTo(S, p, f, DT, 2); }, () => !mobs().length && !S.combat, 600);
    S.listeners.splice(S.listeners.indexOf(hook), 1);
    if (k.boss || V) log.push(`${k.boss || k.mobs.join('+')} L${lv} ${Math.round(S.fightT)}s low ${Math.round(low * 100)}%${wipes > w0 ? ` WIPES ${wipes - w0}` : ''}${V ? ' ' + Object.values(S.meter).map(m => `${m.u.spec}:${Math.round(m.dmg / S.fightT)}/${Math.round(m.heal / S.fightT)}`).join(' ') : ''}`);
    if (!ok || bad) return end(false, bad || `stuck on ${k.boss || k.mobs} at ${p.x.toFixed(0)},${p.z.toFixed(0)}`);
  }
  if (S.won && M.fall) { // the floor gives way, and the way out leads to the next dungeon
    const L = M.fall, use = label => { const i = S.interactAt(); if (i?.label !== label) return false; i.use(); return true; }; let to = '';
    S.on(e => { if (e.type === 'travel') to = e.to; });
    if (!run(() => moveTo(S, p, { x: 0, z: -112 }, DT, 2), () => S.flags.fell && !S.fall, 60)) return end(false, 'the floor held');
    if (!walk(...L.exit, 2.5) || !use(L.climb)) return end(false, 'stuck in the vault');
    if (!walk(...L.down, 2.5) || !use(L.enter) || to !== L.to) return end(false, 'no way down');
  }
  return end(S.won);
}
const [, , c, s, diff = 'normal'] = process.argv; let fail = 0;
for (const cls in CLASSES) for (const spec in CLASSES[cls].specs) {
  if (c && (c !== cls || (s && s !== spec))) continue;
  for (const routes of [['gate', 'alt'], ['alt', 'gate']]) {
    let hero = null;
    for (const [i, map] of Object.keys(MAPS).entries()) { const route = routes[i]; if (!unlocked(map, hero?.clears)) { fail++; console.log(`FAIL ${map} is still locked`); break; } const r = play({ cls, spec, map, hero, diff, route }); hero = r.hero; if (!r.ok) fail++; console.log(`${r.ok ? 'ok  ' : 'FAIL'} ${cls}/${spec} ${diff} ${map}/${route} L${r.from}-${r.level} ${r.time}min wipes ${r.wipes} ${r.why || ''}\n     ${r.log.join(V ? '\n     ' : ' | ')}`); if (!r.ok) break; }
  }
}
process.exit(fail ? 1 : 0);
