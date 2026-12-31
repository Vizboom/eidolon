# Eidolon

A fantasy dungeon crawler for a party of three, being rebuilt in Unreal 4.27. The complete two-dungeon version that plays in a web browser is in [`browser/`](browser/README.md).

A first slice of the move to Unreal: one warrior, a pair of hall guards, one Undercroft warden and the whole of Hollowmoor, with a paladin fighting beside you as the tank. The guards and the warden, all in the great hall, are the only enemies so far, there is no music yet, and the healer who completes the party of three is still to come.

**Status:** builds and opens in Unreal 4.27 on Windows. The combat rules and swing motion have automated tests; the Unreal layer is checked by playing it.

## Open it (Windows)

1. Install Unreal Engine **4.27** from the Epic Games Launcher, and **Visual Studio 2019** with the *Game development with C++* workload. Visual Studio Code is a different program and will not do. Restart the PC afterwards.
2. Get this repository and double-click `Eidolon.uproject`.
3. When asked to rebuild the missing `Eidolon` module, choose **Yes**. The first build takes a while.
4. Press **Play**, then click in the window.

If the build fails, right-click `Eidolon.uproject`, choose *Generate Visual Studio project files*, open `Eidolon.sln` and build *Development Editor / Win64*. The Output window shows the errors. *Error while enumerating Visual Studio toolchains* means Visual Studio is not installed.

The map looks empty in the editor: the castle, heroes and warden are made when you press Play.

## Update it

Close Unreal, open PowerShell and run:

```powershell
irm https://raw.githubusercontent.com/Vizboom/eidolon/main/update.ps1 | iex
```

It finds the copy of the project you played last in your Documents folder, fetches the newest code, builds it and opens it. Your `Content` folder is left alone, but changes made in Project Settings or to the source files are replaced. If the project is inside an extra folder such as `Eidolon\unreal`, it is moved up to the `Eidolon` folder, and anything that was in the way goes into `Before tidy-up` there.

## Eidolon's own characters

The six heroes, the Undercroft warden and the hall guard are Eidolon's own models, in `Art/Warrior`, `Art/Paladin`, `Art/Priest`, `Art/Mage`, `Art/Druid`, `Art/Ranger`, `Art/Warden` and `Art/Guard`. The priest, mage, druid and ranger stand just inside the garden gates, where the game begins, and do not fight yet (`AEidolonCompanion`). The ranger practises her draw while she waits. The updater brings them into Unreal under `Content/Eidolon` the first time, and again whenever the files change. If that fails, the game still runs with plain shapes, and the reason is in `Saved/EidolonImport.txt` and `Documents\eidolon-import-log.txt`.

The paladin carries a war hammer and a wooden shield. He follows you, joins in once a fight starts, and holds the enemy's attention: his blows count five times over, and he taunts anything that goes for someone else. He turns the enemy away from you, steps out of its wide attacks, and bashes with his shield when a heavy blow is coming, which cuts the damage he takes by 40% for five seconds. His health is at the top left. How he decides is in `Battle::Escort` in `Core/EidolonCore.cpp`.

The warden carries his cleaver low until he sees you, then hunches behind it with his empty hand out. He has four blows: a haul down across you, a two-handed slam, a swat back the other way and a punch with his left fist.

Two hall guards stand either side of the carpet, past the tables, with the warden well behind them. They stand together (`Fighter::Pack`): fight one and you fight both. Each has a sword and a round steel shield, about a third of the warden's health and a fifth of the strength of his blows, and winds up a Shield Bash that Pummel stops. Everyone in the fight has a small health bar overhead; the bar at the top of the screen is for the one you have targeted.

With nothing targeted the warrior is relaxed, with the sword on his shoulder and his left arm free. Target an enemy and he takes up a low two-handed stance. His feet plant and step, so they do not slide; how he paces and steps is in `Animator::Pace` and `Animator::Footwork`. The path a foot takes through the air comes from the `WalkSwing` and `RunSwing` tables, which follow the way people walk and run.

It needs no animation clips. `EidolonRig` bends the knees and elbows and keeps both hands on the sword, following the same combat animator as everything else. His wrists are locked while he swings: the sword keeps a fixed angle to his top arm, which leads the cut while the lower hand follows. The angle for each blow is in `Animator::LockWrists`. Every swing starts drawn back over a shoulder. `Art/Tools/hero.py` made the files from the original models: it closes the hands into fists, makes the weapons and shield, and writes the `.inl` file in `Core` that fits the skeleton to each character.

## Graphics

The picture is graded differently outdoors, indoors and underground, with bloom, a vignette and stronger ambient occlusion. Haze catches the light round torches and in beams from the windows, and the three nearest torches cast shadows. Torches and chandeliers have moving flames, there are dust, mist, drips, falling leaves and a breeze in the planting, and the undercroft has puddles. A hit lights up whoever takes it, throws blood and can stain the floor, the screen edge reddens when you are hurt, and your target has a red outline.

