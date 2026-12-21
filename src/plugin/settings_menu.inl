// Sprint Indoors & Hotel Fast Travel: the in-game settings menu (Ctrl+F / RB+R3, both can be changed in it).
// Part of SprintIndoorsHotelFastTravel.cpp: it #includes the .inl parts in order and builds them as one file, so a part can use
// anything from the parts before it.

// ---- Settings menu (Ctrl + F) ----
// A keyboard menu for SprintIndoorsHotelFastTravel.ini, on the left: Up / Down pick, Left / Right / Enter change, Esc (or Ctrl + F)
// closes. Every change applies at once and is saved to SprintIndoorsHotelFastTravel.ini (the file's comments stay). A key setting
// waits for the next key; Esc cancels, Delete or Backspace sets it to none (where none is allowed).
enum SetItem {
    kSetEnabled, kSetSprint, kSetShops, kSetFastTravel, kSetMissions, kSetTravelKey, kSetUpKey, kSetToggleKey,
    kSetMenuKey, kSetMenuButtons, kSetPromptStyle, kSetFade, kSetNotifications, kSetOverlayOnTop, kSetCount
};
struct SettingsMenu {
    char message[96] = {};  // shown under the list for a few seconds ("Saved", "That key is taken ...")
    ULONGLONG messageUntil = 0;
    int sel = 0;
    uint32_t lastPad = 0;
    uint32_t heldBit = 0;  // Up or Down held, for repeat
    ULONGLONG repeatAt = 0;
    // Picking the settings menu's pad buttons: once the pad is let go (A started this), every button held until
    // it's let go again.
    bool chordArmed = false;
    uint32_t chordSeen = 0;
};
SettingsMenu g_set;
// The items the menu shows: the player settings (Developer Mode stays in SprintIndoorsHotelFastTravel.ini).
int setCount() { return kSetCount; }

// A key as SprintIndoorsHotelFastTravel.ini writes it (parseKey reads it back): J, 7, F1, NUMPAD3, INSERT, ..., or 0x7B.
void keyIniName(int vk, wchar_t* out, size_t cap) {
    if (vk == 0) { wcscpy_s(out, cap, L"none"); return; }
    if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9')) { std::swprintf(out, cap, L"%c", vk); return; }
    if (vk >= VK_F1 && vk <= VK_F24) { std::swprintf(out, cap, L"F%d", vk - VK_F1 + 1); return; }
    if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9) { std::swprintf(out, cap, L"NUMPAD%d", vk - VK_NUMPAD0); return; }
    struct Named { int vk; const wchar_t* name; };
    static const Named names[] = {
        {VK_INSERT, L"INSERT"}, {VK_DELETE, L"DELETE"}, {VK_HOME, L"HOME"}, {VK_END, L"END"}, {VK_PRIOR, L"PAGEUP"},
        {VK_NEXT, L"PAGEDOWN"}, {VK_PAUSE, L"PAUSE"}, {VK_SCROLL, L"SCROLLLOCK"}, {VK_MULTIPLY, L"MULTIPLY"},
        {VK_ADD, L"ADD"}, {VK_SUBTRACT, L"SUBTRACT"}, {VK_DIVIDE, L"DIVIDE"}, {VK_DECIMAL, L"DECIMAL"},
    };
    for (const Named& n : names)
        if (n.vk == vk) { wcscpy_s(out, cap, n.name); return; }
    std::swprintf(out, cap, L"0x%02X", vk);
}

void keyShown(int vk, char* out, size_t cap) {
    if (vk == 0) { std::snprintf(out, cap, "None"); return; }
    if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9) { std::snprintf(out, cap, "Num %d", vk - VK_NUMPAD0); return; }
    wchar_t w[24];
    keyIniName(vk, w, 24);
    WideCharToMultiByte(CP_UTF8, 0, w, -1, out, static_cast<int>(cap), nullptr, nullptr);
}

void saveSetting(const wchar_t* key, const wchar_t* value) {
    if (!WritePrivateProfileStringW(kSection, key, value, g_iniPath)) {
        std::snprintf(g_set.message, sizeof g_set.message, "Couldn't save to SprintIndoorsHotelFastTravel.ini");
        vlog("settings: couldn't write SprintIndoorsHotelFastTravel.ini (error %lu)", GetLastError());
    } else {
        std::snprintf(g_set.message, sizeof g_set.message, "Saved");
    }
    g_set.messageUntil = GetTickCount64() + 2500;
}

