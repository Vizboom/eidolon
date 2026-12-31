// The dungeons. Layout, population and quest hooks are data; scene.js builds what they describe.
// Every map shares one convention: the road starts south (z near 160) and climbs north to an
// entrance near z = 37. North of that, the ground is whatever `floors` says it is.
//   paths / clearings   where you can walk outdoors, as [x, z, height]
//   gate    the front door: `key` (a boss carries it) or `switches` (use them all)
//   alt     the hidden second way in, and the note that gives it away
//   seal    the inner door, opened by killing every boss in `needs`
//   needs   another dungeon that has to be cleared before this one can be chosen
//   fall    what happens after the last boss: the floor gives way, and a new path is found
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
  P('bed', -13, 146, { hw: 3, hd: 1.6 }); P('bench', -13, 150, { hw: 1.2, hd: 0.5 }); P('barrow', 11.5, 143.6, { r: 1, rot: 0.6 }); P('ruingate', 42, 117.4, { hw: 5, hd: 0.8, dark: true }); P('midden', 36.6, 124.4, { r: 1.7 }); P('puddle', 42, 124, { s: 3 }); P('lantern', 46.4, 121.6, { r: 0.25 });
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
  // The Broken Vault, where the floor lands
  P('rubble', 34.6, -114.6, { r: 2.4, s: 1.2 }); P('rubble', 45, -104.4, { r: 1.4, s: 0.7 }); P('bones', 32, -119, { r: 1 }); P('puddle', 45.6, -116, { s: 4 }); P('puddle', 35, -101, { s: 2.6 }); P('midden', 47.6, -101, { r: 1.7 }); P('barrel', 31, -100, { r: 0.6 }); P('lantern', 43.6, -99.4, { r: 0.25 }); P('lantern', 49.4, -106, { r: 0.25 });
  for (const p of PROPS) if (p.type === 'sofa' && Math.abs(p.x) > 16.8 && p.z < -90) p.rot = p.x < 0 ? Math.PI / 2 : -Math.PI / 2;
  return PROPS;
})();
/** Garden height: level terraces joined by flights of steps. Knots sit on the 2 m terrain grid. */
const KNOTS = [[142, 0], [130, 4.5], [100, 4.5], [88, 9], [66, 9], [54, 14]];
const terrace = z => { if (z >= 142) return 0; for (let i = 1; i < KNOTS.length; i++) { const [a, ha] = KNOTS[i - 1], [b, hb] = KNOTS[i]; if (z >= b) return ha + (hb - ha) * (a - z) / (a - b); } return 14; };
/** The way down to the Undercroft: hidden behind a hedge in the gardens until the throne room floor falls in. */
const MIDDEN = [[14, 148, 0], [24, 146, -0.6], [36, 137, -2.4], [42, 126, -3.4], [42, 118, -3.8]];
const hollowmoor = {
  id: 'hollowmoor', rev: 2, n: 'Hollowmoor Keep', min: 1, max: 15, road: 'The King\'s Gardens', art: ['leaf', 'blood'],
  d: 'Every hedge is clipped and every lamp is lit, and nobody in the king\'s service has been allowed to leave in forty years. Walk up through the gardens to his house.',
  intro: 'Follow the garden walk up to the castle. The staff have orders about visitors.', goal: 'Find a way into Hollowmoor Keep',
  win: { title: 'The Hollow King is dead', text: 'In the carpeted halls the servants put down their trays and look at the open doors. But the throne stood on something, and the hedge by the garden gates was hiding a path. It goes down.' },
  fall: { room: 'throne', hole: [-5, 5, -106.5, -96.5], land: [40, -110], door: 'midden', exit: [40, -97.4], out: [41.6, 124], down: [42, 119], to: 'undercroft', grate: [50.4, -110],
    crack: 'The floor is moving.', landed: 'The throne room was built over a hole.', search: 'Look around the throne room', climb: 'Climb the old stair', listen: 'Look through the grating', heard: 'Stairs, going down. Something very large is breathing at the bottom of them. The grating is bolted from the far side.', reveal: 'You push out through the hedge by the garden gates. There was a path here all along.', follow: 'Follow the midden path down to the Undercroft', enter: 'Go down to the Undercroft' },
  neat: true,
  mouths: ['keepdoor', 'drain1'], inside: ['courtyard', 'hall', 'crypt'], sideZones: ['cistern', 'drain1'],
  /** Solid castle mass between rooms, as the camera sees it. */
  clear(x, y, z) { if (z > 170.6) return false; if (z < 24.2 && z > -31.2 && Math.abs(x) < 33.4) return y > 25.5 && z > -28; return !(z < 37 && z > 24 && x < -38 && x > -60); },
  cut: (x, z) => (Math.abs(x) < 4 && [[130, 142], [88, 100], [54, 66]].some(([a, b]) => z > a && z < b)) || (x > -53.5 && x < -44.5 && z < 36 && z > -36) || (x > -33 && x < 33 && z < 23 && z > -31) || (x > -62 && x < -40 && z < 10 && z > -14),
  terrace,
  /** Walkable garden: rectangles [x0, x1, z0, z1]. Clipped hedges grow along every outer edge. */
  lawns: [[-18, 18, 142, 172], [-5, 5, 130, 142], [-30, 30, 100, 130], [-5, 5, 88, 100], [-30, 30, 66, 88], [30, 54, 66, 88], [-5, 5, 54, 66], [-14, 14, 46, 54]],
  /** Gravel walks laid over the lawns. */
  walks: [[-4, 4, 142, 172], [-15.5, 15.5, 151, 153.4], [-4, 4, 100, 130], [-9.5, 9.5, 105.5, 124.5], [-30, 30, 112.6, 117.4], [-4, 4, 66, 88], [-30, 54, 75, 79], [-4, 4, 46, 54], [-12, 12, 49.4, 51.6]],
  paths: [{ w: 4, pts: MIDDEN }, { w: 4.5, pts: [[-28, 77, 9], [-40, 75, 8.4], [-49, 63, 5.6], [-49, 48, 2.6], [-49, 38, 2]] }],   // the sunken walk to the servants' door
  clearings: [], areas: [['The Garden Gates', -20, 20, 136, 176], ['The Grand Parterre', -32, 32, 94, 136], ['Gatewarden\'s Lodge', 31, 56, 64, 90], ['The Rose Terrace', -31, 31, 60, 94], ['The Forecourt', -16, 16, 44, 60], ['The Sunken Walk', -66, -31, 36, 84], ['The Midden Path', 20, 56, 112, 152]],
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
    { id: 'vault', zone: 'The Broken Vault', h: 11, x0: 29, x1: 51, z0: -122, z1: -98, y: 0.5 },
  ],
  doors: { gate: { x0: -4, x1: 4, z0: 21.4, z1: 22.6 }, throne: { x0: -4, x1: 4, z0: -78.5, z1: -77.5 }, midden: { x0: 17, x1: 19.5, z0: 142.5, z1: 153.5 } },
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
    inner: [0x3a2a1e, 0xf0d8b8, 2.5], rooms: { crypt: [0x2a2a1e, 0xe4dcb8, 2.4], vault: [0x12160c, 0xa8ac90, 1.9], cistern: [0x241c16, 0xd8c0a0, 2.1], drain1: [0x241f1a, 0xd0c0a8, 2], drain2: [0x241f1a, 0xd0c0a8, 2], chapel: [0x28303e, 0xdcdcf0, 2.5], antechamber: [0x301c20, 0xe8c8c0, 2.3], throne: [0x301a22, 0xecc8c4, 2.5] } },
};

