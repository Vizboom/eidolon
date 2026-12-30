# Hollowmoor Keep

A single-player fantasy dungeon for the browser, in the spirit of classic MMO instances. You lead a **party of three**: one tank, one healer, one damage dealer. Pick any seat; AI companions fill the other two.

The instance does not start at the front door. You begin on the road below the castle and have to walk up, look around and find a way in. There are two.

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

You start at level 10 with 5 talent points and gain levels as you clear the instance.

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
| `src/world.js` | Map layout, heights, collision, pathfinding |
| `src/classes.js` | Abilities, talent trees, companion rotations |
| `src/foes.js` | Enemies, boss mechanics, spawn points, loot |
| `src/sim.js` | Combat, threat, auras, levelling, saves |
| `src/ai.js` | Companion, pet and enemy behaviour |
| `src/scene.js`, `src/models.js`, `src/fx.js` | Rendering |
| `src/ui.js`, `src/main.js`, `src/audio.js` | HUD, input, camera, sound |

The simulation never touches the screen, so the tests can play the entire dungeon:

```
npm test
```

`node test/sim.mjs mage fire heroic` runs one class, tree and difficulty. Balance knobs are `DIFF`, `FOE_HP` and `FOE_DMG` at the top of `src/sim.js`.

Three.js is vendored in `vendor/` under its MIT licence.
