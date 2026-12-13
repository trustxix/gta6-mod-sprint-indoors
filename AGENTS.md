# Notes for AI coding agents

Read [CONTRIBUTING.md](CONTRIBUTING.md) first: how to build, where things live, the spot naming format and how
to test. These rules come from mistakes already made on this project.

## Rules

1. **Ask before calling a state-changing game function on a live game.** Read-only calls are fine. Anything that
   changes the world (removing a blip, moving or freezing the player, fades) needs the user's OK first, and only
   with functions whose arguments you're sure of. `REMOVE_BLIP` was once called with a value where the game
   expected a pointer, and it crashed the game.
2. **Hotel table fields stay named and in order.** In `src/plugin/hotel_table.inl`, every entry uses designated
   initializers (`.exits = {...}`) in the order `BuiltInHotel` declares the fields. Never positional values:
   removing one field once shifted every value after it.
3. **Keep ini files ASCII.** `config/*.ini` are read with `GetPrivateProfileStringW` and have no BOM. No em dashes,
   curly quotes or other non-ASCII characters.
4. **Escape `&` in `build.bat` as `^&`.** A bare `&` splits the command line (the mod's name has one), and an
   `echo` with it then runs half the line as a command.
5. **Spot names are for Developer Mode only.** `entranceName`, `exitName`, `downName`, `floorName` and the like
   show in the F1 menu and the info panel. The player's prompt shows only the hotel name. Follow the naming format in
   CONTRIBUTING.md.
6. **Build with `build.bat`, then test in game.** A clean build (it uses `/W4 /WX`) isn't proof. Tell the user what
   to check in game, and don't call a change done before then.

## Also worth knowing

- The `.inl` files are one unity build, included in order from `SprintIndoorsHotelFastTravel.cpp`. A part can only
  use what the parts before it define.
- `near` and `far` are Windows macros: don't use them as names.
- Call natives with `native<R>(id, args...)` in `vicehook.inl`. The game state for the frame (player, position,
  heading, loading screen, time) is in `g_frame`: use it instead of reading it again.
- Controller buttons have names in `Pad::` (`settings.inl`). Don't write raw XINPUT bits.
- With the user's OK, the ViceHook console can reload plugins without a restart: write `reload` to
  `<mods>\ViceConsole.run`. It only runs while the game is running (not paused).
- The mission check (`OffDuringMissions`) is a guess based on the story flow controller's "busy" field. Don't
  present it as reliable.
- **Never poll `flowRun`.** `flowRun("ctl")` stops the game for ~270 ms. Polling it every 2 s made the game stutter;
  it now runs only on a fast travel press. Use the Developer Mode `perf:` log line to time anything per-frame.
