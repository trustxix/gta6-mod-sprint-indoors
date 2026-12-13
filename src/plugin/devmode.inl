// Sprint Indoors & Hotel Fast Travel: Developer Mode: spot labels, the info panel, and the F1 spot menu.
// Part of SprintIndoorsHotelFastTravel.cpp: it #includes the .inl parts in order and builds them as one file, so a part can use
// anything from the parts before it.

// ---- Developer Mode ----
// Names for a hotel and its spots, as Developer Mode shows them: "H3 Pegassi Residences, Way out 4".
// Entrance 1 is the main one; Room door is room[0]; Way out N is room[N].
void spotName(bool room, int index, char* out, size_t cap) {
    if (room) {
        if (index == 0) std::snprintf(out, cap, "Room door");
        else std::snprintf(out, cap, "Way out %d", index);
    } else {
        std::snprintf(out, cap, "E%d", index + 1);
    }
}

void hotelTag(const Hotel& h, char* out, size_t cap) {
    if (h.number) std::snprintf(out, cap, "H%d %s", h.number, h.name);
    else std::snprintf(out, cap, "%s (your own)", h.name);
}

void spotLabel(int hotel, bool room, int index, char* out, size_t cap) {
    char tag[80], spot[32];
    hotelTag(g_hotels[hotel], tag, sizeof tag);
    spotName(room, index, spot, sizeof spot);
    const Hotel& h = g_hotels[hotel];
    if (!room && index >= 0 && index < kMaxSpots && h.entranceName[index][0])
        std::snprintf(out, cap, "%s, %s", tag, h.entranceName[index]);
    else if (room && index >= 0 && index < kMaxSpots && h.exitName[index][0])
        std::snprintf(out, cap, "%s, %s", tag, h.exitName[index]);
    else
        std::snprintf(out, cap, "%s, %s", tag, spot);
}

// The spot nearest POS over every hotel (height counts double, so a spot a floor up is not "nearest").
struct Nearest {
    int hotel = -1, index = 0;
    bool exitSide = false;  // a way out (else an entrance)
    float distance = 0;  // flat, metres
    float dz = 0;
};

Nearest nearestSpot(const Vec3& pos) {
    Nearest best;
    float bestScore = 1e9f;
    Spot here{pos.x, pos.y, pos.z, 0};
    for (int i = 0; i < g_hotelCount; ++i) {
        const Hotel& h = g_hotels[i];
        for (int side = 0; side < 2; ++side) {
            const Spot* spots = side ? h.exits : h.entrances;
            int n = side ? h.exitCount : h.entranceCount;
            for (int k = 0; k < n; ++k) {
                float d = flatDistance(here, spots[k]), dz = pos.z - spots[k].z;
                float score = d + 2.f * std::fabs(dz);
                if (score < bestScore) {
                    bestScore = score;
                    best.hotel = i;
                    best.exitSide = side != 0;
                    best.index = k;
                    best.distance = d;
                    best.dz = dz;
                }
            }
        }
    }
    return best;
}

float angleOff(float heading, float target) {
    constexpr float kTwoPi = 6.28318531f;
    float d = std::fmod(std::fabs(heading - target), kTwoPi);
    return d > kTwoPi / 2 ? kTwoPi - d : d;
}

int countNotes() {
    FILE* f = nullptr;
    if (_wfopen_s(&f, g_notesPath, L"rb") != 0 || !f) return 0;
    int n = 0, c, prev = '\n';
    while ((c = std::fgetc(f)) != EOF) {
        if (prev == '\n' && c == '#') n++;
        prev = c;
    }
    std::fclose(f);
    return n;
}

int g_noteCount = -1;  // notes in SprintIndoorsHotelFastTravel-notes.txt, read once