void saveBool(const wchar_t* key, bool on) { saveSetting(key, on ? L"true" : L"false"); }

void saveKey(const wchar_t* key, int vk) {
    wchar_t v[24];
    keyIniName(vk, v, 24);
    saveSetting(key, v);
}

// The fast travel items take a keyboard key and a controller button: "J / D-pad Down".
bool isPadItem(int item) { return item == kSetTravelKey || item == kSetUpKey; }

void bindingShown(int vk, uint32_t button, char* out, size_t cap) {
    char k[24] = {};
    if (vk) keyShown(vk, k, sizeof k);
    const PadName* p = button ? padByBit(button) : nullptr;
    if (vk && p) std::snprintf(out, cap, "%s / %s", k, p->label);
    else if (p) std::snprintf(out, cap, "%s", p->label);
    else std::snprintf(out, cap, "%s", vk ? k : "None");
}

// The settings menu's pad buttons as the menu shows them: "RB + R3".
void chordShown(uint32_t bits, char* out, size_t cap) {
    std::snprintf(out, cap, "%s", bits ? "" : "None");
    for (const PadName& p : kPadNames) {
        if (!(bits & p.bit)) continue;
        bits &= ~p.bit;  // some buttons are in kPadNames under two names
        if (out[0]) strncat_s(out, cap, " + ", _TRUNCATE);
        strncat_s(out, cap, p.label, _TRUNCATE);
    }
}

// ... and as the ini writes them (parseChord reads it back): "RB+RS", or none.
void chordIniName(uint32_t bits, wchar_t* out, size_t cap) {
    wcscpy_s(out, cap, bits ? L"" : L"none");
    for (const PadName& p : kPadNames) {
        if (!(bits & p.bit)) continue;
        bits &= ~p.bit;
        if (out[0]) wcsncat_s(out, cap, L"+", _TRUNCATE);
        wcsncat_s(out, cap, p.name, _TRUNCATE);
    }
}

// How to open the settings, for the notifications: "Ctrl + F (pad: RB + R3)".
void settingsHowTo(char* out, size_t cap) {
    char k[24], c[32];
    keyShown(cfg.menuKey, k, sizeof k);
    chordShown(cfg.menuChord, c, sizeof c);
    if (cfg.menuChord) std::snprintf(out, cap, "Ctrl + %s (pad: %s)", k, c);
    else std::snprintf(out, cap, "Ctrl + %s", k);
}

void setItemText(int item, char* name, size_t ncap, char* value, size_t vcap) {
    auto onOff = [&](bool on) { std::snprintf(value, vcap, "%s", on ? "On" : "Off"); };
    switch (item) {
    case kSetEnabled: std::snprintf(name, ncap, "Whole mod"); onOff(cfg.enabled); break;
    case kSetSprint: std::snprintf(name, ncap, "Sprint indoors"); onOff(cfg.sprintIndoors); break;
    case kSetShops: std::snprintf(name, ncap, "Run in shops"); onOff(cfg.runInShops); break;
    case kSetFastTravel: std::snprintf(name, ncap, "Hotel fast travel"); onOff(cfg.fastTravel); break;
    case kSetMissions: std::snprintf(name, ncap, "Off during missions"); onOff(cfg.offInMissions); break;
    case kSetTravelKey: std::snprintf(name, ncap, "Fast travel key"); bindingShown(cfg.fastTravelKey, cfg.padButton, value, vcap); break;
    case kSetUpKey: std::snprintf(name, ncap, "Fast travel \"up\" key"); bindingShown(cfg.upKey, cfg.upButton, value, vcap); break;
    case kSetToggleKey: std::snprintf(name, ncap, "On/off hotkey"); keyShown(cfg.toggleKey, value, vcap); break;
    case kSetMenuKey: {
        char k[24];
        keyShown(cfg.menuKey, k, sizeof k);
        std::snprintf(name, ncap, "Settings menu key");
        std::snprintf(value, vcap, "Ctrl + %s", k);
        break;
    }
    case kSetMenuButtons: std::snprintf(name, ncap, "Settings menu buttons"); chordShown(cfg.menuChord, value, vcap); break;
    case kSetPromptStyle: std::snprintf(name, ncap, "Prompt style"); std::snprintf(value, vcap, "%s", cfg.cardPrompt ? "Card" : "Minimal"); break;
    case kSetFade:
        std::snprintf(name, ncap, "Fast travel fade");
        std::snprintf(value, vcap, "%s", cfg.travelFade == 2 ? "Game" : cfg.travelFade == 1 ? "Overlay" : "Off");
        break;
    case kSetNotifications: std::snprintf(name, ncap, "Notifications"); onOff(cfg.notifications); break;
    case kSetOverlayOnTop: std::snprintf(name, ncap, "Show prompts in fullscreen"); onOff(cfg.overlayOnTop); break;
    default: name[0] = value[0] = 0;
    }
    if (g_input.setCapturing && item == g_set.sel)
        std::snprintf(value, vcap, "%s", item == kSetMenuButtons ? "Hold two buttons..." : isPadItem(item) ? "Press a key or button..." : "Press a key...");
}

