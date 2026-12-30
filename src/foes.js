// Enemy definitions, dungeon population and boss loot.
//
// Enemy ability kinds
//   cone    frontal telegraph            circle  telegraph on a random or current target
//   ring    telegraph around the caster  bolt    single-target spell at current/random target
//   raid    hits the whole party         buster  heavy strike on the tank
//   summon  calls adds                   heal    heals the most wounded ally
//   charge  rushes a random player       buff    aura on self
// every/first are seconds; `phase` limits it to below that health fraction; `once` fires once at `at`.

export const FOES = {
  wolf: { n: 'Mooring Wolf', model: 'wolf', hp: 11, dmg: 0.75, xp: 9, col: [0x57504a, 0x3a3532], speed: 6.4, ab: [] },
  deserter: { n: 'Hollow Deserter', model: 'man', look: { cloth: 0x5a4632, metal: 0x6d6a62, helm: 'hood', weapon: 'sword' }, hp: 14, dmg: 0.85, xp: 11, ab: [{ n: 'Low Cut', k: 'buster', every: 9, first: 4, cast: 1, c: 1.6 }] },
  poacher: { n: 'Deserter Poacher', model: 'man', look: { cloth: 0x44502f, metal: 0x4d4a42, helm: 'hood', weapon: 'bow' }, ranged: 20, hp: 10, dmg: 0.75, xp: 11, ab: [] },
  spider: { n: 'Ravine Weaver', model: 'spider', hp: 10, dmg: 0.7, xp: 10, col: [0x2b2530, 0x7a2f3a], speed: 6, ab: [{ n: 'Venom Spit', k: 'circle', every: 9, first: 3, cast: 1.8, r: 3, c: 1.3, s: 'nature' }] },
  ghoul: { n: 'Drain Ghoul', model: 'ghoul', look: { cloth: 0x4a5340, skin: 0x7d8c6a }, hp: 12, dmg: 0.85, xp: 10, ab: [] },
  slime: { n: 'Cistern Slime', model: 'ooze', scale: 0.7, hp: 9, dmg: 0.6, xp: 8, col: [0x5f8a3a, 0x9fd060], ab: [] },
  guard: { n: 'Hollow Guard', model: 'man', look: { cloth: 0x3a2430, metal: 0x565b66, helm: 'full', weapon: 'sword', shield: true, dead: true }, hp: 16, dmg: 0.95, xp: 12, ab: [{ n: 'Shield Bash', k: 'buster', every: 10, first: 5, cast: 1, c: 1.6 }] },
  archer: { n: 'Hollow Archer', model: 'man', look: { cloth: 0x3a2430, metal: 0x4a4f58, helm: 'hood', weapon: 'bow', dead: true }, ranged: 22, hp: 10, dmg: 0.8, xp: 12, ab: [{ n: 'Barrage', k: 'circle', every: 11, first: 5, cast: 2, r: 3.5, c: 1.4, s: 'phys' }] },
  hound: { n: 'Kennel Hound', model: 'wolf', hp: 8, dmg: 0.7, xp: 7, col: [0x3b2a24, 0x20181a], speed: 7, ab: [] },
  footman: { n: 'Hollow Footman', model: 'man', look: { cloth: 0x4a1f2a, metal: 0x6a707c, helm: 'full', weapon: 'spear', dead: true }, hp: 15, dmg: 0.95, xp: 12, ab: [{ n: 'Sweeping Haft', k: 'cone', every: 10, first: 5, cast: 1.8, r: 7, c: 1.3 }] },
  acolyte: { n: 'Hollow Acolyte', model: 'man', look: { cloth: 0x2d2440, robe: true, helm: 'cowl', weapon: 'staff', dead: true }, ranged: 20, caster: 0xa060ff, hp: 11, dmg: 0.75, xp: 12, ab: [{ n: 'Dark Mending', k: 'heal', every: 10, first: 4, cast: 2.4, c: 5, kick: true }, { n: 'Shadow Bolt', k: 'bolt', every: 6, first: 2, cast: 1.8, c: 1.7, kick: true, s: 'shadow' }] },
  knight: { n: 'Hollow Knight', model: 'man', scale: 1.15, look: { cloth: 0x5a1a22, metal: 0x3c414c, helm: 'horned', weapon: 'great', cape: 0x4a141c, dead: true }, hp: 26, dmg: 1.25, xp: 18, ab: [{ n: 'Cleaving Arc', k: 'cone', every: 9, first: 4, cast: 1.8, r: 8, c: 1.7 }, { n: 'Crushing Blow', k: 'buster', every: 12, first: 8, cast: 1.4, c: 2.2 }] },
  mourner: { n: 'Weeping Mourner', model: 'ghost', hp: 11, dmg: 0.8, xp: 12, col: [0x9fc4d8, 0x5f8aa8], ab: [{ n: 'Sob', k: 'bolt', every: 8, first: 3, cast: 2, c: 1.6, kick: true, s: 'frost' }] },
  skeleton: { n: 'Restless Bones', model: 'man', look: { skel: true, metal: 0x6b5f4c, weapon: 'sword' }, hp: 11, dmg: 0.8, xp: 9, ab: [] },
  bonemage: { n: 'Ossuary Whisperer', model: 'man', look: { skel: true, cloth: 0x27402f, robe: true, helm: 'cowl', weapon: 'staff' }, ranged: 20, caster: 0x70ff90, hp: 10, dmg: 0.75, xp: 12, ab: [{ n: 'Grave Bolt', k: 'bolt', every: 6, first: 2, cast: 1.9, c: 1.7, kick: true, s: 'shadow' }, { n: 'Bone Rot', k: 'circle', every: 12, first: 6, cast: 2, r: 4, c: 1.2, pool: 6, s: 'shadow' }] },
  mournerAdd: { base: 'mourner', n: 'Grieving Shade', hp: 5, xp: 0, add: true },
  houndAdd: { base: 'hound', n: 'Loosed Hound', hp: 5, xp: 0, add: true },
  slimeAdd: { base: 'slime', n: 'Gristly Spawn', hp: 4, xp: 0, add: true },
  deserterAdd: { base: 'deserter', n: 'Rusk\'s Cutthroat', hp: 7, xp: 0, add: true },
  thrallAdd: { base: 'guard', n: 'Oathbound Thrall', hp: 7, xp: 0, add: true },

  rusk: { n: 'Gatewarden Rusk', title: 'Keeper of the Key', boss: true, model: 'man', scale: 1.35, look: { cloth: 0x6a3a1c, metal: 0x7a7466, helm: 'horned', weapon: 'axe', cape: 0x3c2a1c }, hp: 88, dmg: 1.5, xp: 80,
    yell: { pull: 'You want in there? Fools. I ran from what sits on that throne.', die: 'Take the key, then. Tell him... I never went back.', kill: 'Better my axe than his crown.' },
    ab: [{ n: 'Gate Splitter', k: 'cone', every: 11, first: 6, cast: 2.2, r: 10, c: 2 }, { n: 'Skullcracker', k: 'buster', every: 13, first: 10, cast: 1.5, c: 2.4 }, { n: 'To me, you dogs!', k: 'summon', once: true, at: 0.55, cast: 1, add: 'deserterAdd', count: 2 }] },
  gristle: { n: 'Old Gristle', title: 'What the Drains Kept', boss: true, optional: true, model: 'ooze', scale: 2.1, hp: 95, dmg: 1.45, xp: 80, col: [0x6a7a34, 0xb4c860], speed: 4,
    yell: { pull: '(Something vast and wet unfolds from the cistern.)', die: '(It collapses with a long, foul sigh.)' },
    ab: [{ n: 'Bile Spout', k: 'circle', every: 7, first: 4, cast: 2, r: 4.5, c: 1.6, pool: 12, count: 2, s: 'nature' }, { n: 'Heaving Slam', k: 'ring', every: 15, first: 11, cast: 2.6, r: 8, c: 2.4 }, { n: 'Slough Off', k: 'summon', once: true, at: 0.6, cast: 1, add: 'slimeAdd', count: 3 }, { n: 'Slough Off', k: 'summon', once: true, at: 0.3, cast: 1, add: 'slimeAdd', count: 3 }] },
  brannoc: { n: 'Kennelmaster Brannoc', title: 'Master of the Lower Ward', boss: true, model: 'man', scale: 1.4, look: { cloth: 0x4a2a1a, metal: 0x4a4038, helm: 'wolf', weapon: 'spear', cape: 0x2a2420, dead: true }, hp: 118, dmg: 1.6, xp: 90, with: ['hound', 'hound'],
    yell: { pull: 'Fresh meat in the ward! Up, my beauties, UP!', die: 'Good dogs... stay...', kill: 'The pack eats tonight!' },
    ab: [{ n: 'Run Them Down', k: 'charge', every: 14, first: 8, cast: 1.8, c: 1.9, r: 4 }, { n: 'Barbed Net', k: 'circle', every: 10, first: 5, cast: 1.9, r: 4, c: 1.1, count: 2, root: 2.5 }, { n: 'Loose the Hounds', k: 'summon', once: true, at: 0.66, cast: 1.2, add: 'houndAdd', count: 3 }, { n: 'Loose the Hounds', k: 'summon', once: true, at: 0.33, cast: 1.2, add: 'houndAdd', count: 3 }, { n: 'Boar Spear', k: 'buster', every: 12, first: 9, cast: 1.5, c: 2.3 }] },
  ysolde: { n: 'Sister Ysolde', title: 'The Weeping Chaplain', boss: true, model: 'ghost', scale: 1.5, hp: 125, dmg: 1.45, xp: 90, col: [0xc8e4f0, 0x6090c0], crown: true,
    yell: { pull: 'Hush. The dead are finally sleeping.', die: 'Oh... it is quiet now...', kill: 'Weep with me.' },
    ab: [{ n: 'Wail of the Bereft', k: 'raid', every: 15, first: 7, cast: 2.8, c: 1.7, kick: true, s: 'frost' }, { n: 'Grave Frost', k: 'circle', every: 9, first: 4, cast: 2, r: 4, c: 1.5, count: 3, pool: 5, s: 'frost' }, { n: 'Sorrow\'s Touch', k: 'buster', every: 12, first: 10, cast: 1.5, c: 2.2, s: 'frost' }, { n: 'Mourn with Me', k: 'summon', once: true, at: 0.5, cast: 1.5, add: 'mournerAdd', count: 3 }] },
  malreth: { n: 'Lord Malreth', title: 'The Hollow King', boss: true, final: true, model: 'man', scale: 1.75, look: { cloth: 0x2a1030, metal: 0x2c2f3a, helm: 'crown', weapon: 'great', cape: 0x5a1020, dead: true, eyes: 0xff4030, trim: 0xb08a3c }, hp: 205, dmg: 1.8, xp: 0,
    yell: { pull: 'You climbed all this way to kneel. So kneel.', die: 'The crown... was always... empty...', kill: 'Rise. Serve.', p60: 'My oathbound! Your king has need of you!', p30: 'Then let the keep fall with me!' },
    ab: [{ n: 'Hollow Cleave', k: 'cone', every: 12, first: 6, cast: 2, r: 12, c: 2 }, { n: 'Kingsfall', k: 'buster', every: 14, first: 11, cast: 1.6, c: 2.4 }, { n: 'Siphon Soul', k: 'raid', every: 19, first: 15, cast: 3, c: 1.7, kick: true, drain: 0.02, s: 'shadow' }, { n: 'Void Rift', k: 'circle', every: 10, first: 9, cast: 2.1, r: 4, c: 1.6, count: 2, pool: 9, s: 'shadow' },
      { n: 'Raise the Oathbound', k: 'summon', once: true, at: 0.6, cast: 1.5, add: 'thrallAdd', count: 3, yell: 'p60' }, { n: 'Crown of Ruin', k: 'ring', every: 17, first: 3, phase: 0.6, cast: 3, r: 10, c: 2.6, s: 'shadow' }, { n: 'The Keep Falls', k: 'buff', once: true, at: 0.3, cast: 1.2, mods: { dmg: 0.2, haste: 0.2 }, yell: 'p30' }] },
};
for (const id in FOES) { const f = FOES[id]; if (f.base) FOES[id] = { ...FOES[f.base], ...f }; FOES[id].id = id; }