// Ctrl + fast travel key in Developer Mode: write where the player stands to SprintIndoorsHotelFastTravel-notes.txt.
void noteSpot(const Vec3& pos, float heading) {
    if (!cfg.devMode) return;
    if (g_noteCount < 0) g_noteCount = countNotes();
    int number = ++g_noteCount;

    char nearby[160] = "no hotel spot nearby";
    Nearest n = nearestSpot(pos);
    if (n.hotel >= 0 && n.distance < 60.f) {
        char label[120];
        spotLabel(n.hotel, n.exitSide, n.index, label, sizeof label);
        std::snprintf(nearby, sizeof nearby, "%s, %.1f m away", label, n.distance);
    }
    SYSTEMTIME t;
    GetLocalTime(&t);
    FILE* f = nullptr;
    if (_wfopen_s(&f, g_notesPath, L"ab") == 0 && f) {
        std::fprintf(f, "#%d  %04d-%02d-%02d %02d:%02d:%02d  %.2f, %.2f, %.2f, %.3f  (near %s)\r\n", number, t.wYear,
            t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond, pos.x, pos.y, pos.z, heading, nearby);
        std::fclose(f);
    }
    vlog("note #%d: %.2f, %.2f, %.2f, %.3f (near %s)", number, pos.x, pos.y, pos.z, heading, nearby);
    char msg[220];
    std::snprintf(msg, sizeof msg, "Note #%d: %.2f, %.2f, %.2f", number, pos.x, pos.y, pos.z);
    notify(msg);
}

// A small panel at the left edge: where the player is, and the nearest hotel spot.
void drawDev(const Vec3& pos, float heading) {
    if (!vh.drawRect || !vh.drawText) return;
    constexpr float kRadToDeg = 57.2957795f;
    char line1[120], line2[200], line3[160];
    std::snprintf(line1, sizeof line1, "DEV MODE   %.2f, %.2f, %.2f   heading %.3f (%.0f deg)", pos.x, pos.y,
        pos.z, heading, heading * kRadToDeg);
    uint32_t state = 0x8A96A5u;
    Nearest n = nearestSpot(pos);
    if (n.hotel >= 0 && n.distance < 60.f) {
        const Hotel& h = g_hotels[n.hotel];
        const Spot& s = n.exitSide ? h.exits[n.index] : h.entrances[n.index];
        char label[120];
        spotLabel(n.hotel, n.exitSide, n.index, label, sizeof label);
        std::snprintf(line2, sizeof line2, "Nearest: %s", label);
        bool on = atSpot(pos, s, h.radius), faces = facing(heading, s);
        std::snprintf(line3, sizeof line3, "%.1f m away, %+.1f m up, facing %.0f deg off   %s", n.distance, n.dz,
            angleOff(heading, s.heading) * kRadToDeg,
            on && faces ? "ON SPOT" : on ? "on spot, facing wrong way" : "not on spot");
        if (on) state = faces ? 0x34E0A1u : 0xF2C14Eu;
    } else {
        std::snprintf(line2, sizeof line2, "Nearest: no hotel spot within 60 m");
        line3[0] = 0;
    }
    char key[32];
    keyLabel(cfg.fastTravelKey, key, sizeof key);
    char line4[80];
    std::snprintf(line4, sizeof line4, "Ctrl + %s notes this spot (%d noted)", key, g_noteCount < 0 ? 0 : g_noteCount);

    const float size = 0.0135f, step = 0.019f, x = 0.012f, y = 0.30f, pad = 0.006f;
    float w = textWidth(line1, size);
    if (textWidth(line2, size) > w) w = textWidth(line2, size);
    if (textWidth(line3, size) > w) w = textWidth(line3, size);
    w += 2 * pad;
    vh.drawRect(x, y, w, 4 * step + pad, withAlpha(0x0D1117u, 0.72f));
    vh.drawRect(x, y, 0.0018f, 4 * step + pad, withAlpha(state, 1.f));
    vh.drawText(line1, x + pad, y + pad, size, withAlpha(0xE6EDF3u, 1.f), 0);
    vh.drawText(line2, x + pad, y + pad + step, size, withAlpha(0xE6EDF3u, 1.f), 0);
    if (line3[0]) vh.drawText(line3, x + pad, y + pad + 2 * step, size, withAlpha(state, 1.f), 0);
    vh.drawText(line4, x + pad, y + pad + 3 * step, size, withAlpha(0x8A96A5u, 1.f), 0);
}


