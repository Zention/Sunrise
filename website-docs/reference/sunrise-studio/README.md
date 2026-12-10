<!-- Backup of https://projectsunrise.dev/docs/sunrise-studio/ -->

DOCUMENTATION

# Sunrise Studio

A Windows editor that browses, edits and builds Destiny 2 content for Sunrise.

### Warning

> Studio is an alpha, and many of its edits may not work in game. Each guide says which of its steps work in game. A feature known to be broken or only partly working carries a **WIP** tag in Studio. Hover the tag to see what is wrong.

Sunrise Studio is a Windows editor for the Destiny 2 build that Sunrise runs. It reads the packages of the installed game directly, so the game does not need to run. Studio shows maps, missions and assets, keeps changes in a project, and builds the project into a Sunrise mod.

Start with [Getting started](getting-started.md), then read [The interface](interface.md).

## What Studio can do

| area                   | what Studio does                                                                                                                                                                                     |
|------------------------|------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| Browse                 | browse by category, such as items and enemies, each with its own viewer; dress [guardians](guardians.md) in armor; search any package entry by name or tag                                           |
| Maps and missions      | open a whole map or mission in 3D with the game’s own shaders                                                                                                                                        |
| Destinations           | copy an installed destination with the bubbles you choose, as a new destination with its own free-roam activity; place a [World Import Bundle](world-import-bundle.md) in it; add it to the Director |
| Entities               | place a new or copied animated entity, or a door, in a destination your project made; make a squad spawn a copy of an installed enemy                                                                |
| Placement              | move, rotate and scale placed objects and groups of them; copy or remove static objects; edit trigger bounds                                                                                         |
| Collision              | view, export and edit static collision; add new shapes                                                                                                                                               |
| Assets                 | read properties, references and bytes; edit every field the tag registry describes                                                                                                                   |
| Models                 | add static props from OBJ, glTF or Blender; replace a skinned model on an installed rig                                                                                                              |
| Materials and textures | change texture slots and constants; import PNG and DDS images                                                                                                                                        |
| Animation              | play clips; edit dense control channels through glTF; animate an exotic weapon and its first-person arms in Blender                                                                                  |
| UI                     | edit CUI screens and bind their values to mod settings                                                                                                                                               |
| Create                 | start new content as New or Clone from its category; pick or make each part                                                                                                                          |
| Items and vendors      | edit stats, perks, perk behavior, sockets and prices; create items, exotic weapons and vendors from installed ones                                                                                   |
| Mission scripts        | build and edit mission scripts as a node graph or as Lua                                                                                                                                             |
| Audio                  | play, export and audition Wwise audio; replace a weapon’s sounds with WAV files                                                                                                                      |
| Live                   | follow a running game: its camera, map, objects, animation and UI screens                                                                                                                            |
| Mods                   | build packages, install the project as a Sunrise mod, update a running game                                                                                                                          |

## What Studio cannot do

- Create a map, activity, combatant, audio bank or animation clip from nothing. A new destination starts as a copy of an installed one, and a new enemy as a copy of an installed enemy.
- Place a new entity or model in an installed map. New entities and bundle models go only into a destination your project made. A new static prop is a standalone model.
- Author shaders.
- Write into the game’s `packages` folder. Inside the installation, Studio writes only into the Sunrise `mods` folder.
- Run mission logic or reproduce the game’s lighting exactly.

[Author map content](new-map.md) shows the closest supported path for map work.

## Main ideas

### Installation

The installation is the game folder with Sunrise in it. Studio reads its packages, its Sunrise SDK files and the key and decoder files it needs. Studio never changes the installed packages.

### Project

A project is a folder with a `sunrise.project.json` file. All changes live there. Without a project, Studio is view only. A project holds edits, not copies of game data. The exception is a copied destination: its world tags are copies of installed tags, as loose tag files.

### Byte delta and object edit

Studio stores a change in one of two ways.

| kind        | holds                                                                                               | made by                                                         |
|-------------|-----------------------------------------------------------------------------------------------------|-----------------------------------------------------------------|
| object edit | new position, rotation, scale or trigger bounds for one world object, or an added or removed static | the placement editor, collision moves                           |
| byte delta  | which bytes of an asset changed, as copy ranges and XOR masks                                       | property edits, byte edits, imports, material and texture edits |

Both are checked against the installed bytes. If the game files change, Studio refuses to build until the stale edit is reverted. [How projects store edits](project-storage.md) has the detail.

### Added asset

An added asset is a new package entry that the project owns, such as a new texture or a new item. Added assets go into new packages with an unused package ID.

### Build

A build turns the project into package files and patches. **Build packages** writes them into the project’s `build` folder. It never touches the installation.

### Install as mod

**Build and install** builds the project and installs it as a Sunrise mod in `bin/x64/Sunrise/mods/<mod id>`. Sunrise loads it at the next game start. [Mods](../sunrise/mods.md) explains how Sunrise loads it.

## Pages in this section

The pages come in three groups:

- Start here: getting started and the interface.
- Guides: one task each, as numbered steps.
- How it works: the formats and the code behind Studio, for readers who want the detail.

## [Getting started](getting-started.md)

Start Studio, choose the game installation and create a first project.

## [The interface](interface.md)

The window frame, toolbar, editor areas, menus, panels and status bar of Studio.

## [Arrange the layout](layout.md)

Split, resize, swap, maximize and pop out editor areas, and reset the layout.

## [Open a map or mission](open-maps.md)

Open a whole map, add a mission's content to it, and choose which states and layers you see.

## [Use the camera](camera.md)

