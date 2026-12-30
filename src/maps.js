// The six dungeons. Everything here is data: layout, look, population, quest hooks.
// Every map shares one convention: the road starts south (z near 160) and climbs north to an
// entrance line at z = 37. Below that line the ground is whatever `floors` says it is.
//   floors   rooms and passages; touching rectangles get a doorway automatically
//   paths / clearings   where you can walk outdoors, as [x, z, height]
//   gate     how the front door opens: `key` (a boss carries it) or `switches` (use them all)
//   seal     the inner door, opened by killing `needs`
//   back / rough   height and ruggedness of the land behind the entrance; `edge` the land beside the road
import { lerp, noise, rng, smooth } from './world.js';

const room = (id, zone, x0, x1, z0, z1, y, h, o = {}) => ({ id, zone, x0, x1, z0, z1, y, h, ...o });
const pass = (id, zone, x0, x1, z0, z1, h, ax, y0, y1 = y0) => (y0 === y1 ? { id, zone, x0, x1, z0, z1, y: y0, h, pass: ax } : { id, zone, x0, x1, z0, z1, h, ramp: ax, y0, y1, pass: ax });
const packs = (...l) => l.map(([x, z, mobs, patrol]) => (typeof mobs === 'string' ? { boss: mobs, at: [x, z] } : { at: [x, z], mobs, patrol }));
/** Dress a room: `wall` pieces along its sides, clear of doorways, and optional pillar rows. */
const SIZE = { mushroom: 0.7, crystal: 0.9, crates: 1.3, orecart: 1.3, bones: 1.1, brazier: 0.6, gravestone: 0.5, statue: 1.2, sarcophagus: 1.3, candles: 0.5, urn: 0.5, machine: 1.5, anvil: 0.8, chains: 0.4, icespike: 0.9, megalith: 1.1, bookshelf: 1, lectern: 0.6, voidshard: 0.9, webs: 0.9, boulder: 1.3, barrel: 0.6, column: 0.8 };
function dress(floors, id, wall, { every = 5, pillars, px = 0.27, seed = 1 } = {}) {
  const f = floors.find(q => q.id === id), R = rng(seed + id.length * 77 + f.x0), out = [], doors = floors.filter(g => g !== f && g.x0 <= f.x1 && g.x1 >= f.x0 && g.z0 <= f.z1 && g.z1 >= f.z0).map(g => [(Math.max(g.x0, f.x0) + Math.min(g.x1, f.x1)) / 2, (Math.max(g.z0, f.z0) + Math.min(g.z1, f.z1)) / 2]);
  const put = (x, z, rot) => { if (doors.some(d => Math.hypot(d[0] - x, d[1] - z) < 6)) return; const type = wall[Math.floor(R() * wall.length)]; out.push({ type, x, z, rot, r: SIZE[type] || 1 }); };
  for (let x = f.x0 + 3; x < f.x1 - 2; x += every) { put(x, f.z0 + 1.6, 0); put(x + 1.5, f.z1 - 1.6, Math.PI); }
  for (let z = f.z0 + 5; z < f.z1 - 4; z += every) { put(f.x0 + 1.6, z, Math.PI / 2); put(f.x1 - 1.6, z + 1.2, -Math.PI / 2); }
  if (pillars) { const w = f.x1 - f.x0, cx = (f.x0 + f.x1) / 2; for (let z = f.z0 + 7; z < f.z1 - 5; z += 9) for (const s of [-1, 1]) if (!doors.some(d => Math.hypot(d[0] - cx - s * w * px, d[1] - z) < 4)) out.push({ type: pillars, x: cx + s * w * px, z, r: 1.1, tall: true, h: f.h }); }
  return out;
}
const at = (type, x, z, o = {}) => ({ type, x, z, ...o });

