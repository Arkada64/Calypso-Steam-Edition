# Calypso Steam Edition

**Calypso Steam Edition is an early, alternative version of Calypso for online play over Steam.**
It is not normal Calypso. It is a fork of [TheEvilMF/Calypso](https://github.com/TheEvilMF/Calypso) 1.1.6.
The game files are 1.06. It is early work: features may break or change.

## Changes from the regular fork (Calypso-Moddable 1.1.2)

- **Updated to Calypso 1.1.6.** It merges the upstream 1.1.6 source and the 1.06 game program.
- **Online play uses Steam only.** The launcher sets `PS3_NET_ONLINE=1`, `PS3_NET_LAN=none` and
  `PS3_NET_STEAM=1` when Online is on. The custom Server setting and the Steam P2P test setting are removed.
- **Steam backend added.** `ps3recomp/libs/network/np_steam.c`, `np_steam.h` and `np_steam_sdk.cpp` send
  room lists and game packets through Steam Lobby and SteamNetworkingSockets. The runtime must be built with
  `-DCALYPSO_STEAM_SDK=ON`.
- **Built-in AI driver changes.** See the list below. The regular fork did not have these changes.
- **Own update target.** `Paths.UpdateServer` points at this repository's GitHub releases
  (`Arkada64/Calypso-Steam-Edition`).
- **Kept from the regular fork:** mods can stay on for online play (every player in a room needs the same mods),
  the separate `CalypsoModdable.exe` launcher, passworded rooms, the Warthog and Laser Pistol unlocks, and the
  splash skip.

## Changes from stock Calypso 1.1.6

Stock Calypso uses its own master server. This edition changes it in these places:

- Steam backend and Steam-only launcher settings.
- Mods no longer call `np_vlan_keep_off()`, so mods can be used online when every player has the same mods.
- Passworded rooms are back in `tm_lobby.cpp` (`Room password`, `TM_ROOM_PASSWORD`).
- `twistedmetal/src/tm_bots.cpp` has the built-in bot AI changes.
- `twistedmetal/src/tm_polish.cpp` skips the startup splashes and unlocks the Warthog and Laser Pistol.
- `twistedmetal/src/tm_newcars.cpp` keeps the Warthog unlocked.
- The launcher is built as `CalypsoModdable.exe` with its own update key and update target.

## Built-in AI driver changes

These changes apply to every computer driver. They are built into the engine (`twistedmetal/src/tm_bots.cpp`);
no mod folder is needed. They are not tied to difficulty.

- **Turbo stays full:** the bot's turbo tank is refilled to 1.0. A bot also uses turbo to catch up to a far foe.
- **Slow health trip:** while a bot drives to a health truck (AI mode 2), gas is capped at 0.50, turbo is off,
  and it brakes above speed 13.
- **More aggressive fights and weapons:** the bot hunts the nearest foe in every match, stays on the attack,
  flees only below 16% health or when not chased, and gets a title AI skill value of 0.80 when a foe is within 120.
- **Turbo ram:** when a foe is close, in front and aligned, the bot steers into it and holds gas and turbo.
- **Pathing and walls:** custom steering is blended with the title's road steering. A stall check (low speed or
  low movement while gas is held) triggers a short reverse to get off walls and obstacles.

## Steam backend

- `np_vlan.c` hands every public call to the Steam backend while `PS3_NET_STEAM=1`.
- With CMake `-DCALYPSO_STEAM_SDK=ON`, the real backend is `np_steam_sdk.cpp` using the Steamworks SDK headers.
  Put the SDK `public` folder (the one with `steam/steam_api.h`) at `sdk/steamworks`, or pass
  `-DCALYPSO_STEAM_SDK_DIR=<folder>`. Without that switch, `np_steam.c` is a stub that sends nothing.
- The runtime and game also need the SDK import library `steam_api64.lib`. Put `steam_api64.dll` beside
  `TwistedMetal.exe`. App ID 480 (Spacewar); `steam_appid.txt` with `480` is written into the working folder.
  Steam must be running and signed in.
- Each player's virtual address `10.77.x.y` comes from a hash of their SteamID64. A room host publishes its room
  in a Steam Lobby (`game=CalypsoModdable`). Room searches become Steam lobby list requests. Title packets go over
  SteamNetworkingSockets (`ConnectP2P`), with Valve relay fallback when a direct path fails.
- Connection quality: connected = 5 bars, connecting = WAIT, failed = NO WAY. RTT is not measured (-1).
- Steam may use Valve relay servers when a direct connection fails. It is not always pure peer to peer.

## Current state

- **Builds checked on Windows:** the runtime library, the 1.1.6 game engine and the launcher were built with
  exit code 0. The engine contains the `[bots]` and `[unlock]` changes and Steam networking symbols.
- **Launcher dry run checked:** in the play copy, `--dry-run --env` exited with code 0 and printed
  `PS3_NET_ONLINE=1`, `PS3_NET_LAN=none` and `PS3_NET_STEAM=1`.
- **Release manifest checked:** the play copy's `release.json` had 0 missing files and 0 size mismatches.
- **Not checked in a live game:** bot behavior, turbo ram, wall escape, health-truck slowdown, Warthog and Laser
  Pistol in the menus, Steam online play with two accounts, lobby visibility, host change and real gameplay traffic
  are not tested. The launcher pages were not viewed.
- **Limited or not implemented:** passworded rooms are a lobby-level plain-text check, not a secure lock.
  The Steam SDK backend is for Windows; other platforms fall back to the `np_steam.c` stub.
- The game files are not in this repository. You need your own 1.06 disc data.
- A separate engine-only AI mod for normal Calypso 1.1.6 is not part of this repository.

## Build

This is for Windows. You need Python 3.11 or newer, Rust, LLVM (`clang-cl`), CMake, Ninja, Visual Studio 2022
Build Tools for C++, the .NET SDK for the launcher, and the Steamworks SDK at `sdk/steamworks`.

Run the setup, then build the runtime and engine and publish the launcher. `tools/build_rust.bat` passes
`-DCALYPSO_STEAM_SDK=ON` to the runtime build. Put `steam_api64.dll` beside `TwistedMetal.exe`.
The build steps are also in the main `README.md` and in `tools/build_runtime.bat` and `tools/build_rust.bat`.
For a play copy, see `tools/make_copy.ps1`.

## Licence and credits

**Calypso Steam Edition and the Calypso part of it are free under the MIT License.** The full licence text is in
[LICENSE](LICENSE), with copyright `2026 Calypso contributors`. The Steam backend, AI changes and other fork
changes are under the same MIT License. The upstream Calypso project is by TheEvilMF and contributors.

The port stands on MIT-licensed work by Ned Heller (sp00nznet) and contributors: [ps3recomp](https://github.com/sp00nznet/ps3recomp)
and [twistedmetal](https://github.com/sp00nznet/twistedmetal). Other parts keep their own licences. See
[CREDITS.md](CREDITS.md), `ps3recomp/LICENSE`, `twistedmetal/LICENSE` and the licence files in the
`ps3recomp/third_party` folders. Do not remove these notices when you share copies.