// A controller button picked for a fast travel item (B cancels instead, so it can't be picked here).
void bindPad(int item, uint32_t bit) {
    const PadName* p = padByBit(bit);
    if (!p) return;
    const char* reserved = nullptr;
    if (item == kSetTravelKey && bit == cfg.upButton) reserved = "the \"up\" key";
    else if (item == kSetUpKey && bit == cfg.padButton) reserved = "the fast travel key";
    else if (bit & cfg.menuChord) reserved = "the settings menu buttons";
    if (reserved) {
        std::snprintf(g_set.message, sizeof g_set.message, "%s is taken by %s", p->label, reserved);
        g_set.messageUntil = GetTickCount64() + 3000;
        return;
    }
    if (item == kSetTravelKey) { cfg.padButton = bit; saveSetting(L"FastTravelButton", p->name); }
    if (item == kSetUpKey) { cfg.upButton = bit; saveSetting(L"FastTravelUpButton", p->name); }
}

// The two pad buttons held for the settings menu item (B alone cancels).
void bindChord(uint32_t bits) {
    auto say = [](const char* text) {
        std::snprintf(g_set.message, sizeof g_set.message, "%s", text);
        g_set.messageUntil = GetTickCount64() + 3000;
    };
    if (bits == Pad::B) return say("Cancelled");
    int n = 0;
    for (uint32_t b = bits; b; b &= b - 1) ++n;
    if (n != 2) return say("Hold two buttons together, then let go");
    // A fast travel button would also travel each time the menu opens at a hotel.
    uint32_t taken = bits & (cfg.padButton | cfg.upButton);
    if (taken) {
        const PadName* p = padByBit(taken & (0u - taken));
        std::snprintf(g_set.message, sizeof g_set.message, "%s is taken by fast travel", p ? p->label : "That button");
        g_set.messageUntil = GetTickCount64() + 3000;
        return;
    }
    cfg.menuChord = bits;
    wchar_t v[32];
    chordIniName(bits, v, 32);
    saveSetting(L"SettingsButtons", v);
}

bool isKeyItem(int item) { return item >= kSetTravelKey && item <= kSetMenuButtons; }

