// Gear has no fixed list. Every item is a seed: its shape, materials, colours, ornaments and name all grow from that number.
// This file decides what an item is; src/armory.js turns the same choices into a model.
export const SLOTS = { weapon: 'Weapon', head: 'Head', chest: 'Chest', hands: 'Hands', legs: 'Legs', trinket: 'Trinket' };
export const SLOT_W = { weapon: 2.2, head: 1, chest: 1.4, hands: 1, legs: 1, trinket: 1 };
/** Item quality: `k` scales stats, `extra` is how many of critical chance and haste it can carry. */
export const QUALITY = { common: { n: 'Common', col: '#efe6d4', k: 1, extra: 0 }, uncommon: { n: 'Uncommon', col: '#6fd04a', k: 1.2, extra: 1 }, rare: { n: 'Rare', col: '#5a9cf0', k: 1.45, extra: 1 }, epic: { n: 'Epic', col: '#b67ae8', k: 1.75, extra: 2 } };
/** Pick a quality from a table of weights such as { uncommon: 0.94, rare: 0.06 }. */
export function rollQuality(table, rand) { let r = rand() * Object.values(table).reduce((a, b) => a + b, 0), last; for (const q in table) { last = q; if ((r -= table[q]) <= 0) break; } return last; }
/** Stats of an average common item of weight 1. Companions' gear uses the same yardstick. */
export const itemPower = lvl => 0.7 + 0.2 * lvl, itemHp = lvl => 5 + 2.4 * lvl;
/** Drop chances: one roll per number. Nothing in the game drops an item for certain. */
export const CHANCE = { final: [0.85, 0.5, 0.25], boss: [0.6, 0.3], warden: [0.14], slime: [0.02], mob: [0.04], none: [] };
export const chanceFor = d => CHANCE[d.final ? 'final' : d.boss ? 'boss' : d.add || d.small ? 'none' : d.model === 'brute' ? 'warden' : d.model === 'ooze' ? 'slime' : 'mob'];

const stream = seed => { let a = (seed ^ 0x9e3779b9) >>> 0; return () => { a = (a + 0x6d2b79f5) | 0; let t = Math.imul(a ^ (a >>> 15), 1 | a); t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t; return ((t ^ (t >>> 14)) >>> 0) / 4294967296; }; };
export const hash = s => { let h = 2166136261; for (const c of String(s)) h = Math.imul(h ^ c.charCodeAt(0), 16777619); return h >>> 0; };
function hsl(h, s, l) { const f = n => { const k = (n + h * 12) % 12; return Math.round(255 * (l - s * Math.min(l, 1 - l) * Math.max(-1, Math.min(k - 3, 9 - k, 1)))); }; return (f(0) << 16) | (f(8) << 8) | f(4); }

// [name, hue, saturation, lightness]
const METALS = [['Steel', 0.58, 0.08, 0.6], ['Blackened', 0.62, 0.08, 0.2], ['Bronze', 0.08, 0.42, 0.4], ['Brass', 0.12, 0.5, 0.48], ['Verdigris', 0.45, 0.32, 0.42], ['Rust-Bitten', 0.04, 0.5, 0.32], ['Blued', 0.6, 0.42, 0.36], ['Coppered', 0.05, 0.55, 0.46], ['Pale Iron', 0.14, 0.12, 0.72], ['Leaden', 0.7, 0.07, 0.4], ['Wine-Dark', 0.95, 0.4, 0.28], ['Moss-Flecked', 0.27, 0.25, 0.34]];
const HIDES = [['Oxhide', 0.07, 0.42, 0.28], ['Buckskin', 0.09, 0.42, 0.5], ['Tarred', 0.08, 0.15, 0.15], ['Chestnut', 0.03, 0.5, 0.26], ['Mossy', 0.24, 0.34, 0.26], ['Ashen', 0.1, 0.06, 0.42], ['Heather', 0.82, 0.2, 0.34], ['Pinewood', 0.38, 0.32, 0.22], ['Slate', 0.58, 0.18, 0.32], ['Fox-Red', 0.045, 0.62, 0.38], ['Sandy', 0.11, 0.36, 0.58], ['Bramble', 0.92, 0.36, 0.27]];
const DYES = [['Crimson', 0.985, 0.6, 0.32], ['Rust', 0.045, 0.6, 0.38], ['Saffron', 0.115, 0.68, 0.46], ['Olive', 0.19, 0.4, 0.3], ['Fern', 0.32, 0.4, 0.32], ['Teal', 0.49, 0.48, 0.3], ['Sky', 0.56, 0.46, 0.5], ['Ink-Blue', 0.63, 0.5, 0.26], ['Violet', 0.75, 0.38, 0.36], ['Plum', 0.86, 0.38, 0.28], ['Undyed', 0.11, 0.24, 0.7], ['Soot-Grey', 0.6, 0.05, 0.24], ['Rose', 0.94, 0.42, 0.56]];
const PALETTE = { plate: METALS, leather: HIDES, cloth: DYES };
const OF = ['the Third Watch', 'the Lower Garden', 'Quiet Halls', 'the Lost Key', 'Long Service', 'the Empty Chair', 'Spilled Wine', 'the Last Supper', 'Cold Mornings', 'the Kennels', 'Borrowed Time', 'the Hedge Maze', 'Bent Nails', 'the Old Stair', 'Nine Candles', 'the Drowned Bell', 'Unpaid Wages', 'the Back Door', 'a Better Man', 'the Kitchen Fire', 'Salt and Ash', 'the Rook', 'Stubborn Hearts', 'the Wrong King', 'the Long Road', 'Broken Oaths', 'the Moat', 'Second Chances', 'the Gatehouse', 'Winter Roses', 'the Deep Drain', 'Idle Hands', 'the Hollow Crown', 'Muddy Boots', 'the Night Shift', 'Small Mercies', 'the Tall Tower', 'Lost Letters', 'the Black Hound', 'Loose Teeth'];