// Tuned for a party of three. Each pack pulls together. Fourth value = patrol destination.
export const PACKS = [
  { at: [3, 131], mobs: ['wolf', 'wolf'] }, { at: [-5, 118], mobs: ['wolf', 'wolf', 'wolf'], patrol: [0, 126] },
  { at: [12, 101], mobs: ['deserter', 'poacher'] }, { at: [1, 87], mobs: ['deserter', 'deserter', 'poacher'] },
  { at: [29, 90], mobs: ['deserter', 'poacher', 'poacher'] }, { boss: 'rusk', at: [43, 84] },
  { at: [15, 76], mobs: ['wolf', 'wolf', 'deserter'], patrol: [8, 66] },
  { at: [-20, 64], mobs: ['spider', 'spider', 'spider'] }, { at: [-38, 56.5], mobs: ['spider', 'spider'] },
  { at: [-49, 20], mobs: ['ghoul', 'slime', 'ghoul'] }, { boss: 'gristle', at: [-51, -3] }, { at: [-49, -25], mobs: ['ghoul', 'ghoul', 'slime'] },
  { at: [0, 30], mobs: ['guard', 'guard'] },
  { at: [-14, 9], mobs: ['guard', 'archer', 'guard'] }, { at: [-18, -14], mobs: ['guard', 'archer', 'archer'], patrol: [-3, -12] },
  { boss: 'brannoc', at: [18, -9] },
  { at: [0, -38], mobs: ['footman', 'footman', 'acolyte'] }, { at: [0, -53], mobs: ['footman', 'acolyte', 'knight'], patrol: [0, -47] }, { at: [0, -68], mobs: ['knight', 'acolyte', 'archer'] },
  { at: [29, -53], mobs: ['mourner', 'mourner', 'acolyte'] }, { boss: 'ysolde', at: [43.5, -53] },
  { at: [-32, -53], mobs: ['skeleton', 'skeleton', 'bonemage'] }, { at: [-49, -45], mobs: ['skeleton', 'skeleton', 'bonemage'] }, { at: [-49, -64], mobs: ['skeleton', 'bonemage', 'skeleton'] },
  { at: [0, -96], mobs: ['knight', 'acolyte', 'knight'] }, { boss: 'malreth', at: [0, -119] },
];

