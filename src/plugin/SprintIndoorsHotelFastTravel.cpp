// Sprint Indoors & Hotel Fast Travel: small comforts for GTA VI story mode. Sprint and run inside interiors, safe houses and shops,
// and fast travel between a hotel's lobby and your room.
//
// A ViceHook .asi plugin for the GTA VI PC ports (VODKA, MiniXS, LarpCity, larp-amd, larp-xmem, Gimmzy,
// victory-bogdy and any other layer ViceHook runs under). Drop
// SprintIndoorsHotelFastTravel.asi and SprintIndoorsHotelFastTravel.ini beside ViceHook.dll in the port's mods folder (the
// installer, src/installer, does this).
//
// How it works: GTA VI stops the player sprinting indoors unless the ped script config flag
// PCF_CanSprintInInterior is set, and slows the player down in shops while
// PCF_EnableShopSpeedRestrictions is set. The plugin keeps the first one on and the second one
// off for the player ped. Optionally it also lifts the per-frame max move blend ratio indoors
// (3.0 = sprint) in case a script caps it.
//
// Flag ids (ePedScriptConfigFlags, game_scarlett_master.exe 1.0.2.1): the names are only in the
// game as literal joaat hashes, cracked and checked against the game's own parEnumData table:
//   PCF_CanSprintInInterior          0x3651C2F2 -> 535
//   PCF_EnableShopSpeedRestrictions  0x711A97FB -> 507
// On another build the plugin looks the hashes up in the running game's table instead.
//
// Hotel fast travel: built-in hotels (hotel_table.inl) and any added by hand in SprintIndoorsHotelFastTravel-hotels.ini
// (Developer Mode's Ctrl + FastTravelKey notes spots in SprintIndoorsHotelFastTravel-notes.txt). Standing on an entrance or a way out, facing in, puts up a prompt that stays
// while you do; the fast travel key or pad button then moves the player with SET_ENTITY_COORDS.
//
// The code is split into .inl parts, #included below in order and built as this one file (see each part's header).
//
// ViceHook's exports are looked up at run time, so the plugin needs no ViceHook.lib to build.

#include <windows.h>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <type_traits>

#include "version.h"