// =================================================================== 1-15
const mineFloors = [
  pass('mouth', 'Thornwick Mouth', 3, 9, 14, 37, 5, 'z', 8), room('sorting', 'The Sorting Floor', -10, 22, -14, 14, 8, 8), pass('westcut', 'The Old Cut', -20, -10, -4, 2, 4.6, 'x', 4, 8), room('pit', 'Broodpit', -50, -20, -20, 12, 4, 9), pass('crawl', 'The Crawl', -43, -37, 12, 37, 4, 'z', 4),
  pass('northcut', 'The North Cut', 3, 9, -26, -14, 4.6, 'z', 5, 8), room('cavern', 'Cart Cavern', -12, 26, -60, -26, 5, 10), pass('eastcut', 'The Powder Store', 26, 32, -46, -40, 4.6, 'x', 5), room('store', 'The Powder Store', 32, 56, -56, -30, 5, 7), pass('deepcut', 'The Deep Cut', 3, 9, -72, -60, 4.6, 'z', 5), room('burrow', 'Hall of the Burrow King', -16, 28, -112, -72, 5, 12),
];
const thornwick = {
  id: 'thornwick', n: 'Thornwick Burrows', min: 1, max: 15, kind: 'mine', road: 'Thornwick Road', d: 'A silver mine the diggers never came back from. Something is still digging.',
  paths: [{ w: 6.5, pts: [[0, 166, 0], [-8, 140, 1], [4, 118, 3], [-2, 96, 5], [10, 74, 7], [6, 52, 8], [6, 38, 8]] }, { w: 5, pts: [[-2, 96, 5], [24, 100, 5.5]] }, { w: 4.5, pts: [[-2, 96, 5], [-24, 88, 5.6], [-38, 66, 5], [-40, 38, 4]] }],
  clearings: [{ x: 0, z: 160, r: 11, y: 0 }, { x: -2, z: 98, r: 11, y: 5 }, { x: 27, z: 100, r: 13, y: 5.5 }], areas: [['Rag Camp', 28, 100, 16], ['Bramble Gully', -35, 66, 26], ['The Dry Ford', -2, 98, 13]],
  edge: 8, back: 21, rough: 13, floors: mineFloors,
  doors: { gate: { x0: 3, x1: 9, z0: 30.4, z1: 31.6 }, seal: { x0: 3, x1: 9, z0: -67.6, z1: -66.4 } },
  gate: { door: 'gate', at: [6, 33], key: 'moll', keyName: 'windlass handle', use: 'Fit the windlass handle', try: 'Try the shutter', shut: 'Iron shutter, no handle. Someone took it. Or there is another way in.', where: 'Ratcatcher Moll has the windlass handle: Rag Camp, east of the ford', open: 'The shutter rattles up.', winch: [8, 27] },
  alt: { journal: [-6.5, 100], title: 'A foreman\'s tally book', text: ['Eleven down today. Nine up. I am told to write that nobody is missing.', 'If the shutter is dropped again, use the crawl. Go west from the ford, down through the brambles, and keep the hill on your right. It comes out in the pit.', 'Do not use the crawl. There are eggs in the pit.'], hint: 'Or: the crawl, west of the ford through Bramble Gully' },
  seal: { door: 'seal', at: [6, -64], needs: ['brood', 'snaggle'], text: 'A web and a chain hold this door.', open: 'Web and chain fall away. The deep cut is open.' }, final: 'gnarl',
  shrines: ['Roadside', 'Dry Ford', 'Sorting Floor', 'Cart Cavern'],
  packs: packs([2, 132, ['boar', 'boar']], [2, 114, ['boar', 'bandit'], [-1, 122]], [-3, 90, ['bandit', 'cutpurse']], [18, 99, ['bandit', 'cutpurse', 'bandit']], [30, 100, 'moll'], [8, 66, ['boar', 'boar', 'bandit'], [7, 54]], [-28, 82, ['webling', 'webling']], [-39, 54, ['webling', 'webling', 'webling']],
    [6, 5, ['digger', 'digger']], [-2, -6, ['digger', 'candleman', 'digger'], [12, -5]], [-34, 4, ['webling', 'webling', 'digger']], [-36, -10, 'brood'], [6, -33, ['digger', 'digger', 'candleman']], [-4, -48, ['digger', 'blaster', 'digger'], [14, -50]], [38, -43, ['blaster', 'candleman']], [48, -43, 'snaggle'], [6, -80, ['bruiser', 'candleman', 'digger']], [6, -98, 'gnarl']),
  props: [at('wagon', -6.5, 163, { rot: 0.5, r: 1.8 }), at('campfire', 3.5, 163, { r: 0.8 }), at('signpost', 3, 148, { r: 0.3 }), at('shrine', -8, 152, { r: 0.8 }), at('orecart', 9.5, 120, { rot: 0.6, r: 1.3 }), at('lantern', -12, 134, { r: 0.25 }), at('shrine', 5.5, 103, { r: 0.8 }), at('journal', -6.5, 100), at('cart', -9, 95, { rot: 0.4, r: 1.3 }), at('lantern', -8.5, 104, { r: 0.25 }),
    at('campfire', 27, 104, { r: 0.9 }), at('tent', 34, 107, { rot: -2.4, r: 2.2 }), at('tent', 35, 94, { rot: -1.1, r: 2.2 }), at('crates', 25, 110, { r: 1.2 }), at('banner', 22, 91, { r: 0.3 }), at('lantern', 15.5, 74, { r: 0.25 }), at('crates', 12, 46, { r: 1.2 }), at('orecart', 0.6, 44, { rot: 0.2, r: 1.2 }), at('webs', -42, 60, { r: 0.8 }), at('webs', -37, 45, { r: 0.8 }), at('shrine', -7.5, 11.5, { r: 0.8 }), at('shrine', 23.5, -29, { r: 0.8 }),
    ...dress(mineFloors, 'sorting', ['crates', 'orecart', 'barrel', 'mushroom'], { pillars: 'timber' }), ...dress(mineFloors, 'pit', ['webs', 'webs', 'mushroom', 'bones']), ...dress(mineFloors, 'cavern', ['crystal', 'mushroom', 'orecart', 'boulder'], { pillars: 'timber' }), ...dress(mineFloors, 'store', ['barrel', 'barrel', 'crates'], { every: 4 }), ...dress(mineFloors, 'burrow', ['crystal', 'bones', 'mushroom', 'crates'], { pillars: 'timber' })],
  theme: { wall: [118, 96, 72], floor: [104, 86, 66], wallKind: 'rock', grass: 0x5d7a34, dry: 0x93944a, dirt: 0x94754c, rock: 0x7a6d5e, sky: [0xffd9a0, 0x8fb8d8, 0x3f78b8], sun: 0xffdca0, sunK: 3.8, sunDir: [-0.62, 0.62, 0.46], fog: 0xc8c4a8, hemi: 0xc8d8f0, inner: [0x2c2116, 0xe8cca4, 2.2], trees: [0.45, 0.02, 0.53], pine: 0x3f6a38, oak: 0x6f8c34, flame: 0, weather: 'motes', art: '#d8a860' },
};

