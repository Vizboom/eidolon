// Enemy definitions and boss loot. Where they stand is in maps.js.
//
// Enemy ability kinds
//   cone    frontal telegraph            circle  telegraph on a random or current target
//   ring    telegraph around the caster  bolt    single-target spell at current/random target
//   raid    hits the whole party         buster  heavy strike on the tank
//   moat    telegraph everywhere except close to the caster
//   summon  calls adds                   heal    heals the most wounded ally
//   charge  rushes a random player       buff    aura on self
// every/first are seconds; `phase` limits it to below that health fraction; `once` fires once at `at`.

// split   (on the enemy itself) what it breaks into when killed: { to, n }

export const FOES = {
  // Hollowmoor gardens: people in everyday clothes, and their dogs
  gardener: { n: 'Hollowmoor Gardener', model: 'man', look: { armor: 'clothes', cloth: 0x5f7a4a, vest: 0x8a6a42, apron: 0xb8a888, legs: 0x5a4a38, helm: 'straw', weapon: 'fork' }, hp: 11, dmg: 0.75, xp: 9, ab: [{ n: 'Turn the Soil', k: 'cone', every: 11, first: 5, cast: 1.8, r: 6, c: 1.2 }] },
  groundskeeper: { n: 'Groundskeeper', model: 'man', look: { armor: 'clothes', cloth: 0x6a5a3a, vest: 0x3f5236, legs: 0x4a4234, helm: 'cap', weapon: 'bow', quiver: true }, ranged: 20, hp: 8, dmg: 0.7, xp: 9, ab: [] },
  watchman: { n: 'Garden Watchman', model: 'man', look: { armor: 'clothes', cloth: 0x2f4468, vest: 0xc8b070, legs: 0xd0c4a8, hose: 0x2a2622, helm: 'tricorn', weapon: 'sword' }, hp: 13, dmg: 0.85, xp: 10, ab: [{ n: 'Move Along', k: 'buster', every: 10, first: 4, cast: 1, c: 1.6 }] },
  herbalist: { n: 'Kitchen Herbalist', model: 'man', look: { armor: 'clothes', cloth: 0x7a5a78, vest: 0xe0d4bc, skirt: 0x5c4460, apron: 0xe0d4bc, hair: 0x7a4a2a, helm: 'bun', weapon: 'cane', glow: 0x90e070 }, ranged: 18, caster: 0x90e070, hp: 9, dmg: 0.65, xp: 10, ab: [{ n: 'Comfrey Poultice', k: 'heal', every: 11, first: 5, cast: 2.4, c: 4, kick: true }, { n: 'Nettle Sting', k: 'bolt', every: 7, first: 2, cast: 1.9, c: 1.5, kick: true, s: 'nature' }] },
  rosewright: { n: 'Rosewright', model: 'man', look: { armor: 'clothes', cloth: 0x8a3444, vest: 0xe8d8c0, legs: 0x4a3a34, hair: 0x2c2220, weapon: 'cane', glow: 0xff7090 }, ranged: 20, caster: 0xff7090, hp: 9, dmg: 0.7, xp: 10, ab: [{ n: 'Briar Patch', k: 'circle', every: 11, first: 4, cast: 2, r: 3.4, c: 1.2, pool: 5, s: 'nature' }, { n: 'Thorn Dart', k: 'bolt', every: 7, first: 2, cast: 1.8, c: 1.5, kick: true, s: 'nature' }] },
  handler: { n: 'Dog Handler', model: 'man', look: { armor: 'clothes', cloth: 0x7a4a2c, vest: 0x4a3a28, legs: 0x3e3428, hair: 0x5a3a22, helm: 'cap', weapon: 'cane' }, hp: 12, dmg: 0.8, xp: 10, ab: [{ n: 'Crack the Lead', k: 'cone', every: 10, first: 5, cast: 1.7, r: 6.5, c: 1.2 }] },
  hound: { n: 'Garden Hound', model: 'wolf', dog: true, scale: 0.9, hp: 8, dmg: 0.65, xp: 7, col: [0x9a6a3c, 0x5a3a22], speed: 7, ab: [] },
  terrier: { n: 'Ratting Terrier', model: 'wolf', dog: true, scale: 0.62, hp: 6, dmg: 0.5, xp: 6, col: [0xd8ccb4, 0x7a5030], speed: 7, ab: [] },
  mastiff: { n: 'Library Mastiff', model: 'wolf', dog: true, scale: 1.15, hp: 12, dmg: 0.85, xp: 9, col: [0x8a7660, 0x3a2e28], speed: 6.4, ab: [{ n: 'Bowl Over', k: 'charge', every: 13, first: 6, cast: 1.8, c: 1.3, r: 3 }] },
  // Below stairs
  potboy: { n: 'Cellar Lad', model: 'man', scale: 0.92, look: { armor: 'clothes', cloth: 0x9a8a6a, vest: 0x6a4a32, legs: 0x4a4034, hair: 0x8a5a2c, weapon: 'hammer' }, hp: 9, dmg: 0.7, xp: 8, ab: [] },
  housemaid: { n: 'Housemaid', model: 'man', look: { armor: 'clothes', cloth: 0x2e3440, vest: 0xe8e4da, skirt: 0x2e3440, apron: 0xe8e4da, hair: 0x4a2e1e, helm: 'bun', weapon: 'broom' }, hp: 10, dmg: 0.75, xp: 9, ab: [{ n: 'Clean Sweep', k: 'cone', every: 10, first: 4, cast: 1.7, r: 6, c: 1.2 }] },
  cellarman: { n: 'Cellarman', model: 'man', scale: 1.08, look: { armor: 'clothes', cloth: 0x7a3a34, vest: 0x5a4632, apron: 0x6a4a2c, legs: 0x3e3630, helm: 'cap', weapon: 'hammer' }, hp: 14, dmg: 0.9, xp: 11, ab: [{ n: 'Bung Hammer', k: 'buster', every: 10, first: 4, cast: 1.1, c: 1.7 }] },
  // The house: half-armoured fighters
  houseguard: { n: 'House Guard', model: 'man', look: { armor: 'half', cloth: 0x7a2430, metal: 0x9aa0a8, helm: 'coif', weapon: 'sword', shield: true }, hp: 14, dmg: 0.9, xp: 10, ab: [{ n: 'Shield Bash', k: 'buster', every: 10, first: 5, cast: 1, c: 1.6 }] },
  footman: { n: 'Hall Footman', model: 'man', look: { armor: 'half', cloth: 0x8a2a34, metal: 0xa8a49a, helm: 'kettle', weapon: 'spear' }, hp: 13, dmg: 0.85, xp: 10, ab: [{ n: 'Sweeping Haft', k: 'cone', every: 10, first: 5, cast: 1.8, r: 7, c: 1.3 }] },
  archer: { n: 'Gallery Archer', model: 'man', look: { armor: 'half', cloth: 0x5a3a4a, metal: 0x8a8f96, hair: 0x6a3a20, weapon: 'bow', quiver: true }, ranged: 22, hp: 9, dmg: 0.75, xp: 10, ab: [{ n: 'Barrage', k: 'circle', every: 11, first: 5, cast: 2, r: 3.5, c: 1.3, s: 'phys' }] },
  duellist: { n: 'Court Duellist', model: 'man', look: { armor: 'half', bare: true, cloth: 0x34305a, metal: 0xc0c4c8, hair: 0x1e1816, weapon: 'sword' }, hp: 12, dmg: 0.95, xp: 11, ab: [{ n: 'Lunge', k: 'charge', every: 13, first: 5, cast: 1.6, c: 1.3, r: 3 }, { n: 'Riposte', k: 'buster', every: 11, first: 8, cast: 1, c: 1.7 }] },
  sergeant: { n: 'Household Sergeant', model: 'man', scale: 1.12, look: { armor: 'half', pauldron: true, greaves: true, cloth: 0x6a1a24, metal: 0x868c96, helm: 'coif', weapon: 'great', cape: 0x5a1620 }, hp: 20, dmg: 1.1, xp: 14, ab: [{ n: 'Cleaving Arc', k: 'cone', every: 9, first: 4, cast: 1.8, r: 8, c: 1.6 }, { n: 'Mailed Fist', k: 'buster', every: 12, first: 8, cast: 1.4, c: 2 }] },
  // The house: formally dressed casters
  magister: { n: 'Court Magister', model: 'man', look: { robe: true, formal: true, cloth: 0x4a2450, trim: 0xd8b050, hair: 0xb8b0a4, helm: 'cap', weapon: 'staff', glow: 0xffa040 }, ranged: 20, caster: 0xffa040, hp: 10, dmg: 0.7, xp: 11, ab: [{ n: 'Candleflame', k: 'bolt', every: 6, first: 2, cast: 1.8, c: 1.6, kick: true, s: 'fire' }, { n: 'Spilled Lamp', k: 'circle', every: 12, first: 6, cast: 2, r: 3.6, c: 1.2, pool: 5, s: 'fire' }] },
  chaplain: { n: 'House Chaplain', model: 'man', look: { robe: true, formal: true, cloth: 0xe0d8c8, trim: 0x9a2a34, hair: 0x5a4030, weapon: 'book', glow: 0xffe9a0 }, ranged: 20, caster: 0xffe9a0, hp: 10, dmg: 0.65, xp: 11, ab: [{ n: 'Grace Before Meals', k: 'heal', every: 10, first: 4, cast: 2.4, c: 5, kick: true }, { n: 'Rebuke', k: 'bolt', every: 7, first: 2, cast: 1.8, c: 1.5, kick: true, s: 'holy' }] },
  courtier: { n: 'Lady-in-Waiting', model: 'man', look: { robe: true, formal: true, cloth: 0x3a6a8a, trim: 0xe8dcc0, hair: 0x8a5428, helm: 'bun', weapon: 'cane', glow: 0xa8d8ff }, ranged: 18, caster: 0xa8d8ff, hp: 10, dmg: 0.7, xp: 11, ab: [{ n: 'Cold Regard', k: 'bolt', every: 7, first: 3, cast: 1.9, c: 1.6, kick: true, s: 'frost' }] },
  librarian: { n: 'Royal Librarian', model: 'man', look: { robe: true, formal: true, cloth: 0x2f4a3a, trim: 0xc8a860, hair: 0x9a948a, weapon: 'book', glow: 0x80b8ff }, ranged: 20, caster: 0x80b8ff, hp: 9, dmg: 0.7, xp: 11, ab: [{ n: 'Hush', k: 'bolt', every: 6, first: 2, cast: 1.9, c: 1.6, kick: true, s: 'frost' }, { n: 'Falling Shelves', k: 'circle', every: 13, first: 6, cast: 2, r: 3.8, c: 1.3, s: 'frost' }] },
  // The Undercroft: wardens, who stand alone and hit hard
  fleshwarden: { n: 'Undercroft Warden', model: 'brute', scale: 1.25, look: { weapon: 'cleaver' }, hp: 42, dmg: 2.3, xp: 30, speed: 5, ab: [{ n: 'Haymaker', k: 'buster', every: 9, first: 5, cast: 1.6, c: 1.9 }, { n: 'Wide Chop', k: 'cone', every: 11, first: 2.5, cast: 2, r: 8.5, c: 1.5 }] },
  hookwarden: { n: 'Hook Warden', model: 'brute', scale: 1.2, look: { weapon: 'hook', skin: 0x9a8478, skin2: 0x7c8a72, skin3: 0xa87068, cloth: 0x4a2a22 }, hp: 38, dmg: 2.1, xp: 30, speed: 5, ab: [{ n: 'Hook and Drag', k: 'charge', every: 12, first: 3, cast: 1.8, c: 1.1, r: 3.6 }, { n: 'Gut Hook', k: 'buster', every: 10, first: 7, cast: 1.5, c: 1.9 }] },
  bloatwarden: { n: 'Bloated Warden', model: 'brute', scale: 1.3, look: { weapon: 'maul', bloat: true, skin: 0x8c9a5c, skin2: 0x74845a, skin3: 0xb0a070, cloth: 0x34301e }, hp: 46, dmg: 2.1, xp: 32, speed: 4.4, ab: [{ n: 'Belly Flop', k: 'ring', every: 12, first: 4, cast: 2.4, r: 7, c: 1.5 }, { n: 'Leaking Bile', k: 'circle', every: 10, first: 7, cast: 2, r: 3.4, c: 0.8, pool: 7, s: 'nature' }] },
  // The Undercroft: slimes. `split` names what a slime breaks into when it is killed
  sludge: { n: 'Sludge', model: 'ooze', scale: 0.95, col: [0x5f7a1e, 0xd8f070], hp: 7.5, dmg: 0.6, xp: 5, speed: 5.4, split: { to: 'sludgeling', n: 3 }, ab: [] },
  sludgeling: { n: 'Sludgeling', model: 'ooze', scale: 0.48, small: true, col: [0x7a9a26, 0xe4ff80], hp: 2.2, dmg: 0.2, xp: 1.4, speed: 6.4, ab: [] },
  greatsludge: { n: 'Great Sludge', model: 'ooze', scale: 1.6, col: [0x4c6418, 0xc8e060], hp: 14, dmg: 0.95, xp: 9, speed: 4.6, split: { to: 'sludge', n: 2 }, ab: [{ n: 'Slop Over', k: 'ring', every: 11, first: 4, cast: 2.2, r: 5.5, c: 1.1, s: 'nature' }] },
  tallow: { n: 'Tallow Slime', model: 'ooze', scale: 1.1, col: [0xb49a58, 0xfff0b0], hp: 11, dmg: 0.65, xp: 7, speed: 4.4, split: { to: 'tallowblob', n: 4 }, ab: [{ n: 'Hot Fat', k: 'circle', every: 12, first: 5, cast: 2, r: 3, c: 0.9, s: 'fire' }] },
  tallowblob: { n: 'Tallow Blob', model: 'ooze', scale: 0.5, small: true, col: [0xc8b070, 0xfff4c8], hp: 2.4, dmg: 0.2, xp: 1.4, speed: 5.4, ab: [] },
  offal: { n: 'Offal Slime', model: 'ooze', scale: 0.9, col: [0x7a2420, 0xffb090], hp: 7, dmg: 0.65, xp: 5.5, speed: 6.6, split: { to: 'gobbet', n: 3 }, ab: [] },
  gobbet: { n: 'Gobbet', model: 'ooze', scale: 0.46, small: true, col: [0x9a3028, 0xffc0a0], hp: 2, dmg: 0.22, xp: 1.4, speed: 7, ab: [] },
  sludgeAdd: { base: 'sludge', n: 'Fresh Sludge', hp: 5, xp: 0, add: true, split: { to: 'sludgelingAdd', n: 2 } }, sludgelingAdd: { base: 'sludgeling', hp: 1.8, xp: 0, add: true },
  tallowAdd: { base: 'tallow', n: 'Curdled Lump', hp: 5, xp: 0, add: true, ab: [], split: { to: 'tallowblobAdd', n: 3 } }, tallowblobAdd: { base: 'tallowblob', hp: 1.8, xp: 0, add: true },
  offalAdd: { base: 'offal', n: 'Shed Offal', hp: 5.5, xp: 0, add: true, split: { to: 'gobbetAdd', n: 3 } }, gobbetAdd: { base: 'gobbet', hp: 1.8, xp: 0, add: true },
  // Raised by the necromancer. The Unburied is the household, sewn into one body
  skeletonAdd: { n: 'Raised Servant', model: 'man', look: { skel: true, metal: 0x4a4038, weapon: 'sword', eyes: 0xa8ff60 }, hp: 5, dmg: 0.6, xp: 0, add: true, ab: [] },
  unburiedAdd: { n: 'The Unburied', model: 'brute', scale: 1.8, look: { weapon: 'none', many: true, skin: 0x8c9484, skin2: 0xa08478, skin3: 0x6e7c84, cloth: 0x5a1a24, eyes: 0xa8ff60 }, hp: 34, dmg: 1.5, xp: 0, add: true, speed: 5, ab: [{ n: 'Many Hands', k: 'cone', every: 11, first: 3, cast: 2.1, r: 10, c: 1.7 }] },
  choirAdd: { base: 'courtier', n: 'Second Soprano', hp: 5, xp: 0, add: true },
  houndAdd: { base: 'hound', n: 'Loosed Hound', hp: 5, xp: 0, add: true },
  potboyAdd: { base: 'potboy', n: 'Thirsty Lad', hp: 4, xp: 0, add: true },
  watchAdd: { base: 'watchman', n: 'Lodge Watchman', hp: 7, xp: 0, add: true },
  thrallAdd: { base: 'houseguard', n: 'Oathbound Guard', hp: 7, xp: 0, add: true },

  rusk: { n: 'Gatewarden Rusk', title: 'Keeper of the Key', boss: true, model: 'man', scale: 1.35, look: { armor: 'half', pauldron: true, cloth: 0x2f4468, metal: 0x9a9484, helm: 'tricorn', weapon: 'axe', cape: 0x24344e }, hp: 88, dmg: 1.5, xp: 80,
    yell: { pull: 'The gardens are closed. The gardens are always closed.', die: 'Take the key, then. I never... once... used it.', kill: 'Mind the flower beds.' },
    ab: [{ n: 'Gate Splitter', k: 'cone', every: 11, first: 6, cast: 2.2, r: 10, c: 2 }, { n: 'Skullcracker', k: 'buster', every: 13, first: 10, cast: 1.5, c: 2.4 }, { n: 'Watch, to me!', k: 'summon', once: true, at: 0.55, cast: 1, add: 'watchAdd', count: 2 }] },
  gristle: { n: 'Cellarer Gristle', title: 'Keeper of the King\'s Casks', boss: true, optional: true, model: 'man', scale: 1.5, look: { armor: 'clothes', cloth: 0x6a2430, vest: 0x8a6a42, apron: 0x5a3c26, legs: 0x3a302a, skin: 0xd08a74, hair: 0x6a3018, weapon: 'hammer' }, hp: 95, dmg: 1.45, xp: 80, speed: 4,
    yell: { pull: 'Nobody drinks before the king! And the king never drinks!', die: 'Forty years... it will all be vinegar...', kill: 'Put that one in the brine.' },
    ab: [{ n: 'Sour Vintage', k: 'circle', every: 7, first: 4, cast: 2, r: 4.5, c: 1.6, pool: 12, count: 2, s: 'nature' }, { n: 'Barrel Slam', k: 'ring', every: 15, first: 11, cast: 2.6, r: 8, c: 2.4 }, { n: 'Another Round', k: 'summon', once: true, at: 0.6, cast: 1, add: 'potboyAdd', count: 3 }, { n: 'Another Round', k: 'summon', once: true, at: 0.3, cast: 1, add: 'potboyAdd', count: 3 }] },
  brannoc: { n: 'Houndmaster Brannoc', title: 'Master of the Royal Kennels', boss: true, model: 'man', scale: 1.4, look: { armor: 'half', pauldron: true, cloth: 0x7a4a22, metal: 0x8a8272, hair: 0x5a3018, weapon: 'spear', cape: 0x4a3420 }, hp: 118, dmg: 1.6, xp: 90, with: ['hound', 'hound'],
    yell: { pull: 'Strangers on the lawn! Up, my beauties, UP!', die: 'Good dogs... stay...', kill: 'The pack eats tonight!' },
    ab: [{ n: 'Run Them Down', k: 'charge', every: 14, first: 8, cast: 1.8, c: 1.9, r: 4 }, { n: 'Barbed Net', k: 'circle', every: 10, first: 5, cast: 1.9, r: 4, c: 1.1, count: 2, root: 2.5 }, { n: 'Loose the Hounds', k: 'summon', once: true, at: 0.66, cast: 1.2, add: 'houndAdd', count: 3 }, { n: 'Loose the Hounds', k: 'summon', once: true, at: 0.33, cast: 1.2, add: 'houndAdd', count: 3 }, { n: 'Boar Spear', k: 'buster', every: 12, first: 9, cast: 1.5, c: 2.3 }] },
  ysolde: { n: 'Dame Ysolde', title: 'The King\'s Cantor', boss: true, model: 'man', scale: 1.35, look: { robe: true, formal: true, cloth: 0x1e3a5c, trim: 0xe0d0a0, hair: 0xd8d0c0, helm: 'circlet', weapon: 'staff', glow: 0xa0d8ff }, hp: 125, dmg: 1.45, xp: 90,
    yell: { pull: 'You are late, and you are not on the list. Sit.', die: 'Oh... it is quiet now...', kill: 'Flat. Dreadfully flat.' },
    ab: [{ n: 'The High Note', k: 'raid', every: 15, first: 7, cast: 2.8, c: 1.7, kick: true, s: 'frost' }, { n: 'Winter Aria', k: 'circle', every: 9, first: 4, cast: 2, r: 4, c: 1.5, count: 3, pool: 5, s: 'frost' }, { n: 'Tuning Fork', k: 'buster', every: 12, first: 10, cast: 1.5, c: 2.2, s: 'frost' }, { n: 'Chorus!', k: 'summon', once: true, at: 0.5, cast: 1.5, add: 'choirAdd', count: 3 }] },
  malreth: { n: 'Lord Malreth', title: 'The Hollow King', boss: true, final: true, model: 'man', scale: 1.75, look: { armor: 'half', pauldron: true, greaves: true, cloth: 0x4a1030, metal: 0x4a4e5c, skin: 0xb8a898, hair: 0xc8c4bc, helm: 'king', weapon: 'great', cape: 0x6a1424, eyes: 0xff4030, trim: 0xd0a040 }, hp: 205, dmg: 1.8, xp: 90,
    yell: { pull: 'You climbed all this way to kneel. So kneel.', die: 'The crown... was always... empty...', kill: 'Rise. Serve.', p60: 'My household! Your king has need of you!', p30: 'Then let the keep fall with me!' },
    ab: [{ n: 'Hollow Cleave', k: 'cone', every: 12, first: 6, cast: 2, r: 12, c: 2 }, { n: 'Kingsfall', k: 'buster', every: 14, first: 11, cast: 1.6, c: 2.4 }, { n: 'Siphon Soul', k: 'raid', every: 19, first: 15, cast: 3, c: 1.7, kick: true, drain: 0.02, s: 'shadow' }, { n: 'Void Rift', k: 'circle', every: 10, first: 9, cast: 2.1, r: 4, c: 1.6, count: 2, pool: 9, s: 'shadow' },
      { n: 'Call the Household', k: 'summon', once: true, at: 0.6, cast: 1.5, add: 'thrallAdd', count: 3, yell: 'p60' }, { n: 'Crown of Ruin', k: 'ring', every: 17, first: 3, phase: 0.6, cast: 3, r: 10, c: 2.6, s: 'shadow' }, { n: 'The Keep Falls', k: 'buff', once: true, at: 0.3, cast: 1.2, mods: { dmg: 0.2, haste: 0.2 }, yell: 'p30' }] },

  mudgett: { n: 'Mudgett', title: 'The Nightsoil Man', boss: true, optional: true, model: 'man', scale: 1.45, look: { armor: 'clothes', cloth: 0x4a4024, vest: 0x2e2a1a, apron: 0x5a4a2a, legs: 0x2a241a, skin: 0xa88a68, hair: 0x4a4438, helm: 'cap', weapon: 'fork' }, hp: 92, dmg: 1.45, xp: 80,
    yell: { pull: 'Mind where you tread! That is forty years of work, that is!', die: 'Bury me... deep... no. No, he would never allow it.', kill: 'On the heap with you.' },
    ab: [{ n: 'Slop Bucket', k: 'circle', every: 8, first: 4, cast: 2, r: 4.2, c: 1.4, pool: 10, count: 2, s: 'nature' }, { n: 'Turn the Heap', k: 'cone', every: 11, first: 7, cast: 2, r: 9, c: 1.9 }, { n: 'It Moves!', k: 'summon', once: true, at: 0.65, cast: 1, add: 'sludgeAdd', count: 2 }, { n: 'It Moves!', k: 'summon', once: true, at: 0.3, cast: 1, add: 'sludgeAdd', count: 2 }] },
  grole: { n: 'Warden Grole', title: 'Keeper of the Charnel', boss: true, model: 'brute', scale: 1.6, look: { weapon: 'hook', skin: 0xa08c80, skin2: 0x7a8a78, skin3: 0xa8645c, cloth: 0x5a1e1a }, hp: 122, dmg: 1.7, xp: 90, speed: 5.5,
    yell: { pull: 'Fresh. Fresh! Hang them with the others!', die: 'Put me... back... where you found me...', kill: 'This one will keep.' },
    ab: [{ n: 'Hook and Drag', k: 'charge', every: 14, first: 5, cast: 1.8, c: 1.7, r: 4 }, { n: 'Joint the Meat', k: 'cone', every: 11, first: 8, cast: 2, r: 10, c: 1.9 }, { n: 'Haymaker', k: 'buster', every: 13, first: 11, cast: 1.6, c: 2.3 }, { n: 'Drop the Hooks', k: 'circle', every: 15, first: 13, cast: 2.1, r: 3.6, c: 1.4, count: 3, root: 1.5 }] },
  curdle: { n: 'The Curdle', title: 'What the Vats Became', boss: true, model: 'ooze', scale: 2.7, col: [0xa89a48, 0xfff0a0], hp: 122, dmg: 1.45, xp: 90, speed: 4.4, caster: 0xe0d070,
    yell: { pull: '(The vats boil over. Something heaves itself upright.)', die: '(It slackens, and runs away down the drains.)', kill: '(It does not notice.)' },
    ab: [{ n: 'Boil Over', k: 'circle', every: 9, first: 4, cast: 2, r: 4.2, c: 1.4, count: 2, pool: 8, s: 'fire' }, { n: 'Heave', k: 'ring', every: 13, first: 8, cast: 2.6, r: 9, c: 2.1, s: 'nature' }, { n: 'Churn', k: 'raid', every: 18, first: 12, cast: 2.8, c: 1.5, kick: true, s: 'fire' },
      { n: 'Comes Apart', k: 'summon', once: true, at: 0.75, cast: 1.2, add: 'tallowAdd', count: 2 }, { n: 'Comes Apart', k: 'summon', once: true, at: 0.5, cast: 1.2, add: 'tallowAdd', count: 3 }, { n: 'Comes Apart', k: 'summon', once: true, at: 0.25, cast: 1.2, add: 'tallowAdd', count: 3 }] },
  harrow: { n: 'Head Warden Harrow', title: 'Who Never Lost a Prisoner', boss: true, model: 'brute', scale: 1.65, look: { weapon: 'maul', helm: true, skin: 0x7e8890, skin2: 0x98888c, skin3: 0x6a7a70, cloth: 0x26303c }, hp: 128, dmg: 1.75, xp: 90, speed: 5.2,
    yell: { pull: 'Count is short. Count is SHORT. Three to replace.', die: 'All present... all... correct...', kill: 'Cell twelve.', p30: 'NOBODY. LEAVES.' },
    ab: [{ n: 'Shackles', k: 'circle', every: 12, first: 5, cast: 1.9, r: 3.6, c: 1, count: 2, root: 2.5 }, { n: 'Stamp', k: 'ring', every: 13, first: 8, cast: 2.5, r: 8.5, c: 2.1 }, { n: 'Final Count', k: 'buster', every: 12, first: 11, cast: 1.6, c: 2.4 }, { n: 'Long Chain', k: 'moat', every: 20, first: 15, cast: 3, r: 17, hole: 6, c: 2.1 }, { n: 'Lockdown', k: 'buff', once: true, at: 0.3, cast: 1.2, mods: { dmg: 0.15, haste: 0.15 }, yell: 'p30' }] },
  vael: { n: 'Sexton Vael', title: 'The King\'s Necromancer', boss: true, final: true, model: 'man', scale: 1.7, look: { robe: true, cloth: 0x1c1a22, trim: 0x6a8a3a, skin: 0xb4b8a0, helm: 'cowl', hood: 0x14121a, weapon: 'staff', glow: 0x9cff5a, eyes: 0xa8ff60, cape: 0x2a1e30 }, ranged: 20, caster: 0x9cff5a, hp: 185, dmg: 1.6, xp: 90, speed: 4.6,
    yell: { pull: 'The king said nobody leaves. I am the one who saw to it.', die: 'Who will... keep them... now...', kill: 'Do not get up. I will do that for you.', p85: 'Up, all of you. There is work.', p60: 'You want to see what forty years of service looks like? RISE!', p35: 'Again! Dying is no excuse!', p25: 'Then I will wear every one of their deaths!' },
    ab: [{ n: 'Grave Bolt', k: 'bolt', every: 8, first: 3, cast: 1.9, c: 1.7, kick: true, s: 'shadow' }, { n: 'Grasping Dead', k: 'circle', every: 11, first: 6, cast: 2.1, r: 4, c: 1.3, count: 2, root: 2, pool: 6, s: 'nature' }, { n: 'Harvest Souls', k: 'raid', every: 20, first: 14, cast: 3, c: 1.6, kick: true, drain: 0.02, s: 'shadow' }, { n: 'Circle of Graves', k: 'moat', every: 24, first: 6, phase: 0.7, cast: 3.2, r: 22, hole: 7, c: 2.2, s: 'nature' },
      { n: 'Raise the Dead', k: 'summon', once: true, at: 0.85, cast: 1.4, add: 'skeletonAdd', count: 3, yell: 'p85' }, { n: 'Raise the Unburied', k: 'summon', once: true, at: 0.6, cast: 2, add: 'unburiedAdd', count: 1, yell: 'p60' }, { n: 'Raise the Dead', k: 'summon', once: true, at: 0.35, cast: 1.4, add: 'skeletonAdd', count: 4, yell: 'p35' }, { n: 'Mantle of the Dead', k: 'buff', once: true, at: 0.25, cast: 1.2, mods: { dmg: 0.15, haste: 0.2 }, yell: 'p25' }] },
};
for (const id in FOES) { const f = FOES[id]; if (f.base) FOES[id] = { ...FOES[f.base], ...f }; FOES[id].id = id; }