namespace {

#include "vicehook.inl"
#include "flags.inl"
#include "settings.inl"
#include "sprint.inl"
#include "hotels.inl"
#include "prompt.inl"
#include "devmode.inl"
#include "tick.inl"
#include "overlay.inl"
#include "settings_menu.inl"

void scriptMain() {
    resolveFlags();
    bool liftNative = !vh.nativeExists || vh.nativeExists(N_SET_PED_MAX_MOVE_BLEND_RATIO);
    vlog("v" MOD_VERSION_STR " started (enabled=%d, sprint=%d, shops=%d, speedcap=%d, togglekey=0x%02X, "
         "fasttravel=%d key=0x%02X pad=0x%X, pad state %s, overlay %s)",
        cfg.enabled, cfg.sprintIndoors, cfg.runInShops, cfg.liftMoveCap && liftNative, cfg.toggleKey, cfg.fastTravel,
        cfg.fastTravelKey, cfg.padButton, vh.getPadState ? "yes" : "no (ViceHook before 0.6.0)",
        vh.drawText ? "yes" : "no");
    vlog("ViceHook features: pad %s, overlay %s, key blocking %s, story flow %s", vh.getPadState ? "yes" : "no",
        vh.drawText ? "yes" : "no", vh.blockGameKey ? "yes" : "no", vh.flowRun ? "yes" : "no");
    if (cfg.fastTravel || cfg.devMode) loadHotels();  // else the settings menu loads them when fast travel turns on

    ULONGLONG nextFlagCheck = 0;
    bool announced = !cfg.notifications;
    for (;;) {
        {
            PerfScope perf(kPerfRead);
            readFrame();
        }
        const Ped& p = g_frame.ped;
        // Say it's loaded once the player is in the world (a notification during a loading screen goes unseen).
        if (!announced) {
            if (p.valid()) {
                announced = true;
                // One notification (ViceHook's are one line, about 60 characters): how to open the settings, which
                // also says the mod is running. The version is in ViceHook.log.
                if (g_flagCanSprint < 0 && g_flagShopSpeed < 0)
                    notify("Sprint Indoors: this game build isn't supported");
                else if (!cfg.enabled)
                    notify("Sprint Indoors is off. Settings: Ctrl + F (pad: RB + R3)");
                else if (cfg.loadHint)
                    notify("Sprint Indoors settings: Ctrl + F (pad: RB + R3)");
            }
        }

        {
            PerfScope perf(kPerfSettings);
            settingsTick(g_frame.now);
        }
        if (InterlockedExchange(&g_input.togglePending, 0)) {
            cfg.enabled = !cfg.enabled;
            if (!cfg.enabled) restore();
            nextFlagCheck = 0;
            if (cfg.notifications) notify(cfg.enabled ? kModName ": ON" : kModName ": OFF");
            vlog("toggled %s", cfg.enabled ? "on" : "off");
        }

        if (!cfg.enabled) {
            if (g_trip.phase && g_trip.game) gameFadeIn();  // never leave the screen black
            if (g_trip.frozen && p.valid()) freezePlayer(p, false);
            g_trip = Trip{};
            g_offer = Offer{};
        }
        if (cfg.enabled) {
            if (p.valid()) {
                ULONGLONG now = g_frame.now;
                if (!saved.have || saved.ped != p) {
                    // A new player ped (character switch, respawn, load): start from its own values.
                    saved = Saved{};
                    remember(p);
                    nextFlagCheck = 0;
                }
                // Scripts can clear flags (entering a safe house, missions), so check them again a few
                // times a second. A config flag stays set, so this need not run every frame.
                {
                    PerfScope perf(kPerfSprint);
                    if (now >= nextFlagCheck) {
                        apply(p);
                        nextFlagCheck = now + 250;
                    }
                    if (cfg.liftMoveCap && liftNative && interiorOf(p) != 0) setMaxMoveBlendRatio(p, 3.0f);
                }
                if (cfg.fastTravel || cfg.devMode) {
                    PerfScope perf(kPerfHotel);
                    hotelTick(g_frame);
                }
            }
        }
        {
            PerfScope perf(kPerfOverlay);
            keepOverlayOnTop(g_frame.now);
        }
        perfFrameEnd(g_frame.now, cfg.devMode);
        {
            PerfScope perf(kPerfWait);
            vh.scriptWait(0);
        }
    }
}

}  // namespace

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    switch (reason) {
    case DLL_PROCESS_ATTACH: {
        DisableThreadLibraryCalls(module);
        g_module = module;
        // The ini sits beside the .asi in the mods folder (ViceHook gives the plugin that path).
        DWORD n = GetModuleFileNameW(module, g_iniPath, MAX_PATH);
        if (n == 0 || n >= MAX_PATH) return TRUE;
        wchar_t* dot = wcsrchr(g_iniPath, L'.');
        if (dot) wcscpy_s(dot, MAX_PATH - (dot - g_iniPath), L".ini");
        wcscpy_s(g_hotelsPath, g_iniPath);
        dot = wcsrchr(g_hotelsPath, L'.');
        if (dot) wcscpy_s(dot, MAX_PATH - (dot - g_hotelsPath), L"-hotels.ini");
        wcscpy_s(g_notesPath, g_iniPath);
        dot = wcsrchr(g_notesPath, L'.');
        if (dot) wcscpy_s(dot, MAX_PATH - (dot - g_notesPath), L"-notes.txt");
        if (!loadViceHook()) {
            OutputDebugStringW(L"SprintIndoorsHotelFastTravel: ViceHook.dll is not loaded; this plugin needs ViceHook.\n");
            return TRUE;
        }
        // Some layers (older larp builds, forks of it) load every .asi in mods themselves as well as
        // leaving them to ViceHook, which loads its own copy: only the first copy runs.
        {
            wchar_t name[80];
            std::swprintf(name, 80, L"Local\\SprintIndoorsHotelFastTravel-%lu", GetCurrentProcessId());
            g_instance = CreateMutexW(nullptr, FALSE, name);
            if (!g_instance || GetLastError() == ERROR_ALREADY_EXISTS) {
                if (g_instance) CloseHandle(g_instance);
                g_instance = nullptr;
                return TRUE;
            }
        }
        loadSettings();
        if (vh.keyboardHandlerRegister) vh.keyboardHandlerRegister(onKey);
        vh.scriptRegister(module, scriptMain);
        break;
    }
    case DLL_PROCESS_DETACH:
        if (!g_instance) break;  // a second copy that never started
        if (vh.keyboardHandlerUnregister) vh.keyboardHandlerUnregister(onKey);
        if (vh.scriptUnregister) vh.scriptUnregister(module);
        CloseHandle(g_instance);  // lets the next copy run after a ViceHook reload (Insert)
        g_instance = nullptr;
        break;
    }
    return TRUE;
}
