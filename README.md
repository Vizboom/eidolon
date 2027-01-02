# Eidolon

A fantasy dungeon crawler for a party of three, being rebuilt in Unreal 4.27. The complete two-dungeon version that plays in a web browser is in [`browser/`](browser/README.md).

A move to Unreal in progress: one warrior with a paladin fighting beside him as the tank, both dungeons, their bosses and ordinary enemies, placed where the browser game's maps put them. The Midden Path, the open-air approach to the undercroft, is not built yet, so its enemies and its boss, Mudgett, are not in. Brannoc fights without his hounds for now, there is no music, and the healer who completes the party of three is still to come.

**Status:** builds and opens in Unreal 4.27 on Windows. The combat rules and swing motion have automated tests; the Unreal layer is checked by playing it.

## Open it (Windows)

1. Install Unreal Engine **4.27** from the Epic Games Launcher, and **Visual Studio 2019** with the *Game development with C++* workload. Visual Studio Code is a different program and will not do. Restart the PC afterwards.
2. Get this repository and double-click `Eidolon.uproject`.
3. When asked to rebuild the missing `Eidolon` module, choose **Yes**. The first build takes a while.
4. Press **Play**, then click in the window.

If the build fails, right-click `Eidolon.uproject`, choose *Generate Visual Studio project files*, open `Eidolon.sln` and build *Development Editor / Win64*. The Output window shows the errors. *Error while enumerating Visual Studio toolchains* means Visual Studio is not installed.

The map looks empty in the editor: the castle, heroes and enemies are made when you press Play.

## Update it

Close Unreal, open PowerShell and run:

```powershell
irm https://raw.githubusercontent.com/Vizboom/eidolon/main/update.ps1 | iex
```

It finds the copy of the project you played last in your Documents folder, fetches the newest code, builds it and opens it. Your `Content` folder is left alone, but changes made in Project Settings or to the source files are replaced. If the project is inside an extra folder such as `Eidolon\unreal`, it is moved up to the `Eidolon` folder, and anything that was in the way goes into `Before tidy-up` there.

## Eidolon's own characters

Every hero, boss and enemy is Eidolon's own model, one folder each in `Art`. The six heroes stand about the armory (`AEidolonCompanion`). The updater brings the models into Unreal under `Content/Eidolon` the first time, and again whenever the files change. If that fails, the game still runs with plain shapes, and the reason is in `Saved/EidolonImport.txt` and `Documents\eidolon-import-log.txt`. An enemy whose model did not come in is left out.

The paladin carries a war hammer and a wooden shield. He follows you, joins in once a fight starts, and holds the enemy's attention: his blows count five times over, and he taunts anything that goes for someone else. He turns the enemy away from you, steps out of its wide attacks, and bashes with his shield when a heavy blow is coming, which cuts the damage he takes by 40% for five seconds. His health is at the top left. How he decides is in `Battle::Escort` in `Core/EidolonCore.cpp`.

## Enemies

The bosses are described in `Core/Bosses.inl` and everyone else in `Core/Mobs.inl`. Where they stand comes from the browser game's maps: `node Art/Tools/packs.mjs` writes it into `Core/Packs.inl`.

Enemies stand in packs (`Fighter::Pack`): fight one and you fight them all. None notices you through a wall. Archers, magisters and the like attack from a distance, so you have to close on them. A chaplain or herbalist mends whoever near them is worst hurt, unless Pummel stops it. A slime breaks into smaller ones when it dies. Houndmaster Brannoc has two hounds at his side and calls three more at two thirds of his health and again at one third; those he called fall when he does. Any boss can be given helpers this way (`Helpers` in `Core/Bosses.inl`, with an attack of the shape `Call`). Everyone in the fight has a small health bar overhead; the bar at the top of the screen is for the one you have targeted.

Some who have no model of their own wear another's: the herbalist the housemaid's, the courtier, handler and duellist the watchman's, and so on, as `Core/Mobs.inl` says. The slimes are the Curdle made small and coloured.

