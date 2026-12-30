// The dungeons. Layout, population and quest hooks are data; scene.js builds what they describe.
// Every map shares one convention: the road starts south (z near 160) and climbs north to an
// entrance near z = 37. North of that, the ground is whatever `floors` says it is.
//   paths / clearings   where you can walk outdoors, as [x, z, height]
//   gate    the front door: `key` (a boss carries it) or `switches` (use them all)
//   alt     the hidden second way in, and the note that gives it away
//   seal    the inner door, opened by killing every boss in `needs`
//   packs   `way` marks packs that only one of the two routes meets
import { lerp, noise, smooth } from './world.js';

const room = (id, zone, x0, x1, z0, z1, y, h, o = {}) => ({ id, zone, x0, x1, z0, z1, y, h, ...o });
const pass = (id, zone, x0, x1, z0, z1, h, ax, y0, y1 = y0) => (y0 === y1 ? { id, zone, x0, x1, z0, z1, y: y0, h, pass: ax } : { id, zone, x0, x1, z0, z1, h, ramp: ax, y0, y1, pass: ax });
const at = (type, x, z, o = {}) => ({ type, x, z, ...o });

// ============================================================ Hollowmoor Keep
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
  id: 'hollowmoor', n: 'Hollowmoor Keep', min: 1, max: 15, road: 'Hollowmoor Road', art: ['skull', 'blood'],
  d: 'The garrison swore to serve their king for ever. He held them to it. Climb the forest road to the landward gate.',
  intro: 'Follow the road north to the castle. Watch for wolves.', goal: 'Find a way into Hollowmoor Keep',
  win: { title: 'The Hollow King is dead', text: 'The bells of Hollowmoor ring once, with nobody pulling the ropes. Far off, on the seaward side of the castle, a single window is still lit.' },
  mouths: ['keepdoor', 'drain1'], inside: ['courtyard', 'hall', 'crypt'], sideZones: ['cistern', 'drain1'],
  /** Solid castle mass between rooms, as the camera sees it. */
  clear(x, y, z) { if (z < 24.2 && z > -31.2 && Math.abs(x) < 33.4) return y > 25.5 && z > -28; return !(z < 37 && z > 24 && x < -38 && x > -60); },
  cut: (x, z) => (x > -53.5 && x < -44.5 && z < 36 && z > -36) || (x > -33 && x < 33 && z < 23 && z > -31) || (x > -62 && x < -40 && z < 10 && z > -14),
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
  seal: { door: 'throne', at: [0, -76], goal: 'Break the throne room seals', needs: { brannoc: 'the Lower Ward', ysolde: 'the Chapel of Tears' }, text: 'The door is bound by grief and by fang.', open: 'Both seals are broken. The way to the throne stands open.' }, final: 'malreth', finalGoal: 'Slay Lord Malreth on his throne', optional: 'gristle', optionalText: 'Optional: the thing in the cistern',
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
    { at: [29, 90], mobs: ['deserter', 'poacher', 'poacher'], way: 'gate' }, { boss: 'rusk', at: [43, 84], way: 'gate' },
    { at: [15, 76], mobs: ['wolf', 'wolf', 'deserter'], patrol: [8, 66] },
    { at: [-20, 64], mobs: ['spider', 'spider', 'spider'], way: 'alt' }, { at: [-38, 56.5], mobs: ['spider', 'spider'], way: 'alt' },
    { at: [-49, 20], mobs: ['ghoul', 'slime', 'ghoul'], way: 'alt' }, { boss: 'gristle', at: [-51, -3], way: 'alt' }, { at: [-49, -25], mobs: ['ghoul', 'ghoul', 'slime'], way: 'alt' },
    { at: [0, 30], mobs: ['guard', 'guard'], way: 'gate' },
    { at: [-14, 9], mobs: ['guard', 'archer', 'guard'] }, { at: [-18, -14], mobs: ['guard', 'archer', 'archer'], patrol: [-3, -12] },
    { boss: 'brannoc', at: [18, -9] },
    { at: [0, -38], mobs: ['footman', 'footman', 'acolyte'] }, { at: [0, -53], mobs: ['footman', 'acolyte', 'knight'], patrol: [0, -47] }, { at: [0, -68], mobs: ['knight', 'acolyte', 'archer'] },
    { at: [29, -53], mobs: ['mourner', 'mourner', 'acolyte'] }, { boss: 'ysolde', at: [43.5, -53] },
    { at: [-32, -53], mobs: ['skeleton', 'skeleton', 'bonemage'] }, { at: [-49, -45], mobs: ['skeleton', 'skeleton', 'bonemage'] }, { at: [-49, -64], mobs: ['skeleton', 'bonemage', 'skeleton'] },
    { at: [0, -96], mobs: ['knight', 'acolyte', 'knight'] }, { boss: 'malreth', at: [0, -119] },
  ],
  props: hollowProps,
  vista: [[-2, 21, 74], [-10, 24, 0]],
  theme: { stone: {}, grass: 0x4f5e33, dry: 0x7a6f40, dirt: 0x806648, rock: 0x686058, sky: [[0.80, 0.47, 0.33], [0.36, 0.36, 0.50], [0.10, 0.15, 0.28]], glow: [1, 0.5, 0.18], cloud: [[0.30, 0.25, 0.33], [1, 0.62, 0.42]], sunAt: [-0.8, 0.16, -0.34], sun: 0xffb27a, sunK: 3.4, sunFrom: [-62, 46, 34], fog: 0x9a7568, fogFar: 210, hemi: 0xa8b4d8, ground: 0x6e5c48, trees: [0.68, 0.18, 1], treeN: 520, leaf: 0x8a5a26,
    inner: [0x2e2118, 0xe4c8a8, 2.3], rooms: { crypt: [0x18261f, 0xa8c4b0, 2.1], cistern: [0x1c2a1a, 0xacc89a, 2], drain1: [0x18231c, 0xa4b8a4, 1.8], drain2: [0x18231c, 0xa4b8a4, 1.8], weststair: [0x221f18, 0xc4b8a0, 2], chapel: [0x1e2c40, 0xb4c8ec, 2.4], eastpass: [0x222a34, 0xb8c0d4, 2.1], antechamber: [0x25182a, 0xc8b0d4, 2.1], throne: [0x26182c, 0xc8b0dc, 2.4] } },
};

