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
  const pair = (type, x, z, o = {}) => { P(type, -x, z, o); P(type, x, z, o); };
  // Garden Gates: the entry lawn
  P('irongate', 0, 171.2, { hw: 5.5, hd: 0.4 }); P('shrine', -7, 150, { r: 0.8 }); P('signpost', 6.4, 145, { r: 0.3 });
  pair('lantern', 5.2, 166, { r: 0.25 }); pair('lantern', 5.2, 143.2, { r: 0.25 }); pair('statue', 8.5, 163, { r: 1.1, marble: true }); pair('bed', 13.4, 158, { hw: 2.6, hd: 5 }); pair('topiary', 13.4, 167, { r: 0.7, k: 2 }); pair('urn', 6.6, 156, { r: 0.5 });
  P('bed', -13, 146, { hw: 3, hd: 1.6 }); P('bench', -13, 150, { hw: 1.2, hd: 0.5 }); P('barrow', 14.5, 148.6, { r: 1, rot: 0.6 });
  // The Grand Parterre
  P('fountain', 0, 115, { r: 3.9, s: 1.45 });
  for (const z of [105, 125]) { pair('bed', 19.5, z, { hw: 6.4, hd: 1.4 }); pair('topiary', 27.6, z, { r: 0.7, k: 1 }); } pair('bed', 14.4, 109.6, { hw: 1.8, hd: 1 }); pair('bed', 14.4, 120.4, { hw: 1.8, hd: 1 });
  for (const z of [104.6, 125.4]) pair('topiary', 10.4, z, { r: 0.75, k: 0 });
  for (const z of [109, 121]) pair('statue', 26.4, z, { r: 1.1, marble: true }); pair('bench', 21, 121.6, { hw: 1.2, hd: 0.5, rot: Math.PI }); pair('bench', 21, 108.4, { hw: 1.2, hd: 0.5 });
  pair('lantern', 8.6, 111.4, { r: 0.25 }); pair('lantern', 8.6, 118.6, { r: 0.25 }); P('shrine', -7.4, 124.5, { r: 0.8 }); P('journal', -21, 107.4, { r: 0 }); pair('urn', 5.8, 100.8, { r: 0.5 }); pair('urn', 5.8, 129.2, { r: 0.5 });
  // The Rose Terrace
  pair('fountain', 16, 77, { r: 2.7 }); pair('bed', 16, 70, { hw: 4.6, hd: 1.3 }); pair('bed', 16, 84.4, { hw: 4.6, hd: 1.3 }); pair('topiary', 9, 70, { r: 0.75, k: 2 }); pair('topiary', 9, 84.4, { r: 0.75, k: 2 }); pair('statue', 26.4, 85, { r: 1.1, marble: true }); pair('statue', 26.4, 69, { r: 1.1, marble: true });
  pair('lantern', 5.4, 77, { r: 0.25 }); pair('urn', 5.8, 87.2, { r: 0.5 }); pair('urn', 5.8, 66.8, { r: 0.5 });
  // Gatewarden's Lodge
  P('house', 50, 71, { hw: 3.6, hd: 3, tall: true, fine: true }); P('barrow', 40.5, 69, { r: 1, rot: 2 }); P('bed', 42.5, 86, { hw: 4, hd: 1 }); P('lantern', 45.6, 73.2, { r: 0.25 }); P('bench', 51.5, 78, { hw: 0.5, hd: 1.2, rot: -Math.PI / 2 }); P('kennel', 35.5, 69, { hw: 2.6, hd: 1.8 });
  // the sunken walk
  P('signpost', -29, 79.8, { r: 0.3, west: true }); P('barrow', -45, 69.5, { r: 1, rot: 1.2 }); P('lantern', -45.6, 47, { r: 0.25 }); P('crates', -52, 53, { r: 1.2 });
  // forecourt
  P('shrine', -9.5, 51.5, { r: 0.8 }); pair('statue', 7, 48.4, { r: 1.1, marble: true }); pair('lantern', 5.2, 53, { r: 0.25 }); pair('topiary', 11.8, 48.4, { r: 0.75, k: 0 }); P('bench', 9.5, 52.6, { hw: 1.2, hd: 0.5, rot: Math.PI });
  // The Fountain Court
  P('fountain', 0, -2, { r: 3.1, s: 1.15 }); P('kennel', 26.5, -4, { hw: 2.6, hd: 1.8 }); P('kennel', 26.5, -11, { hw: 2.6, hd: 1.8 }); P('kennel', 26.5, -18, { hw: 2.6, hd: 1.8 });
  P('bed', -20, 15.5, { hw: 5, hd: 1.2 }); P('bed', 17, 15.5, { hw: 5, hd: 1.2 }); P('bed', -27, 2, { hw: 1.2, hd: 5 }); P('topiary', -27.5, 15.5, { r: 0.75, k: 1 }); P('topiary', 27.5, 12, { r: 0.75, k: 1 }); P('topiary', -27.5, -25, { r: 0.75, k: 2 }); P('bed', -20, -25.4, { hw: 5, hd: 1.1 });
  P('statue', -9, -21, { r: 1.2, marble: true }); P('statue', 9, -21, { r: 1.2, marble: true }); P('shrine', -8.5, 15.5, { r: 0.8 }); P('winch', 6, 18.6, { r: 0.7 }); pair('urn', 6.4, -24, { r: 0.5 }); P('bench', -25, -8, { hw: 0.5, hd: 1.2, rot: Math.PI / 2 });
  // The Great Hall
  for (const z of [-37, -45, -61, -69]) for (const x of [-9, 9]) P('pillar', x, z, { r: 1.1, tall: true });
  P('table', -4.8, -41, { hw: 1, hd: 4, fine: true }); P('table', 4.8, -41, { hw: 1, hd: 4, fine: true }); P('table', -4.8, -66, { hw: 1, hd: 3.6, fine: true }); P('table', 4.8, -66, { hw: 1, hd: 3.6, fine: true });
  P('shrine', 11.8, -34, { r: 0.8 }); P('hearth', -13.2, -41, { rot: Math.PI / 2, hw: 0.9, hd: 2.2 }); P('hearth', 13.2, -66, { rot: -Math.PI / 2, hw: 0.9, hd: 2.2 });
  P('armchair', -10.8, -43.2, { r: 0.7, rot: -1.9 }); P('armchair', -10.8, -38.8, { r: 0.7, rot: -1.2 }); P('armchair', 10.8, -68.2, { r: 0.7, rot: 1.2 }); P('armchair', 10.8, -63.8, { r: 0.7, rot: 1.9 });
  P('sideboard', -13.2, -66, { hw: 0.6, hd: 1.8, rot: Math.PI / 2 }); P('sideboard', 13.2, -42, { hw: 0.6, hd: 1.8, rot: -Math.PI / 2 }); pair('candelabra', 12.6, -57.6, { r: 0.35 }); pair('plant', 12.8, -48.6, { r: 0.5 }); pair('plant', 5, -74.8, { r: 0.5 }); P('plant', -12.6, -32.6, { r: 0.5 });
  for (const z of [-41, -53, -66]) P('chandelier', 0, z, { h: 7.2 });
  // The Music Room
  for (const x of [27.5, 32, 36.5]) for (const z of [-46, -60]) P('chairs', x, z, { hw: 0.5, hd: 3 });
  P('harpsichord', 46.5, -53, { hw: 1, hd: 1.7 }); P('harp', 45.4, -44, { r: 0.8 }); P('harp', 45.4, -62, { r: 0.8, rot: Math.PI }); P('sofa', 36, -39.4, { hw: 1.7, hd: 0.7 }); P('sofa', 36, -66.6, { hw: 1.7, hd: 0.7, rot: Math.PI });
  for (const z of [-40, -66]) { P('candelabra', 48.4, z, { r: 0.35 }); P('candelabra', 23.6, z, { r: 0.35 }); P('plant', 28, z, { r: 0.5 }); } P('chandelier', 34, -53, { h: 8 });
  // The King's Library
  for (const z of [-40, -47, -59, -66]) for (const x of [-37, -44.6]) P('bookcase', x, z, { hw: 0.6, hd: 2.3, tall: true });
  P('hearth', -55.2, -53, { rot: Math.PI / 2, hw: 0.9, hd: 2.2 }); P('armchair', -52.4, -50.8, { r: 0.7, rot: -1.2 }); P('armchair', -52.4, -55.2, { r: 0.7, rot: -1.9 }); P('desk', -31, -65, { hw: 1.5, hd: 0.8 }); P('desk', -31, -43, { hw: 1.5, hd: 0.8, rot: Math.PI }); P('shrine', -28.6, -37.2, { r: 0.8 });
  P('candelabra', -28, -69.8, { r: 0.35 }); P('candelabra', -53.8, -70, { r: 0.35 }); P('plant', -54.4, -36, { r: 0.5 }); P('chandelier', -40.8, -53, { h: 4.6 }); P('sofa', -40.8, -70.8, { hw: 1.7, hd: 0.7, rot: Math.PI });
  // The Wine Cellar
  for (const z of [-8, 4]) for (const x of [-57, -45]) P('column', x, z, { r: 0.8, tall: true });
  for (const z of [-5.4, -2.6, 0.2]) P('cask', -58.6, z, { hw: 1.1, hd: 1.2, rot: Math.PI / 2 }); P('winerack', -42.7, -2, { hw: 0.5, hd: 3, rot: -Math.PI / 2 }); P('barrel', -55, 6.8, { r: 0.6 }); P('barrel', -56.6, 6.6, { r: 0.6 }); P('crates', -43.8, 6.4, { r: 1 });
  // The throne
  for (const z of [-97, -106, -115, -124]) for (const x of [-12.5, 12.5]) P('pillar', x, z, { r: 1.2, tall: true });
  P('throne', 0, -126.5, { hw: 1.8, hd: 1.4 }); pair('candelabra', 4, -126, { r: 0.35 }); pair('candelabra', 6.5, -91.4, { r: 0.35 }); pair('plant', 16.4, -92, { r: 0.5 }); pair('sofa', 16.9, -110.5, { hw: 0.7, hd: 1.7 }); P('chandelier', 0, -104, { h: 9 }); P('chandelier', 0, -118, { h: 9 });
  for (const p of PROPS) if (p.type === 'sofa' && Math.abs(p.x) > 16.8 && p.z < -90) p.rot = p.x < 0 ? Math.PI / 2 : -Math.PI / 2;
  return PROPS;
})();
/** Garden height: level terraces joined by flights of steps. Knots sit on the 2 m terrain grid. */
const KNOTS = [[142, 0], [130, 4.5], [100, 4.5], [88, 9], [66, 9], [54, 14]];
const terrace = z => { if (z >= 142) return 0; for (let i = 1; i < KNOTS.length; i++) { const [a, ha] = KNOTS[i - 1], [b, hb] = KNOTS[i]; if (z >= b) return ha + (hb - ha) * (a - z) / (a - b); } return 14; };
const hollowmoor = {
  id: 'hollowmoor', rev: 2, n: 'Hollowmoor Keep', min: 1, max: 15, road: 'The King\'s Gardens', art: ['leaf', 'blood'],
  d: 'Every hedge is clipped and every lamp is lit, and nobody in the king\'s service has been allowed to leave in forty years. Walk up through the gardens to his house.',
  intro: 'Follow the garden walk up to the castle. The staff have orders about visitors.', goal: 'Find a way into Hollowmoor Keep',
  win: { title: 'The Hollow King is dead', text: 'Along the carpeted halls the servants put down their trays and look at the open doors. Far off, on the seaward side of the castle, a single window is still lit.' },
  mouths: ['keepdoor', 'drain1'], inside: ['courtyard', 'hall', 'crypt'], sideZones: ['cistern', 'drain1'],
  /** Solid castle mass between rooms, as the camera sees it. */
  clear(x, y, z) { if (z > 170.6) return false; if (z < 24.2 && z > -31.2 && Math.abs(x) < 33.4) return y > 25.5 && z > -28; return !(z < 37 && z > 24 && x < -38 && x > -60); },
  cut: (x, z) => (Math.abs(x) < 4 && [[130, 142], [88, 100], [54, 66]].some(([a, b]) => z > a && z < b)) || (x > -53.5 && x < -44.5 && z < 36 && z > -36) || (x > -33 && x < 33 && z < 23 && z > -31) || (x > -62 && x < -40 && z < 10 && z > -14),
  terrace,
  /** Walkable garden: rectangles [x0, x1, z0, z1]. Clipped hedges grow along every outer edge. */
  lawns: [[-18, 18, 142, 172], [-5, 5, 130, 142], [-30, 30, 100, 130], [-5, 5, 88, 100], [-30, 30, 66, 88], [30, 54, 66, 88], [-5, 5, 54, 66], [-14, 14, 46, 54]],
  /** Gravel walks laid over the lawns. */
  walks: [[-4, 4, 142, 172], [-15.5, 15.5, 151, 153.4], [-4, 4, 100, 130], [-9.5, 9.5, 105.5, 124.5], [-30, 30, 112.6, 117.4], [-4, 4, 66, 88], [-30, 54, 75, 79], [-4, 4, 46, 54], [-12, 12, 49.4, 51.6]],
  paths: [{ w: 4.5, pts: [[-28, 77, 9], [-40, 75, 8.4], [-49, 63, 5.6], [-49, 48, 2.6], [-49, 38, 2]] }],   // the sunken walk to the servants' door
  clearings: [], areas: [['The Garden Gates', -20, 20, 136, 176], ['The Grand Parterre', -32, 32, 94, 136], ['Gatewarden\'s Lodge', 31, 56, 64, 90], ['The Rose Terrace', -31, 31, 60, 94], ['The Forecourt', -16, 16, 44, 60], ['The Sunken Walk', -66, -31, 36, 84]],
  blocked: (x, z) => z < 47 && x > -36,
  terrain(x, z, c) {
    let h = c.y + smooth(2, 26, c.d) * (1 + noise(x * 0.06, z * 0.06) * 6) + (noise(x * 0.35, z * 0.35) - 0.5) * 0.4 * smooth(1, 4, c.d);
    h = lerp(h, lerp(1.6, -1, smooth(-43, -37, x)) + noise(x * 0.2, z * 0.2) * 0.8, smooth(28, 32, z) * (1 - smooth(40, 45, z)) * smooth(-68, -58, x) * (1 - smooth(60, 72, x)));
    const plateau = 1 - smooth(29, 34, z); h = lerp(h, 13.9, plateau);
    const edge = Math.max(smooth(66, 84, Math.abs(x)), smooth(-134, -148, z)); return lerp(h, z < 34 ? -12 : h + 8, z < 34 ? edge * plateau : edge * 0.6);
  },
  floors: [  
    { id: 'bridge', zone: 'The Canal Bridge', open: true, x0: -4, x1: 4, z0: 24, z1: 48, y: 14 },
    { id: 'gate', zone: 'Hollowmoor Gate', open: true, x0: -4, x1: 4, z0: 20, z1: 24, y: 14 },
    { id: 'courtyard', zone: 'The Fountain Court', open: true, x0: -30, x1: 30, z0: -28, z1: 20, y: 14 },
    { id: 'steps', zone: 'The Fountain Court', open: true, x0: -5, x1: 5, z0: -28, z1: -23, ramp: 'z', y0: 15.2, y1: 14 },
    { id: 'keepdoor', zone: 'The Great Hall', h: 5.4, x0: -3, x1: 3, z0: -31, z1: -28, y: 15.2 },
    { id: 'hall', zone: 'The Great Hall', h: 11, x0: -14, x1: 14, z0: -76, z1: -31, y: 15.2 },
    { id: 'eastpass', zone: 'The Music Room', h: 4.6, x0: 14, x1: 22, z0: -56, z1: -50, y: 15.2 },
    { id: 'chapel', zone: 'The Music Room', h: 13, x0: 22, x1: 50, z0: -68, z1: -38, y: 15.2 },
    { id: 'weststair', zone: 'The King\'s Library', h: 4.4, x0: -26, x1: -14, z0: -56, z1: -50, ramp: 'x', y0: 9, y1: 15.2 },
    { id: 'crypt', zone: 'The King\'s Library', h: 6.5, x0: -56, x1: -26, z0: -72, z1: -34, y: 9 },
    { id: 'drain2', zone: 'The Servants\' Passage', h: 4, x0: -52, x1: -46, z0: -34, z1: -12, ramp: 'z', y0: 9, y1: 5 },
    { id: 'cistern', zone: 'The Wine Cellar', h: 8, x0: -60, x1: -42, z0: -12, z1: 8, y: 5 },
    { id: 'drain1', zone: 'The Servants\' Passage', h: 4, x0: -52, x1: -46, z0: 8, z1: 37, ramp: 'z', y0: 5, y1: 2 },
    { id: 'antechamber', zone: 'The King\'s Stair', h: 6, x0: -4, x1: 4, z0: -90, z1: -76, ramp: 'z', y0: 18, y1: 15.2 },
    { id: 'throne', zone: 'Throne of the Hollow King', h: 15, x0: -18, x1: 18, z0: -130, z1: -90, y: 18 },
  ],
  doors: { gate: { x0: -4, x1: 4, z0: 21.4, z1: 22.6 }, throne: { x0: -4, x1: 4, z0: -78.5, z1: -77.5 } },
  gate: { door: 'gate', at: [0, 23], key: 'rusk', keyName: 'Hollowmoor gate key', use: 'Unlock the gate', try: 'Try the gate', shut: 'Locked. There must be a key, or another way in.', where: 'Rusk holds the gate key: his lodge is east of the Rose Terrace', open: 'The key turns. The portcullis grinds open.', winch: [6, 18.6] },
  alt: { journal: [-21, 107.4], title: 'A gardener\'s daybook', text: ['Forty years of roses. Rusk keeps the gate key at his lodge, east of the upper terrace, and he sleeps with it in his fist. Nobody goes out. Nobody has asked to in a long while.', 'The kitchen lads still use the servants\' door. Take the sunken walk from the west side of the Rose Terrace, down to the canal. It comes up through the wine cellar into the library. Mind the cellarer.', 'Tomorrow: clip the east hedge. Again.'], hint: 'Or: the servants\' door, down the sunken walk west of the Rose Terrace' },
  seal: { door: 'throne', at: [0, -76], goal: 'Break the throne room seals', needs: { brannoc: 'the Fountain Court', ysolde: 'the Music Room' }, text: 'Two household seals hold the door: a hound and a harp.', open: 'Both seals are broken. The way to the throne stands open.' }, final: 'malreth', finalGoal: 'Slay Lord Malreth on his throne', optional: 'gristle', optionalText: 'Optional: the cellarer, in the wine cellar',
  shrines: ['Garden Gates', 'Grand Parterre', 'Forecourt', 'Fountain Court', 'Great Hall', 'Library'],
  torches: [  
    [-5.2, 24.6, 4.4], [5.2, 24.6, 4.4], [-29.6, -8, 3.6], [-29.6, 14, 3.6], [29.6, 4, 3.6], [-7, -27.6, 4.4], [7, -27.6, 4.4], [-18, -27.6, 3.6], [18, -27.6, 3.6], [16, 19.6, 3.6], [-16, 19.6, 3.6],
    [-13.6, -36, 3.6], [13.6, -45, 3.6], [-13.6, -61, 3.6], [-13.6, -72, 3.6], [13.6, -72, 3.6], [-7, -75.6, 3.6], [7, -75.6, 3.6], [18, -50.4, 3], [-20, -50.4, 3],
    [22.4, -44, 3.6], [22.4, -62, 3.6], [36, -38.4, 3.6], [36, -67.6, 3.6], [49.6, -46, 3.6], [49.6, -60, 3.6],
    [-26.4, -44, 3], [-26.4, -62, 3], [-40, -34.4, 3], [-40, -71.6, 3], [-55.6, -44, 3], [-55.6, -62, 3],
    [-46.4, 26, 2.4], [-51.6, 14, 2.4], [-42.4, -2, 3], [-59.6, -2, 3], [-46.4, -24, 2.4], [-53.4, 37.6, 3],
    [-3.6, -83, 3], [3.6, -87, 3], [-17.6, -98, 4], [17.6, -98, 4], [-17.6, -112, 4], [17.6, -112, 4], [-8, -129.6, 4], [8, -129.6, 4],
  ],
  packs: [
    // the gardens: working clothes, garden tools and dogs
    { at: [9, 147.5], mobs: ['gardener', 'gardener', 'terrier'] }, { at: [0, 126.5], mobs: ['watchman', 'gardener', 'herbalist'] },
    { at: [-20, 115], mobs: ['gardener', 'groundskeeper', 'herbalist', 'terrier'] }, { at: [20, 115], mobs: ['handler', 'hound', 'hound'] }, { at: [0, 104], mobs: ['watchman', 'watchman', 'rosewright'] },
    { at: [0, 81], mobs: ['watchman', 'herbalist', 'handler', 'hound'], patrol: [0, 71] },
    { at: [30, 77], mobs: ['watchman', 'groundskeeper', 'hound'], way: 'gate' }, { boss: 'rusk', at: [44, 79], way: 'gate' },
    { at: [-26, 77], mobs: ['gardener', 'groundskeeper', 'rosewright'], way: 'alt' }, { at: [-48.5, 60], mobs: ['gardener', 'gardener', 'terrier'], way: 'alt' },
    { at: [0, 33], mobs: ['watchman', 'watchman', 'groundskeeper'], way: 'gate' },
    // below stairs
    { at: [-49, 20], mobs: ['potboy', 'potboy', 'housemaid'], way: 'alt' }, { boss: 'gristle', at: [-51, -2], way: 'alt' }, { at: [-49, -25], mobs: ['cellarman', 'potboy', 'housemaid'], way: 'alt' },
    // the house: loose mail, single gauntlets, and formal robes
    { at: [-14, 9], mobs: ['houseguard', 'watchman', 'archer'] }, { at: [-18, -14], mobs: ['handler', 'hound', 'hound', 'houseguard'], patrol: [-6, -13] }, { boss: 'brannoc', at: [18, -9] },
    { at: [0, -38], mobs: ['footman', 'footman', 'magister'] }, { at: [0, -53], mobs: ['footman', 'sergeant', 'magister', 'archer'], patrol: [0, -47] }, { at: [0, -69], mobs: ['duellist', 'sergeant', 'chaplain'] },
    { at: [29.5, -53], mobs: ['courtier', 'courtier', 'duellist'] }, { boss: 'ysolde', at: [42.5, -53] },
    { at: [-32, -53], mobs: ['footman', 'librarian', 'librarian'] }, { at: [-49.5, -44], mobs: ['houseguard', 'librarian', 'archer'] }, { at: [-49.5, -63], mobs: ['duellist', 'librarian', 'chaplain', 'mastiff'] },
    { at: [0, -97], mobs: ['sergeant', 'chaplain', 'magister', 'footman'] }, { boss: 'malreth', at: [0, -119] },
  ],
  props: hollowProps,
  vista: [[-3, 27, 134], [-12, 14, 60]],
  theme: { stone: { wall: [150, 141, 126], cobble: [136, 126, 110], slab: [146, 136, 122], roof: [70, 74, 92] }, paint: { paper: true }, grass: 0x5c8238, dry: 0x739043, dirt: 0xa08a64, rock: 0x767060, sky: [[0.90, 0.72, 0.54], [0.50, 0.62, 0.78], [0.22, 0.38, 0.62]], glow: [1, 0.55, 0.2], cloud: [[0.66, 0.62, 0.66], [1, 0.86, 0.68]], stars: 0, sunAt: [-0.8, 0.3, -0.34], sun: 0xffd2a0, sunK: 3.1, sunFrom: [-52, 56, 34], fog: 0xc4b298, fogFar: 240, hemi: 0xbccae6, ground: 0x6e6a48, trees: [0.24, 1, 1], treeN: 90, leaf: 0x55803a,
    inner: [0x3a2a1e, 0xf0d8b8, 2.5], rooms: { crypt: [0x2a2a1e, 0xe4dcb8, 2.4], cistern: [0x241c16, 0xd8c0a0, 2.1], drain1: [0x241f1a, 0xd0c0a8, 2], drain2: [0x241f1a, 0xd0c0a8, 2], chapel: [0x28303e, 0xdcdcf0, 2.5], antechamber: [0x301c20, 0xe8c8c0, 2.3], throne: [0x301a22, 0xecc8c4, 2.5] } },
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