// Shapes per slot and armour. The first word list names the base form, the second its ornament ('' adds no word).
const FORMS = {
  plate: { head: [['Greathelm', 'Sallet', 'Kettle Hat', 'Barbute', 'Spired Helm'], ['', 'Plumed', 'Horned', 'Winged', 'Finned', 'Spiked', 'Crowned', 'Antlered']], chest: [['Breastplate', 'Cuirass', 'Hauberk', 'Plate Coat'], ['Tabarded', 'Ridged', 'Banded', 'Scaled', 'Cross-Marked', 'Ribbed', 'Emblazoned', 'Studded']], hands: [['Gauntlets', 'Vambraces', 'Fists'], ['', 'Flared', 'Spiked', 'Banded', 'Winged', 'Gemmed']], legs: [['Greaves', 'Legplates', 'Sabatons'], ['', 'Spiked', 'Banded', 'Winged', 'Strapped', 'Skirted']] },
  leather: { head: [['Hood', 'Cap', 'Mask', 'Wide Hat', 'Fur Cap'], ['', 'Feathered', 'Horned', 'Eared', 'Studded', 'Goggled', 'Bone-Set', 'Antlered']], chest: [['Jerkin', 'Coat', 'Harness', 'Vest'], ['Laced', 'Strapped', 'Buttoned', 'Quilted', 'Fur-Lined', 'Scaled', 'Toothed', 'Studded']], hands: [['Grips', 'Bracers', 'Mitts'], ['', 'Flared', 'Clawed', 'Strapped', 'Furred', 'Toothed']], legs: [['Breeches', 'Boots', 'Chaps'], ['', 'Toothed', 'Strapped', 'Furred', 'Buckled', 'Skirted']] },
  cloth: { head: [['Pointed Hat', 'Hood', 'Circlet', 'Turban', 'Mitre'], ['', 'Feathered', 'Horned', 'Starred', 'Gemmed', 'Spired', 'Haloed', 'Antlered']], chest: [['Robes', 'Vestments', 'Gown', 'Mantle'], ['Sashed', 'Striped', 'Hemmed', 'Chevroned', 'Buttoned', 'Starred', 'Emblazoned', 'Beaded']], hands: [['Wraps', 'Sleeves', 'Gloves'], ['', 'Flared', 'Ringed', 'Banded', 'Furred', 'Gemmed']], legs: [['Leggings', 'Slippers', 'Skirts'], ['', 'Gemmed', 'Banded', 'Furred', 'Wrapped', 'Skirted']] },
};
const ARMS = { warrior: ['Blade', 'Cleaver', 'Axe', 'Falchion'], paladin: ['Warhammer', 'Mace', 'Maul', 'Morningstar'], priest: ['Stave', 'Crozier', 'Candlestaff', 'Sceptre'], mage: ['Staff', 'Orbstaff', 'Forkstaff', 'Moonstaff'], ranger: ['Longbow', 'Recurve', 'Horn Bow', 'Thorn Bow'], druid: ['Crook', 'Totem', 'Branch', 'Antlerstaff'] };
const ARMS_AD = ['', 'Notched', 'Spiked', 'Ringed', 'Gemmed', 'Bound', 'Winged', 'Toothed'], CHARMS = ['Pendant', 'Lantern', 'Skull', 'Ledger', 'Vial', 'Bell', 'Horn', 'Idol', 'Key'], CHARMS_AD = ['Chained', 'Cracked', 'Whispering', 'Waxed', 'Ribboned', 'Tarnished', 'Lucky', 'Warm'];