const abbeyFloors = [
  pass('porch', 'Abbey of Saint Morwen', -4, 4, 24, 37, 7, 'z', 2), room('nave', 'The Drowned Nave', -14, 14, -34, 24, 2, 14), pass('cloisterway', 'The Cloister', -24, -14, -8, -2, 5, 'x', 2), room('cloister', 'The Cloister', -54, -24, -26, 14, 2, 8), pass('culvert', 'The Eel Run', -47, -41, 14, 37, 4.2, 'z', 2, 0.6),
  pass('cryptway', 'The Brine Crypt', 14, 24, -8, -2, 5, 'x', 2, -1), room('brinecrypt', 'The Brine Crypt', 24, 54, -28, 16, -1, 6.5), pass('descent', 'The Descent', -4, 4, -48, -34, 6, 'z', -1, 2), room('sanctuary', 'The Sunken Sanctuary', -22, 22, -96, -48, -1, 14),
];
const abbey = {
  id: 'abbey', n: 'The Drowned Abbey', min: 1, max: 15, kind: 'abbey', road: 'The Causeway', d: 'The marsh took the abbey in one night. The choir did not stop singing.',
  paths: [{ w: 6, pts: [[0, 166, 1.2], [10, 140, 1.2], [-4, 120, 1.4], [-10, 98, 1.6], [4, 76, 1.6], [0, 54, 2], [0, 38, 2]] }, { w: 4.5, pts: [[-10, 98, 1.6], [-34, 84, 1.3], [-45, 60, 1], [-44, 38, 0.6]] }, { w: 4.5, pts: [[-4, 118, 1.4], [16, 110, 1.4], [30, 100, 1.6]] }],
  clearings: [{ x: 0, z: 160, r: 10, y: 1.2 }, { x: -10, z: 98, r: 13, y: 1.6 }, { x: 32, z: 98, r: 11, y: 1.6 }], areas: [['Bellwether Isle', 32, 98, 15], ['The Sinking Yard', -10, 98, 14], ['Reedmaze', -42, 62, 27]],
  edge: -3.4, back: 1.9, water: { y: 0.35, c: 0x35544e, o: 0.82 }, floors: abbeyFloors,
  doors: { gate: { x0: -4, x1: 4, z0: 30.4, z1: 31.6 }, seal: { x0: -4, x1: 4, z0: -39.6, z1: -38.4 } },
  gate: { door: 'gate', at: [0, 33], switches: [{ x: 35, z: 95, label: 'Ring the island bell' }, { x: -15, z: 91, label: 'Ring the yard bell' }], use: 'Push the doors', try: 'Try the doors', shut: 'The doors are held shut from inside. A verse is cut in the lintel: "Two bells call us to open."', where: 'Ring both bells: one in the Sinking Yard, one on an isle to the east', open: 'Both bells sound. Something inside lifts the bar.', winch: [2.5, 27] },
  alt: { journal: [-4, 104], title: 'A novice\'s letter', text: ['Mother, do not come at the feast. The water is in the crypt and the Abbot says it is a blessing.', 'We caught eels in the old run under the cloister. You can walk it when the tide is out. It starts in the reeds, past the graveyard, on the west side.', 'He has started baptising people who are already baptised.'], hint: 'Or: the Eel Run, through the reeds west of the graveyard' },
  seal: { door: 'seal', at: [0, -35], needs: ['caul', 'brine'], text: 'Two voices sing on the far side. The door will not move while they do.', open: 'The singing stops. The way down is open.' }, final: 'morwen',
  shrines: ['Causeway', 'Sinking Yard', 'Nave', 'Cloister'],
  packs: packs([5, 132, ['leech', 'leech']], [-3, 114, ['drowned', 'leech'], [4, 126]], [-14, 101, ['drowned', 'drowned']], [22, 106, ['drowned', 'chorister']], [32, 100, ['drowned', 'chorister', 'drowned']], [-3, 85, ['drowned', 'leech', 'leech'], [3, 72]], [-30, 86, ['leech', 'leech']], [-44, 54, ['leech', 'drowned', 'leech']],
    [0, 14, ['drowned', 'chorister']], [0, -4, ['drowned', 'chorister', 'drowned'], [0, 6]], [0, -24, ['penitent', 'chorister', 'drowned']], [-34, 2, ['drowned', 'chorister']], [-42, -14, 'caul'], [32, -4, ['brineling', 'brineling', 'penitent']], [44, -14, 'brine'], [44, 8, ['brineling', 'brineling', 'chorister']], [0, -56, ['penitent', 'chorister', 'drowned']], [0, -78, 'morwen']),
  props: [at('campfire', 3.5, 163, { r: 0.8 }), at('tent', -6, 164, { rot: 0.8, r: 2 }), at('shrine', -6, 155, { r: 0.8 }), at('signpost', 4, 150, { r: 0.3 }), at('lantern', 14.5, 138, { r: 0.25 }), at('lantern', -9, 120, { r: 0.25 }), at('shrine', -2, 91, { r: 0.8 }), at('bell', -15, 91, { r: 0.7 }), at('bell', 35, 95, { r: 0.7 }), at('journal', -4, 104),
    ...[[-18, 104], [-20, 99], [-16, 97], [-12, 106], [-19, 94], [-6, 95], [-9, 90], [26, 94], [38, 103], [30, 106]].map(([x, z], i) => at('gravestone', x, z, { r: 0.45, rot: i * 0.5 - 1 })), at('statue', 39, 92, { r: 1.2, weep: true }), at('lantern', 8.5, 76, { r: 0.25 }), at('gibbet', -5, 60, { r: 0.4 }), at('reeds', -38, 72, { r: 0.6 }), at('reeds', -47.5, 56, { r: 0.6 }), at('reeds', -42, 47, { r: 0.6 }),
    at('shrine', 11, 20, { r: 0.8 }), at('shrine', -27, 11, { r: 0.8 }), ...[12, 2, -12, -20].flatMap(z => [at('pew', -7, z, { hw: 3, hd: 0.55, rot: Math.PI / 2, turn: true }), at('pew', 7, z, { hw: 3, hd: 0.55, rot: Math.PI / 2, turn: true })]),
    ...dress(abbeyFloors, 'nave', ['candles', 'statue', 'urn'], { every: 7, pillars: 'pillar', px: 0.38 }), ...dress(abbeyFloors, 'cloister', ['gravestone', 'urn', 'reeds', 'statue'], { pillars: 'column', px: 0.3 }), ...dress(abbeyFloors, 'brinecrypt', ['sarcophagus', 'urn', 'bones', 'candles'], { every: 6 }), ...dress(abbeyFloors, 'sanctuary', ['candles', 'statue', 'sarcophagus'], { every: 6, pillars: 'pillar', px: 0.34 }), at('altar', 0, -92, { hw: 2.2, hd: 1, turn: true })],
  theme: { wall: [116, 126, 118], floor: [98, 108, 102], wallKind: 'block', grass: 0x4c5c3c, dry: 0x72704a, dirt: 0x6a5c46, rock: 0x4e5648, sky: [0xb8c4b0, 0x8498a0, 0x50646e], sun: 0xd8e0c8, sunK: 2.2, sunDir: [0.5, 0.6, 0.6], fog: 0x93a398, fogFar: 150, hemi: 0xb8c8c4, inner: [0x1c2c2c, 0xb8d4cc, 2.2], trees: [0.05, 0.75, 0.2], pine: 0x33503c, oak: 0x55663a, flame: 0, weather: 'rain', art: '#7fa59a' },
};