Orbit, pan and zoom, fly through a map like a player, and jump to a spawn point.

## [Find and open assets](find-assets.md)

Search and filter the asset browser, open an asset, follow its links, and go back and forward.

## [Hide and isolate objects](hide-and-isolate.md)

Hide objects and branches of the object tree, isolate a selection, and show everything again.

## [Move, rotate and scale objects](move-objects.md)

Move, rotate and scale placed objects and groups in a map, then undo or revert the change.

## [Edit trigger bounds](trigger-bounds.md)

Resize a mission trigger volume by changing its minimum and maximum corners, or move it.

## [Convert placement deltas](convert-deltas.md)

Turn byte deltas that only move objects into object edits.

## [Edit properties and bytes](edit-properties.md)

Change any asset through its decoded fields, its bytes or an exported file.

## [Create from a category](create-content.md)

Start new content as New or Clone from its category, pick or make each part, and edit an existing asset in a workflow.

## [Add a static prop](static-prop.md)

Create a new standalone static model from an OBJ, glTF or GLB file.

## [Import an original Blender asset](original-asset.md)

Export a model you made in Blender and import it with its materials and textures.

## [Edit an asset in Blender](blender-round-trip.md)

Install the Blender add-on, edit a full asset bundle in Blender and import the edits.

## [Import and edit textures](textures.md)

Create a texture from a PNG, or replace the pixels of an installed texture.

## [Edit materials](materials.md)

Read, change and copy a material, in Studio or in Blender.

## [Edit collision](collision.md)

Show collision, edit parts of a collision mesh, and move, change and add collision shapes.

## [Replace a skinned model](skinned-model.md)

Put new skinned geometry on an installed rig, or create a new entity on the Hob profile.

## [Edit animation controls](animation.md)

Export a clip's control channels to glTF, edit them in Blender and import them back.

## [Export a map to Blender](export-world.md)

Write the open map or mission as a shared world scene and open it in Blender.

## [Author map content](new-map.md)

Copy an installed destination as a new one, place content in it, change maps and missions, and ship the changes as a mod.

## [Place a World Import Bundle](world-import-bundle.md)

Place bubbles made in Blender into a new destination: statics, collision, lights, entities, triggers, doors, squads, creatures and sounds.

## [Edit CUI screens](cui.md)

Move, resize, add and remove UI widgets, change their text and bitmaps, and preview bindings.

## [Bind CUI values to mod settings](config-bindings.md)

Let players change a CUI layout value or comparison through a mod config setting.

## [Edit items and vendors](investment.md)

Browse the item and vendor catalog and change rarity, stats, perks, sockets, sales and prices.

## [Create items and vendors](create-items.md)

Clone items of any category and vendors, create exotic weapons, and edit items later.

## [Edit perk behavior](perk-behavior.md)

Build a new perk graph, or open an installed perk and save a patch.

## [Create an exotic weapon](exotic-weapon.md)

Model a weapon in Blender, export it with the add-on, and build an exotic weapon from it.

## [Guardians](guardians.md)

View the Titan, Hunter and Warlock bodies with a face, armor and a weapon, and export the whole guardian to Blender.

## [Enemies and NPCs](enemies.md)

Find enemies and NPCs, see their model and components, edit their configs, and copy an enemy into a squad.

## [Script a mission](mission-graph.md)

Create and edit mission scripts in the Mission Graph, as nodes or as Lua.

## [Play and export audio](audio.md)

Play and export game audio, and preview music compositions, playlists and transitions.

## [Connect to a running game](live.md)

Attach Studio to a running game to follow its camera, map, objects, animation and UI screens.

## [Wide-hash aliases](wide-hash-aliases.md)

Give a new native asset the 64-bit keys the game uses to find it.

## [Build and install a mod](build-and-install.md)

Build a project, install it as a Sunrise mod, and update a running game.

## [Cache settings](cache.md)

Turn the loading cache on or off, set its size limit and clear it.

## [Shortcuts and presets](shortcuts.md)

Every shortcut, its binding in each preset, and how to change a binding.

## [How Studio is built](architecture.md)

The libraries that make up Studio, what each one owns, its threads, and how to extend it.

## [How projects store edits](project-storage.md)

How a project stores its changes as differences from the installed game.

## [How a build works](build-pipeline.md)

How a build writes packages and patches, updates dependency records and manifests, and installs a mod.

## [Interchange formats](interchange.md)

What each export and import format holds, including Blender asset bundles and world scenes.

## [Native authoring profiles](authoring-profiles.md)

The exact game layouts Studio writes new geometry, materials, skins and animation controls for.

## [Static collision internals](collision-internals.md)

How Studio reads, draws, moves and writes baked Havok collision.

## [How Studio names assets](names.md)

Where asset, object and bubble names come from, how sure each one is, and how naming loads.

## [CUI layout internals](cui-internals.md)

How the CUI page composes screens, writes layout and content edits, evaluates bindings, draws text and matches game widgets.

## [Investment editing internals](investment-internals.md)

How item and vendor edits are written, and what new items, vendors, perks and string banks add to the game data.

## [Rendering and lighting](rendering.md)

How Studio draws game materials, decals, foliage and particles, and how it lights them.

## [Viewport performance](performance.md)

What the viewport keeps between frames and edits, so large maps stay fast to draw and edit.

## [The live link](live-link.md)

How Studio and a running game share camera, world, object, animation and UI screen data, the command link and the investment link.

## [Audio internals](audio-internals.md)

How Studio reads Wwise banks, mixes music timelines, times transitions and builds new sound and music banks.