// Change ITEM one step (DIR -1 or +1; a key item starts waiting for a key instead).
void changeSetting(int item, int dir) {
    switch (item) {
    case kSetEnabled:
        InterlockedExchange(&g_input.togglePending, 1);  // the main loop turns it over (and restores the flags when off)
        saveBool(L"Enabled", !cfg.enabled);
        break;
    case kSetSprint:
        restore();  // back to the game's own flags first (it only touches what's on); the main loop applies again
        cfg.sprintIndoors = !cfg.sprintIndoors;
        saveBool(L"SprintIndoors", cfg.sprintIndoors);
        break;
    case kSetShops:
        restore();
        cfg.runInShops = !cfg.runInShops;
        saveBool(L"RunInShops", cfg.runInShops);
        break;
    case kSetFastTravel:
        cfg.fastTravel = !cfg.fastTravel;
        if (cfg.fastTravel && g_hotelCount == 0) loadHotels();  // off at startup: the hotels were never loaded
        saveBool(L"FastTravel", cfg.fastTravel);
        break;
    case kSetMissions: cfg.offInMissions = !cfg.offInMissions; saveBool(L"OffDuringMissions", cfg.offInMissions); break;
    case kSetTravelKey:
    case kSetUpKey:
    case kSetToggleKey:
    case kSetMenuKey:
    case kSetMenuButtons:
        g_set.chordArmed = false;
        g_set.chordSeen = 0;
        InterlockedExchange(&g_input.setCaptured, 0);
        InterlockedExchange(&g_input.setCapturing, 1);
        break;
    case kSetPromptStyle: cfg.cardPrompt = !cfg.cardPrompt; saveSetting(L"PromptStyle", cfg.cardPrompt ? L"card" : L"minimal"); break;
    case kSetFade: {
        // Game -> Overlay -> Off, and back the other way.
        static const int order[3] = {2, 1, 0};
        int at = cfg.travelFade == 2 ? 0 : cfg.travelFade == 1 ? 1 : 2;
        at = (at + (dir < 0 ? 2 : 1)) % 3;
        cfg.travelFade = order[at];
        saveSetting(L"TravelFade", cfg.travelFade == 2 ? L"game" : cfg.travelFade == 1 ? L"overlay" : L"off");
        break;
    }
    case kSetNotifications: cfg.notifications = !cfg.notifications; saveBool(L"Notifications", cfg.notifications); break;
    case kSetOverlayOnTop: cfg.overlayOnTop = !cfg.overlayOnTop; saveBool(L"OverlayOnTop", cfg.overlayOnTop); break;
    }
}

// A key picked for ITEM: refuse the menu's own keys and keys another setting already has.
void bindKey(int item, int vk) {
    if (vk == VK_ESCAPE) {
        std::snprintf(g_set.message, sizeof g_set.message, "Cancelled");
        g_set.messageUntil = GetTickCount64() + 2000;
        return;
    }
    bool clear = vk == VK_DELETE || vk == VK_BACK;
    if (item == kSetMenuButtons) {  // the pad's item: the keyboard can only set it to none
        if (clear) {
            cfg.menuChord = 0;
            saveSetting(L"SettingsButtons", L"none");
        } else {
            std::snprintf(g_set.message, sizeof g_set.message, "This one takes two controller buttons");
            g_set.messageUntil = GetTickCount64() + 3000;
        }
        return;
    }
    if (clear && item != kSetToggleKey && item != kSetUpKey) {
        std::snprintf(g_set.message, sizeof g_set.message, "%s", item == kSetMenuKey ? "The settings menu key can't be none" : "The fast travel key can't be none");
        g_set.messageUntil = GetTickCount64() + 2500;
        return;
    }
    if (clear) vk = 0;
    const char* reserved = nullptr;
    if (vk == VK_INSERT) reserved = "ViceHook (reload)";
    else if (vk == VK_UP || vk == VK_DOWN || vk == VK_LEFT || vk == VK_RIGHT || vk == VK_RETURN) reserved = "this menu";
    else if (vk && item != kSetMenuKey && vk == cfg.menuKey) reserved = "this menu (Ctrl + it)";
    else if (vk && vk == cfg.devMenuKey && cfg.devMode) reserved = "the Developer Mode menu";
    else if (vk && item != kSetTravelKey && vk == cfg.fastTravelKey) reserved = "the fast travel key";
    else if (vk && item != kSetUpKey && vk == cfg.upKey) reserved = "the \"up\" key";
    else if (vk && item != kSetToggleKey && vk == cfg.toggleKey) reserved = "the on/off hotkey";
    if (reserved) {
        char name[24];
        keyShown(vk, name, sizeof name);
        std::snprintf(g_set.message, sizeof g_set.message, "%s is taken by %s", name, reserved);
        g_set.messageUntil = GetTickCount64() + 3000;
        return;
    }
    if (item == kSetTravelKey) { cfg.fastTravelKey = vk; saveKey(L"FastTravelKey", vk); }
    if (item == kSetUpKey) { cfg.upKey = vk; saveKey(L"FastTravelUpKey", vk); }
    if (item == kSetToggleKey) { cfg.toggleKey = vk; saveKey(L"ToggleKey", vk); }
    if (item == kSetMenuKey) { cfg.menuKey = vk; saveKey(L"SettingsKey", vk); }
}