// ================================================================== 15-30
const hollowProps = (() => {
  const PROPS = [], P = (type, x, z, o = {}) => PROPS.push({ type, x, z, rot: 0, ...o });
  // starting camp
  P('wagon', -6.5, 163, { rot: 0.5, r: 1.8 }); P('campfire', 3.5, 163, { r: 0.8 }); P('tent', 8, 165, { rot: -0.7, r: 2 }); P('signpost', 5.6, 146, { r: 0.3 });
  P('shrine', -5, 153, { r: 0.8 }); P('gibbet', -11.5, 126, { r: 0.4 }); P('lantern', 9.8, 137, { r: 0.25 }); P('lantern', -12, 114, { r: 0.25 });
  // Ashwick
  P('house', -6, 108, { rot: 0, hw: 3.6, hd: 3, tall: true }); P('house', 17, 110, { rot: 1, hw: 3, hd: 3.6, tall: true }); P('house', -6, 92, { rot: 0, hw: 3.6, hd: 3, tall: true, ruin: true });
  P('house', 21, 99, { rot: 1, hw: 2.6, hd: 3.2, tall: true, ruin: true }); P('well', 6, 100, { r: 1.5 }); P('shrine', 12, 92, { r: 0.8 }); P('cart', 0, 101, { rot: 1.1, r: 1.3 });
  P('journal', -1.8, 95.2, { r: 0 });
  P('lantern', 11.5, 104, { r: 0.25 });
  // Deserter camp
  P('campfire', 42, 88, { r: 0.9 }); P('tent', 49, 82, { rot: -0.9, r: 2.2 }); P('tent', 50, 92, { rot: -1.9, r: 2.2 }); P('tent', 40, 97, { rot: 3.1, r: 2.2 }); P('banner', 36, 79, { r: 0.3 }); P('crates', 45, 78, { r: 1.2 });
  // upper road
  P('lantern', 20.2, 78, { r: 0.25 }); P('gibbet', 12.6, 65, { r: 0.4 }); P('shrine', 6, 53.5, { r: 0.8 }); P('lantern', -5.3, 50, { r: 0.25 });
  P('signpost', -6.6, 62, { r: 0.3, west: true }); P('boulder', -14, 70, { r: 1.2 }); P('boulder', -26, 66, { r: 1.3 }); P('webs', -22, 69.5, { r: 1 }); P('webs', -40, 60.4, { r: 0.8 });
  // courtyard
  P('well', -12, 2, { r: 1.7 }); P('hay', 25, 14, { r: 1.7 }); P('hay', 26.5, 10, { r: 1.5 }); P('kennel', 26.5, -4, { hw: 2.6, hd: 1.8 }); P('kennel', 26.5, -11, { hw: 2.6, hd: 1.8 }); P('kennel', 26.5, -18, { hw: 2.6, hd: 1.8 });
  P('dummy', -24, 12, { r: 0.5 }); P('dummy', -24, 8, { r: 0.5 }); P('rack', -28.6, 3, { rot: Math.PI / 2, hw: 0.5, hd: 1.6 }); P('crates', -26, -22, { r: 1.7 }); P('cart', 10, 15, { rot: 0.4, r: 1.4 });
  P('statue', -9, -21, { r: 1.2 }); P('statue', 9, -21, { r: 1.2 }); P('shrine', -8.5, 15.5, { r: 0.8 }); P('winch', 6, 18.6, { r: 0.7 });
  // great hall
  for (const z of [-37, -45, -61, -69]) for (const x of [-9, 9]) P('pillar', x, z, { r: 1.1, tall: true });
  P('table', -4.5, -41, { hw: 1, hd: 4 }); P('table', 4.5, -41, { hw: 1, hd: 4 }); P('table', -4.5, -66, { hw: 1, hd: 3.6 }); P('table', 4.5, -66, { hw: 1, hd: 3.6 });
  P('shrine', 11.8, -34, { r: 0.8 }); P('hearth', 0, 0, { x: -13.2, z: -41, rot: Math.PI / 2, hw: 0.9, hd: 2.2 }); P('hearth', 0, 0, { x: 13.2, z: -66, rot: -Math.PI / 2, hw: 0.9, hd: 2.2 });
  // chapel
  for (const x of [27, 31.5, 36]) for (const z of [-46, -60]) P('pew', x, z, { hw: 0.55, hd: 4 });
  P('altar', 46.5, -53, { hw: 1, hd: 2.2 }); for (const z of [-42, -64]) P('statue', 44, z, { r: 1.2, weep: true });
  // ossuary
  for (const z of [-40, -48, -58, -66]) for (const x of [-34, -45]) P('sarcophagus', x, z, { hw: 1.1, hd: 1.9 });
  P('bones', -53.5, -53, { r: 1.2 }); P('bones', -29, -69, { r: 1.2 });
  P('shrine', -29, -37.5, { r: 0.8 });
  // cistern
  P('column', -57, -8, { r: 0.8, tall: true }); P('column', -57, 4, { r: 0.8, tall: true }); P('column', -45, -8, { r: 0.8, tall: true }); P('column', -45, 4, { r: 0.8, tall: true });
  // throne
  for (const z of [-97, -106, -115, -124]) for (const x of [-12.5, 12.5]) P('pillar', x, z, { r: 1.2, tall: true });
  P('throne', 0, -126.5, { hw: 1.8, hd: 1.4 });
  return PROPS;
})();
const hollowmoor = {
  id: 'hollowmoor', n: 'Hollowmoor Keep', min: 15, max: 30, kind: 'keep', road: 'Hollowmoor Road', d: 'The garrison swore to serve their king for ever. He held them to it.',
  paths: [
    { w: 6.5, pts: [[0, 166, 0], [4, 142, 0.5], [-6, 121, 2], [4, 100, 4.5], [14, 80, 8], [5, 63, 12], [0, 50, 14], [0, 46, 14]] },   // main road
    { w: 5, pts: [[8, 98, 4.5], [24, 92, 5.5], [40, 88, 6]] },                                   // deserter camp
    { w: 4.5, pts: [[4, 64, 12], [-18, 66, 9.5], [-36, 58, 6], [-49, 48, 2.6], [-49, 38, 2]] },  // hidden ravine trail
  ],
  clearings: [{ x: 0, z: 160, r: 11, y: 0 }, { x: 6, z: 100, r: 19, y: 4.5 }, { x: 42, z: 87, r: 14, y: 6 }, { x: -20, z: 65, r: 8, y: 9.5 }], areas: [['Deserters\' Camp', 42, 87, 16], ['Widow\'s Ravine', -36, 56, 26], ['Ashwick, abandoned', 6, 100, 21]],
  blocked: (x, z) => z < 47 && x > -36,
  terrain(x, z, c) {
    let h = c.y + smooth(0, 13, c.d) * (3.5 + noise(x * 0.07, z * 0.07) * 9) + (noise(x * 0.35, z * 0.35) - 0.5) * 0.35;
    h = lerp(h, 1.6 + noise(x * 0.2, z * 0.2) * 0.8, smooth(28, 32, z) * (1 - smooth(42, 47, z)) * smooth(-68, -58, x) * (1 - smooth(60, 72, x)));
    const plateau = 1 - smooth(29, 34, z); h = lerp(h, 13.9, plateau);
    const edge = Math.max(smooth(66, 84, Math.abs(x)), smooth(-134, -148, z)); return lerp(h, z < 34 ? -12 : h + 8, z < 34 ? edge * plateau : edge * 0.6);
  },
  floors: [  
    { id: 'bridge', zone: 'The Broken Span', open: true, x0: -4, x1: 4, z0: 24, z1: 48, y: 14 },
    { id: 'gate', zone: 'Hollowmoor Gate', open: true, x0: -4, x1: 4, z0: 20, z1: 24, y: 14 },
    { id: 'courtyard', zone: 'The Lower Ward', open: true, x0: -30, x1: 30, z0: -28, z1: 20, y: 14 },
    { id: 'steps', zone: 'The Lower Ward', open: true, x0: -5, x1: 5, z0: -28, z1: -23, ramp: 'z', y0: 15.2, y1: 14 },
    { id: 'keepdoor', zone: 'The Great Hall', h: 5.4, x0: -3, x1: 3, z0: -31, z1: -28, y: 15.2 },
    { id: 'hall', zone: 'The Great Hall', h: 11, x0: -14, x1: 14, z0: -76, z1: -31, y: 15.2 },
    { id: 'eastpass', zone: 'Chapel of Tears', h: 4.6, x0: 14, x1: 22, z0: -56, z1: -50, y: 15.2 },
    { id: 'chapel', zone: 'Chapel of Tears', h: 13, x0: 22, x1: 50, z0: -68, z1: -38, y: 15.2 },
    { id: 'weststair', zone: 'The Ossuary', h: 4.4, x0: -26, x1: -14, z0: -56, z1: -50, ramp: 'x', y0: 9, y1: 15.2 },
    { id: 'crypt', zone: 'The Ossuary', h: 6.5, x0: -56, x1: -26, z0: -72, z1: -34, y: 9 },
    { id: 'drain2', zone: 'The Old Drains', h: 4, x0: -52, x1: -46, z0: -34, z1: -12, ramp: 'z', y0: 9, y1: 5 },
    { id: 'cistern', zone: 'The Sunken Cistern', h: 8, x0: -60, x1: -42, z0: -12, z1: 8, y: 5 },
    { id: 'drain1', zone: 'The Old Drains', h: 4, x0: -52, x1: -46, z0: 8, z1: 37, ramp: 'z', y0: 5, y1: 2 },
    { id: 'antechamber', zone: 'The King\'s Stair', h: 6, x0: -4, x1: 4, z0: -90, z1: -76, ramp: 'z', y0: 18, y1: 15.2 },
    { id: 'throne', zone: 'Throne of the Hollow King', h: 15, x0: -18, x1: 18, z0: -130, z1: -90, y: 18 },
  ],
  doors: { gate: { x0: -4, x1: 4, z0: 21.4, z1: 22.6 }, throne: { x0: -4, x1: 4, z0: -78.5, z1: -77.5 } },
  gate: { door: 'gate', at: [0, 23], key: 'rusk', keyName: 'Hollowmoor gate key', use: 'Unlock the gate', try: 'Try the gate', shut: 'Locked. There must be a key, or another way in.', where: 'Rusk holds the gate key: camp east of Ashwick', open: 'The key turns. The portcullis grinds open.', winch: [6, 18.6] },
  alt: { journal: [-1.8, 95.2], title: 'A rain-warped journal', text: ['Third night. Rusk took the gate key when he deserted. He sits at his camp east of the village with a dozen of ours, and swears he will never hand it over.', 'The masons left another way. A drain runs out under the west wall into the ravine. Take the narrow trail that leaves the upper road before the bridge. I heard something moving in the cistern, so I came back here.', 'I should not have come back here.'], hint: 'Or: the old drain in the ravine, west of the upper road' },
  seal: { door: 'throne', at: [0, -76], needs: ['brannoc', 'ysolde'], text: 'The door is bound by grief and by fang.', open: 'Both seals are broken. The way to the throne stands open.' }, final: 'malreth', optional: 'gristle',
  shrines: ['Roadside', 'Ashwick', 'Broken Span', 'Lower Ward', 'Great Hall', 'Ossuary'],
  torches: [  
    [-5.2, 24.6, 4.4], [5.2, 24.6, 4.4], [-29.6, -8, 3.6], [-29.6, 14, 3.6], [29.6, 4, 3.6], [-7, -27.6, 4.4], [7, -27.6, 4.4], [-18, -27.6, 3.6], [18, -27.6, 3.6], [16, 19.6, 3.6], [-16, 19.6, 3.6],
    [-13.6, -36, 3.6], [13.6, -45, 3.6], [-13.6, -61, 3.6], [-13.6, -72, 3.6], [13.6, -72, 3.6], [-7, -75.6, 3.6], [7, -75.6, 3.6], [18, -50.4, 3], [-20, -50.4, 3],
    [22.4, -44, 3.6], [22.4, -62, 3.6], [36, -38.4, 3.6], [36, -67.6, 3.6], [49.6, -46, 3.6], [49.6, -60, 3.6],
    [-26.4, -44, 3, 1], [-26.4, -62, 3, 1], [-40, -34.4, 3, 1], [-40, -71.6, 3, 1], [-55.6, -44, 3, 1], [-55.6, -62, 3, 1],
    [-46.4, 26, 2.4, 1], [-51.6, 14, 2.4, 1], [-42.4, -2, 3, 1], [-59.6, -2, 3, 1], [-46.4, -24, 2.4, 1], [-53.4, 37.6, 3, 1],
    [-3.6, -83, 3, 2], [3.6, -87, 3, 2], [-17.6, -98, 4, 2], [17.6, -98, 4, 2], [-17.6, -112, 4, 2], [17.6, -112, 4, 2], [-8, -129.6, 4, 2], [8, -129.6, 4, 2],
  ],
  packs: [  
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
  ],
  props: hollowProps,
  theme: { wall: [122, 116, 108], floor: [112, 104, 98], wallKind: 'block', grass: 0x4f5e33, dry: 0x7a6f40, dirt: 0x806648, rock: 0x686058, sky: [0xcc7854, 0x5c5c80, 0x1a2647], sun: 0xffb27a, sunK: 3.4, sunDir: [-0.74, 0.55, 0.41], fog: 0x9a7568, hemi: 0xa8b4d8, inner: [0x2e2118, 0xe4c8a8, 2.3], trees: [0.68, 0.14, 0.18], pine: 0x375236, oak: 0x8a5a26, flame: 0, weather: 'motes', art: '#c0764c',
    rooms: { crypt: [0x18261f, 0xa8c4b0, 2.1], cistern: [0x1c2a1a, 0xacc89a, 2], drain1: [0x18231c, 0xa4b8a4, 1.8], drain2: [0x18231c, 0xa4b8a4, 1.8], weststair: [0x221f18, 0xc4b8a0, 2], chapel: [0x1e2c40, 0xb4c8ec, 2.4], eastpass: [0x222a34, 0xb8c0d4, 2.1], antechamber: [0x25182a, 0xc8b0d4, 2.1], throne: [0x26182c, 0xc8b0dc, 2.4] } },
};