There are three dogs: the garden hound, the ratting terrier and the library mastiff, who marks a spot on the floor and bounds at whoever is standing there. `Core/EidolonHound` moves them without animation clips. They walk, trot and gallop according to their speed and the length of their legs, and a paw that is down stays where it is. Their bites keep to the same clock as everyone's blows. Their models were generated from the paintings in `Art/Designs/dogs.jpg`. `Art/Tools/hound.py` gives each model its bones, cuts its mouth open, puts in a tongue, teeth and eyes, and writes the `.inl` file in `Core` that fits the skeleton to it. It needs the three original `.glb` files, which are not kept here.

With nothing targeted the warrior is relaxed, with the sword on his shoulder and his left arm free. Target an enemy and he takes up a low two-handed stance. His feet plant and step, so they do not slide; how he paces and steps is in `Animator::Pace` and `Animator::Footwork`. The path a foot takes through the air comes from the `WalkSwing` and `RunSwing` tables, which follow the way people walk and run.

It needs no animation clips. `EidolonRig` bends the knees and elbows and keeps both hands on the sword, following the same combat animator as everything else. His wrists are locked while he swings: the sword keeps a fixed angle to his top arm, which leads the cut while the lower hand follows. The angle for each blow is in `Animator::LockWrists`. Every swing starts drawn back over a shoulder. `Art/Tools/hero.py` made the files from the original models: it closes the hands into fists, makes the weapons and shield, and writes the `.inl` file in `Core` that fits the skeleton to each character.

## Graphics

The picture is graded differently outdoors, indoors and underground, with bloom, a vignette and stronger ambient occlusion. Haze catches the light round torches and in beams from the windows, and the three nearest torches cast shadows. Torches and chandeliers have moving flames, there are dust, mist, drips and falling leaves, and the undercroft has puddles. A hit lights up whoever takes it, throws blood and can stain the floor, the screen edge reddens when you are hurt, and your target has a red outline.

Spells come in ten kinds: fire, frost, void, holy, thorn, grave, song, filth, blood and plain steel. Each has its own colours, circle, missile, landing and sound. Power gathers at the end of a caster's staff as they cast, missiles arrive as the cast ends, and a kicked spell fizzles. The hero's abilities, potions and the paladin's shield have effects of their own, and spells light the room. All of it, with the flames and dust of the castle, is worked out in `Core/EidolonSpells.cpp` and drawn in two meshes cut from one sheet, `Art/Fx/Spells.png`, which `Art/Tools/spells.py` paints. The Effects setting thins it out for slower PCs.

The castle comes in about 140 compact pieces, so that Unreal draws only those in sight, and torches keep the shadows of everything that never moves. Plants and furniture have plainer copies for far away, and the undercroft and the castle above it are never both drawn. Patches of wear, damp and, outdoors, moss run across the stones at a larger scale than their pattern, so it does not look repeated. The armory and all worn gear are made of stone, wood, metal, leather and cloth rather than plain colour. With ray tracing off, light still bounces off whatever is on the screen.

**Ray tracing** is on, for reflections, shadows, ambient occlusion and bounced light. It needs Windows 10 (1809 or later) and a graphics card that supports it, such as an NVIDIA RTX; without one the game runs as before. G turns it off and on, as does the switch in the options. The project now uses DirectX 12, and the first opening after this change compiles shaders for a long while. If the editor will not start, set `DefaultGraphicsRHI` to `DefaultGraphicsRHI_DX11` and `r.RayTracing` to `False` in `Config/DefaultEngine.ini`.

The mood of each place is the `Grades` table in `EidolonAtmosphere.cpp`. The materials are made by `Content/Python/eidolon_import.py`.

## Character packs

Every fighter now has a model of its own. If one has not been imported, that fighter wears one of Epic's free character packs when it is in the project, and plain shapes when it is not. You do not need any. The packs may be used in an Unreal game but not handed out as files, so this repository does not include them.

1. Get **Paragon: Rampage** (the warden) from Fab with your Epic account. It is free.
2. Add it to the Eidolon project, so that `Content/ParagonRampage` exists.
3. Press Play. The first time is slow while Unreal prepares the materials.

