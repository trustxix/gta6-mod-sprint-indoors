SPRINT INDOORS & HOTEL FAST TRAVEL
==================================

Small comforts for GTA VI story mode:
  - sprint and run inside interiors, safe houses and shops
  - fast travel between a hotel's lobby and your room

Works on the PC ports that can run ViceHook: VODKA, MiniXS, LarpCity, larp-amd, larp-xmem, Gimmzy,
victory-bogdy (and VIctory, darner, Nerr). Made for game build 1.0.2.1.


NEEDS
-----
ViceHook 0.7.0 or newer in your port's mods folder. If you use Kerosene or Bogdy Menu, you already have it.
If not, the setup's Download button in the ViceHook row gets it for you (from
https://github.com/0x000NULL/vicehook, checked against its published checksum).


INSTALL
-------
1. Run SprintIndoorsHotelFastTravel-Setup.exe.
2. It finds GTA VI and the ports on your PC. Tick the port(s) to install to.
   (Not listed? "Add a port folder..." and pick the port's folder.)
3. Press Install, then start the game. Once you are in the world, a notification says
   "Sprint Indoors settings: Ctrl + F (pad: RB + R3)".

If the game is already running, press Insert in game so ViceHook reloads its plugins.

Windows SmartScreen may warn about an unknown publisher, because the setup isn't code-signed (a signing
certificate costs money every year): "More info" > "Run anyway". Some antivirus programs flag the .asi too:
it is a DLL that loads into the game and changes it while it runs, which is what game mods do. The full source
is public, and each release's page has a .sha256 file for the zip and the setup so you can check your download
(PowerShell: Get-FileHash SprintIndoorsHotelFastTravel-<version>.zip).


SETTINGS
--------
Easiest: run SprintIndoorsHotelFastTravel-Setup.exe, tick the port(s) and press Settings. You can switch each
option on or off and pick a hotkey there; it saves to SprintIndoorsHotelFastTravel.ini in each ticked port.
Settings you pick before installing are used for the install.

Or edit SprintIndoorsHotelFastTravel.ini in the port's mods folder yourself:

  Enabled             = true    master switch
  SprintIndoors       = true    sprint and run inside interiors and safe houses
  RunInShops          = true    no walking speed limit in shops
  ToggleKey           = none    hotkey to turn the mod on/off (e.g. NUMPAD9)
  Notifications       = true    messages in game: the settings hint after loading in, and when the hotkey toggles the mod
  LoadHint            = true    after loading in, a notification saying how to open the settings menu
  SettingsKey         = F       the settings menu opens with Ctrl + this key
  SettingsButtons     = RB+RS   ...and with these two controller buttons held together (none = keyboard only)
  FastTravel          = true    hotel fast travel (below)
  OffDuringMissions   = true    no hotel fast travel during story missions
  FastTravelKey       = J       keyboard key for the prompt
  FastTravelButton    = DPAD_DOWN  controller button for the prompt (A, B, X, Y, LB, RB, DPAD_UP, ...)
  FastTravelUpKey     = K       where a prompt offers two places, picks the top line (e.g. Bayside: the lobby)
  FastTravelUpButton  = DPAD_UP
  PromptStyle         = minimal minimal (text only) or card (a small panel)
  TravelFade          = game    the fade during the trip: game, overlay or off

Edit, save, then press Insert in game (or restart).



HOTEL FAST TRAVEL
-----------------
Walk into a hotel lobby and a prompt comes up: press J (or D-pad Down) to go straight to your room.
Walk out of the room and it offers the lobby. At a hotel with several floors, a floor menu asks which one.

Built in, working straight away: Bayside Apartments, The Y Hotel, Pegassi Residences.

The prompt stays up while you stand at the door facing it, and fades when you walk away. It only asks
when you walk in through an entrance, out of your room, or up to an elevator or stair door. In game,
Ctrl + F (or RB + R3) opens the settings menu.
The on-screen prompt and the controller button need ViceHook 0.6.0 or newer. With an older
ViceHook the prompt is a notification and only the keyboard works.


INSTALL BY HAND
---------------
Copy manual-install\mods\SprintIndoorsHotelFastTravel.asi, SprintIndoorsHotelFastTravel.ini and SprintIndoorsHotelFastTravel-hotels.ini into the mods folder that has
ViceHook.dll:

  VODKA                                   <VODKA folder>\mods
  LarpCity, Gimmzy, larp-amd, larp-xmem   <larp folder>\mods        (the folder with bin\larp.exe)
  any larp-based port                     %LOCALAPPDATA%\larp\mods
  MiniXS                                  <MiniXS folder>\mods
  victory-bogdy, VIctory                  %LOCALAPPDATA%\victory\mods
  darner                                  %LOCALAPPDATA%\darner\mods

Using VISE and no ViceHook: copy manual-install\scripts\sprint_indoors_hotel_fast_travel.luau into VISE's
scripts folder.


UNINSTALL
---------
Run the setup, tick the port, press Uninstall. Or delete SprintIndoorsHotelFastTravel.asi and SprintIndoorsHotelFastTravel.ini.
Uninstall keeps SprintIndoorsHotelFastTravel-hotels.ini if you saved hotels in it.


PROBLEMS
--------
ViceHook.log in the mods folder has a [SprintIndoorsHotelFastTravel] line when the mod starts, with the version
and the game build. Include it when you report a problem.

Missions that make you walk on purpose may now let you run: set a ToggleKey to switch the mod off.


DISCLAIMER
----------
An unofficial fan-made mod, not made, endorsed or supported by Rockstar Games or Take-Two Interactive and
not affiliated with them. Grand Theft Auto and GTA are their trademarks. It contains no game files or assets
and only changes how the running game behaves, in story mode. Use it at your own risk.