const forgeFloors = [
  pass('gatehall', 'Emberdeep Gate', -4, 4, 16, 37, 6, 'z', 8), room('furnace', 'The Great Furnace', -20, 20, -22, 16, 8, 13), pass('pumpway', 'The Pump Room', 20, 30, -8, -2, 5, 'x', 8, 4), room('pumps', 'The Pump Room', 30, 58, -24, 10, 4, 8), pass('coolant', 'The Coolant Tunnel', 41, 47, 10, 37, 4.4, 'z', 4),
  pass('runeway', 'The Rune Gallery', -30, -20, -8, -2, 5, 'x', 11, 8), room('gallery', 'The Rune Gallery', -58, -30, -26, 10, 11, 9), pass('heartway', 'The Heart Stair', -4, 4, -38, -22, 6, 'z', 5, 8), room('crucible', 'The Crucible', -24, 24, -88, -38, 5, 16),
];
const emberdeep = {
  id: 'emberdeep', n: 'Emberdeep Foundry', min: 15, max: 30, kind: 'forge', road: 'The Slag Road', d: 'The smiths are long dead. The orders keep arriving, and the foundry keeps filling them.',
  paths: [{ w: 6, pts: [[0, 166, 2], [-12, 142, 3], [-4, 120, 4], [14, 104, 5], [12, 82, 6], [-2, 64, 7], [0, 38, 8]] }, { w: 4.5, pts: [[-4, 120, 4], [-18, 116, 4.4], [-30, 112, 4.6]] }, { w: 4.5, pts: [[12, 82, 6], [34, 72, 5.6], [44, 54, 4.6], [44, 38, 4]] }],
  clearings: [{ x: 0, z: 160, r: 10, y: 2 }, { x: 14, z: 102, r: 13, y: 5 }, { x: -31, z: 111, r: 12, y: 4.6 }], areas: [['Slagmaster\'s Yard', -31, 111, 15], ['Cinder Flats', 14, 102, 14], ['The Cooling Beds', 40, 58, 24]],
  edge: -7, back: 21, rough: 16, water: { y: 1.4, c: 0xff5a14, o: 1, glow: true }, floors: forgeFloors,
  doors: { gate: { x0: -4, x1: 4, z0: 30.4, z1: 31.6 }, seal: { x0: -4, x1: 4, z0: -31.6, z1: -30.4 } },
  gate: { door: 'gate', at: [0, 33], key: 'orrick', keyName: 'foundry seal', use: 'Press the foundry seal', try: 'Try the gate', shut: 'A socket the size of a fist, and no handle. The seal is missing.', where: 'Slagmaster Orrick wears the foundry seal: his yard, west of the road', open: 'The seal turns white hot. The gate splits open.', winch: [2.5, 27] },
  alt: { journal: [9, 108], title: 'A work order, scorched', text: ['ORDER 40,212: eleven hundred swords. DELIVER TO: a kingdom that fell in my grandfather\'s time.', 'The gate only knows the seal. If the Slagmaster is in one of his moods, take the coolant tunnel. East fork, along the cooling beds, down to the outflow. Mind the steam.', 'ORDER 40,213: eleven hundred swords.'], hint: 'Or: the coolant tunnel, along the east fork past the Cooling Beds' },
  seal: { door: 'seal', at: [0, -27], needs: ['valve', 'haldra'], text: 'Pressure and rune-light hold this door.', open: 'The pressure drops, the runes go dark, and the heart stair opens.' }, final: 'ignarok',
  shrines: ['Slag Road', 'Cinder Flats', 'Furnace', 'Pump Room'],
  packs: packs([-8, 134, ['cinder', 'cinder']], [-3, 122, ['slagger', 'cinder']], [16, 107, ['slagger', 'slagger']], [-22, 114, ['slagger', 'stoker', 'slagger']], [-34, 110, 'orrick'], [12, 90, ['slagger', 'stoker', 'cinder'], [4, 72]], [0, 52, ['sentinel', 'stoker']], [32, 73, ['cinder', 'cinder', 'cinder']], [44, 50, ['slagger', 'cinder', 'cinder']],
    [0, 6, ['sentinel', 'stoker']], [-8, -10, ['slagger', 'stoker', 'slagger'], [9, -10]], [36, 0, ['cinder', 'sentinel']], [46, -14, 'valve'], [-38, -2, ['slagger', 'runewright']], [-46, 2, ['sentinel', 'runewright']], [-46, -17, 'haldra'], [0, -46, ['sentinel', 'stoker', 'runewright']], [0, -72, 'ignarok']),
  props: [at('wagon', -5.5, 163, { rot: 0.4, r: 1.8 }), at('campfire', 3.5, 163, { r: 0.8 }), at('shrine', -8, 154, { r: 0.8 }), at('signpost', 1, 148, { r: 0.3 }), at('brazier', -7, 140, { r: 0.6 }), at('shrine', 22, 97, { r: 0.8 }), at('journal', 9, 108), at('anvil', 20, 108, { r: 0.8 }), at('orecart', 6, 97, { rot: 0.8, r: 1.3 }), at('brazier', -26, 119, { r: 0.6 }), at('anvil', -38, 115, { r: 0.8 }), at('crates', -36, 103, { r: 1.2 }), at('chains', -25, 105, { r: 0.4 }), at('brazier', 6.5, 80, { r: 0.6 }), at('brazier', -5.5, 45, { r: 0.6 }), at('brazier', 5.5, 45, { r: 0.6 }), at('machine', 39.8, 47, { r: 1.2 }),
    at('shrine', 15, 12.5, { r: 0.8 }), at('shrine', 54.5, 7, { r: 0.8 }), ...dress(forgeFloors, 'furnace', ['machine', 'anvil', 'chains', 'orecart'], { every: 6, pillars: 'pillar', px: 0.32 }), at('furnaceheart', 0, -9, { r: 2.6 }), ...dress(forgeFloors, 'pumps', ['machine', 'machine', 'barrel'], { every: 6 }), ...dress(forgeFloors, 'gallery', ['anvil', 'crystal', 'brazier', 'statue'], { every: 6 }), ...dress(forgeFloors, 'crucible', ['machine', 'chains', 'brazier'], { every: 7, pillars: 'pillar', px: 0.38 })],
  theme: { wall: [96, 80, 76], floor: [82, 74, 74], wallKind: 'block', grass: 0x3a3230, dry: 0x54423a, dirt: 0x6a5248, rock: 0x332c2c, sky: [0xe0602a, 0x5a3038, 0x1c1420], sun: 0xff9a60, sunK: 2.6, sunDir: [0.6, 0.6, 0.5], fog: 0x6a3a30, hemi: 0xd0a090, inner: [0x34160e, 0xf0b48c, 2.2], trees: [0, 1, 0], pine: 0x2a2624, oak: 0x2a2624, treeN: 0.35, flame: 0, weather: 'ash', art: '#e0602a' },
};

