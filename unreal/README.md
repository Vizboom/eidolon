# Eidolon in Unreal 4.27

A first slice of the move to Unreal: one warrior, one Undercroft warden and one hall. Bodies and room are plain stand-in shapes, there is no sound yet, and the party of three is still to come.

**Status:** builds and opens in Unreal 4.27 on Windows. The combat rules and swing motion have automated tests; the Unreal layer is checked by playing it.

## Open it (Windows)

1. Install Unreal Engine **4.27** from the Epic Games Launcher, and **Visual Studio 2019** with the *Game development with C++* workload. Visual Studio Code is a different program and will not do. Restart the PC afterwards.
2. Get this repository and double-click `unreal/Eidolon.uproject`.
3. When asked to rebuild the missing `Eidolon` module, choose **Yes**. The first build takes a while.
4. Press **Play**, then click in the window.

If the build fails, right-click `Eidolon.uproject`, choose *Generate Visual Studio project files*, open `Eidolon.sln` and build *Development Editor / Win64*. The Output window shows the errors. *Error while enumerating Visual Studio toolchains* means Visual Studio is not installed.

The map looks empty in the editor: the hall, hero and warden are made when you press Play.

## Controls

WASD move, mouse look, wheel zoom, Space jump, R restart.

| Key | Ability | |
| --- | --- | --- |
| 1 | Mortal Strike | Builds rage and causes a bleed |
| 2 | Heroic Strike | Spends 25 rage |
| 3 | Charge | From 6 to 24 m; stuns |
| 4 | Pummel | Quick kick |
| 5 | Whirlwind | Spends 25 rage; hits everything near |
| 6 | Execute | Below 25% health only |

Step out of the red cone before Wide Chop lands.

## Layout

| Path | What it is |
| --- | --- |
| `Source/Eidolon/Core` | Combat rules and swing motion in plain C++, with no Unreal types |
| `Source/Eidolon/Core/Generated.inl` | Moves, timings and stats copied from the browser game |
| `Source/Eidolon/EidolonFighter.*` | The jointed body, and the warden |
| `Source/Eidolon/EidolonHero.*` | The player's hero, camera and controls |
| `Source/Eidolon/EidolonGameMode.*` | Runs the battle and turns its events into swings, flinches and numbers |
| `Source/Eidolon/EidolonHall.*`, `EidolonHUD.*` | The room and the on-screen bars |
| `Tests/run.sh` | Tests the core without Unreal: motion against a recording of the browser game, then 400 whole fights |
| `Tools/export.mjs` | Copies the numbers again after a change to the browser game: `node unreal/Tools/export.mjs` |

You fight alone here, so the hero has three times the health and the warden does 32% damage. Both settings are at the top of `Battle` in `Core/EidolonCore.h`.