void drawSettings(ULONGLONG now) {
    if (!vh.drawRect || !vh.drawText) return;
    const int count = setCount();
    const float size = 0.0165f, step = 0.0255f, x = 0.012f, y = 0.10f, pad = 0.010f, valueX = 0.20f;
    // Wide enough for the longest value ("Num 5 / D-pad Right"), and never narrower than before.
    float w = 0.30f;
    for (int i = 0; i < count; ++i) {
        char n[64], v[32];
        setItemText(i, n, sizeof n, v, sizeof v);
        float need = valueX + textWidth(v, size) + pad * 2;
        if (need > w) w = need;
    }
    float h = pad + step * (count + 3.2f) + pad;
    vh.drawRect(x, y, w, h, withAlpha(0x0D1117u, 0.84f));
    vh.drawRect(x, y, 0.0018f, h, withAlpha(0x34E0A1u, 1.f));
    vh.drawText("Sprint Indoors & Hotel Fast Travel", x + pad, y + pad, size * 1.1f, withAlpha(0xE6EDF3u, 1.f), 0);
    float ry = y + pad + step * 1.5f;
    for (int i = 0; i < count; ++i, ry += step) {
        char name[64], value[32];
        setItemText(i, name, sizeof name, value, sizeof value);
        bool sel = i == g_set.sel;
        if (sel) vh.drawRect(x + 0.003f, ry - 0.003f, w - 0.006f, step, withAlpha(0x34E0A1u, 0.28f));
        vh.drawText(name, x + pad, ry, size, withAlpha(sel ? 0xFFFFFFu : 0xC9D1D9u, 1.f), 0);
        bool on = std::strcmp(value, "On") == 0, off = std::strcmp(value, "Off") == 0;
        uint32_t col = on ? 0x34E0A1u : off ? 0x8A96A5u : 0xE6EDF3u;
        if (g_input.setCapturing && sel) col = 0xF2C14Eu;
        vh.drawText(value, x + valueX, ry, size, withAlpha(col, 1.f), 0);
    }
    bool padLast = g_input.lastPadAt > g_input.lastKeyboardAt;
    const char* help = g_input.setCapturing
                           ? (g_set.sel == kSetMenuButtons ? (padLast ? "Hold two buttons together, then let go (B cancels)"
                                                                      : "Hold two controller buttons (Esc cancels, Delete sets none)")
                              : isPadItem(g_set.sel) ? (padLast ? "Press a button, or a key on the keyboard (B cancels)"
                                                              : "Press a key or a controller button (Esc cancels)")
                              : padLast ? "Press a key on the keyboard (B cancels)"
                                        : "Press a key (Esc cancels, Delete sets none)")
                       : padLast ? "Up/Down pick   Left/Right/A change   B close"
                                 : "Up/Down pick   Left/Right/Enter change   Esc close";
    vh.drawText(help, x + pad, ry + step * 0.3f, size * 0.85f, withAlpha(0x8A96A5u, 1.f), 0);
    if (now < g_set.messageUntil)
        vh.drawText(g_set.message, x + pad, ry + step * 1.15f, size * 0.85f, withAlpha(0xF2C14Eu, 1.f), 0);
}

void openSettings() {
    closeDevMenu();
    InterlockedExchange(&g_input.setNavKey, 0);
    InterlockedExchange(&g_input.setCapturing, 0);
    g_set.messageUntil = 0;
    if (g_set.sel >= setCount()) g_set.sel = 0;
    InterlockedExchange(&g_input.settingsOpen, 1);
}

void closeSettings() {
    InterlockedExchange(&g_input.settingsOpen, 0);
    InterlockedExchange(&g_input.setCapturing, 0);
}

