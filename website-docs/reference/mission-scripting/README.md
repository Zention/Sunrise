<!-- Backup of https://projectsunrise.dev/docs/mission-scripting/ -->

DOCUMENTATION

# Mission Scripting

Write and run mission scripts for Sunrise.

### Warning

> Sunrise is a work in progress. The scripting SDK and API are not complete. Some parts may be missing or may not work.

A mission script is a Lua file that runs on the local server while an activity is live. It reacts to what the game client reports, and it asks the client to do things: spawn enemies, open doors, show goals, play lines. Sunrise does the networking, counting and bookkeeping. The script only decides what should happen.

Your scripts live in `Sunrise/scripts/<name>/<name>.lua` in your game install. A [mod](../sunrise/mods.md) can ship scripts too, and its script replaces the base one. The scripts that ship with Sunrise, and the shared libraries in `Sunrise/scripts/lib/`, are working examples. Start with [Your first script](first-script.md).

These pages use a few conventions:

- Lua is shown for anything a script does. C-like pseudocode is shown for what Sunrise does.
- `Slot.X`, `Squad.X` and similar names are placeholders unless the text names a real mission.
- A path like `scripts/lib/flow.lua` is relative to the `Sunrise` folder in your game install.

November 16, 2026

## [Your first script](first-script.md)

From an empty folder to a running, reloadable mission script.

November 16, 2026

## [The world model](world-model.md)

Activity, scenario, state, region, slot, squad: the words the other pages use.

November 16, 2026

## [How a script runs](program-model.md)

Callbacks, transactions, faults, limits, the sandbox and what survives a reload.

November 16, 2026

## [Lua API reference](lua-api.md)

Every call a mission script can make, and every field an event carries.

November 16, 2026

## [The generated SDK modules](generated-sdk.md)

The mission, activity and incident modules Sunrise writes, and how their keys are made.

November 16, 2026

## [The live SDK views](live-sdk-views.md)

Reading the catalog, manifest and generated world from a running script.

November 16, 2026

## [Recipes](recipes.md)

Short answers to how do I spawn, open, show, play, wait and finish.

November 16, 2026

## [The shared script libraries](libraries.md)

Reference for lib.mission_lib, lib.flow, lib.campaign, lib.freeroam and lib.combat.

November 16, 2026

## [Build a mission from scratch](new-mission.md)

A whole mission in four beats, from survey to a finished run.

November 16, 2026

## [Finding things in game](finding-things.md)

Use the in-game tools to find the slot, squad, line or goal you need.

November 16, 2026

## [Debugging a script](debugging.md)

The Script page, the log, common errors, faults and an offline check.

November 16, 2026

## [Quick reference](quick-reference.md)

The program skeleton, the calls you need most, and where every file lives.
