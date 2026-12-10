<!-- Backup of https://projectsunrise.dev/docs/destiny-2/ -->

DOCUMENTATION

# Destiny 2

How Destiny 2 works: data formats, network protocols and engine systems.

These pages describe how the game works: its data formats, its network protocols and its engine systems. The facts come from reverse engineering the client that Sunrise runs on.

Every page is about PC build 86657, the build Sunrise uses. It is dated 2020-08-23, in Season of Arrivals, the last season before Beyond Light. Other builds differ, and layouts and ids may not carry over. [The build](the-build.md) has the details.

Conventions:

- Most function and field names are descriptive names, not Bungie’s. The game ships without most of its names.
- Offsets are in hex. Sizes are in bytes unless a page says bits.
- Data layouts are C-like structs. Logic is C-like pseudocode.
- A fact that is not proven is marked “unverified” or “unknown”.

For how Sunrise answers the game, see [Sunrise](../sunrise/README.md).

November 16, 2026

## [The build](the-build.md)

The Destiny 2 build Sunrise targets, its reference build, and how it differs from newer builds and Destiny 1.

November 8, 2026

## [Packages](packages.md)

The Tiger package format: file names, header, entry table, blocks, named tags, how the client registers packages, and how entries get loaded.

November 8, 2026

## [Tags, classes and definitions](tags-and-definitions.md)

Tag hashes, tag classes, loaded tags in memory, the definition registry, field descriptors and the bit-packed codec.

November 16, 2026

## [Items, characters and inventory](investment-data.md)

The account, character and item objects the client holds, and the package tables they point into.

November 16, 2026

## [Collections, vendors and other catalogs](content-catalogs.md)

The investment catalogs beyond items: collectibles, objectives, records, progressions, vendors, plug sets, map nodes, strings and icons.

November 16, 2026

## [Weapons and perks](weapons-and-perks.md)

How a weapon is put together from package data: sandbox perks, weapon type, fire rate tables, first-person presentation, firing effects, enemy weapons and sounds.

November 8, 2026

## [Behaviors](behaviors.md)

The compiled logic in the packages: object behaviors on entities, perk programs, unlock expressions and UI bindings. How each runs, and how to decompile and recompile it.

November 16, 2026

## [Activities and destinations](activities-and-destinations.md)

The activity and destination tables, how the client loads a level and picks a spawn point, how a mission is authored, public regions and waypoints.

November 16, 2026

## [The Activity Host protocol](activity-host-protocol.md)

How the client talks to the Activity Host: the envelope, the message ids, slots, and the Auth and Sense tables.

November 16, 2026

## [Network stack](networking.md)

The client's network protocols: SignOn, the bdLobby services, the web-service RPC, replicated objects, matchmaking and the peer transport.

November 8, 2026

## [Bootflow](bootflow.md)

The client's boot state machine: its 79 steps, how a step runs, and how it fails.

November 16, 2026

## [Rendering](rendering.md)

How package data drives the D3D11 renderer: TFX, scopes, stages, materials, lighting, shadows, fog, atmosphere, water and decorators.

October 15, 2026

## [Effects and particles](effects-and-particles.md)

How maps and entities place effects: particle nodes, the sequence player, particle locations, systems, emitters and their programs, and lens flares.

October 15, 2026

## [The UI format](ui-format.md)

How the game UI ships as package data and runs: screens, hierarchies, widget tables, bindings, layout, text, fonts and bitmaps.

November 16, 2026

## [World geometry and collision](world-geometry-and-collision.md)

Static map instances, culling, occlusion tomes, level of detail, baked Havok collision, entity physics, hitboxes and the collision filter.

November 16, 2026

## [Audio and music](audio-and-music.md)

The game's Wwise banks, destination music and the music sensor, music transitions, random playlists, switches, clip automation and 2D panning.

November 16, 2026

## [Actors and AI](actors-and-ai.md)

How client actors get commands and walk, the nav mesh, action kinds and rules, sequences, abilities, behavior programs, animation, the authored squad spawner, and the class definitions objects are built from.
