<!-- Backup of https://projectsunrise.dev/docs/sunrise/ -->

DOCUMENTATION

# Sunrise

The parts, settings and internals of Sunrise.

Sunrise is one DLL. It loads into the game and carries both a client mod and a local server. The game talks to that server as if it were the live service. No outside server is involved. In [co-op](co-op.md), one player’s Sunrise serves the others on the local network.

Start with [How Sunrise is built](architecture.md).

Conventions:

- A path like `src/server/bap/` is relative to the `Sunrise` folder of the [Sunrise repo](https://github.com/stanuwu/Sunrise).
- Most function and field names come from Sunrise, not Bungie. The game ships without them.
- Code is either a short excerpt from the source or C-like pseudocode.
- For how the game itself works, see [Destiny 2](../destiny-2/README.md).

November 16, 2026

## [How Sunrise is built](architecture.md)

The parts, threads and startup order of the Sunrise DLL.

November 16, 2026

## [Settings, logs and in-game tools](settings-and-logs.md)

The settings file, the log and its format, and the in-game menu.

November 16, 2026

## [From launch to orbit](boot-and-sign-in.md)

How the game reaches Sunrise, signs on, opens its BAP link and walks the boot steps to orbit.

November 16, 2026

## [Accounts, characters and saves](save-data.md)

How Sunrise stores the player's account and sends it to the game over the BAP link.

November 16, 2026

## [The Activity Host](activity-host.md)

How Sunrise loads the client into a destination and serves the activity link after that.

November 16, 2026

## [Co-op play](co-op.md)

How one Sunrise install hosts a shared session and others join it over the local network.

November 16, 2026

## [Client hooks](client-hooks.md)

Every hook Sunrise installs in the game client, what it does, and what retires it.

November 16, 2026

## [Mods](mods.md)

How Sunrise finds, orders, checks and loads mods, the folder and manifest a mod needs, mod config and cheat mods.