// ---- Developer Mode: the hotel spot menu ----
// DevMenuKey (F1) opens a list of every hotel's spots on the left: entrances, ways out, floors and landings, each
// with its name and where it is. Up / Down (or the D-pad) pick one, Enter (or A) teleports there facing the way it
// was saved (so its prompt comes up), Backspace / Esc (or B, or the menu key) closes it.
struct DevItem {
    int hotel;
    int kind;   // 0 the hotel (a heading), 1 entrance, 2 way out, 3 floor, 4 lobby landing, 5 room landing, 6 "up" spot, 7 the info panel switch
    int index;
};
constexpr int kMaxDevItems = kMaxHotels * (1 + 2 * kMaxSpots + kMaxFloors + 2);
struct DevMenu {
    DevItem items[kMaxDevItems];
    int count = 0, sel = 0, top = 0;
    uint32_t heldBit = 0;     // a D-pad direction held, for repeat
    ULONGLONG repeatAt = 0;
    ULONGLONG frozenUntil = 0;  // after a teleport: the player is held still until then (devTeleport)
};
DevMenu g_dev;
constexpr int kDevRows = 22;        // rows on screen at once

void buildDevItems() {
    g_dev.count = 0;
    auto add = [](int hotel, int kind, int index) {
        if (g_dev.count < kMaxDevItems) g_dev.items[g_dev.count++] = DevItem{hotel, kind, index};
    };
    add(0, 7, 0);  // the info panel switch, first
    for (int i = 0; i < g_hotelCount; ++i) {
        const Hotel& h = g_hotels[i];
        add(i, 0, 0);
        for (int e = 0; e < h.entranceCount; ++e) add(i, 1, e);
        for (int r = 0; r < h.exitCount; ++r) add(i, 2, r);
        for (int f = 0; f < h.floors; ++f) add(i, 3, f);
        if (h.hasLanding) add(i, 4, 0);
        if (h.hasRoomLanding) add(i, 5, 0);
        if (h.hasUp) add(i, 6, 0);
    }
}

Spot devItemSpot(const DevItem& it) {
    const Hotel& h = g_hotels[it.hotel];
    switch (it.kind) {
    case 1: return h.entrances[it.index];
    case 2: return h.exits[it.index];
    case 3: return h.floor[it.index];
    case 4: return h.landing;
    case 5: return h.roomLanding;
    case 6: return h.up;
    default: return h.entrances[0];
    }
}

void devItemName(const DevItem& it, char* out, size_t cap) {
    const Hotel& h = g_hotels[it.hotel];
    char spot[32];
    switch (it.kind) {
    case 0: hotelTag(h, out, cap); return;
    case 7: std::snprintf(out, cap, "Info panel (where you stand, nearest spot): %s", cfg.devInfoPanel ? "On" : "Off"); return;
    case 1:
        spotName(false, it.index, spot, sizeof spot);
        if (h.entranceName[it.index][0]) std::snprintf(out, cap, "%s", h.entranceName[it.index]);
        else std::snprintf(out, cap, "%s", spot);
        return;
    case 2: {
        spotName(true, it.index, spot, sizeof spot);
        if (it.index < kMaxSpots && h.exitName[it.index][0]) std::snprintf(spot, sizeof spot, "%.31s", h.exitName[it.index]);
        bool stair = !h.exitName[it.index][0] && it.index < 32 && (h.stairs >> it.index & 1u), two = it.index < 32 && (h.floorMenuLobby >> it.index & 1u);
        std::snprintf(out, cap, "%s%s%s", spot, stair ? " [stairs]" : "", two ? " [floors + lobby]" : "");
        return;
    }
    case 3: std::snprintf(out, cap, "Floor: %s", h.floorName[it.index]); return;
    case 4:
        if (h.downName[0]) std::snprintf(out, cap, "%s", h.downName);
        else std::snprintf(out, cap, "Landing going down (%s)", downAction(h));
        return;
    case 5:
        std::snprintf(out, cap, "%s", h.roomLandingName[0] ? h.roomLandingName : "Landing going up");
        return;
    case 6:
        if (h.upName[0]) std::snprintf(out, cap, "%s", h.upName);
        else std::snprintf(out, cap, "Up from the room (%s)", h.upLabel);
        return;
    }
    out[0] = 0;
}

