# Eidolon

A single-player fantasy dungeon crawler for the browser, in the spirit of classic MMO instances. You lead a **party of three**: one tank, one healer, one damage dealer. Pick any seat; AI companions fill the other two.

No dungeon starts at the front door. You begin on the road below the castle and have to walk up, look around and find a way in. Each has two.

## Dungeons

| Dungeon | Levels | Ways in | Bosses |
|---|---|---|---|
| Hollowmoor Keep | 1 to 15 | The gate key, or the servants' door | Rusk, Gristle (optional), Brannoc, Ysolde, Malreth |
| The Undercroft | 1 to 15, opens once Hollowmoor Keep is cleared | The two sluice wheels, or the corpse chute | Mudgett (optional), Grole, the Curdle, Harrow, Sexton Vael |

**Hollowmoor Keep** starts in formal gardens: gravel walks, clipped hedges, fountains and statues on three terraces, watched by gardeners, watchmen, herbalists and their dogs. Past the Fountain Court it moves indoors to carpeted, furnished halls held by half-armoured household guards and formally dressed casters. Packs are three or four strong. When the king dies the throne room floor gives way, drops the party into a vault below, and the way out uncovers a second path beside the garden gates.

**The Undercroft** starts at the same garden gates and follows that path down to the drains under the castle. It holds two kinds of enemy: wardens, stitched together from several people, who stand alone and hit hard; and slimes, which break into smaller, weaker slimes when killed (`split` in `src/foes.js`). The last boss is the king's necromancer, who raises the dead as you fight him.

Your hero keeps level, talents and gear between dungeons, and enemies match your level. Loot is never certain: a boss usually leaves something, a warden sometimes does, anyone else rarely. There is no fixed list of items. Each one is rolled from a seed that decides its shape, materials, colours, ornaments, name and stats, and your hero wears exactly what the picture shows. One clear of each takes a hero from 1 to 15.

## Level road

| Levels | Loot | State |
|---|---|---|
| 1 to 15 | Common | Playable |
| 15 to 30 | Uncommon | Planned, two dungeons |
| 30 to 45 | Uncommon, rarely Rare | Planned, two dungeons |
| 45, all dungeons | Rare, rarely Epic; Heroic gives Rare and a better chance of Epic | Planned |

## Play

```
npm start
```

Then open http://localhost:8080. There is nothing to install or build (Node 18 or newer). Any static host works too, including GitHub Pages served from the repository root.

## Classes

| Class | Armour | Tree one | Tree two |
|---|---|---|---|
| Warrior | Plate | Bulwark (tank) | Warlord (damage) |
| Priest | Cloth | Mercy (healer) | Umbral (damage) |
| Paladin | Plate | Radiance (healer) | Aegis (tank) |
| Mage | Cloth | Frost (damage) | Fire (damage) |
| Ranger | Leather | Packlord (pet damage) | Trapper (bow and trap damage) |
| Druid | Leather | Grovekeeper (healer) | Wildfang (melee damage) |

You start at level 1 with three abilities and learn the rest by level 11. You get a talent point every second level.

## Controls

| Input | Action |
|---|---|
| W A S D, Q, E | Move, turn, sidestep |
| Mouse drag, wheel | Look, zoom |
| 1 to = | Abilities |
| Tab, click, F1 to F3 | Target enemies and party |
| F | Interact |
| G | Send your companion tank at your target |
| N, C, M, Esc | Talents, gear, meter, menu |

On touch screens there is a movement stick, drag to look, and tap to target.

## Code map

| File | What it holds |
|---|---|
| `src/maps.js` | The dungeons: layout, enemies, doors, quest text, level brackets |
| `src/world.js` | Heights, collision, pathfinding for whichever dungeon is loaded |
| `src/classes.js` | Abilities, talent trees, companion rotations |
| `src/foes.js` | Enemies and boss mechanics |
| `src/gear.js` | Loot chances (`CHANCE`), item rolls, names and looks |
| `src/armory.js` | Models and pictures for worn gear |
| `src/motion.js` | Movement and combat animation: `MOVES`, move sets per weapon, weapon trails |
| `src/tempo.js` | Swing timing shared by the simulation and the animation |
| `src/shapes.js` | Shared low-poly building blocks |
| `src/sim.js` | Combat, threat, auras, levelling, saves |
| `src/ai.js` | Companion, pet and enemy behaviour |
| `src/scene.js`, `src/models.js`, `src/fx.js` | Rendering |
| `src/ui.js`, `src/main.js`, `src/audio.js` | HUD, input, camera, sound |

The simulation never touches the screen, so the tests can play both dungeons with every tree:

```
npm test
```

`node test/sim.mjs mage fire heroic` runs one class, tree and difficulty. Balance knobs are `DIFF`, `FOE_HP`, `FOE_DMG` and `ease` at the top of `src/sim.js`; levelling pace is `xpNeed` and `LEARN_AT` in `src/classes.js`. Heroic is hidden from players until the level 45 endgame exists.

Three.js is vendored in `vendor/` under its MIT licence.

## Unreal version

A first slice in Unreal 4.27 lives in [`unreal/`](unreal/README.md). The browser game here stays the playable version for now.