// ============================================================ The Queen's Reach
const reachFloors = [
  pass('seagate', 'The Sea Gate', -4, 4, 24, 37, 6.4, 'z', 12),
  room('armoury', 'The Queen\'s Armoury', -14, 14, -6, 24, 12, 10),
  pass('cellstair', 'The Cells', -26, -14, 6, 12, 4.6, 'x', 7, 12), room('cells', 'The Cells', -56, -26, -10, 24, 7, 6.5),
  pass('cave', 'Smugglers\' Cave', -47, -41, 24, 37, 4.4, 'z', 7, 3),
  pass('servery', 'The Kitchens', 14, 26, 6, 12, 4.8, 'x', 12), room('kitchen', 'The Kitchens', 26, 54, -10, 26, 12, 8.5),
  pass('gardendoor', 'The Moon Garden', -3, 3, -10, -6, 5.6, 'z', 12), room('garden', 'The Moon Garden', -20, 20, -44, -10, 12, 0, { open: true }),
  pass('queenstair', 'The Queen\'s Stair', -4, 4, -70, -44, 6, 'z', 20, 12), room('crown', 'The Tower Crown', -20, 20, -116, -70, 20, 0, { open: true }),
];
const cellBars = [[-51, 9], [-51, -5], [-31, 19], [-31, -5]].map(([x, z], i) => at('cell', x, z, { hw: 3, hd: 2.6, tall: true, open: i % 2 }));
const reach = {
  id: 'reach', n: 'The Queen\'s Reach', min: 1, max: 15, road: 'The Saltstair', art: ['moon', 'frost'],
  d: 'The seaward half of the same castle. The king is only half of Hollowmoor, and his queen has never left her tower. Climb the cliffs from the cove.',
  intro: 'Climb the cliff road to the Sea Gate. The wreckers are not friendly.', goal: 'Find a way into the Queen\'s Reach',
  win: { title: 'The Pale Queen is dead', text: 'The last lit window in Hollowmoor goes dark. Below, for the first time in years, the tide turns.' },
  paths: [{ w: 6.2, pts: [[0, 166, 2], [5, 140, 3], [-4, 120, 5], [6, 100, 7], [-6, 80, 9.4], [4, 58, 11.4], [0, 38, 12]] }, { w: 5, pts: [[6, 100, 7], [26, 105, 5.6], [42, 101, 5]] }, { w: 4.6, pts: [[-4, 120, 5], [-28, 110, 4.6], [-42, 86, 3], [-45, 60, 2.4], [-44, 38, 3]] }],
  clearings: [{ x: 0, z: 160, r: 11, y: 2 }, { x: 42, z: 100, r: 13, y: 5 }, { x: -7, z: 81, r: 10, y: 9.4 }], areas: [['Wreckers\' Point', 42, 100, 15], ['The Upper Beacon', -8, 81, 12], ['Smugglers\' Strand', -40, 80, 30], ['Mourning Cove', 0, 160, 14]],
  terrain(x, z, c) {
    const sea = smooth(-4, 26, x + (z - 100) * 0.08), out = smooth(0, 11, c.d), bump = (noise(x * 0.35, z * 0.35) - 0.5) * 0.35;
    let h = c.y + bump + out * lerp(3 + noise(x * 0.07, z * 0.07) * 9, -(c.y + 7), sea);
    h = lerp(h, -7, smooth(172, 186, z)); h = lerp(h, -7, smooth(-50, -68, x) * smooth(40, 60, z));
    const top = 1 - smooth(29, 37, z); h = lerp(h, 11.8, top);
    return lerp(h, -9, Math.max(smooth(58, 70, Math.abs(x)) * top, smooth(-112, -128, z), smooth(24, 34, Math.abs(x)) * smooth(-40, -56, z)));
  },
  sea: { y: -1.2, c: 0x2c5a6c }, floors: reachFloors,
  doors: { gate: { x0: -4, x1: 4, z0: 29.4, z1: 30.6 }, seal: { x0: -3, x1: 3, z0: -8.6, z1: -7.4 } },
  gate: { door: 'gate', at: [0, 33], switches: [{ x: 46, z: 104, label: 'Light the lower beacon' }, { x: -11, z: 85, label: 'Light the upper beacon' }], use: 'Hail the Sea Gate', try: 'Try the Sea Gate', shut: 'Barred from inside. Words are cut above the arch: "When both beacons burn, open to the Queen\'s ships."', where: 'Light both beacons: one above the road, one out on Wreckers\' Point', open: 'Both beacons burn. Somewhere inside, a dead hand lifts the bar.', winch: [2.6, 26] },
  alt: { journal: [-1.5, 112], title: 'A wrecker\'s tally', text: ['Two casks lamp oil, one of brandy. Sallow says the beacons stay dark until he says otherwise. No light, no ships. More wrecks.', 'The gaoler still takes brandy at the cave door, though I do not think he drinks it now. Go down the west path by the strand and keep under the cliff. It comes up in the cells.', 'I counted the prisoners. There are more than there were.'], hint: 'Or: the cave below the cells, along the strand to the west' },
  seal: { door: 'seal', at: [0, -5], goal: 'Open the way to the Moon Garden', needs: { muldrec: 'the Cells', rend: 'the Kitchens' }, text: 'Two locks, for the two servants who hold the queen\'s keys.', open: 'The queen\'s keys turn on their own. The garden door is open.' },
  final: 'isaude', finalGoal: 'Slay Queen Isaude on the Tower Crown', optional: 'sallow', optionalText: 'Optional: Wreckmaster Sallow, on Wreckers\' Point',
  shrines: ['Mourning Cove', 'Upper Beacon', 'Sea Gate', 'Armoury', 'Moon Garden'],
  mouths: ['seagate', 'cave', 'gardendoor', 'queenstair'], inside: ['armoury', 'cells', 'kitchen'], sideZones: [],
  clear(x, y, z) {
    if (z > 37.6) return true; if (z < -44 && Math.abs(x) < 24) return z < -68.4 ? y > 21.6 : y > 27;
    if (z < -8 && z >= -46 && Math.abs(x) < 23) return y > 20.4; return y > 25;
  },
  cut: (x, z) => (x > -50 && x < -38 && z < 36 && z > 20) || (x > -15 && x < 15 && z < 36 && z > -8) || (Math.abs(x) < 21 && z < -8 && z > -117) || (x > -57.5 && x < -13 && z < 25 && z > -11.5) || (x > 13 && x < 55.5 && z < 27 && z > -11.5),
  packs: [
    { at: [4, 139], mobs: ['crab', 'crab'] }, { at: [-3, 124], mobs: ['wrecker', 'lampman'], patrol: [3, 133] }, { at: [7, 102], mobs: ['wrecker', 'wrecker', 'lampman'] },
    { at: [28, 104], mobs: ['wrecker', 'crab', 'lampman'], way: 'gate' }, { boss: 'sallow', at: [43, 99], way: 'gate' }, { at: [-8, 79], mobs: ['drownedman', 'drownedman', 'lampman'], way: 'gate' },
    { at: [3, 58], mobs: ['warden', 'halberdier'], patrol: [0, 49], way: 'gate' }, { at: [-27, 110], mobs: ['crab', 'crab', 'crab'], way: 'alt' }, { at: [-44, 66], mobs: ['drownedman', 'drownedman', 'drownedman'], way: 'alt' },
    { at: [-44, 15], mobs: ['prisoner', 'prisoner', 'prisoner'], way: 'alt' }, { at: [-5, 13], mobs: ['warden', 'halberdier'] }, { at: [5, 1], mobs: ['warden', 'handmaid', 'halberdier'] },
    { at: [-34, 8], mobs: ['turnkey', 'prisoner', 'prisoner'] }, { boss: 'muldrec', at: [-43, -5] },
    { at: [33, 8], mobs: ['scullion', 'scullion', 'rat'] }, { at: [46, 19], mobs: ['scullion', 'handmaid', 'rat'] }, { boss: 'rend', at: [45, -3] },
    { at: [-11, -19], mobs: ['handmaid', 'handmaid', 'warden'] }, { at: [12, -19], mobs: ['halberdier', 'handmaid', 'warden'] }, { boss: 'corvane', at: [0, -39] },
    { at: [0, -57], mobs: ['gargoyle', 'gargoyle'] }, { at: [0, -77], mobs: ['warden', 'handmaid', 'gargoyle'] }, { boss: 'isaude', at: [0, -100] },
  ],
  props: [
    at('campfire', 3.5, 163, { r: 0.8 }), at('boat', -7.5, 161, { rot: 0.5, r: 2 }), at('boat', 8.5, 166, { rot: -0.9, r: 1.8 }), at('tent', 8, 156, { rot: -1.1, r: 2 }), at('shrine', -5, 153, { r: 0.8 }), at('signpost', 1, 146, { r: 0.3 }), at('barrel', -4.2, 164.5, { r: 0.6 }),
    at('lantern', 10.5, 138, { r: 0.25 }), at('gibbet', -9.5, 126, { r: 0.4 }), at('journal', -1.5, 112), at('crates', -0.2, 104, { r: 1.2 }), at('lantern', 12, 96, { r: 0.25 }),
    at('beacon', 46, 104, { r: 1.1, sw: 0 }), at('beacon', -11, 85, { r: 1.1, sw: 1 }), at('tent', 50, 95, { rot: -1.6, r: 2.2 }), at('boat', 38, 109, { rot: 1.3, r: 2 }), at('crates', 36, 94, { r: 1.2 }), at('campfire', 45, 93, { r: 0.8 }), at('bones', 50.5, 101, { r: 0.8 }),
    at('shrine', -13, 77, { r: 0.8 }), at('statue', -1.5, 75.5, { r: 1.2, weep: true }), at('lantern', 8, 62, { r: 0.25 }), at('shrine', 4.8, 44, { r: 0.8 }), at('lantern', -5.2, 47, { r: 0.25 }), at('boat', -47, 74, { rot: 0.2, r: 1.8 }), at('bones', -41.5, 55, { r: 0.8 }), at('barrel', -47, 45, { r: 0.6 }), at('lantern', -40.6, 47, { r: 0.25 }), at('boulder', -24, 113.5, { r: 1.2 }),
    // armoury
    ...[-1, 8, 17].flatMap(z => [-8.5, 8.5].map(x => at('pillar', x, z, { r: 1.1, tall: true, h: 10 }))), at('rack', -12.8, 1, { rot: Math.PI / 2, hw: 0.5, hd: 1.6 }), at('rack', 12.8, 1, { rot: Math.PI / 2, hw: 0.5, hd: 1.6 }), at('rack', -12.8, 18, { rot: Math.PI / 2, hw: 0.5, hd: 1.6 }), at('dummy', 11.8, 15, { r: 0.5 }), at('dummy', 11.8, 20, { r: 0.5 }), at('shrine', -11.5, 22, { r: 0.8 }), at('winch', 2.9, 26, { r: 0.6 }), at('crates', 11, -4, { r: 1.2 }),
    // cells
    ...cellBars, at('bones', -53.5, 21.5, { r: 1.1 }), at('table', -38, 19.5, { hw: 1, hd: 2 }), at('barrel', -28, -8, { r: 0.6 }), at('barrel', -27.4, 1.5, { r: 0.6 }), at('gibbet', -45, -8.2, { r: 0.4 }), at('gibbet', -37.5, -8.2, { r: 0.4 }), at('column', -40, 6, { r: 0.8, tall: true }), at('column', -40, 12.5, { r: 0.8, tall: true }),
    // kitchens
    at('hearth', 53.1, -1, { rot: -Math.PI / 2, hw: 0.9, hd: 2.2, side: -1 }), at('hearth', 53.1, 16, { rot: -Math.PI / 2, hw: 0.9, hd: 2.2, side: -1 }), at('table', 37, 19, { hw: 1, hd: 3.4 }), at('table', 35, -3, { hw: 1, hd: 3.4 }), at('cauldron', 49, -7, { r: 1 }), at('cauldron', 49.5, 9, { r: 1 }), at('barrel', 28, 24, { r: 0.6 }), at('barrel', 29.4, 24.4, { r: 0.6 }), at('barrel', 28, -8, { r: 0.6 }), at('crates', 51.5, 23.8, { r: 1.2 }), at('crates', 29, 1, { r: 1.2 }), at('hay', 33, 24, { r: 1.4 }),
    // moon garden
    at('fountain', 0, -25, { r: 2.6 }), ...[[-14, -14.5], [14, -14.5], [-14, -30], [14, -39.5], [-13, -40]].map(([x, z]) => at('hedge', x, z, { hw: 4, hd: 0.8 })), at('statue', -17.5, -22, { r: 1.2, weep: true }), at('statue', 17.5, -22, { r: 1.2, weep: true }), at('statue', -7.5, -42, { r: 1.1 }), at('statue', 7.5, -42, { r: 1.1 }), at('shrine', 6, -12.3, { r: 0.8 }), at('lantern', -7, -17, { r: 0.25 }), at('lantern', 7, -31, { r: 0.25 }), at('tree', -17, -36, { r: 0.6 }), at('tree', 17, -31, { r: 0.6 }), at('tree', -17, -17, { r: 0.6 }),
    // tower crown
    ...[[-14, -80], [14, -80], [-14, -108], [14, -108]].map(([x, z]) => at('statue', x, z, { r: 1.2 })), ...[[-17, -94], [17, -94], [-8, -113], [8, -113]].map(([x, z]) => at('lantern', x, z, { r: 0.25 })), at('throne', 0, -112.5, { hw: 1.8, hd: 1.4 }),
  ],
  vista: [[-6, 23, 92], [-17, 24, 0]],
  theme: { stone: { wall: [126, 132, 138], slab: [112, 118, 126], cobble: [106, 110, 114], roof: [58, 72, 88], carpet: ['#24305c', '#b8c0d8'] }, sand: 0xa89c82, grass: 0x5c6c48, dry: 0x7e7c58, dirt: 0x86796a, rock: 0x5e646a, sky: [[0.78, 0.80, 0.76], [0.42, 0.55, 0.66], [0.16, 0.26, 0.42]], glow: [1, 0.86, 0.6], cloud: [[0.34, 0.40, 0.48], [0.98, 0.92, 0.82]], sunAt: [0.8, 0.22, -0.3], sun: 0xffe6c4, sunK: 3.1, sunFrom: [58, 48, 30], fog: 0x9fb0b8, fogFar: 240, hemi: 0xbcd0e4, ground: 0x5c6468, trees: [0.55, 0.9, 1], treeN: 170, leaf: 0x66743c,
    inner: [0x1e242c, 0xc4ccd8, 2.3], rooms: { cells: [0x161f20, 0xa4bcb8, 2], cave: [0x16201f, 0xa4bcb8, 1.9], cellstair: [0x1a2020, 0xb0bcb8, 2], kitchen: [0x32190e, 0xf0c49c, 2.3], servery: [0x2a1e16, 0xe0c4a8, 2.2], queenstair: [0x1a2038, 0xb8c4f0, 2.3] } },
};

export const MAPS = { hollowmoor, reach };
/** The level road. Dungeons below 45 match your level inside their bracket. Later brackets are planned, not built. */
export const BRACKETS = [{ min: 1, max: 15, maps: ['hollowmoor', 'reach'], quality: { common: 1 } }, { min: 15, max: 30, maps: [], quality: { uncommon: 1 } }, { min: 30, max: 45, maps: [], quality: { uncommon: 0.94, rare: 0.06 } }];
export const bracketOf = map => BRACKETS.find(b => b.maps.includes(map.id));
