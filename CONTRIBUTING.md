# Contributing

Thanks for helping. Bug reports, new hotel spots and code are all welcome. AI coding agents: read
[AGENTS.md](AGENTS.md) too.

## Building

Needs Windows, Visual Studio 2022 or newer (or Build Tools) with **Desktop development with C++**, and the
**.NET SDK 8** or newer.

```bat
build.bat
```

It builds the plugin (`build\payload\SprintIndoorsHotelFastTravel.asi`), the setup
(`build\setup\SprintIndoorsHotelFastTravel-Setup.exe`) and the release zip (`release\`). The plugin compiles with
`/W4 /WX`, so a warning fails the build.

Output:

- `build\payload\`: `SprintIndoorsHotelFastTravel.asi`, the default ini files, `sprint_indoors_hotel_fast_travel.luau`
- `build\setup\SprintIndoorsHotelFastTravel-Setup.exe` (it carries the payload inside it)
- `release\SprintIndoorsHotelFastTravel-<version>.zip` (+ `.sha256`): the setup, a `manual-install` folder, README and LICENSE
- `release\SprintIndoorsHotelFastTravel-Setup.exe` (+ `.sha256`): the setup on its own, the main download

The version comes from the `VERSION` file and goes into the plugin, the setup and the zip name.

To try a build, copy `build\payload\SprintIndoorsHotelFastTravel.asi` into your port's `mods` folder and press
**Insert** in game (ViceHook reloads its plugins), or restart the game.

## Where things live

| Path | What |
| --- | --- |
| `src/plugin/SprintIndoorsHotelFastTravel.cpp` | Entry point and script loop. It `#include`s the `.inl` parts in order and builds them as one file |
| `src/plugin/vicehook.inl` | ViceHook exports, the `native<R>(id, args...)` helper, native wrappers, the per-frame `g_frame` |
| `src/plugin/settings.inl` | The ini settings, pad button names (`Pad::`), keyboard input |
| `src/plugin/sprint.inl` | Sprint indoors (the ped config flags) |
| `src/plugin/hotels.inl` | Hotel spots, zone checks, the mission check |
| `src/plugin/hotel_table.inl` | **The built-in hotels: every spot, landing, floor and Developer Mode name** |
| `src/plugin/prompt.inl` | The prompt, the floor menu and the trip (fade, teleport) |
| `src/plugin/tick.inl` | The per-frame hotel logic (`hotelTick`) |
| `src/plugin/devmode.inl` | Developer Mode: info panel, notes, the F1 spot menu |
| `src/plugin/settings_menu.inl` | The in-game settings menu (Ctrl + F) |
| `src/installer/` | The setup (C# WinForms, .NET Framework 4.8) |
| `src/vise/` | The VISE Luau version (sprint indoors only) |
| `config/` | The default ini files that ship |
| `docs/README-release.txt` | The README in the release zip |
| `tools/make-zip.ps1` | Zips the release (`build.bat` runs it) |
| `.gitlab-ci.yml`, `.gitlab/issue_templates/` | CI and the issue templates |

## Developer Mode

`DeveloperMode = true` in `SprintIndoorsHotelFastTravel.ini` is for building and checking hotel spots:

- A panel at the left shows where you stand, your heading, and the nearest hotel spot by name
  (`H3 Pegassi Residences, PH1 - Stairs (Door)`): how far it is, how far off your facing is, and whether you're on it.
- **Ctrl + J** (Ctrl + the fast travel key) writes where you stand to `SprintIndoorsHotelFastTravel-notes.txt`,
  numbered (`#1`, `#2` ...), with the nearest spot.
- **F1** (`DevMenuKey`) opens a list of every hotel's entrances, ways out, floors and landings: pick one to teleport
  there (no fade). It stays open until F1 again, and has a switch for the info panel.
- `ViceHook.log` gets a `perf:` line every 10 s: frames per second, and how long each part of the mod takes per
  frame (average, worst case, calls). Check it after any change that runs every frame.

Unnamed spots show as `E1`, `E2` ... (entrances) and `Room door`, `Way out 1` ... (ways out).

## Adding or fixing hotel spots

Spots go in `src/plugin/hotel_table.inl`. Each hotel is one entry written with C++20 designated initializers:

- Name every field (`.entrances = {...}`). No positional values.
- Keep the fields in the order `BuiltInHotel` declares them, or it won't compile. Leave out fields you don't need.
- A spot is `{x, y, z, heading}`. The heading is the game's, in radians, and it's the way the player faces when
  walking through (into the lobby, out of the room).

### Spot names

Names show only in Developer Mode (the F1 menu and the info panel). The player's prompt only ever shows the hotel
name. Use plain names, with levels as the building's own sign has them:

```
{Level} - {Place} - {Position} ({Kind})
```

| Part | Examples |
| --- | --- |
| Level | `L1` (lobby), `B1`, `P1`-`P4` (parking), `L6`, `SG1` (sky garage), `PH1`-`PH3` (penthouse) |
| Place | `Main Entrance/Lobby`, `Parking`, `Amenities`, `Stairs`, `Main`, `Sky Garage` |
| Position (optional) | `CL` / `CR` centre left / right, `SL` / `SR` side left / right |
| Kind | `Door`, `Elevator`, `Landing` |

For example `L1 - Main Entrance/Lobby - CL (Door)`, `PH1 - Stairs (Door)`, `SG1 - Sky Garage (Elevator)` and
`L1 - Outside Main Entrance (Landing)`. A building with no level sign can skip the level: `Lobby (Front Door)`.

## Reporting a spot

You don't need to build anything to report a new or broken spot:

1. Set `DeveloperMode = true` in `SprintIndoorsHotelFastTravel.ini` (in your port's `mods` folder) and start the game.
2. Stand on the spot, facing the way you'd walk through it (into the lobby, out of the room, toward the elevator).
3. Press **Ctrl + J** (Ctrl + your fast travel key). It writes your position and heading to
   `SprintIndoorsHotelFastTravel-notes.txt`, numbered (`#1`, `#2` ...), with the nearest known spot.
4. Open an issue. Say which hotel it is, what each note number is (for example "#3: PH2 stair door"), and attach the
   notes file.

The info panel at the left also shows the nearest spot, how far away it is, and whether you're on it, which helps
with "the prompt doesn't come up here" reports.

## Testing

The mod targets game build **1.0.2.1**: test on that build. Before opening a merge request:

- `build.bat` passes with no warnings.
- In game: sprint indoors works, and each hotel you touched offers the prompt where it should and lands where it
  should. If you changed it, check the floor menu, the sky garage elevator menu and the settings menu (Ctrl + F,
  RB + R3).
- Say in the merge request which port and ViceHook version you tested on.

## How it works

### Sprint indoors

GTA VI decides indoor movement with two ped script config flags (`ePedScriptConfigFlags`):

| Flag | Id (1.0.2.1) | Literal joaat | The mod sets it to |
| --- | --- | --- | --- |
| `PCF_CanSprintInInterior` | 535 | `0x3651C2F2` | on |
| `PCF_EnableShopSpeedRestrictions` | 507 | `0x711A97FB` | off |

The game keeps only the hashes of these names. They were found by hashing candidate names and matching them
against the game's own `parEnumData` table (`.rdata` RVA `0x061F04A0`, 1,116 records), checked on known
entries (`PCF_InfiniteStamina` = 540, `PCF_NoCriticalHits` = 209). GTA V's equivalent was
`PCF_IgnoreInteriorCheckForSprinting`, which GTA VI does not have.

The plugin finds the player with `PLAYER_PED_ID` and sets both flags with `SET_PED_CONFIG_FLAG`, checking them
again four times a second because scripts clear them (entering a safe house, missions, a character switch, a
respawn). It doesn't call `SET_PED_MAX_MOVE_BLEND_RATIO`: 1.0.0 did, every frame indoors, and after using Focus the
player couldn't sprint outdoors. The flags are enough without it. Turning it off with the hotkey restores the earlier flag values. On a build other than 1.0.2.1 it
looks both name hashes up in the running game's table (through ViceHook's `getGameBase`); what it can't find stays
off, and `ViceHook.log` says so.

Some larp builds load every `.asi` themselves as well as through ViceHook; the plugin makes sure only one copy runs.

### Hotel fast travel

Each frame the plugin checks whether the player stands on a hotel spot facing its saved heading, and shows the
prompt with ViceHook's overlay (`drawRect` / `drawText`). The pad is read through ViceHook's `getPadState` (Xbox
pads, and PlayStation pads under larp ports), which needs ViceHook 0.6.0 or newer. With an older ViceHook the
prompt is a notification and only the keyboard works. A trip fades out, moves the player with `SET_ENTITY_COORDS`
(asking the game to load the collision there first), and fades back in.

*Off during missions* reads ViceHook's story flow controller (`flowRun("ctl")`) and takes its "busy" field as the
sign of a running mission. That call stops the game for about a quarter of a second, so it only runs when the
player presses to fast travel (the screen fades right after), and the answer is kept for 10 seconds. The natives come from the community NativeDB.

## Releasing

1. Update `VERSION` and `CHANGELOG.md` (a `## <version>` section).
2. Commit, tag `v<version>` and push the tag. The GitLab pipeline (`.gitlab-ci.yml`) builds it and publishes a
   release: the setup, the zip and their checksums go to the package registry, and the notes come from the changelog. It needs a
   Windows runner with Visual Studio (C++) and the .NET 8 SDK. Every push and merge request is built too.

## Style and versions

- `.clang-format` and `.editorconfig` hold the style: 4 spaces, 120 columns, braces on the same line. The hotel
  table is laid out by hand and excluded from clang-format.
- Keep the ini files plain ASCII. The mod reads them with the Windows ini functions, which read a file without a
  BOM in the local code page, so a non-ASCII character can turn into garbage.
- Versions are semantic (`MAJOR.MINOR.PATCH`) and live in `VERSION`. A release is a `v<version>` tag that matches
  `VERSION` and has a section in `CHANGELOG.md`. CI rejects a release that doesn't.