// Each frame, whether the mod is on or off (so it can be turned back on here). Ctrl + the settings key (F) or the
// settings buttons (RB + R3) open and close it.
void settingsTick(ULONGLONG now) {
    // Ctrl + F: keep F (enter a vehicle) from the game while Ctrl is held, so opening the menu doesn't also act.
    if (vh.blockGameKey && (GetAsyncKeyState(VK_CONTROL) & 0x8000)) vh.blockGameKey(cfg.menuKey);
    uint32_t pad = padButtons();
    uint32_t padDown = pad & ~g_set.lastPad;
    g_set.lastPad = pad;
    // The settings buttons: both held, the second one just pressed (not while a setting waits for buttons: the
    // ones held there are the answer). Most can't be kept from the game.
    const uint32_t chord = cfg.menuChord;
    bool padToggle = chord && !g_input.setCapturing && (pad & chord) == chord && (padDown & chord);
    if (InterlockedExchange(&g_input.settingsToggle, 0) || padToggle) {
        if (g_input.settingsOpen) closeSettings();
        else openSettings();
        return;
    }
    if (!g_input.settingsOpen) return;
    if (g_frame.loading) return;
    if (vh.blockGameInput) vh.blockGameInput(kBlockPadNav);
    if (vh.blockGameKey) {
        const int keys[] = {VK_UP, VK_DOWN, VK_LEFT, VK_RIGHT, VK_RETURN, VK_ESCAPE, VK_BACK, VK_DELETE};
        for (int k : keys) vh.blockGameKey(k);
    }
    const int count = setCount();
    if (g_set.sel >= count) g_set.sel = 0;
    int captured = static_cast<int>(InterlockedExchange(&g_input.setCaptured, 0));
    if (captured) bindKey(g_set.sel, captured);

    if (g_input.setCapturing && g_set.sel == kSetMenuButtons) {
        // Waiting for the settings buttons: every button held from the first press until the pad is let go.
        if (!g_set.chordArmed) g_set.chordArmed = pad == 0;
        else if (pad) g_set.chordSeen |= pad;
        else if (g_set.chordSeen) {
            InterlockedExchange(&g_input.setCapturing, 0);
            bindChord(g_set.chordSeen);
        }
        padDown = 0;
    } else if (g_input.setCapturing && (padDown & Pad::B)) {  // waiting for a key: B cancels
        InterlockedExchange(&g_input.setCapturing, 0);
        std::snprintf(g_set.message, sizeof g_set.message, "Cancelled");
        g_set.messageUntil = now + 2000;
        padDown = 0;
    }
    // Waiting on a fast travel item: a controller button sets its button (the keyboard sets its key).
    if (g_input.setCapturing && isPadItem(g_set.sel) && padDown) {
        uint32_t bit = padDown & (0u - padDown);  // the lowest one pressed
        if (padByBit(bit)) {
            InterlockedExchange(&g_input.setCapturing, 0);
            bindPad(g_set.sel, bit);
            padDown = 0;
        }
    }
    int key = static_cast<int>(InterlockedExchange(&g_input.setNavKey, 0));
    if (g_input.setCapturing) {
        drawSettings(now);
        return;
    }
    // The pad: Up / Down (repeating while held), Left / Right / A change, B closes.
    {
        if (padDown & Pad::Up) key = VK_UP;
        else if (padDown & Pad::Down) key = VK_DOWN;
        else if (padDown & Pad::Left) key = VK_LEFT;
        else if (padDown & (Pad::Right | Pad::A)) key = VK_RIGHT;
        else if (padDown & Pad::B) key = VK_ESCAPE;
        uint32_t held = pad & (Pad::Up | Pad::Down);
        if (held != g_set.heldBit) {
            g_set.heldBit = held;
            g_set.repeatAt = now + 400;
        } else if (held && now >= g_set.repeatAt && !key) {
            key = held & Pad::Up ? VK_UP : VK_DOWN;
            g_set.repeatAt = now + 90;
        }
    }
    if (key) {
        if (key == VK_UP) g_set.sel = (g_set.sel + count - 1) % count;
        else if (key == VK_DOWN) g_set.sel = (g_set.sel + 1) % count;
        else if (key == VK_LEFT) changeSetting(g_set.sel, -1);
        else if (key == VK_RIGHT || key == VK_RETURN) changeSetting(g_set.sel, 1);
        else if ((key == VK_DELETE || key == VK_BACK) && isKeyItem(g_set.sel)) bindKey(g_set.sel, VK_DELETE);
        else if (key == VK_ESCAPE) {
            closeSettings();
            return;
        }
    }
    drawSettings(now);
}