**Ray tracing** is on, for reflections, shadows, ambient occlusion and bounced light. It needs Windows 10 (1809 or later) and a graphics card that supports it, such as an NVIDIA RTX; without one the game runs as before. G turns it off and on. The project now uses DirectX 12, and the first opening after this change compiles shaders for a long while. If the editor will not start, set `DefaultGraphicsRHI` to `DefaultGraphicsRHI_DX11` and `r.RayTracing` to `False` in `Config/DefaultEngine.ini`.

The mood of each place is the `Grades` table in `EidolonAtmosphere.cpp`. The materials are made by `Content/Python/eidolon_import.py`.

## Character packs

Every fighter now has a model of its own. If one has not been imported, that fighter wears one of Epic's free character packs when it is in the project, and plain shapes when it is not. You do not need any. The packs may be used in an Unreal game but not handed out as files, so this repository does not include them.

1. Get **Paragon: Rampage** (the warden) from Fab with your Epic account. It is free.
2. Add it to the Eidolon project, so that `Content/ParagonRampage` exists.
3. Press Play. The first time is slow while Unreal prepares the materials.

Clips are picked by name. What was found and chosen is written to `Saved/EidolonArt-Warrior.txt` and `Saved/EidolonArt-Warden.txt`. To use other packs, or to change how far through an attack clip the blow connects, edit `[Eidolon.Art]` in `Config/DefaultGame.ini`. Epic does not allow the Paragon name in a game's title or advertising.

## Controls

WASD move, Tab targets the nearest enemy and then the next one, left click targets the one you point at (click empty space to let go outside a fight), hold the right mouse button to turn the camera, wheel zoom, Space jump, G turns ray tracing off and on, T goes on to the next room of the castle, R starts the fight again at the door of the great hall. The zoom stays where you leave it, and only the outer walls bring the camera closer.

| Key | Ability | |
| --- | --- | --- |
| 1 | Mortal Strike | 8 s. Builds 20 rage, bleeds, and makes the next Heroic Strike within 6 s hit 50% harder |
| 2 | Heroic Strike | 3 s. Spends 30 rage |
| 3 | Charge | 15 s. From 6 to 24 m; stuns, and stops any attack being wound up |
| 4 | Pummel | 14 s. Quick kick that stops a Haymaker or a Shield Bash |
| 5 | Whirlwind | 9 s. Spends 30 rage; hits everything near |
| 6 | Execute | 6 s. Spends 20 rage; huge, below 25% health only |

Damage lands when the weapon does. A key pressed up to 0.4 s early is remembered. A glowing ability is one worth using now. Step out of the red cone before Wide Chop lands.

## Layout

| Path | What it is |
| --- | --- |
| `Source/Eidolon/Core` | Combat rules and swing motion in plain C++, with no Unreal types |
| `Source/Eidolon/Core/Generated.inl` | Moves, timings and stats copied from the browser game |
| `Source/Eidolon/EidolonFighter.*` | The jointed body, the warden and the guards |
| `Source/Eidolon/Core/EidolonRig.*` | Turns the animator's pose into a full body with knees, elbows and gripping hands |
| `Source/Eidolon/EidolonModel.*` | Wears one of Eidolon's own models |
| `Art`, `Content/Python` | Model files, and the script that brings them into Unreal |
| `Source/Eidolon/EidolonArt.*` | Plays a character pack's clips on Eidolon's combat timing |
| `Source/Eidolon/EidolonHero.*` | The player's hero, camera and controls |
| `Source/Eidolon/EidolonGameMode.*` | Runs the battle and turns its events into swings, flinches and numbers |
| `Source/Eidolon/EidolonEffects.*` | Weapon trails, sparks, shockwaves and sound; sounds are made in `Core/EidolonSound.*` |
| `Source/Eidolon/EidolonAtmosphere.*` | Colour grade, flames, smoke, dust, mist, blood and the target outline |
| `Source/Eidolon/EidolonCastle.*` | The gardens, the castle and the undercroft: puts the pieces, plants and lights in place |
| `Art/Castle`, `Art/Tools/castle.mjs`, `Art/Tools/castle.py` | The castle's pieces and surfaces, and the tools that make them from the browser game's layout |
| `Art/Tools/models` | Every prop, tree and piece of stonework in the two dungeons, modelled in code to the look of `Art/Designs/castle-look.jpg` |
| `Art/Designs` | Design pictures for the enemies and the castle that are still to be modelled; the game does not read them |
| `Art/Tools/painted.py` | Turns paintings of stone, slate, wood, cloth and grass into the castle's repeating surfaces, in the same style as the heroes |
| `Source/Eidolon/EidolonHall.*`, `EidolonHUD.*` | The plain room used if the castle has not been imported, and the on-screen bars |
| `Tests/run.sh` | Tests the core without Unreal: motion against a recording of the browser game, then 1,000 whole fights, alone and with the paladin |
| `Tools/export.mjs` | Copies the numbers again after a change to the browser game: `node Tools/export.mjs` |

There is no healer yet, so you have 1.6 times the health, the paladin has 2.9 times, and the warden does 70% damage. The warden also has 1.3 times the health, since two of you are hitting it. These settings are at the top of `Battle` in `Core/EidolonCore.h`.