// ================================================================== 30-45
const barrowFloors = [
  pass('barrowmouth', 'The Barrow Mouth', -4, 4, 14, 37, 6, 'z', 14), room('kings', 'Hall of Quiet Kings', -13, 13, -40, 14, 14, 11), pass('eastway', 'The Den', 13, 28, -14, -8, 5, 'x', 14, 9), room('den', 'The Den', 28, 58, -28, 8, 9, 10), pass('icecave', 'The Blue Cave', 43, 49, 8, 37, 4.6, 'z', 9),
  pass('westway', 'The Shieldwall Vault', -26, -13, -14, -8, 5, 'x', 11, 14), room('vault', 'The Shieldwall Vault', -56, -26, -30, 8, 11, 8), pass('jarlstair', 'The Jarl\'s Stair', -4, 4, -58, -40, 6, 'z', 8, 14), room('jarlhall', 'The Frozen Mead Hall', -24, 24, -108, -58, 8, 16),
];
const frostbarrow = {
  id: 'frostbarrow', n: 'The Frostbarrow', min: 30, max: 45, kind: 'barrow', road: 'The Whitepath', d: 'Seven jarls were buried here with their households. Six of them are still asleep.',
  paths: [{ w: 6, pts: [[0, 166, 0], [8, 142, 2], [16, 120, 5], [2, 102, 8], [-12, 84, 11], [-4, 62, 13], [0, 38, 14]] }, { w: 4.8, pts: [[16, 120, 5], [38, 108, 6], [50, 84, 8], [48, 60, 9], [46, 38, 9]] }, { w: 4.8, pts: [[-12, 84, 11], [-34, 90, 11], [-40, 94, 11]] }],
  clearings: [{ x: 0, z: 160, r: 10, y: 0 }, { x: 2, z: 102, r: 13, y: 8 }, { x: -41, z: 94, r: 10, y: 11 }], areas: [['Hunter\'s Rest', 2, 102, 14], ['The Cairn Ring', -40, 94, 14], ['Wolfrun', 48, 76, 34]],
  edge: 13, back: 27, rough: 15, floors: barrowFloors,
  doors: { gate: { x0: -4, x1: 4, z0: 30.4, z1: 31.6 }, seal: { x0: -4, x1: 4, z0: -47.6, z1: -46.4 } },
  gate: { door: 'gate', at: [0, 33], switches: [{ x: -44, z: 97, label: 'Light the cairn beacon' }, { x: 7.5, z: 107, label: 'Light the hunter\'s beacon' }], use: 'Push through the thaw', try: 'Try the door', shut: 'A hand\'s breadth of ice seals the stone. Two cold beacons stand on the hill.', where: 'Light both beacons: Hunter\'s Rest and the Cairn Ring to the west', open: 'Both beacons burn. The ice cracks and slides off the door.', winch: [2.5, 27] },
  alt: { journal: [-2, 109], title: 'A trapper\'s last page', text: ['Lost four dogs to the white one. She dens under the barrow, not in it, and she comes out by the blue cave.', 'Down the Wolfrun, east side, past the frozen fall. A man could walk in the same way she walks out. I would not call him a clever man.', 'If you light the beacons, you wake the door. If you wake the door, you wake him.'], hint: 'Or: the Blue Cave, down the Wolfrun on the east side' },
  seal: { door: 'seal', at: [0, -43], needs: ['whitemaw', 'ulfgar'], text: 'Carved in the stone: "Not while the hound runs. Not while the shield stands."', open: 'The hound is dead and the shield is broken. The stair is open.' }, final: 'hrimgar',
  shrines: ['Whitepath', 'Hunter\'s Rest', 'Quiet Kings', 'Wolf Den'],
  packs: packs([5, 136, ['rimewolf', 'rimewolf']], [14, 121, ['rimewolf', 'raider']], [-2, 98, ['raider', 'raider', 'seer']], [-28, 88, ['raider', 'seer']], [-41, 92, ['raider', 'raider', 'rimewolf']], [-10, 76, ['raider', 'icebound', 'seer'], [-5, 64]], [34, 110, ['rimewolf', 'rimewolf']], [50, 80, ['rimewolf', 'rimewolf', 'rimewolf']], [47, 52, ['icebound', 'rimewolf']],
    [0, 4, ['draugr', 'draugr']], [0, -11, ['draugr', 'seer', 'draugr'], [0, -4]], [0, -30, ['thane', 'seer']], [36, -11, ['rimewolf', 'rimewolf', 'draugr']], [47, -16, 'whitemaw'], [-34, -11, ['draugr', 'draugr', 'seer']], [-46, -18, 'ulfgar'], [0, -64, ['thane', 'seer', 'draugr']], [0, -90, 'hrimgar']),
  props: [at('campfire', 3.5, 163, { r: 0.8 }), at('tent', 7, 160, { rot: -1, r: 2 }), at('shrine', -6, 154, { r: 0.8 }), at('signpost', 3, 149, { r: 0.3 }), at('megalith', 20.5, 126, { r: 1 }), at('shrine', 10, 98, { r: 0.8 }), at('beacon', 7.5, 107, { r: 0.8 }), at('beacon', -44, 97, { r: 0.8 }), at('journal', -2, 109), at('tent', -5, 107, { rot: 2.2, r: 2 }), ...[0, 1, 2, 3, 4, 5, 6].map(i => at('megalith', -41 + Math.sin(i * 0.9 + 0.5) * 8.6, 94 + Math.cos(i * 0.9 + 0.5) * 8.6, { r: 0.9, rot: i * 0.9 })).filter(p => Math.hypot(p.x + 32, p.z - 90) > 5), at('icespike', 54, 74, { r: 0.8 }), at('icespike', 43.6, 66, { r: 0.8 }), at('bones', 50.5, 62, { r: 1 }), at('megalith', -6, 44, { r: 1 }), at('megalith', 6, 44, { r: 1 }),
    at('shrine', -10.5, 11, { r: 0.8 }), at('shrine', 32, 5, { r: 0.8 }), ...dress(barrowFloors, 'kings', ['sarcophagus', 'brazier', 'statue', 'urn'], { every: 7, pillars: 'pillar', px: 0.33 }), ...dress(barrowFloors, 'den', ['bones', 'icespike', 'icespike', 'boulder']), ...dress(barrowFloors, 'vault', ['rack2', 'sarcophagus', 'urn', 'icespike'], { every: 6 }), ...dress(barrowFloors, 'jarlhall', ['icespike', 'brazier', 'statue', 'megalith'], { every: 7, pillars: 'pillar', px: 0.36 }), at('table', -7, -84, { hw: 1, hd: 4 }), at('table', 7, -84, { hw: 1, hd: 4 }), at('throne', 0, -104, { hw: 1.8, hd: 1.4 })],
  theme: { wall: [112, 122, 134], floor: [120, 130, 142], wallKind: 'block', grass: 0xdfe8f0, dry: 0xc8d6e4, dirt: 0xa9b4c0, rock: 0x6c7684, sky: [0xf0c8c0, 0x8fb0d4, 0x35588c], sun: 0xffe0cc, sunK: 2.7, sunDir: [-0.7, 0.5, 0.5], fog: 0xb4c4d8, hemi: 0xc0d4f0, inner: [0x18283c, 0xb8d4f4, 2.3], trees: [0.85, 0.15, 0], pine: 0x9fb4b4, oak: 0x8a8a8a, flame: 3, weather: 'snow', art: '#a8c8e8', noTufts: true },
};

