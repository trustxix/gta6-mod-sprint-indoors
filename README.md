# ![Sprint Indoors & Hotel Fast Travel](docs/images/logo.png)

Two quality-of-life features for GTA VI story mode on the PC ports:

- **Sprint indoors**: run and sprint inside interiors, safe houses and shops, instead of the forced walk.
- **Hotel fast travel**: skip the elevator. Jump from a hotel lobby to your room and back.

**[Download the latest release](https://gitlab.com/Derksniff/gta6-sprint-indoors-hotel-fast-travel/-/releases)**
· [Quick start](#quick-start) · [Preview](#preview) · [Compatibility](#compatibility) · [Controls](#controls) · [Troubleshooting](#troubleshooting) · [Settings](#settings)

## Quick start

You need GTA VI on PC with a port that runs it (VODKA, LarpCity, MiniXS, ...). Made for game build **1.0.2.1**.

Then:

1. Download **SprintIndoorsHotelFastTravel-Setup.exe** from the
   [releases page](https://gitlab.com/Derksniff/gta6-sprint-indoors-hotel-fast-travel/-/releases). (The
   `SprintIndoorsHotelFastTravel-<version>.zip` there has the same setup, plus the files to [install by hand](#installing-by-hand).)
2. Run it. If Windows says *"Windows protected your PC"*, press
   **More info**, then **Run anyway** ([why](#smartscreen-and-antivirus-warnings)).
3. The setup finds your game and ports by itself. If a port doesn't have [ViceHook](https://github.com/0x000NULL/vicehook)
   yet (the mod runs on it), press **Download** in the ViceHook row and the setup fetches it for you. Make sure your
   port is ticked and press **Install**.
4. Start the game. Once you're in the world, a notification says *Sprint Indoors settings: Ctrl + F (pad: RB + R3)*.

That's it: walk into any building and sprint. For fast travel, walk into one of the [hotels](#hotel-fast-travel).

<!-- screenshot: docs/images/setup.jpg: the setup window with a port ticked -->

If the game was already running, press **Insert** in game (ViceHook reloads its plugins) or restart it.

## Preview

**Hotel fast travel**

![Fast travel at Pegassi Residences: the lobby door, the floor menu, the penthouse, and back down from its elevator](docs/images/fast-travel.mp4)

**Sprint indoors**

![Sprinting through a hotel corridor](docs/images/sprint-indoors.mp4)

## Compatibility

| | |
| --- | --- |
| **Game** | GTA VI on PC through a port, game build **1.0.2.1**, story mode only |
| **Needs** | [ViceHook](https://github.com/0x000NULL/vicehook) **0.7.0** or newer (tested on 0.9.0). The setup can download it for you, and Kerosene and Bogdy Menu include it. On older versions the prompt's keys also reach the game, and before 0.6.0 the prompt is a notification with keyboard only |
| **Controllers** | Xbox pads (and Steam Input / DS4Windows). PlayStation pads under the larp-based ports |
| **Other mods** | Works alongside **Kerosene** (tested together) |
| **Installing** | Every port below is found and installed **automatically** by `SprintIndoorsHotelFastTravel-Setup.exe` (see [Quick start](#quick-start)). You can also [install by hand](#installing-by-hand) |

| Port | Status |
| --- | --- |
| [VODKA](https://github.com/skuza-oss/vodka) | ✅ Tested |
| LarpCity | ✅ Tested |
| larp (CNF), Gimmzy, larp-amd, larp-xmem, Nerr | Should work (runs ViceHook, like LarpCity), not tested yet |
| [MiniXS](https://github.com/Androtim/MiniXS) | Should work (runs ViceHook), not tested yet |
| [victory-bogdy](https://github.com/ByBogdy/victory-bogdy), VIctory, foxhound | Should work (runs ViceHook), not tested yet |
| darner | Should work (runs ViceHook), not tested yet |
| Ports with [VISE](https://github.com/letilav0/VISE) only | Sprint indoors only (the Luau version; no hotel fast travel) |

Tried it on a port marked "not tested yet"? Please [open an issue](https://gitlab.com/Derksniff/gta6-sprint-indoors-hotel-fast-travel/-/issues)
and say whether it worked, so this table can be updated.

## Controls

| What | Keyboard | Controller |
| --- | --- | --- |
| Fast travel (when the prompt is up) | **J** | **D-pad Down** |
| Second choice on a prompt (e.g. Bayside: up to the lobby) | **K** | **D-pad Up** |
| Pick a floor (Pegassi Residences) | **1 / 2 / 3** (lower / middle / upper) | **D-pad Down / Right / Up** |
| Lobby, from the sky garage elevator's floor menu | **4** | **D-pad Left** |
| Close the floor menu | **Backspace** | **B** |
| Settings menu | **Ctrl + F** | **RB + R3** (right stick click) |

All of these can be changed in the settings.

## Hotel fast travel

Walk into a hotel lobby, facing in, and a prompt comes up with the hotel's name: press **J** (or **D-pad Down**) to
go up to your room. Step out of the room (or up to one of its elevators or stair doors) and it offers the lobby.

- The prompt stays while you stand at the door, and fades when you walk away.
- It only asks when you face the way you'd go in, not when you walk past or out.
- At a stair door it asks at most once every 30 seconds, so walking down a stairwell asks once.
- **Y** is the game's own elevator. Pressing it near a hotel's elevator hides the prompt there for 20 seconds.
- It's off while a story mission is running (see *Off during missions* in the settings).

All three hotels work straight away, wherever your character lives:

| Place | Ways in | Ways out |
| --- | --- | --- |
| Bayside Apartments | 3 lobby doors | the apartment door: up to the lobby, down to the parking lot |
| The Y Hotel | 3 lobby entrances | the room door: down to the lobby, up to the gym; the gym's two elevators: up to the lobby, down to the room |
| Pegassi Residences (penthouse) | 13: street doors on two levels, the parking elevator, level 6 | 10: the penthouse elevator and stairs on three levels, the sky garage elevators |

At Pegassi Residences, going up asks which penthouse floor you want. The sky garage elevators show the same menu,
with the lobby added. While the menu is up the D-pad doesn't reach the game (so your phone stays away), and it
stays until you choose, cancel, press **Y** or walk away.

![The "Choose a floor" menu at Pegassi Residences](docs/images/floor-menu.jpg)

## Settings

In game, press **Ctrl + F** (or **RB + R3** on a controller) to open the settings menu. Use the arrow keys or
D-pad to move, **Enter / A** to change a setting and **Esc / B** to close. Changes save straight away.

![The in-game settings menu (Ctrl + F)](docs/images/settings-menu.png)

You can also change settings in the setup (tick your port and press **Settings**), or edit
`SprintIndoorsHotelFastTravel.ini` in your port's `mods` folder with Notepad. After editing the file, press
**Insert** in game or restart.

| Setting (ini key) | Default | What it does |
| --- | --- | --- |
| `Enabled` | `true` | Master switch |
| `SprintIndoors` | `true` | Sprint and run inside interiors and safe houses |
| `RunInShops` | `true` | Lift the walking speed limit in shops |
| `ToggleKey` | `none` | A hotkey to turn the mod on and off (`F1`-`F24`, `NUMPAD0`-`9`, `HOME`, a letter, ...) |
| `Notifications` | `true` | Messages in game: the settings hint after loading in, and when the hotkey turns the mod on or off |
| `LoadHint` | `true` | After loading in, a notification saying how to open the settings (it also shows the mod is running) |
| `SettingsKey` | `F` | The settings menu opens with Ctrl + this key |
| `SettingsButtons` | `RB+RS` | ...and with these two controller buttons held together (`none` = keyboard only). In the menu: pick *Settings menu buttons*, hold the two buttons you want, then let go |
| `FastTravel` | `true` | Hotel fast travel |
| `OffDuringMissions` | `true` | No fast travel while a story mission is running |
| `FastTravelKey` | `J` | Keyboard key for the prompt (`none` = keyboard off) |
| `FastTravelButton` | `DPAD_DOWN` | Controller button for the prompt: `A` `B` `X` `Y` `LB` `RB` `LT` `RT` `DPAD_UP/DOWN/LEFT/RIGHT` `MENU` `VIEW` `LS` `RS` `none` |
| `FastTravelUpKey` | `K` | Key for a prompt's second choice |
| `FastTravelUpButton` | `DPAD_UP` | ...and its controller button |
| `PromptStyle` | `minimal` | `minimal` (text low on the right) or `card` (a small panel) |
| `TravelFade` | `game` | The fade when you fast travel: `game`, `overlay` or `off` |
| `OverlayOnTop` | `true` | Keep the prompt above the game in borderless fullscreen |

`SprintIndoorsHotelFastTravel-hotels.ini` can turn a hotel off: under `[Built-in hotels]`, add a line like
`The Y Hotel = off`.

## Updating and uninstalling

- **Update:** download the new release and run its setup. Your settings are kept (untick *Keep my settings* to reset
  them).
- **Uninstall:** run the setup, tick the port and press **Uninstall**. Or delete the `SprintIndoorsHotelFastTravel`
  files from the port's `mods` folder.

## Troubleshooting

**No "Sprint Indoors settings" message in game.**
If `LoadHint` and `Notifications` are on, ViceHook isn't running in that port. Check that `ViceHook.dll` is in the port's `mods` folder, next to
`SprintIndoorsHotelFastTravel.asi`. The setup's list shows which ports have ViceHook, and its **Download** button installs it.

**It loaded, but there's no prompt at a hotel.**
Walk in facing into the lobby, not sideways. Check that *Fast travel* is on, and that you're not on a mission. If
you get a phone-style notification instead of the prompt, your ViceHook is older than 0.6.0: update it for the
on-screen prompt and controller support.

**"This game build isn't supported."**
The mod is made for game build 1.0.2.1. On other builds it tries to find what it needs, and switches off what it
can't find.

**A mission wants me to walk, but I can run.**
Set a `ToggleKey` and switch the mod off for that mission.

**Something else.**
Open an issue and attach `ViceHook.log` from your port's `mods` folder (it has a `[SprintIndoorsHotelFastTravel]`
line with the version and game build).

### SmartScreen and antivirus warnings

The setup isn't code-signed (a signing certificate costs money every year), so Windows SmartScreen may say
*"Windows protected your PC"* the first time you run it:

| 1. Press **More info** | 2. Press **Run anyway** |
| --- | --- |
| ![SmartScreen's "Windows protected your PC" with the More info link](docs/images/smartscreen-more-info.png) | ![SmartScreen showing the app name and the Run anyway button](docs/images/smartscreen-run-anyway.png) |

Some antivirus programs also flag the mod itself. An `.asi` is a DLL that loads into the game and changes it while it runs, which is what game mods do and
also what some malware does. The full source is in this repository, and each release is built from it with `build.bat`.

To check your download is the published one, compare its hash with the `.sha256` file next to it on the release
page:

```powershell
Get-FileHash .\SprintIndoorsHotelFastTravel-Setup.exe -Algorithm SHA256
Get-FileHash .\SprintIndoorsHotelFastTravel-1.1.0.zip -Algorithm SHA256
```

## Installing by hand

The setup finds these ports by itself. To install by hand instead, copy the files from the zip's `manual-install\mods` folder
into the port's mods folder:

| Port | Mods folder |
| --- | --- |
| [VODKA](https://github.com/skuza-oss/vodka) | `<vodka.exe folder>\mods` |
| LarpCity / larp (CNF), Gimmzy, larp-amd, larp-xmem, Nerr | `<larp folder>\mods` (the folder with `bin\larp.exe`) |
| [MiniXS](https://github.com/Androtim/MiniXS) | `<MiniXS.exe folder>\mods` (or the folder above `bin`) |
| any larp-based port | `%LOCALAPPDATA%\larp\mods` |
| [victory-bogdy](https://github.com/ByBogdy/victory-bogdy), VIctory, foxhound | `%LOCALAPPDATA%\victory\mods` |
| darner | `%LOCALAPPDATA%\darner\mods` |

For a port with VISE and no ViceHook, copy `manual-install\scripts\sprint_indoors_hotel_fast_travel.luau` into VISE's scripts
folder (the setup does this by itself). Where ViceHook is there too, the plugin covers it: don't add the Luau script.

## Known limits

- The game doesn't tell mods where your character lives, so every hotel works all the time.
- Sprinting indoors stays on during missions that make you walk. Set a `ToggleKey` to
  switch the mod off for those.
- *Off during missions* reads the game's story progress to tell when a mission is running. It's new and may miss
  some missions. Don't fast travel during a mission that expects you to walk through the hotel.
- Story mode only.

## Contributing

Found a spot where the prompt should come up but doesn't, or want to add a hotel? See
[CONTRIBUTING.md](CONTRIBUTING.md). It covers reporting a spot with Developer Mode (no coding needed), building from
source, and how the mod works.

## Credits

- [ViceHook](https://github.com/0x000NULL/vicehook) (plugin API) and its NativeDB (from ScriptHook VI, CC BY 4.0)
  for the native ids.
- [VISE](https://github.com/letilav0/VISE) for its research notes on GTA VI's ped flags and natives.
- [GameplayFixesV](https://github.com/SuleMareVientu/GameplayFixesV-ScriptHookV) for the GTA V approach.

## Disclaimer

> [!warning]
> **This is an unofficial fan-made mod.** It is not made, endorsed or supported by Rockstar Games or Take-Two
> Interactive, and it is not affiliated with them. Grand Theft Auto and GTA are their trademarks. The mod contains
> no game files or assets: it only changes how the running game behaves, in **story mode only**.
> **Use it at your own risk.**

## License

MIT. See [LICENSE](LICENSE).