// ------------------------------------------------------------------- loot
export const SLOTS = { weapon: 'Weapon', head: 'Head', chest: 'Chest', hands: 'Hands', legs: 'Legs', trinket: 'Trinket' };
const W = { warrior: ['Greatsword', 'axe'], priest: ['Stave', 'star'], paladin: ['Warhammer', 'hammer'], mage: ['Staff', 'orb'], ranger: ['Longbow', 'arrow'], druid: ['Totem', 'tree'] };
const PIECE = { cloth: { head: 'Hood', chest: 'Robes', hands: 'Wraps', legs: 'Leggings' }, leather: { head: 'Mask', chest: 'Jerkin', hands: 'Grips', legs: 'Breeches' }, plate: { head: 'Greathelm', chest: 'Breastplate', hands: 'Gauntlets', legs: 'Legplates' } };
const DROPS = {
  rusk: { slots: ['hands', 'legs'], name: 'Gatewarden\'s' }, gristle: { slots: ['trinket', 'legs'], name: 'Bile-Stained', trinket: 'Undissolved Signet' },
  brannoc: { slots: ['chest', 'weapon'], name: 'Kennelmaster\'s' }, ysolde: { slots: ['head', 'trinket'], name: 'Mourner\'s', trinket: 'Vial of Cold Tears' }, malreth: { slots: ['weapon', 'chest', 'trinket'], name: 'Hollow King\'s', trinket: 'Shard of the Empty Crown' },
  mudgett: { slots: ['hands', 'weapon'], name: 'Nightsoil' }, grole: { slots: ['chest', 'hands'], name: 'Charnel' }, curdle: { slots: ['legs', 'trinket'], name: 'Tallow-Slick', trinket: 'Something From the Vats' },
  harrow: { slots: ['head', 'weapon'], name: 'Head Warden\'s' }, vael: { slots: ['weapon', 'legs', 'trinket'], name: 'Sexton\'s', trinket: 'Ledger of the Kept' },
};
/** Item quality: `k` scales stats, `extra` is how many of critical chance and haste it can carry. */
export const QUALITY = { common: { n: 'Common', col: '#efe6d4', k: 1, extra: 0 }, uncommon: { n: 'Uncommon', col: '#6fd04a', k: 1.2, extra: 1 }, rare: { n: 'Rare', col: '#5a9cf0', k: 1.45, extra: 1 }, epic: { n: 'Epic', col: '#b67ae8', k: 1.75, extra: 2 } };
/** Pick a quality from a table of weights such as { uncommon: 0.94, rare: 0.06 }. */
export function rollQuality(table, rand) { let r = rand() * Object.values(table).reduce((a, b) => a + b, 0), last; for (const q in table) { last = q; if ((r -= table[q]) <= 0) break; } return last; }
export const SLOT_W = { weapon: 2.2, head: 1, chest: 1.4, hands: 1, legs: 1, trinket: 1 };
/** Stats of an average common item of weight 1. Companions' gear uses the same yardstick. */
export const itemPower = lvl => 0.7 + 0.2 * lvl, itemHp = lvl => 5 + 2.4 * lvl;
export function lootFor(boss, cls, armor, role, rand, lvl = 1, table = { common: 1 }) {
  const d = DROPS[boss]; if (!d) return [];
  return d.slots.map((slot, i) => {
    const q = rollQuality(table, rand), Q = QUALITY[q], tough = role === 'tank' && i === 0 || rand() < 0.35, b = SLOT_W[slot] * Q.k;
    const it = { slot, boss, q, lvl, ic: slot === 'weapon' ? W[cls][1] : { head: 'skull', chest: 'shield', hands: 'fist', legs: 'boot', trinket: 'star' }[slot], power: Math.max(1, Math.round(itemPower(lvl) * b * (tough ? 0.7 : 1.15))), hp: Math.round(itemHp(lvl) * b * (tough ? 1.6 : 0.8)), crit: 0, haste: 0 };
    const pick = rand() < 0.5 ? ['crit', 'haste'] : ['haste', 'crit']; for (let k = 0; k < Q.extra; k++) it[pick[k]] = Math.round(12 * b) / 1000;
    it.n = `${slot === 'trinket' ? d.trinket : `${d.name} ${slot === 'weapon' ? W[cls][0] : PIECE[armor][slot]}`} ${tough ? 'of Endurance' : 'of Force'}`;
    it.kind = slot === 'weapon' ? W[cls][0] : slot === 'trinket' ? 'Trinket' : armor[0].toUpperCase() + armor.slice(1);
    return it;
  });
}