// ============================================================ The Undercroft
const underProps = (() => {
  const PROPS = [], P = (type, x, z, o = {}) => PROPS.push({ type, x, z, rot: 0, ...o });
  // The entry lawn again, with the hedge broken open and the garden gates shut behind it
  P('irongate', 0, 171.2, { hw: 5.5, hd: 0.4 }); P('irongate', 0, 141.6, { hw: 5.5, hd: 0.4 }); P('shrine', -7, 150, { r: 0.8 }); P('signpost', 6.4, 145, { r: 0.3 });
  for (const s of [-1, 1]) { P('lantern', s * 5.2, 166, { r: 0.25 }); P('lantern', s * 5.2, 143.8, { r: 0.25 }); P('statue', s * 8.5, 163, { r: 1.1, marble: true }); P('bed', s * 13.4, 158, { hw: 2.6, hd: 5 }); P('topiary', s * 13.4, 167, { r: 0.7, k: 2 }); P('urn', s * 6.6, 156, { r: 0.5 }); }
  // The Midden Path
  P('lantern', 20, 151, { r: 0.25 }); P('puddle', 27, 144.4, { s: 2.6 }); P('midden', 31.5, 146.5, { r: 1.7 }); P('ruingate', 42, 118); P('shrine', 38.2, 126, { r: 0.8 }); P('midden', 47.2, 128, { r: 1.7 }); P('bones', 37.8, 131.4, { r: 0.7 });
  P('journal', 41.2, 101); P('gibbet', 49.3, 101, { r: 0.4 }); P('puddle', 45, 96, { s: 3 }); P('midden', 40, 91, { r: 1.7 }); P('barrow', 48, 88, { r: 1, rot: 0.8 }); P('lantern', 48.6, 77, { r: 0.25 }); P('puddle', 37, 65, { s: 2.6 }); P('bones', 26.5, 60.4, { r: 0.8 }); P('gibbet', 40.6, 63, { r: 0.4 });
  // Mudgett's heap, and the lower wheel
  P('valve', 65, 112, { r: 0.8, sw: 0, rot: -1.2 }); P('midden', 60, 117.4, { r: 2.2, s: 1.4 }); P('midden', 65.4, 106, { r: 1.8 }); P('midden', 55, 103, { r: 1.7 }); P('tent', 53, 116, { rot: 2.4, r: 2 }); P('campfire', 56.4, 113, { r: 0.8 }); P('barrow', 66.4, 109, { r: 1, rot: 2 }); P('puddle', 61, 110, { s: 4 });
  P('valve', 18.4, 80, { r: 0.8, sw: 1, rot: 1.57 }); P('bones', 25, 87, { r: 0.9 }); P('gibbet', 19, 85.6, { r: 0.4 }); P('crates', 27.5, 73.6, { r: 1.2 }); P('puddle', 25, 80, { s: 3.4 });
  // The drained canal
  P('shrine', 6.6, 44.6, { r: 0.8 }); P('puddle', 0, 43, { s: 4 }); P('puddle', 10, 50.4, { s: 2.6 }); P('puddle', -14, 49.6, { s: 3 }); P('puddle', -34, 50, { s: 3 }); P('midden', -25, 54, { r: 1.7 }); P('midden', -51, 47, { r: 1.7 }); P('bones', -42.6, 53.2, { r: 0.8 }); P('lantern', 5.2, 40, { r: 0.25 }); P('lantern', -42.6, 41, { r: 0.25 }); P('bones', 14.6, 55.6, { r: 0.7 });
  // The Settling Hall
  for (const z of [-2, 8, 18]) for (const x of [-9, 9]) P('column', x, z, { r: 0.8, tall: true });
  P('winch', 6.4, 21.6, { r: 0.7 }); P('shrine', -13.6, 21.4, { r: 0.8 }); P('midden', 13.4, 20.8, { r: 1.7 }); P('crates', -13.4, -5.4, { r: 1.1 }); P('barrel', 14.6, -6.6, { r: 0.6 }); P('barrel', 13.2, -6.8, { r: 0.6 }); P('bones', -12, 14, { r: 0.8 }); P('puddle', 5, 13, { s: 3 }); P('puddle', -5.4, 2, { s: 3.4 }); P('hooks', -12.6, 1, { h: 6 });
  // The Charnel Stores
  for (const x of [-54, -47, -40, -33]) P('hooks', x, 4, { h: 5.4 }); for (const x of [-52, -42]) P('slab', x, 9.6, { hw: 1.7, hd: 0.9 });
  P('slab', -54.4, -2, { hw: 0.9, hd: 1.7 }); P('barrel', -30, 22, { r: 0.6 }); P('barrel', -31.4, 22.6, { r: 0.6 }); P('bones', -55, 21, { r: 1 }); P('bones', -33, -9.6, { r: 1 }); P('midden', -55.6, -9.4, { r: 1.7 }); P('sarcophagus', -37, 20.4, { hw: 1.8, hd: 1, rot: 1.57 }); P('puddle', -46, 0, { s: 3.4, c: 0x5a1614 }); P('puddle', -38, 12, { s: 2.6, c: 0x5a1614 }); P('column', -36, -4, { r: 0.8, tall: true }); P('column', -56, 14, { r: 0.8, tall: true });
  // The Rendering Vats
  for (const [x, z, c] of [[34, -8.6], [54, 21], [34.4, 21], [54, 8]]) P('vat', x, z, { r: 2.1, c }); P('cauldron', 31, 1, { r: 1 }); P('cauldron', 55, -0.4, { r: 1 }); P('hooks', 44, 20, { h: 7 }); P('barrel', 30, 14.4, { r: 0.6 }); P('barrel', 30, 16, { r: 0.6 }); P('crates', 45, 23.6, { r: 1.1 }); P('puddle', 45, 10, { s: 4 }); P('puddle', 46, -6, { s: 5 }); P('puddle', 38, 14, { s: 2.6 }); P('bones', 40, -11.6, { r: 0.8 });
  // The Warden Cells
  for (const z of [-37, -46, -55]) for (const s of [-1, 1]) P('cell', s * 18, z, { hw: 3, hd: 2.8, tall: true, open: z === -46 });
  P('shrine', -5.4, -32.4, { r: 0.8 }); P('table', 9.4, -33, { hw: 2, hd: 0.8, rot: 0 }); P('rack', -13, -61, { hw: 1.6, hd: 0.5 }); P('rack', 13, -61, { hw: 1.6, hd: 0.5 }); P('hooks', 9, -51, { h: 6.4 }); P('hooks', -9, -51, { h: 6.4 }); P('puddle', 3, -43, { s: 3 }); P('puddle', -7, -56, { s: 2.6, c: 0x5a1614 }); P('bones', 12.4, -42, { r: 0.7 });
  // The Sump, under the throne
  P('rubble', 0, -100.4, { r: 2.6, s: 1.3 }); P('rubble', 7, -97, { r: 1.5, s: 0.7 }); P('rubble', -6.4, -103, { r: 1.5, s: 0.7 }); for (const z of [-88, -124]) for (const x of [-16, 16]) P('column', x, z, { r: 1.5, tall: true, big: true });
  P('midden', -21, -96, { r: 2.2, s: 1.4 }); P('midden', 21, -118, { r: 2.2, s: 1.4 }); P('bones', 20, -94, { r: 1 }); P('bones', -20, -114, { r: 1 }); P('bones', 9, -126.6, { r: 1 }); P('altar', 0, -121.6, { hw: 2, hd: 1 }); for (const s of [-1, 1]) { P('candelabra', s * 3.6, -121.4, { r: 0.35 }); P('sarcophagus', s * 10.5, -119.5, { hw: 1, hd: 1.8 }); P('sarcophagus', s * 15, -114, { hw: 1, hd: 1.8 }); } P('puddle', 0, -113, { s: 8 }); P('puddle', -13, -106, { s: 5 }); P('puddle', 13, -106, { s: 5 }); P('puddle', 0, -126, { s: 4 });
  return PROPS;
})();
const undercroft = {
  id: 'undercroft', n: 'The Undercroft', min: 1, max: 15, needs: 'hollowmoor', road: 'The Midden Path', art: ['skull', 'wild'],
  d: 'Under the carpets, everything the king\'s house wished not to see. What the servants washed away has learned to move, and the king\'s necromancer keeps the dead at their work.',
  intro: 'The hedge is down. Follow the midden path to the drains under the castle.', goal: 'Find a way into the Undercroft',
  win: { title: 'The necromancer is dead', text: 'All through the undercroft, forty years of servants lie down at last. High above, light from the broken throne room reaches the floor of the Sump for the first time.' },
  lawns: [[-18, 18, 142, 172]], terrace, walks: [[-4, 4, 142, 172], [-15.5, 15.5, 151, 153.4]],
  paths: [{ w: 4, pts: MIDDEN }, { w: 5, pts: [MIDDEN.at(-1), [45, 108, -4.2], [44, 94, -5], [44, 78, -5.6], [34, 61, -6], [16, 52, -6], [0, 48, -6], [0, 37, -6]] }, { w: 4.5, pts: [[45, 110, -4.1], [60, 110, -4]] }, { w: 4.5, pts: [[44, 82, -5.5], [25, 80, -5]] }, { w: 5, pts: [[0, 48, -6], [-22, 50, -6.4], [-42, 49, -7], [-47, 43, -7.4], [-47, 36, -7.5]] }],
  clearings: [{ x: 60, z: 110, r: 9.5, y: -4 }, { x: 24, z: 80, r: 8.5, y: -5 }, { x: 0, z: 47, r: 8, y: -6 }],
  areas: [['The Garden Gates', -20, 20, 141, 176], ['Mudgett\'s Heap', 50, 76, 98, 122], ['The Gallows Hollow', 12, 33, 70, 90], ['The Drained Canal', -60, 24, 36, 58]],
  terrain(x, z, c) {
    const bump = (noise(x * 0.35, z * 0.35) - 0.5) * 0.4 * smooth(-3, 2, c.d); let h = c.y + bump + smooth(1, 13, c.d) * (3.4 + noise(x * 0.07, z * 0.07) * 8);
    h = lerp(h, 13.8, smooth(3, 9, c.d) * smooth(59, 66, z) * (1 - smooth(92, 104, z)) * (1 - smooth(9, 18, Math.abs(x))));   // the gardens, seen from below
    const plateau = 1 - smooth(29, 34, z); h = lerp(h, 13.9, plateau); return lerp(h, -14, Math.max(smooth(66, 84, Math.abs(x)), smooth(-134, -148, z)) * plateau);
  },
  floors: [
    pass('sluice', 'The Great Drain', -4, 4, 24, 37, 5.6, 'z', -6), room('settling', 'The Settling Hall', -16, 16, -8, 24, -6, 9),
    pass('westcut', 'The Charnel Stores', -28, -16, 4, 10, 4.6, 'x', -9, -6), room('charnel', 'The Charnel Stores', -58, -28, -12, 24, -9, 7),
    pass('chute', 'The Corpse Chute', -50, -44, 24, 37, 4.4, 'z', -9, -7.5),
    pass('eastcut', 'The Rendering Vats', 16, 28, 4, 10, 4.6, 'x', -6, -10), room('vats', 'The Rendering Vats', 28, 58, -14, 26, -10, 9),
    pass('descent', 'The Warden Cells', -3, 3, -30, -8, 5, 'z', -15, -6), room('wards', 'The Warden Cells', -22, 22, -62, -30, -15, 8),
    pass('throat', 'The Throat', -4, 4, -80, -62, 5.6, 'z', -21, -15), room('sump', 'The Sump', -24, 24, -130, -80, -21, 18),
  ],
  doors: { gate: { x0: -4, x1: 4, z0: 29.4, z1: 30.6 }, seal: { x0: -3, x1: 3, z0: -10.6, z1: -9.4 } },
  gate: { door: 'gate', at: [0, 33], switches: [{ x: 65, z: 112, label: 'Turn the lower wheel' }, { x: 18.4, z: 80, label: 'Turn the upper wheel' }], one: 'The wheel shrieks round. Somewhere below, water starts to fall.', all: 'Both sluices are open. The Great Drain is running dry.', use: 'Raise the drain grate', try: 'Try the drain grate', shut: 'The grate is held down by a chest-high rush of filth. Two sluice wheels up the path would cut it off.', where: 'Open both sluices: one in the Gallows Hollow, one on Mudgett\'s Heap', open: 'The flow drops to a trickle. The grate comes up.', winch: [6.4, 21.6] },
  alt: { journal: [41.2, 101], title: 'A burial clerk\'s list', text: ['No more graves, by the king\'s order. A grave is a kind of leaving. From today the dead go to the stores, and Sexton Vael goes down at night to get them up again.', 'Mudgett has the sluice wheels and will not open them for anyone. If the grate is under, use the corpse chute: west along the canal bed, below the servants\' door. It comes out in the charnel.', 'Do not hit the slimes. Or do, but bring a broom. There are always more of them after.'], hint: 'Or: the corpse chute, west along the drained canal' },
  seal: { door: 'seal', at: [0, -6], goal: 'Open the way down to the cells', needs: { grole: 'the Charnel Stores', curdle: 'the Rendering Vats' }, text: 'Two bolts, one worked from the charnel and one from the vats.', open: 'The second bolt drops. The stair down to the cells is open.' },
  final: 'vael', finalGoal: 'Slay Sexton Vael, the king\'s necromancer, in the Sump', optional: 'mudgett', optionalText: 'Optional: Mudgett the Nightsoil Man, on his heap',
  shrines: ['Garden Gates', 'Midden Path', 'Drained Canal', 'Settling Hall', 'Warden Cells'],
  mouths: ['sluice', 'chute'], inside: ['settling', 'charnel', 'vats'], sideZones: [],
  clear: (x, y, z) => z < 170.6 && (z > 37.8 || y > 25),
  cut: (x, z) => (Math.abs(x) < 5 && z > 20 && z < 38) || (x > -51 && x < -43 && z > 20 && z < 38) || (Math.abs(x) < 4 && z > 130 && z < 142),
  packs: [
    { at: [27, 144], mobs: ['sludge', 'sludge'] }, { at: [42, 122], mobs: ['fleshwarden'], patrol: [40, 131] },
    { at: [51, 110], mobs: ['sludge', 'sludge', 'sludge'], way: 'gate' }, { boss: 'mudgett', at: [61, 109], way: 'gate' },
    { at: [44, 91], mobs: ['tallow', 'sludge', 'sludge'] }, { at: [25, 80], mobs: ['hookwarden'], way: 'gate' }, { at: [32, 60], mobs: ['bloatwarden'] },
    { at: [3, 47], mobs: ['sludge', 'sludge', 'tallow', 'sludge'] }, { at: [-27, 50], mobs: ['offal', 'offal', 'offal'], way: 'alt' }, { at: [-46, 45], mobs: ['hookwarden'], way: 'alt' },
    { at: [-47, 29], mobs: ['offal', 'offal'], way: 'alt' },
    { at: [0, 13], mobs: ['greatsludge', 'sludge', 'sludge'] }, { at: [0, -2], mobs: ['fleshwarden'] },
    { at: [-36, 9], mobs: ['offal', 'offal', 'offal', 'offal'] }, { at: [-49, 16], mobs: ['hookwarden'] }, { boss: 'grole', at: [-46, -5] },
    { at: [36, 9], mobs: ['tallow', 'tallow', 'tallow'] }, { at: [47, 15], mobs: ['bloatwarden'] }, { boss: 'curdle', at: [46, -6] },
    { at: [0, -35], mobs: ['fleshwarden'] }, { at: [0, -43], mobs: ['greatsludge', 'greatsludge'] }, { boss: 'harrow', at: [0, -58.4] },
    { at: [0, -72], mobs: ['sludge', 'sludge', 'sludge', 'sludge', 'sludge'] }, { at: [0, -89], mobs: ['bloatwarden'] }, { boss: 'vael', at: [0, -114] },
  ],
  props: underProps, vista: [[30, 5, 74], [-6, 3, 30]],
  theme: { stone: { wall: [104, 98, 88], cobble: [84, 80, 70], slab: [96, 92, 82], roof: [58, 60, 70] }, grass: 0x55602f, dry: 0x6a6238, dirt: 0x54432f, rock: 0x4e4a42, sky: [[0.52, 0.46, 0.34], [0.32, 0.34, 0.33], [0.16, 0.19, 0.22]], glow: [0.8, 0.5, 0.2], cloud: [[0.24, 0.25, 0.25], [0.7, 0.58, 0.4]], stars: 0, sunAt: [-0.8, 0.22, -0.34], sun: 0xe0b888, sunK: 1.9, sunFrom: [-44, 60, 40], fog: 0x74705c, fogFar: 170, hemi: 0xa8ac9c, ground: 0x4a4432, trees: [0.12, 0.3, 0.3], treeN: 170, leaf: 0x4c5a2c,
    inner: [0x14160e, 0xa8aa8c, 2.50], rooms: { charnel: [0x1c100c, 0xb89a88, 2.45], chute: [0x1a120e, 0xb09a88, 2.45], westcut: [0x1a120e, 0xb09a88, 2.45], vats: [0x161c0a, 0xb4be84, 2.55], eastcut: [0x161c0a, 0xb4be84, 2.45], wards: [0x141a22, 0xa8b4bc, 2.9], descent: [0x10141a, 0x98a4ac, 2.45], throat: [0x12160c, 0xa0a888, 2.35], sump: [0x12180c, 0xa8b48c, 2.55] } },
};

export const MAPS = { hollowmoor, undercroft };
/** Some dungeons only open once another has been cleared. */
export const unlocked = (id, clears = {}) => !MAPS[id].needs || !!clears[MAPS[id].needs];
/** The level road. Dungeons below 45 match your level inside their bracket. Later brackets are planned, not built. */
export const BRACKETS = [{ min: 1, max: 15, maps: ['hollowmoor', 'undercroft'], quality: { common: 1 } }, { min: 15, max: 30, maps: [], quality: { uncommon: 1 } }, { min: 30, max: 45, maps: [], quality: { uncommon: 0.94, rare: 0.06 } }];
export const bracketOf = map => BRACKETS.find(b => b.maps.includes(map.id));