// ------------------------------------------------------------------- loot
export const SLOTS = { weapon: 'Weapon', head: 'Head', chest: 'Chest', hands: 'Hands', legs: 'Legs', trinket: 'Trinket' };
const W = { warrior: ['Greatsword', 'axe'], priest: ['Stave', 'star'], paladin: ['Warhammer', 'hammer'], mage: ['Staff', 'orb'], ranger: ['Longbow', 'arrow'], druid: ['Totem', 'tree'] };
const PIECE = { cloth: { head: 'Hood', chest: 'Robes', hands: 'Wraps', legs: 'Leggings' }, leather: { head: 'Mask', chest: 'Jerkin', hands: 'Grips', legs: 'Breeches' }, plate: { head: 'Greathelm', chest: 'Breastplate', hands: 'Gauntlets', legs: 'Legplates' } };
const DROPS = {
  rusk: { slots: ['hands', 'legs'], name: 'Gatewarden\'s', q: 1 }, gristle: { slots: ['trinket', 'legs'], name: 'Bile-Stained', trinket: 'Undissolved Signet', q: 1.2 },
  brannoc: { slots: ['chest', 'weapon'], name: 'Kennelmaster\'s', q: 1.3 }, ysolde: { slots: ['head', 'trinket'], name: 'Mourner\'s', trinket: 'Vial of Cold Tears', q: 1.4 },
  malreth: { slots: ['weapon', 'chest', 'trinket'], name: 'Hollow King\'s', trinket: 'Shard of the Empty Crown', q: 1.9 },
};
const FLAVOUR = [['crit', 'of Precision'], ['haste', 'of Quickness'], ['hp', 'of Endurance']];
export function lootFor(boss, cls, armor, role, rand) {
  const d = DROPS[boss]; if (!d) return [];
  return d.slots.map((slot, i) => {
    const [stat, suffix] = role === 'tank' && i === 0 ? FLAVOUR[2] : FLAVOUR[Math.floor(rand() * 3)];
    const base = slot === 'weapon' ? 2.2 : slot === 'chest' ? 1.4 : 1;
    const it = { slot, boss, q: d.q, ic: slot === 'weapon' ? W[cls][1] : { head: 'skull', chest: 'shield', hands: 'fist', legs: 'boot', trinket: 'star' }[slot], power: Math.round(4 * d.q * base), hp: Math.round(45 * d.q * base * (role === 'tank' ? 1.5 : 1)), crit: 0, haste: 0 };
    if (stat === 'hp') it.hp = Math.round(it.hp * 1.6); else it[stat] = Math.round(1.6 * d.q * base * 10) / 1000;
    it.n = `${slot === 'trinket' ? d.trinket : `${d.name} ${slot === 'weapon' ? W[cls][0] : PIECE[armor][slot]}`} ${suffix}`;
    it.kind = slot === 'weapon' ? W[cls][0] : slot === 'trinket' ? 'Trinket' : armor[0].toUpperCase() + armor.slice(1);
    return it;
  });
}