const spireFloors = [
  pass('threshold', 'The Threshold', -4, 4, 22, 37, 7, 'z', 9), room('atrium', 'The Atrium', -18, 18, -14, 22, 9, 14), pass('libraryway', 'The Unread Library', -28, -18, 0, 6, 5, 'x', 6, 9), room('library', 'The Unread Library', -58, -28, -20, 22, 6, 9), pass('servants', 'The Servants\' Stair', -49, -43, 22, 37, 4.4, 'z', 6),
  pass('orreryway', 'The Orrery', 18, 28, 0, 6, 5, 'x', 9, 12), room('orrery', 'The Orrery', 28, 58, -18, 22, 12, 13), pass('starstair', 'The Star Stair', -4, 4, -30, -14, 6, 'z', 13, 9), room('gallery', 'Nyx\'s Gallery', -15, 15, -60, -30, 13, 11), pass('laststair', 'The Last Stair', -4, 4, -74, -60, 6, 'z', 17, 13), room('starwell', 'The Starwell', -25, 25, -126, -74, 17, 18),
];
const spire = {
  id: 'spire', n: 'The Umbral Spire', min: 30, max: 45, kind: 'spire', road: 'The Shattered Way', d: 'The astronomers called down a star. It is still landing.',
  paths: [{ w: 6, pts: [[0, 166, 4], [-10, 144, 4], [6, 124, 5], [16, 104, 6], [0, 86, 7], [-8, 66, 8], [0, 38, 9]] }, { w: 4.6, pts: [[16, 104, 6], [28, 106, 6], [38, 104, 6]] }, { w: 4.6, pts: [[0, 86, 7], [-26, 80, 6.6], [-44, 62, 6.2], [-46, 38, 6]] }],
  clearings: [{ x: 0, z: 160, r: 10, y: 4 }, { x: 0, z: 86, r: 11, y: 7 }, { x: 39, z: 104, r: 12, y: 6 }], areas: [['The Watching Rock', 39, 104, 15], ['Astronomers\' Rest', 0, 86, 13], ['The Falling Garden', -42, 62, 26]],
  edge: -34, back: 8.9, floors: spireFloors, void: true,
  doors: { gate: { x0: -4, x1: 4, z0: 30.4, z1: 31.6 }, seal: { x0: -4, x1: 4, z0: -22.6, z1: -21.4 } },
  gate: { door: 'gate', at: [0, 33], key: 'argus', keyName: 'Warden\'s sigil', use: 'Raise the Warden\'s sigil', try: 'Try the door', shut: 'The door is watching you. It is waiting to be shown something.', where: 'The Warden Eye carries the sigil: the Watching Rock, east of the road', open: 'The door blinks, and opens.', winch: [2.5, 27] },
  alt: { journal: [-5.5, 91], title: 'An astronomer\'s star chart', text: ['Observation 1: the star is brighter. Observation 2: the star is larger. Observation 3: the star has seen us.', 'The Warden no longer knows its masters. Staff are to use the servants\' stair. West through the falling garden. Keep to the stones that are still attached.', 'Observation 9: it is not a star.'], hint: 'Or: the servants\' stair, west through the Falling Garden' },
  seal: { door: 'seal', at: [0, -18], needs: ['velm', 'orreryx'], text: 'Two locks: one of ink, one of brass.', open: 'Ink and brass run out of the lock. The star stair is open.' }, final: 'azharoth',
  shrines: ['Shattered Way', 'Astronomers\' Rest', 'Atrium', 'Library'],
  packs: packs([-6, 138, ['voidling', 'voidling']], [4, 122, ['acolyte2', 'voidling']], [15, 108, ['acolyte2', 'watcher']], [28, 105, ['watcher', 'voidling', 'voidling']], [41, 104, 'argus'], [-3, 82, ['acolyte2', 'acolyte2', 'watcher']], [-5, 58, ['construct', 'acolyte2'], [-2, 46]], [-24, 80, ['voidling', 'voidling']], [-45, 54, ['voidling', 'watcher', 'voidling']],
    [0, 12, ['construct', 'acolyte2']], [-7, 0, ['acolyte2', 'watcher', 'voidling'], [8, 0]], [-35, 3, ['acolyte2', 'watcher']], [-47, -8, 'velm'], [35, 3, ['construct', 'watcher']], [44, -6, 'orreryx'], [0, -36, ['construct', 'acolyte2', 'watcher']], [0, -50, 'nyx'], [0, -82, ['starspawn', 'starspawn', 'acolyte2']], [0, -106, 'azharoth']),
  props: [at('campfire', 3.5, 163, { r: 0.8 }), at('tent', 6, 159, { rot: -1.2, r: 2 }), at('shrine', -6, 156, { r: 0.8 }), at('signpost', -3, 150, { r: 0.3 }), at('voidshard', -14.6, 143, { r: 0.9 }), at('voidshard', 10.8, 127, { r: 0.9 }), at('shrine', 7, 80, { r: 0.8 }), at('journal', -5.5, 91), at('lectern', 5, 93, { r: 0.6 }), at('statue', -8, 81, { r: 1.2 }), at('voidshard', 46, 110, { r: 0.9 }), at('voidshard', 45, 97, { r: 0.9 }), at('voidshard', -38, 70.5, { r: 0.8 }), at('statue', -5.8, 46, { r: 1 }), at('statue', 5.8, 46, { r: 1 }),
    at('shrine', 14, 18.5, { r: 0.8 }), at('shrine', -32, 18.5, { r: 0.8 }), ...dress(spireFloors, 'atrium', ['statue', 'lectern', 'candles'], { every: 7, pillars: 'pillar', px: 0.34 }), ...dress(spireFloors, 'library', ['bookshelf', 'bookshelf', 'bookshelf', 'lectern'], { every: 4.4 }), ...dress(spireFloors, 'orrery', ['lectern', 'crystal', 'machine'], { every: 7 }), at('orrery', 44, 8, { r: 1.6 }), ...dress(spireFloors, 'gallery', ['statue', 'candles', 'voidshard'], { every: 6 }), ...dress(spireFloors, 'starwell', ['voidshard', 'crystal', 'statue'], { every: 7, pillars: 'pillar', px: 0.38 })],
  theme: { wall: [98, 92, 124], floor: [92, 90, 120], wallKind: 'block', grass: 0x4a4870, dry: 0x5e5684, dirt: 0x7a7098, rock: 0x3c3658, sky: [0x8a58b0, 0x3a2a6c, 0x0c0a24], sun: 0xc8b0ff, sunK: 2.6, sunDir: [-0.5, 0.7, 0.5], fog: 0x4c3a78, hemi: 0xa8a0e0, inner: [0x1e1638, 0xc0b4f0, 2.4], trees: [0, 0.4, 0.6], pine: 0x4a4478, oak: 0x8a5ab0, treeN: 0.3, flame: 2, weather: 'stars', art: '#9a78d8' },
};

export const MAPS = { thornwick, abbey, hollowmoor, emberdeep, frostbarrow, spire };
export const BRACKETS = [[1, 15], [15, 30], [30, 45]];
