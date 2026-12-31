// How long blows take. The simulation lands damage at the moment of contact, and src/motion.js animates to the same clock.
/** Seconds of wind-up, strike, follow-through and recovery for each fighting style. */
export const TEMPO = { one: [0.18, 0.07, 0.15, 0.28], two: [0.3, 0.085, 0.22, 0.38], pole: [0.22, 0.08, 0.16, 0.3], fist: [0.14, 0.06, 0.12, 0.24], brute: [0.46, 0.1, 0.32, 0.5], claw: [0.13, 0.06, 0.12, 0.22], ooze: [0.28, 0.08, 0.16, 0.3], bow: [0.02, 0.06, 0.16, 0.3], cast: [0.12, 0.08, 0.16, 0.3] };
const FOE = { sword: 'one', mace: 'one', hammer: 'one', cane: 'one', great: 'two', axe: 'two', staff: 'pole', spear: 'pole', fork: 'pole', broom: 'pole', bow: 'bow' };
export function styleOf(u) {
  if (u.kind === 'pet' || u.spec === 'wildfang') return 'claw';
  if (u.side === 'party') return u.cls === 'ranger' ? 'bow' : u.cls === 'warrior' || u.cls === 'paladin' ? (u.spec === 'bulwark' || u.spec === 'aegis' ? 'one' : 'two') : 'cast';
  const d = u.def; if (d.model === 'brute' || d.model === 'ooze') return d.model; if (d.model === 'wolf' || d.model === 'spider') return 'claw';
  return d.caster ? 'cast' : d.ranged ? 'bow' : FOE[d.look?.weapon] || 'fist';
}
/** Delay between starting a basic melee attack and it connecting. */
export const contactOf = u => { const t = TEMPO[(u.style ||= styleOf(u))]; return (t[0] + t[1]) / Math.max(0.6, u.s?.haste || 1); };