void devMove(int delta) {
    if (g_dev.count == 0) return;
    int step = delta > 0 ? 1 : -1, moves = delta > 0 ? delta : -delta;
    int sel = g_dev.sel;
    while (moves-- > 0) {
        int next = sel + step;
        while (next >= 0 && next < g_dev.count && g_dev.items[next].kind == 0) next += step;  // skip headings
        if (next < 0 || next >= g_dev.count) break;
        sel = next;
    }
    g_dev.sel = sel;
}

void openDevMenu(const Vec3& pos) {
    InterlockedExchange(&g_input.settingsOpen, 0);  // one menu at a time
    buildDevItems();
    g_dev.sel = 0;
    // Start on the spot nearest the player.
    float best = 1e30f;
    for (int i = 0; i < g_dev.count; ++i) {
        if (g_dev.items[i].kind == 0 || g_dev.items[i].kind >= 7) continue;
        Spot s = devItemSpot(g_dev.items[i]);
        float dx = s.x - pos.x, dy = s.y - pos.y, dz = (s.z - pos.z) * 2.f;
        float d = dx * dx + dy * dy + dz * dz;
        if (d < best) {
            best = d;
            g_dev.sel = i;
        }
    }
    g_dev.top = g_dev.sel - kDevRows / 2;
    InterlockedExchange(&g_input.devMenuOpen, 1);
    InterlockedExchange(&g_input.devNavKey, 0);
    g_dev.heldBit = 0;
}

void closeDevMenu() { InterlockedExchange(&g_input.devMenuOpen, 0); }

void drawDevMenu() {
    if (!vh.drawRect || !vh.drawText) return;
    if (g_dev.sel < g_dev.top + 1) g_dev.top = g_dev.sel - 1;  // keep the heading above it in view where it can be
    if (g_dev.sel >= g_dev.top + kDevRows) g_dev.top = g_dev.sel - kDevRows + 1;
    if (g_dev.top > g_dev.count - kDevRows) g_dev.top = g_dev.count - kDevRows;
    if (g_dev.top < 0) g_dev.top = 0;

    const float size = 0.0150f, step = 0.0215f, x = 0.012f, y = 0.08f, pad = 0.008f, coordX = 0.20f, w = 0.34f;
    int rows = g_dev.count - g_dev.top < kDevRows ? g_dev.count - g_dev.top : kDevRows;
    float h = pad + step * (rows + 2.6f) + pad;
    vh.drawRect(x, y, w, h, withAlpha(0x0D1117u, 0.82f));
    vh.drawRect(x, y, 0.0018f, h, withAlpha(0x34E0A1u, 1.f));

    int spots = 0, selNumber = 0;
    for (int i = 0; i < g_dev.count; ++i)
        if (g_dev.items[i].kind != 0 && g_dev.items[i].kind < 7) {
            ++spots;
            if (i == g_dev.sel) selNumber = spots;
        }
    char title[96];
    std::snprintf(title, sizeof title, "Hotel spots (%d of %d)", selNumber, spots);
    vh.drawText(title, x + pad, y + pad, size, withAlpha(0xE6EDF3u, 1.f), 0);

    float ry = y + pad + step * 1.3f;
    for (int r = 0; r < rows; ++r, ry += step) {
        int i = g_dev.top + r;
        const DevItem& it = g_dev.items[i];
        char name[96];
        devItemName(it, name, sizeof name);
        if (it.kind == 0) {
            vh.drawText(name, x + pad, ry, size, withAlpha(0x34E0A1u, 1.f), 0);
            continue;
        }
        bool sel = i == g_dev.sel;
        if (sel) vh.drawRect(x + 0.003f, ry - 0.002f, w - 0.006f, step, withAlpha(0x34E0A1u, 0.28f));
        uint32_t col = sel ? 0xFFFFFFu : 0xC9D1D9u;
        vh.drawText(name, x + pad + 0.010f, ry, size, withAlpha(col, 1.f), 0);
        if (it.kind >= 7) continue;  // a switch: no position
        Spot s = devItemSpot(it);
        char where[64];
        std::snprintf(where, sizeof where, "%.2f, %.2f, %.2f", s.x, s.y, s.z);
        vh.drawText(where, x + coordX, ry, size * 0.92f, withAlpha(sel ? 0xE6EDF3u : 0x8A96A5u, 1.f), 0);
    }
    char menuKey[32], help[128];
    keyLabel(cfg.devMenuKey, menuKey, sizeof menuKey);
    std::snprintf(help, sizeof help, "Up/Down pick   Enter or A: teleport (or switch)   %s: close", menuKey);
    vh.drawText(help, x + pad, ry + step * 0.3f, size * 0.9f,
        withAlpha(0x8A96A5u, 1.f), 0);
}

