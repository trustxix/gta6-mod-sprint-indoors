# Changelog

All notable changes to this mod. Versions follow [semantic versioning](https://semver.org/); each release is a
`v<version>` tag that matches the `VERSION` file.

## 1.1.0

- The settings menu's own shortcut can be changed, in the menu: *Settings menu key* (Ctrl + a key, default F) and
  *Settings menu buttons* (two controller buttons held together, default RB + R3, or none). RB + R3 opened the menu
  while shooting from a car.

## 1.0.1

- Fixed not being able to sprint outdoors after using Focus. The *Lift indoor speed cap* setting caused it and isn't
  needed for sprinting indoors, so it's gone. A `LiftIndoorSpeedCap` line left in your ini is ignored.

## 1.0.0

First public release.

### Sprint indoors

- Sprint and run inside interiors and safe houses (keeps the `PCF_CanSprintInInterior` ped flag on).
- Run in shops (keeps `PCF_EnableShopSpeedRestrictions` off), and optionally lifts the indoor move speed cap.
- The flags are checked again four times a second, since scripts clear them; turning the mod off puts them back.
- On a game build other than 1.0.2.1 the flag ids are looked up in the running game.

### Hotel fast travel

- Built in: Bayside Apartments, The Y Hotel and Pegassi Residences (19 ways in, 14 ways out in all).
- Stand on an entrance facing in and a prompt with the hotel's name offers your room; at the room door (or an
  elevator or stair door) it offers the lobby. The prompt stays while you stand there and fades when you walk away.
- Pegassi Residences asks which penthouse floor (D-pad Down / Right / Up, or 1 / 2 / 3); from the sky garage
  elevators the same menu offers the lobby on D-pad Left / 4. While a menu or a prompt is up the D-pad doesn't reach the game
  (D-pad Down is the game's hide-HUD button), and a button pressed for the mod stays the mod's until it's let go.
- Bayside's apartment door offers both the lobby (D-pad Up / K) and the parking lot (D-pad Down / J).
- The Y Hotel's room door also offers the gym (D-pad Up / K); the gym's two elevators offer the lobby (D-pad Up / K)
  and the room (D-pad Down / J).
- Pressing Y (the game's elevator) hides the prompt there for 20 seconds.
- Off during story missions by default (`OffDuringMissions`; the mission check is new).
- A screen fade for the trip (the game's own, the mod's, or none).
- Any hotel can be turned off in `SprintIndoorsHotelFastTravel-hotels.ini`.

### Settings

- In-game settings menu: Ctrl+F, or RB+R3 on a controller. A notification after loading in says how to open it.
- Everything is also in `SprintIndoorsHotelFastTravel.ini`.
- Keeps the prompt above the game in borderless fullscreen.

### Setup

- `SprintIndoorsHotelFastTravel-Setup.exe` finds GTA VI and the ports (VODKA, larp family, MiniXS,
  victory-bogdy, darner), installs, updates and uninstalls, and edits the main settings.
- A VISE Luau edition (sprint indoors only) is installed where VISE is found and ViceHook isn't.
- Shows each port's ViceHook version (from `ViceHook.log`, or worked out from the DLL's exports) and flags ports with
  no ViceHook, or one older than 0.7.0, as needing it. It can download the latest ViceHook release from GitHub
  (checked against its published SHA-256) or add a `ViceHook.dll` or release zip you already have.

### For mod makers

- Developer Mode: a panel with your position and the nearest hotel spot, Ctrl+J to note where you stand, and an
  F1 menu that lists every spot and teleports to it.