Clips are picked by name. What was found and chosen is written to `Saved/EidolonArt-Warrior.txt` and `Saved/EidolonArt-Warden.txt`. To use other packs, or to change how far through an attack clip the blow connects, edit `[Eidolon.Art]` in `Config/DefaultGame.ini`. Epic does not allow the Paragon name in a game's title or advertising.

## Controls

WASD or the arrows move, Tab targets the nearest enemy and then the next one, Space jumps, the wheel zooms, T goes on to the next room of the castle, R starts the fight again at the nearest of those rooms, or after a death takes you home. B or I opens the bag, or in the armory your gear. E uses the station you are standing by, and H and J drink your two potions. The zoom stays where you leave it, and only the outer walls bring the camera closer.

**Mouse.** Click an enemy, with either button, to target it. Holding the right button and dragging turns the camera and does not change the target. A left click on empty space lets go of the target outside a fight. Click an ability to use it.

**Options.** Press O, or click Options in the corner. The game waits while the window is open. Escape ends play in the Unreal editor, so it is not the menu key.

- **Graphics:** presets from Low to Epic, a setting each for view distance, shadows, textures, effects, post processing and anti-aliasing, then resolution scale, brightness, bloom, frame rate limit, ray tracing and V-sync.
- **Controls:** every key can be changed, two to an action, with Shift, Ctrl or Alt if you like. Mouse speed, inverted mouse and screen shake are here too.
- **Action bars:** drag abilities onto buttons, show a second bar (Shift+1 to 6), choose its shape and the size of the buttons, and use "Move the screen" to drag the bars, health and target frames where you want them.

Your choices are remembered. The interface pictures are `UI/Atlas.png`, painted by `Tools/ui/paint.js`; `node Tools/ui/build.mjs` makes it and `Core/Atlas.inl` again.

| Key to begin with | Ability | |
| --- | --- | --- |
| 1 | Mortal Strike | 8 s. Builds 20 rage, bleeds, and makes the next Heroic Strike within 6 s hit 50% harder |
| 2 | Heroic Strike | 3 s. Spends 30 rage |
| 3 | Charge | 15 s. From 6 to 24 m; stuns, and stops any attack being wound up |
| 4 | Pummel | 14 s. Quick kick that stops anything with a violet cast bar |
| 5 | Whirlwind | 9 s. Spends 30 rage; hits everything near |
| 6 | Execute | 6 s. Spends 20 rage; huge, below 25% health only |

Damage lands when the weapon does. A key pressed up to 0.4 s early is remembered. A glowing ability is one worth using now. Step out of anything red before it lands.

### Enemies hit hard

A pack pulled with no plan usually ends the run. They give fair warning, and the warnings are what the fight is about:

- **Red on the floor, orange cast bar:** step out. Wide swings, rings and thrown things are aimed at you as often as at the paladin.
- **Violet cast bar with a boot:** kick it with Pummel, or Charge at it. Spells and heavy blows that are let through hurt badly, and a mending undoes your work.
- **Battered:** every marked attack you take needlessly makes everything hit you 25% harder for 12 seconds, up to four times over. One mistake is survivable; three in a row are not.

Enemies keep pace with your level, so better gear keeps you even rather than letting you stop paying attention. The tests play every pack on the map with a stand-in for the player: one who heeds nothing wins about one fight in four, one who heeds half the warnings two in three, and one who pays attention nearly all.

## The armory

The game begins in the armory, and you come back to it after every run. Walk about, or use the tabs at the top. **Set out** starts a run at the garden gates.

Pick a hero along the top. All six have their own gear and training, and you can dress any of them and plan their talents, but **only the warrior can go out** so far. Level, money, stash and what you have built are shared.