// A Developer Mode teleport: no fade. Stand on the spot facing the way it was saved, so its prompt comes up as if the
// player had walked there (no 30 s stair wait, no quiet time). Held still a moment while the floor loads.

void devTeleport(const Ped& p, int hotel, const Spot& to, ULONGLONG now) {
    Hotel& h = g_hotels[hotel];
    Vec3 v;
    v.x = to.x;
    v.y = to.y;
    v.z = to.z;
    requestCollisionAt(v);
    setEntityCoords(p, v);
    setEntityHeading(p, to.heading);
    freezePlayer(p, true);
    g_dev.frozenUntil = now + 700;
    cameraBehind();
    h.atEntrance = h.atExit = false;
    h.offeredUp = h.offeredDown = h.quietUntil = 0;
    g_offer = Offer{};
    vlog("dev teleport: %s at %.2f, %.2f, %.2f", h.name, v.x, v.y, v.z);
}

// While the menu is up: its keys and the pad's D-pad and A are the menu's (the prompts still show, but take no
// input). Returns true when it has the frame.
bool devMenuTick(const Ped& p, uint32_t pad, uint32_t padDown, ULONGLONG now, bool canTravel) {
    if (!g_input.devMenuOpen) return false;
    if (vh.blockGameInput) vh.blockGameInput(kBlockPadNav);
    if (vh.blockGameKey) {
        const int keys[] = {VK_UP, VK_DOWN, VK_PRIOR, VK_NEXT, VK_RETURN, VK_HOME, VK_END};
        for (int k : keys) vh.blockGameKey(k);
        if (cfg.devMenuKey) vh.blockGameKey(cfg.devMenuKey);
    }
    int key = static_cast<int>(InterlockedExchange(&g_input.devNavKey, 0));
    if (key == VK_UP) devMove(-1);
    if (key == VK_DOWN) devMove(1);
    if (key == VK_PRIOR) devMove(-(kDevRows - 2));
    if (key == VK_NEXT) devMove(kDevRows - 2);
    if (key == VK_HOME) devMove(-kMaxDevItems);
    if (key == VK_END) devMove(kMaxDevItems);
    // D-pad Up / Down, repeating while held; Left / Right a page.
    if (padDown & Pad::Up) devMove(-1);
    if (padDown & Pad::Down) devMove(1);
    if (padDown & Pad::Left) devMove(-(kDevRows - 2));
    if (padDown & Pad::Right) devMove(kDevRows - 2);
    uint32_t held = pad & (Pad::Up | Pad::Down);
    if (held != g_dev.heldBit) {
        g_dev.heldBit = held;
        g_dev.repeatAt = now + 400;
    } else if (held && now >= g_dev.repeatAt) {
        devMove(held & Pad::Up ? -1 : 1);
        g_dev.repeatAt = now + 70;
    }
    if ((key == VK_RETURN || (padDown & Pad::A)) && g_dev.count > 0 && g_dev.items[g_dev.sel].kind != 0) {
        if (g_dev.items[g_dev.sel].kind == 7) {
            cfg.devInfoPanel = !cfg.devInfoPanel;
            WritePrivateProfileStringW(kSection, L"DevInfoPanel", cfg.devInfoPanel ? L"true" : L"false", g_iniPath);
        } else if (!canTravel) {
            notify("Dev: get out of the vehicle first");
        } else {
            // Straight there, no fade; the menu stays open (only the menu key closes it).
            const DevItem& it = g_dev.items[g_dev.sel];
            devTeleport(p, it.hotel, devItemSpot(it), now);
        }
    }
    drawDevMenu();
    return true;
}


