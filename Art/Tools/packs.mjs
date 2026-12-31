// Takes where the ordinary enemies stand from the browser game's maps and writes Core/Packs.inl for Unreal and the tests.
// Usage: node Art/Tools/packs.mjs   (run it again if maps.js moves anyone)
import fs from 'fs';
import path from 'path';
import { fileURLToPath } from 'url';

const root = path.join(path.dirname(fileURLToPath(import.meta.url)), '../..');
const world = await import(path.join(root, 'browser/src/world.js')), { MAPS } = await import(path.join(root, 'browser/src/maps.js'));
const DOGS = new Set(['hound', 'terrier', 'mastiff']); // nothing yet moves a body on four legs

const lines = [];
let pack = 0;
for (const id of ['hollowmoor', 'undercroft']) {
  world.loadMap(MAPS[id]);
  // Unreal lays the undercroft out beside the castle and far below it: see Art/Tools/castle.mjs.
  const under = id === 'undercroft', shift = under ? 200 : 0, drop = under ? 60 : 0;
  // castle.py builds the undercroft only as far as the drains, not the Midden Path outside them. Anyone put out there would have no floor.
  const unbuilt = p => under && p.at[1] > 37.6;
  MAPS[id].packs.forEach((p, i) => {
    if (p.boss || unbuilt(p)) return;
    pack += 1;
    p.mobs.forEach((mob, k) => {
      if (DOGS.has(mob)) return;
      // As the browser game places them: the first on the spot, the rest round about.
      const a = k * 2.4 + i, r = k ? 1.6 + k * 0.45 : 0, at = world.nearestFree(p.at[0] + Math.sin(a) * r, p.at[1] + Math.cos(a) * r);
      const turn = ((i * 37 + k * 101) % 47) - 23; // facing the way the player comes, give or take
      const n = v => (Math.abs(v) < 0.005 ? 0 : v).toFixed(2) + 'f';
      lines.push(`\t{"${mob}", ${n(-at.z)}, ${n(at.x + shift)}, ${n(world.groundY(at.x, at.z) - drop)}, ${n(180 - turn)}, ${pack}},`);
    });
  });
}
fs.writeFileSync(path.join(root, 'Source/Eidolon/Core/Packs.inl'), `// Written by Art/Tools/packs.mjs from browser/src/maps.js. Do not edit by hand.
// Who, x, y and floor height in Unreal's axes but in metres, the way he faces in degrees, and which pack he stands with.
static const MobSpot GSpots[] = {
${lines.join('\n')}
};
`);
console.log(lines.length, 'enemies in', pack, 'packs');
