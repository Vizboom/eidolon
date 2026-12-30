// Plays the full dungeon headlessly with AI in every seat, for every spec.
// Usage: node test/sim.mjs [class spec] [difficulty]   VERBOSE=1 for per-fight detail
import { Sim } from '../src/sim.js';
import { CLASSES, autoTalents } from '../src/classes.js';
import { PACKS } from '../src/foes.js';
import { moveTo } from '../src/ai.js';
import { DOORS, dist } from '../src/world.js';

const DT = 1 / 20, V = process.env.VERBOSE;
export function play(cls, spec, diff = 'normal', seed = 7, route = 'gate') {
  const S = new Sim({ cls, spec, diff, seed }); S.auto = true; const p = S.player, log = []; let wipes = 0, bad = '';
  const learn = () => { p.talents = autoTalents(cls, spec, S.level, p.talents); S.refresh(p); }; learn();
  S.on(e => { if (e.type === 'level') learn(); if (e.type === 'boss') { const l = S.loot.pop(); if (l) S.equip(l.items[0]); } });
  const run = (goal, done, max) => { let t = 0; while (!done() && t < max) { S.step(DT); t += DT; if (!isFinite(p.x + p.hp + p.res)) { bad = 'NaN'; return false; } if (S.wiped) { wipes++; S.releaseSpirit(); if (wipes > 6) return false; } if (!S.combat && p.alive && S.party.every(u => u.alive && u.hp > u.max * 0.8)) goal(); } return done(); };
  const walk = (x, z, r = 3) => run(() => moveTo(S, p, { x, z }, DT, r - 0.5), () => p.alive && Math.hypot(p.x - x, p.z - z) < r, 400);
  const order = PACKS.map((k, i) => i).filter(i => route === 'gate' ? !(i >= 7 && i <= 11) : !(i === 4 || i === 5 || i === 12));
  if (route !== 'gate') { const c = order.filter(i => PACKS[i].at[0] < -25 && PACKS[i].at[1] < -30); for (const i of c) order.splice(order.indexOf(i), 1); order.splice(order.indexOf(11) + 1, 0, ...c); }
  for (const i of order) {
    const k = PACKS[i];
    if (route === 'gate' && i === 13) { walk(0, 25); S.interactAt()?.use(); if (!DOORS.gate.open) return { ok: false, why: 'gate stayed shut' }; }
    const mobs = () => S.foes.filter(f => f.pack === i && f.alive), t0 = S.time, w0 = wipes, lv = S.level; let low = 1; const hook = e => { if (e.type === 'hit' && e.t.side === 'party' && !e.t.owner) low = Math.min(low, e.t.hp / e.t.max); }; S.on(hook);
    const ok = run(() => { const f = mobs()[0]; if (!f) return; if (dist(p, f) < 9) { p.target = f; S.engage(f, p); } moveTo(S, p, f, DT, 2); }, () => !mobs().length && !S.combat, 600);
    S.listeners.splice(S.listeners.indexOf(hook), 1);
    if (k.boss || V) log.push(`${k.boss || k.mobs.join('+')} L${lv} fight ${Math.round(S.fightT)}s low ${Math.round(low * 100)}%${wipes > w0 ? ` WIPES ${wipes - w0}` : ''}${V ? ' dps ' + Object.values(S.meter).map(m => `${m.u.spec}:${Math.round(m.dmg / S.fightT)}/${Math.round(m.heal / S.fightT)}`).join(' ') : ''}`);
    if (!ok || bad) return { ok: false, why: bad || `stuck on ${k.boss || k.mobs} at ${p.x.toFixed(0)},${p.z.toFixed(0)}`, log, wipes };
  }
  return { ok: S.won, log, wipes, time: Math.round(S.time / 60), level: S.level };
}
const [, , c, s, d] = process.argv; let fail = 0;
for (const cls in CLASSES) for (const spec in CLASSES[cls].specs) {
  if (c && (c !== cls || (s && s !== spec))) continue;
  for (const [diff, route] of d ? [[d, 'gate']] : [['normal', 'gate'], ['normal', 'drain']]) { const r = play(cls, spec, diff, 7, route); if (!r.ok) fail++; console.log(`${r.ok ? 'ok  ' : 'FAIL'} ${cls}/${spec} ${diff}/${route} L${r.level} ${r.time}min wipes ${r.wipes} ${r.why || ''}\n     ${r.log?.join(V ? '\n     ' : ' | ')}`); }
}
process.exit(fail ? 1 : 0);