- **Gear.** The hero stands on the dais with eleven places round them: weapon, helm, neck, wrists, hands, belt, pants, two trinkets, a cloak and a hat. Click a piece to wear it, right click a worn piece to take it off, click a place to show only what fits it, and drag beside the hero to turn them. Plate fits the warrior and paladin, cloth the priest and mage, leather the ranger and druid, and jewellery anyone. Swords, axes and maces go to the warrior and paladin, staves to the priest, mage and druid, and bows to the ranger. Gear can only be changed at home.
- **Training.** Each class has two talent trees of eight, taken from the browser game. A hero gets a point for every second level, and rows open as you put points into a tree. "Start over" gives them all back, free. The warrior's Recklessness, Bladestorm, Last Stand and Shockwave are learnt here and go onto your action bars. The paladin who fights beside you wears the paladin's gear, but it and the paladin's talents change nothing yet.
- **Bag, then Stash.** What you own. Sell what you do not want.
- **Workshop.** Seven stations to unlock, each by reaching a level and bringing back the materials. Walk up to one and press E, or use the tab.
- **Quests.** The story and the bounty board. Read the board on the far wall with E, or use the tab.

| Station | Level | To build it | What it does |
| --- | --- | --- | --- |
| Stash | 1 | 3 wood, 2 iron | Keeps what you bring home safe for good, with room for 72 pieces of gear |
| Loom | 5 | 5 linen, 4 wood | Sews bigger bags (4 slots each, up to 4), and weaves cloaks and hats, which are for looks only |
| Training Dummies | 5 | 6 wood, 2 linen, 1 iron | Three dummies to hit, with your damage a second counted and compared with the last time. The third is nearly down, for Execute |
| Forge | 10 | 10 iron, 6 wood, Rusk's Gate Key | Makes weapons and armour, and raises a piece up to +5 |
| Cauldron | 15 | 4 jelly, 6 iron, Gristle's Cellar Tap | Brews potions, three at a time |
| Enchanting Table | 30 | 10 wax, 6 stitching, Ysolde's Tuning Fork | Lays an enchantment on a weapon or armour, and breaks unwanted gear down into the dust that takes |
| Jeweler's Table | 45 | 10 iron, 8 wax, the Crown of the Hollow King | Makes necklaces and trinkets, and sets gems. Bosses carry gems from level 45 |

**Until the Stash is built, what you bring home stays in your bag.** It goes out with you on the next run, and is lost if you die. A save from before the stations that had things stored starts with the Stash already built.

**Potions** give a boon and nothing else: more damage, less damage taken, quicker swings, rage at once, or (the whetstone) more critical blows. Choose up to two kinds at the Cauldron, and up to three of each go into your bag when you set out. One can be drunk every 30 seconds. At the dummies they are not used up.

### Quests

**The Fall of Hollowmoor** is the story: eleven chapters, one at a time, through the gardens, the castle and the undercroft to Lord Malreth. Each pays money, experience and a piece of gear the warrior can wear, from uncommon at first to epic at the end. What you do for it counts at once, even if you die.

**Bounties** hang on the board four at a time, and new ones go up after every run. Take up to three. They ask you to:

- kill a number of one sort of enemy, or a boss
- bring out a material
- get out with enough money from one run
- break off spells and attacks before they land
- kill a number in one run while being caught by no more than two of the marked attacks
- kill a number and be out before time runs out

**Bounties only count once you get out alive.** One to three stars tell how hard they are. Harder ones pay more money and experience, and gear or gems rather than materials. Each star is a point of renown. Six ranks of renown make bounties pay up to half as much again, and the first rank brings the three-star ones. What you are after is listed down the right of the screen during a run. Claim rewards at the board, which needs room for them.

## Loot and getting out

Kills give experience (up to level 60) and drop money, treasure, materials and gear. Walk over them to pick them up. 100 copper make a silver, and 100 silver a gold. Every boss carries a trophy and a piece of gear. Which material an ordinary enemy carries depends on who they are: the gardens give wood, guards iron, the household linen, magisters wax, wardens stitching and slimes jelly. Enemies grow with your level. It also decides what they carry and how big your bag is.

| Level | Enemies mostly carry | Bag slots |
| --- | --- | --- |
| 1 to 14 | copper | 12 |
| 15 to 29 | silver | 18 |
| 30 to 44 | more silver | 24 |
| 45 and up | gold | 24, and up to 12 more bought with banked gold |

The Loom's bags add up to 16 more.