const looks = new Map();
/** Everything the model needs to know, worked out from the seed alone, so a save only stores the number. */
export function lookOf(it) {
  const key = `${it.seed}|${it.slot}|${it.mat}|${it.q}`; if (looks.has(key)) return looks.get(key);
  const r = stream(it.seed), n = k => Math.floor(r() * k), v = (a, b) => a + (b - a) * r(), arm = ARMS[it.mat], pal = arm ? METALS : it.slot === 'trinket' ? METALS : PALETTE[it.mat];
  const rich = { common: 0.68, uncommon: 0.85, rare: 1.1, epic: 1.35 }[it.q] || 0.68, tone = (p, dl = 0) => { const h = (p[1] + v(-0.025, 0.025) + 1) % 1; return hsl(h, Math.min(1, p[2] * v(0.8, 1.2) * rich), Math.max(0.1, Math.min(0.82, p[3] * v(0.85, 1.18) + dl))); };
  const a = pal[n(pal.length)], b = (r() < 0.5 ? DYES : METALS)[n(12)], c = METALS[n(METALS.length)], g = DYES[n(DYES.length)];
  const F = arm ? [arm, ARMS_AD] : it.slot === 'trinket' ? [CHARMS, CHARMS_AD] : FORMS[it.mat][it.slot];
  const l = { word: a[0], c1: tone(a), c2: tone(b), c3: tone(c, 0.08), gem: hsl((g[1] + v(-0.04, 0.04) + 1) % 1, 0.85, v(0.55, 0.7)), form: n(F[0].length), orn: n(F[1].length), a: r(), b: r(), c: r(), d: r(), e: r(), f: r(), asym: r() < 0.3, shoulder: n(7), shoulder2: n(7), collar: n(5), cape: r() < 0.4 ? 1 + n(3) : 0, emblem: n(6), shield: n(4) };
  if (/priest|mage|druid/.test(it.mat)) l.c3 = l.c1; // a staff is named after its fittings
  if (it.mat === 'cloth' && it.slot === 'head' && l.form === 2) l.word = c[0];
  l.noun = F[0][l.form]; l.adj = F[1][l.orn]; looks.set(key, l); return l;
}
export function nameOf(it) { const l = lookOf(it), r = stream(it.seed ^ 0x51ed27), ad = l.adj && r() < 0.6 ? `${l.adj} ` : ''; return `${l.word} ${ad}${l.noun} of ${OF[Math.floor(r() * OF.length)]}`; }
/** Items saved before gear had looks get one that never changes, and keep their name and stats. */
export function mendItem(it, cls, armor) { if (it.seed !== undefined) return it; return { ...it, mat: it.slot === 'weapon' ? cls : it.slot === 'trinket' ? 'charm' : armor, seed: hash(`${it.n}|${it.lvl}|${it.power}|${it.hp}`) }; }

export function rollItem({ slot, cls, armor, role, rand, lvl = 1, q = 'common' }) {
  const Q = QUALITY[q], b = SLOT_W[slot] * Q.k, tough = Math.min(1, Math.max(0, rand() * 0.8 + (role === 'tank' ? 0.25 : 0))), luck = 0.85 + rand() * 0.35;
  const it = { slot, q, lvl, mat: slot === 'weapon' ? cls : slot === 'trinket' ? 'charm' : armor, seed: Math.floor(rand() * 4294967296), power: Math.max(1, Math.round(itemPower(lvl) * b * (1.3 - 0.75 * tough) * luck)), hp: Math.max(1, Math.round(itemHp(lvl) * b * (0.55 + 1.15 * tough) * luck)), crit: 0, haste: 0 };
  const pick = rand() < 0.5 ? ['crit', 'haste'] : ['haste', 'crit']; for (let k = 0; k < Q.extra; k++) it[pick[k]] = Math.round(12 * b * luck) / 1000;
  it.n = nameOf(it); it.kind = slot === 'weapon' ? lookOf(it).noun : slot === 'trinket' ? 'Trinket' : armor[0].toUpperCase() + armor.slice(1); return it;
}
/** What an enemy leaves behind: often nothing. Never two pieces for one slot in the same drop. */
export function lootFor(def, { cls, armor, role, rand, lvl = 1, table = { common: 1 } }) {
  const out = [], left = Object.keys(SLOTS);
  for (const p of chanceFor(def)) { if (rand() >= p) continue; const slot = left.splice(Math.floor(rand() * left.length), 1)[0]; out.push(rollItem({ slot, cls, armor, role, rand, lvl, q: rollQuality(table, rand) })); }
  return out;
}
/** Companions pick up pieces as they level. These only change how they look. */
const WEAR = { weapon: 1, chest: 1, legs: 3, hands: 5, head: 7, trinket: 9 };
export function companionWear(cls, armor, key, lvl) { const o = {}; for (const slot in WEAR) if (lvl >= WEAR[slot]) o[slot] = { slot, q: 'common', mat: slot === 'weapon' ? cls : slot === 'trinket' ? 'charm' : armor, seed: hash(`${key}|${slot}`) }; return o; }