**Nothing you pick up is yours until you get it out.** Stand on a way out, marked by rings of green light, for 6 seconds with no one fighting you. The ways out are the gate, the fountain court, the wine cellar, the broken vault, the settling hall and the warden cells. Your money is banked, everything else goes into the stash (gear that will not fit is sold) or stays in your bag if there is no stash yet, and you are back in the armory. **If you die, everything you carried is lost.** What you were wearing stays yours. T and R ask a second time before leaving behind what you have picked up. There are no healing items.

Right click something in the bag to put it down. To try the higher levels, open the console (the key above Tab) and type `EidolonLevel 45`.

## Layout

| Path | What it is |
| --- | --- |
| `Source/Eidolon/Core` | Combat rules and swing motion in plain C++, with no Unreal types |
| `Source/Eidolon/Core/Generated.inl` | Moves, timings and stats copied from the browser game |
| `Source/Eidolon/EidolonFighter.*` | The jointed body, and each kind of fighter that wears it |
| `Source/Eidolon/Core/EidolonLoot.*` | Money, levels, what enemies drop, the bag, gear, the stations and getting out |
| `Source/Eidolon/Core/EidolonQuests.cpp` | The story, the bounties and what they pay |
| `Source/Eidolon/Core/EidolonTalents.*` | The talent trees, and what a hero is worth with talents and gear added up |
| `Source/Eidolon/Core/GearMeshes.inl`, `Art/Tools/gear.py` | The shapes of armour, weapons, cloaks and hats, fitted to each hero, and the tool that makes them |
| `Source/Eidolon/EidolonArmory.*` | The room you come home to |
| `Source/Eidolon/Core/EidolonRig.*` | Turns the animator's pose into a full body with knees, elbows and gripping hands |
| `Source/Eidolon/Core/EidolonHound.*`, `Art/Tools/hound.py` | How the dogs move, and the tool that makes their models ready |
| `Source/Eidolon/EidolonModel.*` | Wears one of Eidolon's own models |
| `Art`, `Content/Python` | Model files, and the script that brings them into Unreal |
| `Source/Eidolon/EidolonArt.*` | Plays a character pack's clips on Eidolon's combat timing |
| `Source/Eidolon/EidolonHero.*` | The player's hero, camera and controls |
| `Source/Eidolon/EidolonGameMode.*` | Runs the battle and turns its events into swings, flinches and numbers |
| `Source/Eidolon/EidolonEffects.*` | Draws every spell, spark and flame and the lights they throw, from `Core/EidolonSpells.*`; weapon trails and sound, made in `Core/EidolonSound.*` |
| `Source/Eidolon/EidolonAtmosphere.*` | Colour grade, flames, smoke, dust, mist, blood and the target outline |
| `Source/Eidolon/EidolonCastle.*` | The gardens, the castle and the undercroft: puts the pieces, plants and lights in place |
| `Art/Castle`, `Art/Tools/castle.mjs`, `Art/Tools/castle.py` | The castle's pieces and surfaces, and the tools that make them from the browser game's layout |
| `Art/Tools/models` | Every prop, tree and piece of stonework in the two dungeons, modelled in code to the look of `Art/Designs/castle-look.jpg` |
| `Art/Designs` | Design pictures for the enemies and the castle; the game does not read them |
| `Art/Tools/painted.py` | Turns paintings of stone, slate, wood, cloth and grass into the castle's repeating surfaces, in the same style as the heroes |
| `Source/Eidolon/EidolonHall.*` | The plain room used if the castle has not been imported |
| `Source/Eidolon/Core/EidolonUI.*`, `EidolonHUD.*` | The interface: what it looks like and does is in `Core`; the HUD draws it and passes on the mouse and keys |
| `UI`, `Tools/ui` | The interface pictures, and the code that paints them |
| `Tests/run.sh` | Tests the core without Unreal: motion against a recording of the browser game, how the dogs move, then 1,000 whole fights, alone and with the paladin |
| `Tools/export.mjs` | Copies the numbers again after a change to the browser game: `node Tools/export.mjs` |

There is no healer yet, so you have 1.6 times the health, the paladin has 2.9 times, and enemies do 70% damage. Some also have more health, since two of you are hitting them. These settings are at the top of `Battle` in `Core/EidolonCore.h`.
